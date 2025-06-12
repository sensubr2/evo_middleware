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

#include "ABRBridgeSmoothStream.h"
#include "ABR_legacy.h"
#include "AccessUnitDeliverer.h"
#include "SegmentDeliverer.h"
#include "IAVManager.h"
#include "IPTVDecoderHal.h"
#include "SystemCounter.h"
#include "CXDrm.h"
#include <string>
#include <iostream>
#include <iomanip>
#include <fstream>

#define DEFAULT_DECODER_BUFFER_MARGIN_MS (2000)
#define CIRCULAR_BUFFER_TIMEOUT_MS (50)

/// Reasonable timeout to wait for another thread to complete processing, after which we will
/// probably start to run out of data.
#define ABR_REASONABLE_TIMEOUT_MS (1000)

/// Time to allow to download the next required subtitle fragment (in 90kHz ticks)
#define ABR_SUBTITLE_DOWNLOAD_MARGIN_PTS (500 * 90)

inline SSPK::TimeSpan_NTP NTP_FROM_MS( int64_t v )
{
    return( SSPK::TimeSpan_NTP::ConvertFrom( SSPK::TimeSpan_ms::FromTicks( v ) ) );
}

inline int64_t MS_FROM_NTP( int64_t v )
{
    return( SSPK::TimeSpan_ms::ConvertFrom( SSPK::TimeSpan_NTP::FromTicks( v ) ).Ticks() );
}

namespace legacy_abr {

#ifdef WIN32
// C4355: 'this' : used in base member initializer list
#pragma warning(disable: 4355)
#endif

void SmoothStreamFactory::Init() {
    porting::mutex::scoped_lock lock(m_lock);
    if (m_refCount == 0) {
        LOG_MILESTONE("SmoothStreamFactory Ctor");
        // These guys should only be done once
        IAVManager::Create();
        IPTV_HAL_Decoder_HALInit();
        //end
    }
    m_refCount++;
}
void SmoothStreamFactory::Destroy() {
    porting::mutex::scoped_lock lock(m_lock);
    m_refCount--;
    if (m_refCount == 0) {
        LOG_MILESTONE("SmoothStreamFactory Destructor");
        IAVManager::Destroy();
        IPTV_HAL_Decoder_HALExit();
    }
}

static SmoothStreamFactory f_smoothStreamFactory;

/*
 * extracts queries from uri strings
 * @param uri the uri string to parse.
 * @param queryString the name of the query to match.
 * @param keepNaming set true to keep the query name with a prepended '&' and appended '='
 * @return resultString the matching query string to append the resulting match to.
 */
static porting::string parseUriForQuery(const porting::string &uri, const char *queryString, bool keepNaming) {
    porting::string query("");
    // Only search through the query portion of the URI to ensure we don't find any weirdness
    porting::string::size_type uriQueryStart = uri.find('?');

    if (uriQueryStart != porting::string::npos) {
        porting::string uriQueryStrings = uri.substr(uriQueryStart, porting::string::npos);
        porting::string::size_type startPosition = uriQueryStrings.find(queryString);
        if (startPosition != porting::string::npos) {
            // build up a return value from the matched query name

            // identify the named part
            porting::string::size_type endNamePosition = uriQueryStrings.find("=", startPosition);
            if (endNamePosition != porting::string::npos) {
                size_t queryNameLength = endNamePosition + 1 - startPosition; // include the '='

                if (keepNaming) {
                    query += '&'; // prepend with an ampersand (only if the name is to be kept)
                    query += uriQueryStrings.substr(startPosition, queryNameLength);
                }

                // get the value part
                startPosition = startPosition + queryNameLength;
                porting::string::size_type endPosition = uriQueryStrings.find("&", startPosition);
                size_t queryValueLength;
                if (endPosition == porting::string::npos) {
                    queryValueLength = uri.length() - startPosition;
                } else {
                    queryValueLength = endPosition - startPosition;
                }

                query += uriQueryStrings.substr(startPosition, queryValueLength);
            }
        }
    }

    return query;
}

const int AbrBridgeSmoothStream::m_defaultCallbackReturnTimeExpectation = 250;

AbrBridgeSmoothStream * fp_current_instance = NULL;

/// Mutex to control access to opening SSPK sessions (used during AbrSetNextSource)
legacy_abr::porting::mutex f_mutexSetSource;

extern AbrBridgeBase * CreateAbrBridgeSmoothStream(const DEPRECATED_ABR_CALLBACKS &      callbacks,
                                                   const DEPRECATED_ABR_SESSION_CONFIG & config)
{
    return static_cast<AbrBridgeBase*>(new AbrBridgeSmoothStream(callbacks, config));
}

/// AbrBridgeSmoothStream statics
const legacy_abr::porting::string AbrBridgeSmoothStream::ms_CHUNK_CLASS_FRAGMENTS = "Fragments";
const legacy_abr::porting::string AbrBridgeSmoothStream::ms_CHUNK_CLASS_KEYFRAMES = "KeyFrames";

AbrBridgeSmoothStream::AbrBridgeSmoothStream(const DEPRECATED_ABR_CALLBACKS &callbacks,
                                             const DEPRECATED_ABR_SESSION_CONFIG &config,
                                             const std::string *id) :
    AbrBridgeBase(callbacks, config),
    m_timer(m_systemCounter),
    m_thread(new WorkThread<porting::shared_ptr<WorkFunctor> >),
    m_smoothTransport(0),
    m_manifest(0),
    m_session_type(config._sessionType),
    m_audioSelected(legacy_abr::porting::make_pair<AudioDetails::first_type, AudioDetails::second_type>(0, 0)),
    m_videoSelected(legacy_abr::porting::make_pair<VideoDetails::first_type, VideoDetails::second_type>(0, 0)),
    m_abrStatus(DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED),
    m_pendingSpeed(m_normalPlaybackSpeed),
    m_playreadyCustomData(""),
    m_handleSubtitlePesFragmentCallback(this),
    m_lastCurrentPositionMs(0) {

    // If no factory class has been created yet we need to create a new one.
    f_smoothStreamFactory.Init();

    // Create a circular buffer from the decrypt buffer (if there is one) or from
    // the system buffer (if there is one)
    if (config._decrypt._drm_decrypt_buffer) {
        m_circularBuffer.init(this, (char *)config._decrypt._drm_decrypt_buffer, config._decrypt._drm_decrypt_buffer_len);
    } else if (config._systemBuffer) {
        m_circularBuffer.init(this, config._systemBuffer, config._systemBufferLength);
    } else {
        // In the absence of either of these, create a zero sized buffer.
        // This will then use malloc for any blocks.
        m_circularBuffer.init(this, NULL, 0);
    }
    m_thread->start();

    if (id != NULL) {
        m_smoothTransport = SSPK::ISmoothTransport::CreateSmoothTransport(*id);
    } else {
        m_smoothTransport = SSPK::ISmoothTransport::CreateSmoothTransport();
    }

    m_smoothTransport->RegisterStatusCallback( this );
    m_smoothTransport->RegisterErrorCallback( this );
    m_smoothTransport->SetManifestCallback( this );

    // m_subtitlePes has not yet been populated with data, so setting the iterator to the end as a precaution.
    m_subtitleIterator = m_subtitlePes.end();
    
    m_lastProcessedSubtitlePesPts = DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED;
    m_selectedSubtitleStream.Release();

    // Override the default buffer delay to 2000ms (normally 900ms)
    const char *command = "defaultbufferdelay";
    char defaultBufferMarginMs[16];
    const char *firstBurstDelay = &defaultBufferMarginMs[0];
    snprintf(defaultBufferMarginMs, 16 * sizeof(char), "%d", DEFAULT_DECODER_BUFFER_MARGIN_MS);
    m_smoothTransport->SendExtendedCommand(command, 1, &firstBurstDelay);

    // Override the underflow threshold to 1000ms (usually zero)
    // This is required because the SSPK uses the audio stream to get pts values
    // that it can compare against the decoder clock, but we use the video pts...
    command = "avbufferunderflowthreshold";
    const char *underflowThreshold = "1000";
    m_smoothTransport->SendExtendedCommand(command, 1, &underflowThreshold);

    // Override the rebuffer threshold (usually 250) for the same reason as above
    command = "avrebufferthresholdms";
    const char *rebufferthreshold = "0";
    m_smoothTransport->SendExtendedCommand(command, 1, &rebufferthreshold);

    // Override the chunklist size limit, set to max accepted value
    // Default is only 6 hours of 2 second chunks, max is 48 hours, QC want to test 10 hour content
    command = "chunklistmaxsize";
    const char *chunklistmaxsize = "86400";
    m_smoothTransport->SendExtendedCommand(command, 1, &chunklistmaxsize);

    // Override the default ffwd and rwd speeds to match the standard STB ones
    command = "ffspeeds";
    const char * ffSpeeds[] = {"2", "6", "12", "30"};
    m_smoothTransport->SendExtendedCommand(command, 4, ffSpeeds);

    command = "rwspeeds";
    const char * rwSpeeds[] = {"-2", "-6", "-12", "-30"};
    m_smoothTransport->SendExtendedCommand(command, 4, rwSpeeds);

    // Override the default HTTP timeouts - we want to be able to notify the system of a 
    // network error in a fairly resoponsive manner.
    command = "httpresponsetimeout";
    const char * httpresponsetimeout = "5";
    m_smoothTransport->SendExtendedCommand(command, 1, &httpresponsetimeout);

    command = "httpinitialreceivetimeout";
    const char * httpinitialreceivetimeout = "5";
    m_smoothTransport->SendExtendedCommand(command, 1, &httpinitialreceivetimeout);
    
    command = "httpsubsequentreceivetimeout";
    const char * httpsubsequentreceivetimeout = "5";
    m_smoothTransport->SendExtendedCommand(command, 1, &httpsubsequentreceivetimeout);

}

AbrBridgeSmoothStream::~AbrBridgeSmoothStream() {
    // stop any more work being queued while we destroy this object
    m_thread->shutdown();

    if (m_manifest != NULL) {
        m_manifest->Release();
    }

    SSPK::ISmoothTransport::DestroySmoothTransport( m_smoothTransport );

    f_smoothStreamFactory.Destroy();
}

void AbrBridgeSmoothStream::storeDRMObjectHandle(legacy_abr::porting::uint32_t objHandle) {
    m_objectHandle = objHandle;
}

legacy_abr::porting::uint32_t AbrBridgeSmoothStream::retrieveDRMObjectHandle() {
    return m_objectHandle;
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

struct NoOpDecoderCallbacks {
    void operator()(SystemCounter &) {}
};

#endif

int AbrBridgeSmoothStream::getPendingSpeed() {
    return m_pendingSpeed;
}

void AbrBridgeSmoothStream::stop(const int stopMode) {
    LOG_MILESTONE("Stopping delivery");

    // Asynchronous Stop (will always be followed by DestroySession)
    if (stopMode & DEPRECATED_ABR_STOP_ASYNCHRONOUS) {
        m_inConnectionRetry = false;
        porting::shared_ptr<WorkFunctor> functor(new DoAsyncStop(this));
        m_thread->post(functor);
    }

    //Normal stop
    else {
        // SSPK doesn't have a "stop" so we'll just pause playback...
        // Enqueue the pause to the worker thread
        porting::shared_ptr<WorkFunctor> pauseFunctor = 
            new PauseFunctor(this, DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING, DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED);
        m_thread->post(pauseFunctor);
        waitForTunerStateChange(DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED);
    }
}

void AbrBridgeSmoothStream::doAsyncStop() {

    // Close the smooth transport
    m_smoothTransport->Close();

    // Send the delivery mode change notification - This will also block this thread until the delivery
    // mode change has been received.
    changeDeliveryMode(DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING, DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED);

    // Destroy any DRM object associated with the tuned service before we close it
    if (m_objectHandle != 0) {
        CXDrm::DestroyVGCDRMObject(m_objectHandle);
        m_objectHandle = 0;
    }

    // Send the flush complete notification
    handleFlushCompleteNotification();

}

void AbrBridgeSmoothStream::DoAsyncStop::operator()() {
    getAbrBridge()->doAsyncStop();
}

unsigned long long manifestTimeToMs(long long time) {
    return (time / 90);
}

bool AbrBridgeSmoothStream::evaluateSubtitlePosition(DEPRECATED_ABR_PTS_90_KHZ currentPositionPts) {

    bool downloadNewSubtitle = false;

    // Loop around the available subtitle fragments to find one that is the nearest match to
    // our current playback time, and if found return a bool to indicate that we need to download it.
    legacy_abr::porting::vector<_DEPRECATED_ABR_PES>::iterator it = m_subtitlePes.begin();
    for (; it != m_subtitlePes.end(); it++) {          
        if (it->_pts <= currentPositionPts) { // The position is not before the subtitles start
            legacy_abr::porting::vector<_DEPRECATED_ABR_PES>::iterator nextIterator = it;                
            nextIterator++;

            if (nextIterator != m_subtitlePes.end()) {
                if (nextIterator->_pts > currentPositionPts) {
                    if ((nextIterator->_pts - currentPositionPts) < ABR_SUBTITLE_DOWNLOAD_MARGIN_PTS) {
                        m_subtitleIterator = nextIterator;                            
                    } else if (m_subtitleIterator != it) {                            
                        m_subtitleIterator = it;
                    } else {
                        // MISRA compliance
                    }
                    downloadNewSubtitle = true;
                    break;
                } 
            } else {
                m_subtitleIterator = it;
                downloadNewSubtitle = true;
            }
        }
    }

    return downloadNewSubtitle;
}

void AbrBridgeSmoothStream::handleSubtitlePes(DEPRECATED_ABR_PTS_90_KHZ currentPositionPTS) {

    // Lock to ensure that we don't race with any stream selection callbacks.
    porting::mutex::scoped_lock l(m_mutexStreamSelection);

    while (!m_streamsSelected) {
        m_conditionStreamSelection.wait(l);
    }

    if (m_subtitleStreamPresent) {

        if (!m_subtitlePes.empty()) {
            bool needToHandle = false;

            if (m_lastProcessedSubtitlePesPts != DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED) { // Normal flow, no need to recalculate position
                if (m_subtitleIterator != m_subtitlePes.end()) {
                    legacy_abr::porting::vector<_DEPRECATED_ABR_PES>::iterator subtitleIteratorNext = m_subtitleIterator;
                    subtitleIteratorNext++;
                    if (subtitleIteratorNext != m_subtitlePes.end()) {
                        if ((subtitleIteratorNext->_pts - currentPositionPTS) < ABR_SUBTITLE_DOWNLOAD_MARGIN_PTS) { // Less than 0.5 s left until the next subtitle PES. Download now.
                            needToHandle = true;
                            m_subtitleIterator = subtitleIteratorNext; // Save for the next call to handleSubtitlePes
                        } else {
                            if (currentPositionPTS > subtitleIteratorNext->_pts) { // The position might have advanced too quickly and we could have missed the 500 boundary
                                needToHandle = evaluateSubtitlePosition(currentPositionPTS);
                            }
                        }
                    }
                }
            } else { // Start or resume
                needToHandle = evaluateSubtitlePosition(currentPositionPTS);
            }

            if (needToHandle && 
                (m_lastProcessedSubtitlePesPts != m_subtitleIterator->_pts)) {
                m_lastProcessedSubtitlePesPts = m_subtitleIterator->_pts;
                m_handleSubtitlePesFragmentCallback.setPes(m_subtitleIterator.operator->());

                legacy_abr::porting::vector<AutoRefPtr<IManifestTrack> > selectedTracks;
                m_selectedSubtitleStream->GetSelectedTracks(&selectedTracks);
                AutoRefPtr<IManifestTrack> selectedTrack = selectedTracks.front();

                int64_t fragmentTime = SSPK::TimeSpan_hns::ConvertFrom( SSPK::TimeSpan_PTS::FromTicks( m_subtitleIterator->_pts ) ).Ticks();
                ChunkIterator itChunk = m_selectedSubtitleStream->GetIterator(fragmentTime, fragmentTime);

                pkRESULT rv = m_selectedSubtitleStream->DownloadFragmentAsync(itChunk, selectedTrack, (size_t)-1, &m_handleSubtitlePesFragmentCallback); 
                if (pkFAILED(rv)) {
                    LOG_ERROR("Subtitle download failed:" + paramToStr(rv));
                }
            }
        }
    }
}

void AbrBridgeSmoothStream::start() {
    LOG_MILESTONE("Starting delivery");
    porting::shared_ptr<WorkFunctor> functor = new DoPlay(this);
    m_thread->post(functor);
}

void AbrBridgeSmoothStream::pause() {
    LOG_MILESTONE("Pausing delivery");

    // Enqueue the pause to the worker thread
    porting::shared_ptr<WorkFunctor> pauseFunctor = 
        new PauseFunctor(this, DEPRECATED_ABR_DELIVERY_MODE_PAUSED, DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED);
    m_thread->post(pauseFunctor);
    waitForTunerStateChange(DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED);

    // If we were going to post HEAD requests to the server to keep the connection alive (which
    // is only necessary for playback of local PDL content) this would be the place to do it
    // by creating a new DoKeepAlive functor and posting it to our queue...
    // However we aren't doing that right now
}

void AbrBridgeSmoothStream::resume() {
    // IMPORTANT: STB is currently relying on resume having the same behaviour
    // as AbrStart.  We could change it now, but it's risky, so just note that
    // any changes to resume will require development and verification for STB
    // also once it has been delivered.
    LOG_MILESTONE("Resuming delivery");
    porting::shared_ptr<WorkFunctor> functor = new DoPlay(this);
    m_thread->post(functor);
}

void AbrBridgeSmoothStream::setNextSource(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode, bool flushBuffer) {

    // Call close on the transport in case we're moving to a new URI...
    m_smoothTransport->Close();
    // Complete any queued operations left over from the old transport
    m_thread->waitUntilDrained();

    // Destroy any DRM object associated with the tuned service before we close it
    if (m_objectHandle != 0) {
        CXDrm::DestroyVGCDRMObject(m_objectHandle);
        m_objectHandle = 0;
    }
    // lock access so that we don't try and tune on another session, so that the SSPK (HAL wrapper)
    // can get a pointer to this bridge class.
    legacy_abr::porting::mutex::scoped_lock l(f_mutexSetSource);
    fp_current_instance = this;

    // Reset subchannel and stream selection details.
    m_inConnectionRetry = false;
    m_subChannelDetails.clear();
    m_videoSelected.second = 0;

    /*
     * Note: All customer projects will execute the conditional statements below
     *       Parsing has to be done before Open is called on the smooth transport.
     */
    if (m_sessionConfig._sessionType == DEPRECATED_ABR_SESSION_TYPE_PLAYBACK &&
        m_sessionConfig._protocolType == DEPRECATED_ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING)
    {
        // look for 'customdata' first
        m_playreadyCustomData = parseUriForQuery(uri, "customdata", false);

        if (m_playreadyCustomData != "") {
            // if the "customdata" query string was found don't bother looking for any other query strings
        } else {
            // parse for any query strings required as user content in a PlayReady license challenge.
            m_playreadyCustomData = "";
            m_playreadyCustomData += parseUriForQuery(uri, "environment", true);
            m_playreadyCustomData += parseUriForQuery(uri, "media_type", true);
            m_playreadyCustomData += parseUriForQuery(uri, "media_pointer", true);
        }
    }

    // Open the new manifest: playback will be triggered within the ManifestReady callback handler
    m_uri = uri;
    m_nextPosition = seekPosition;
    m_nextPositionMode = positionMode;
    m_playOnNetworkRecovery = false;
    m_smoothTransport->Open(m_uri, SSPK::SmoothTransportProtocol_Mbr, false);
}

bool AbrBridgeSmoothStream::querySourceUri(const porting::string &uri, const int seekPosition, const DEPRECATED_ABR_POSITION_TYPE positionMode) {
    LOG_ERROR("AbrQuerySourceUri is not supported in HSS.");
    return false;
}

void AbrBridgeSmoothStream::doHandleStreamingReady() {

    // Pass an empty chunk info structure
    DEPRECATED_ABR_CHUNK_INFO emptyInfo;
    memset(&emptyInfo, 0, sizeof(DEPRECATED_ABR_CHUNK_INFO));

    // And these flags
    const bool followingFlush = true;
    const bool followingEcmPsiChange = false;

    handleStreamingReady(emptyInfo, followingFlush, followingEcmPsiChange);
}

void AbrBridgeSmoothStream::seek(const int seekPositionMs, const DEPRECATED_ABR_POSITION_TYPE positionMode) {

    // Get the current playback position in milliseconds
    SSPK::TimeSpan_NTP currentPositionNTP;
    m_smoothTransport->GetCurrentPlaybackTime(&currentPositionNTP);
    int64_t currentPositionMs = SSPK::TimeSpan_ms::ConvertFrom(currentPositionNTP).Ticks();

    // Convert the seek position according to the position mode
    //    ABR_POSITION_START_POINT, ABR_POSITION_REVIEW_BUFFER_START & ABR_POSITION_RESTART: Seek from the beginning of the asset
    //
    m_pendingSeekPositionMs = seekPositionMs;
    if (positionMode == DEPRECATED_ABR_POSITION_RELATIVE) {
        m_pendingSeekPositionMs = currentPositionMs + seekPositionMs;
    } else if (positionMode == DEPRECATED_ABR_POSITION_END_POINT) {
        m_pendingSeekPositionMs = m_assetEndTimeMs + seekPositionMs;
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }

    // Check for clipping
    const int approxChunkDurationMs = 2000;
    int64_t endClipplingPoint = 0LL;

    if (m_manifest) {
        if (m_manifest->IsLive()) {
            // no additional back off time should be removed from the clipping point at the end of a live asset
            // because the SSPK will also back off using internal values (sslivebackoffsec + ssliveplaybackoffsetsec)
            endClipplingPoint = m_assetEndTimeMs;
        } else {
            // remove one chunks-worth of playtime from the clipping point at the end of a VOD asset
            endClipplingPoint = m_assetEndTimeMs - approxChunkDurationMs;
        }
    }

    m_pendingSeekBoundaryClipping = DEPRECATED_ABR_SEEK_NOT_CLIPPED;

    if (m_pendingSeekPositionMs < 0) {
        m_pendingSeekPositionMs = 0;
        m_pendingSeekBoundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_START;
    } else if (m_pendingSeekPositionMs > endClipplingPoint) {
        m_pendingSeekPositionMs = endClipplingPoint;
        m_pendingSeekBoundaryClipping = DEPRECATED_ABR_SEEK_CLIPPED_END;
    } else {
        // MISRA requirement to terminate if-else-if with an unconditional else
    }

    // Flag the pending seek - to be invoked the next time AbrStart or AbrResume is called
    m_aSeekIsPending = true;
}

int AbrBridgeSmoothStream::getAttainedSeekPosition(DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING &boundaryClipping) {

    // Initialise the return values
    boundaryClipping = DEPRECATED_ABR_SEEK_NOT_CLIPPED;
    int seekPositionMs = 0;

    // Set them from a pending seek request
    if (m_aSeekIsPending) {
        seekPositionMs = m_pendingSeekPositionMs;
        boundaryClipping = m_pendingSeekBoundaryClipping;
    }

    // Ensure a streaming ready callback is invoked
    porting::shared_ptr<WorkFunctor> functor(new DoStreamingReady(this));
    m_thread->post(functor);

    return seekPositionMs;
}

int AbrBridgeSmoothStream::getCurrentPosition(const DEPRECATED_ABR_POSITION_TYPE positionMode) {

    int64_t currentPositionMs = 0;
    bool transitionHappensNow = false;
    {
        legacy_abr::porting::mutex::scoped_lock lock(m_currentPositionMutex);
        transitionHappensNow = m_transitionHappensNow;
    } 

    // If a play, pause or stop transition is happening now or we're not delivering, return the previous retrieved current position.
    if(transitionHappensNow || (m_pendingDeliveryMode != DEPRECATED_ABR_DELIVERY_MODE_DELIVERING)) {
        if (transitionHappensNow) {
            LOG_MESSAGE("Trying to get the current position while a transition is happening."); 
        } else {
            LOG_MESSAGE("Trying to get the current position while we're not delivering."); 
        }

        if (m_aSeekIsPending) {
            LOG_MESSAGE("Returning the pending seek position"); 
            currentPositionMs = m_pendingSeekPositionMs;
        } else { 
            LOG_MESSAGE("Returning the last retrieved current position"); 
            currentPositionMs = m_lastCurrentPositionMs;
        }
    } else { // Otherwise calculate and return the accurate current position.

        // If there is a pending seek then we should initialise to it instead of querying the SSPK
        // whos current playback time will not change until a call to start/resume has been completed
        if (m_aSeekIsPending) {
            currentPositionMs = m_pendingSeekPositionMs;
        }

        // otherwise initialise to the SSPK current playback position
        else {
            SSPK::TimeSpan_NTP currentPositionNTP;
            m_smoothTransport->GetCurrentPlaybackTime(&currentPositionNTP);
            currentPositionMs = SSPK::TimeSpan_ms::ConvertFrom(currentPositionNTP).Ticks();
        }

        // ABR_POSITION_START_POINT, ABR_POSITION_REVIEW_BUFFER_START & ABR_POSITION_RESTART:
        // Position from the beginning of the asset
        //
        if (positionMode == DEPRECATED_ABR_POSITION_RELATIVE) {
            currentPositionMs = 0;
        } else if (positionMode == DEPRECATED_ABR_POSITION_END_POINT) {
            currentPositionMs -= m_assetEndTimeMs;
        } else {
            // MISRA requirement to terminate if-else-if with an unconditional else
        }
    }
    // Store this current position as the last retrieved one.
    m_lastCurrentPositionMs = currentPositionMs;

    LOG_LOW("Current position returned is " + porting::lexical_cast<porting::string>(currentPositionMs));
    return static_cast<int>(currentPositionMs);
}

void AbrBridgeSmoothStream::doResetConnection() {
    if (m_inConnectionRetry) {
        LOG_ERROR("Lost download connection: attempting to reconnect");

        // Ensure we reset our delivery mode, otherwise we won't allow ourselves to start up.
        m_pendingDeliveryMode = DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING;

        // Load up the manifest again (or for the first time)
        // Playback will be triggered from the last known position within the ManifestReady callback handler
        m_smoothTransport->Open(m_uri, SSPK::SmoothTransportProtocol_Mbr, false);
    }
}

void AbrBridgeSmoothStream::ResetConnection::operator()() {
    getAbrBridge()->doResetConnection();
}

void AbrBridgeSmoothStream::ErrorCallback(SSPK::SmoothTransportError& error)
{
    DEPRECATED_ABR_STATUS sc;
    bool send = true;

    switch( error._errorCode )
    {
    case SSPK::SmoothTransportError_ManifestParseFailed:
    case SSPK::SmoothTransportError_ManifestVersionUnsupported:
    case SSPK::SmoothTransportError_ManifestInvalid:
    case SSPK::SmoothTransportError_ManifestHttpInvalidResult:
    case SSPK::SmoothTransportError_ChunkHdrParseFailed:
    case SSPK::SmoothTransportError_ChunkInvalidData:
        if (m_session_type == DEPRECATED_ABR_SESSION_TYPE_PLAYBACK) {
            sc = DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT;
        } else {
            sc = DEPRECATED_ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT;
        }
        break;

    case SSPK::SmoothTransportError_SocketOpenFailed:
        // this indicates an error opening the socket - probably due to a bad uri string
        LOG_ERROR("Failed to open socket");
        if (m_session_type == DEPRECATED_ABR_SESSION_TYPE_PLAYBACK) {
            sc = DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION;
        } else {
            sc = DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE;
        }
        break;

    case SSPK::SmoothTransportError_SocketAlreadyClosed:
    case SSPK::SmoothTransportError_SocketReadError:
    case SSPK::SmoothTransportError_SocketConnectFailed:
    case SSPK::SmoothTransportError_SocketSendFailed:
    case SSPK::SmoothTransportError_SocketRecvFailed:
    case SSPK::SmoothTransportError_HttpParseResponseFailed:
    case SSPK::SmoothTransportError_HttpInvalidResult:
    case SSPK::SmoothTransportError_HttpTooManyRedirect:
    case SSPK::SmoothTransportError_HttpRedirectFailed:
    case SSPK::SmoothTransportError_HttpRedirectNotAllowed:
    case SSPK::SmoothTransportError_HttpCreateFailed:
        if (m_session_type == DEPRECATED_ABR_SESSION_TYPE_PLAYBACK) {
            sc = DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION;
            // If there is an HTTP related error case we want to retry the session -
            // we will do this by posting a functor to our worker thread which will 
            // attempt to re-tune the session. In this scenario we want to suppress
            // additional error notifications until we have successfully tuned again.
            if (m_inConnectionRetry) {
                send = false;
            } else {
                m_inConnectionRetry = true;
            }
            porting::shared_ptr<WorkFunctor> functor(new ResetConnection(this));
            m_thread->post(functor);
        } else {
            sc = DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE;
        }
        break;

    /*The cases below are not specified in Work Package 2231. Mapped to default error codes.*/
    case SSPK::SmoothTransportError_Unknown:
    case SSPK::SmoothTransportError_TunerAllocationFailure:
    case SSPK::SmoothTransportError_TunerSharedReceivers:
    case SSPK::SmoothTransportError_ChunkConnectHttpInvalidResult:
    case SSPK::SmoothTransportError_ChunkNextHttpInvalidResult:
    case SSPK::SmoothTransportError_DrmInitFailed:
    default:
        if (m_session_type == DEPRECATED_ABR_SESSION_TYPE_PLAYBACK) {
            sc = DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION;
        } else {
            sc = DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE;
        }
        break;
    }

    if (send) {
        handleStatusNotification(sc);
    }
}

void AbrBridgeSmoothStream::StatusCallback(SSPK::SmoothTransportStatus& status)
{
    DEPRECATED_ABR_STATUS sc;
    bool send = true;
    switch( status._update )
    {
    case SSPK::SmoothTransportStatus_Unknown:
        send = false;
        break;
    case SSPK::SmoothTransportStatus_Heartbeat:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_HEARTBEAT;
        break;
    case SSPK::SmoothTransportStatus_TunerStateChanged:
        {
            bool notify = false;
            switch( status._currentState )
            {
            case SSPK::SmoothTransportTunerState_Unknown:
                send = false;
                break;
            case SSPK::SmoothTransportTunerState_Tuning:
                sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_TUNING;
                break;
            case SSPK::SmoothTransportTunerState_Playing:
                sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING;
                notify = true;
                break;
            case SSPK::SmoothTransportTunerState_Paused:
                sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED;
                notify = true;
                break;
            case SSPK::SmoothTransportTunerState_MediaEnded:
                sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_MEDIA_ENDED;
                // If we're playing a trick mode we don't want to report the end
                // of data immediately since some data will be queued in our circular
                // buffer, waiting to be paced out.
                if (m_circularBuffer.getNumAllocations() == 0U) {
                    handleEndOfData();
                } else {
                    m_endOfDataSeen = true;
                }
                break;
            case SSPK::SmoothTransportTunerState_Detuned:
                sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_DETUNED;
                break;
            case SSPK::SmoothTransportTunerState_Closed:
                sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED;
                notify = true;
                break;
            default:
                send = false;
                break;
            }
            if (send) {
                // For tuner state changes we are only interested in if the tuner is playing or paused or closed
                legacy_abr::porting::mutex::scoped_lock l(m_mutexTunerStateChange);
                m_abrStatus = sc;
                if (notify) {
                    m_conditionTunerStateChange.notify_all();
                }
            }
        }
        break;
    case SSPK::SmoothTransportStatus_Streaming:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_STREAMING;
        break;
    case SSPK::SmoothTransportStatus_Rendering:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_RENDERING;
        break;
    case SSPK::SmoothTransportStatus_Underrun:
        sc = DEPRECATED_ABR_STATUS_BANDWIDTH_TOO_LOW;
        break;
    case SSPK::SmoothTransportStatus_Rebuffer:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_REBUFFER;
        break;
    case SSPK::SmoothTransportStatus_StartEndTime:
        m_assetEndTimeMs = SSPK::TimeSpan_ms::ConvertFrom(status._endTime).Ticks();
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_START_END_TIME;
        break;
    case SSPK::SmoothTransportStatus_DrmStateChanged:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DRM_STATE_CHANGED;
        break;
    case SSPK::SmoothTransportStatus_BitrateChanged:
        {
            sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_BITRATE_CHANGED;
            m_currentBitrate = atoi(status._additionalInfo.c_str());
            doHandleStatistics();
        }

        break;
    case SSPK::SmoothTransportStatus_DecoderError:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DECODER_ERROR;
        break;
    case SSPK::SmoothTransportStatus_ChunkConnectHttpInvalid:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_CONNECT_HTTP_INVALID;
        break;
    case SSPK::SmoothTransportStatus_NextChunkHttpInvalid:
        sc = DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION;
        break;
    case SSPK::SmoothTransportStatus_ChunkHdrHttpInvalid:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_HTTP_INVALID;
        break;
    case SSPK::SmoothTransportStatus_ChunkHdrError:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_ERROR;
        break;
    case SSPK::SmoothTransportStatus_AtWindowEdge:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_AT_WINDOW_EDGE;
        break;
    case SSPK::SmoothTransportStatus_EndOfLive:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_END_OF_LIVE;
        break;
    case SSPK::SmoothTransportStatus_OutsideWindowEdge:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_OUTSIDE_WINDOW_EDGE;
        break;
    case SSPK::SmoothTransportStatus_SegmentManifestError:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_SEGMENT_MANIFEST_ERROR;
        break;
    case SSPK::SmoothTransportStatus_DrmInitError:
        sc = DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DRM_INIT_ERROR;
        break;
    default:
        send = false;
        break;
    }

    if (send)
    {
        handleStatusNotification(sc);
    }
}

void AbrBridgeSmoothStream::StreamSelectedCallback(_In_ StreamSelectedEventArgs* pEventArgs) {
    LOG_MILESTONE("AbrBridgeSmoothStream::StreamSelectedCallback");

    porting::mutex::scoped_lock l(m_mutexStreamSelection);
    
    legacy_abr::porting::vector<AutoRefPtr<IManifestStream> > availableStreams;
    m_manifest->GetAvailableStreams(&availableStreams);  
    legacy_abr::porting::vector<AutoRefPtr<IManifestStream> >::iterator streamIter = availableStreams.begin();

    int streamId = 0;

    for ( ; streamIter != availableStreams.end(); ++streamIter) {
        if (streamId == m_selectedSubtitleId) {
            legacy_abr::fp_current_instance->setSelectedSubtitleStream(*streamIter);            
        }
        ++streamId;
    }
    legacy_abr::fp_current_instance->collectSubtitlePes();

    m_streamsSelected = true;
    m_conditionStreamSelection.notify_all();
}

pkRESULT AbrBridgeSmoothStream::OnFragmentData(_In_ pkRESULT hrResult,
                                               _In_ CHUNK_INFO* pChunkInfo,
                                               _In_opt_ IRefBuffer* pBuffer,
                                               _In_ bool fFinalBuffer,
                                               _In_ size_t cbTotalLength )
{
    LOG_MILESTONE("AbrBridgeSmoothStream::OnFragmentData");

    return pkS_OK;
}

void AbrBridgeSmoothStream::getCodecs(DEPRECATED_ABR_STREAM_TYPE type, legacy_abr::porting::vector<AutoRefPtr<IManifestTrack> >& streamTracks, legacy_abr::porting::vector<unsigned int>& streamCodecs) {

    for (legacy_abr::porting::vector<AutoRefPtr<IManifestTrack> >::iterator trackIter = streamTracks.begin(); trackIter != streamTracks.end(); ++trackIter) {
        bool found = false;
        for (legacy_abr::porting::vector<unsigned int>::iterator codecIter = streamCodecs.begin(); codecIter != streamCodecs.end() && !found ; ++codecIter){
            if(type == DEPRECATED_ABR_STREAM_VIDEO && (*trackIter)->FourCC() == *codecIter) {
                    found = true;
            }else if ((*trackIter)->AudioTag() == *codecIter) {
                found = true;
            } else {
                // MISRA requirement to terminate if-else-if with an unconditional else
            }
        }
        if (!found) {
            if (type == DEPRECATED_ABR_STREAM_VIDEO) {
                streamCodecs.push_back((*trackIter)->FourCC());
            } else {
                streamCodecs.push_back((*trackIter)->AudioTag());
            }
        }
    }
}

void AbrBridgeSmoothStream::doHandleManifestReady() {
    LOG_MESSAGE("Processing worker for ManifestReadyCallback");
    // If this is the first stream selection, notify that we're ready to go
    DEPRECATED_ABR_ASSET_TYPE type;
    if (m_manifest->IsLive()) {
        type = DEPRECATED_ABR_ASSET_TYPE_LIVE;
    } else {
        type = DEPRECATED_ABR_ASSET_TYPE_VOD;
    }
    if (!m_inConnectionRetry) {
        if (m_manifest->IsLive()) {
            // If we have a live source, default behaviour should be to start from the live point.
            // This requires seeking to the end point.
            seek(0, DEPRECATED_ABR_POSITION_END_POINT);
            LOG_MESSAGE("Live asset, seeking at the end");
        } else {
            // Use the seek position set up from setNextSource
            seek(m_nextPosition, m_nextPositionMode);
        }
        // only do this if we're not recovering from a lost network connection
        handleStartOfAssetDownload(type,
            static_cast<int>(convertToMs(m_manifest->Duration())));
        handleStartOfData();
    }
    // Make a handle streaming ready callback
    doHandleStreamingReady();

    if (m_inConnectionRetry) {
        // we had previously lost our network connection
        if (m_playOnNetworkRecovery) {
            // trigger playback from the last position we had before we lost the connection
            DEPRECATED_ABR_PTS_90_KHZ resetPts = getLastDisplayPts();
            const int seekPositionMs = SSPK::TimeSpan_ms::ConvertFrom( SSPK::TimeSpan_PTS::FromTicks( resetPts ) ).Ticks();
            seek(seekPositionMs, DEPRECATED_ABR_POSITION_START_POINT);
            doPlay();
        } else {
            // the network has now recovered, don't do anything else
            m_inConnectionRetry = false;
        }
    }
}

void AbrBridgeSmoothStream::HandleManifestReady::operator()() {
    getAbrBridge()->doHandleManifestReady();
}

void AbrBridgeSmoothStream::ManifestReadyCallback(_In_ IManifest* pManifest, pkRESULT result)
{
    LOG_MILESTONE("AbrBridgeSmoothStream::ManifestReadyCallback result="+paramToStr(result));

    if (SUCCEEDED(result)) {
        // Release any old manifest we have
        if (m_manifest != NULL) {
            m_manifest->Release();
        }

        m_manifest = pManifest;
        m_manifest->AddRef();
        m_assetEndTimeMs = convertToMs(m_manifest->Duration()) + MS_FROM_NTP(m_manifest->StartTime());

        refreshStreams();
        LOG_MESSAGE("enqueue worker for ManifestReadyCallback");
        porting::shared_ptr<WorkFunctor> functor(new HandleManifestReady(this));
        m_thread->post(functor);
    }
}

void AbrBridgeSmoothStream::refreshSubchannels() {
    porting::shared_ptr<WorkFunctor> functor(new DoSubchannelRefresh(this));
    m_thread->post(functor);
}

void AbrBridgeSmoothStream::DoSubchannelRefresh::operator()() {
    getAbrBridge()->doSubchannelRefresh();
}

void AbrBridgeSmoothStream::doSubchannelRefresh()
{
    legacy_abr::porting::vector< AutoRefPtr<IManifestStream> > currentSelection;
    legacy_abr::porting::vector< AutoRefPtr<IManifestTrack> > availableTracks;
    legacy_abr::porting::vector< AutoRefPtr<IManifestTrack> > selectedTracks;
    legacy_abr::porting::vector< AutoRefPtr<IManifestTrack> >::iterator trackIter;
    IManifestStream * videoStream = NULL;
    bool makeCallback = (!m_inConnectionRetry || m_subChannelDetails.empty());
    unsigned long maxBitrate = 0;

    // Get the selected streams
    m_manifest->GetSelectedStreams(&currentSelection);

    legacy_abr::porting::vector< AutoRefPtr<IManifestStream> >::iterator streamIter = currentSelection.begin();

    for ( ; streamIter != currentSelection.end(); ++streamIter) {
        // Just look at the video track for now...
        if (MediaStreamTypeVideo == (*streamIter)->Type()) {
            videoStream = *streamIter;

            // Get the available tracks for the stream
            (*streamIter)->GetAvailableTracks(&availableTracks);
            trackIter = availableTracks.begin();

            if (makeCallback) {
                // clear the last subchannel details before putting new ones in
                m_subChannelDetails.clear();

                for ( ; trackIter != availableTracks.end(); ++trackIter) {
                    DEPRECATED_ABR_SUBCHANNEL_DETAIL currentTrack;


                    // Form this up into an DEPRECATED_ABR_SUBCHANNEL_DETAIL structure
                    currentTrack._bitrate = (*trackIter)->Bitrate();
                    currentTrack._horizontalRes = (*trackIter)->MaxWidth();
                    currentTrack._verticalRes = (*trackIter)->MaxHeight();
                    currentTrack._canBeSelected = 1;

                    m_subChannelDetails.push_back(currentTrack);
                }
            }
            break;
        }
    }

    if (makeCallback) {
        if (NULL != videoStream) {
            // Calculate average chunk duration
            HRESULT hr;
            CHUNK_INFO chunkInfo;
            ChunkIterator itChunk = videoStream->GetFirstInCurrentChunkList();

            unsigned int counter = 0;
            while( SUCCEEDED( hr = videoStream->TryGetChunkInfo( itChunk, &chunkInfo ) ) ) {
                counter++;
                itChunk.MoveNext();
            }

            unsigned int averageChunkDurationMs = convertToMs(m_manifest->Duration()) / counter;

            // Send it all off to the client
            refreshSubchannelsCallback(&m_subChannelDetails[0], m_subChannelDetails.size(), averageChunkDurationMs);
        }
    }

    // Form a new vector containing only the selected tracks
    legacy_abr::porting::vector< DEPRECATED_ABR_SUBCHANNEL_DETAIL >::iterator selIter = m_subChannelDetails.begin();
    trackIter = availableTracks.begin();

    for ( ; selIter != m_subChannelDetails.end(); ++trackIter) {
        if (selIter->_canBeSelected) {
            selectedTracks.push_back(*trackIter);
            if ((*trackIter)->Bitrate() > maxBitrate) {
                maxBitrate = (*trackIter)->Bitrate();
            }
        }
        ++selIter;
    }

    // Pass back into SSPK the selections of which tracks can be used.
    if (NULL != videoStream) {
        videoStream->SelectTracks(selectedTracks);
        LOG_MESSAGE("Tracks selected");
    } else {
        LOG_MESSAGE("Couldn't select tracks: NULL videoStream");
    }

    if (maxBitrate) {
        // Nobble trick mode fifo limits to fit inside the bridge's buffer.
        const char * command = "maxesfifolimitintrickplayback90kHz";
        // Amount of time in trick play is our buffer size divided by the maximum bitrate we support.
        // The default amount is 270000, which equates to 3 seconds at 4 frames / sec (in 90kHz ticks)
        unsigned long tmFifoLimit = 270000;

        LOG_MESSAGE("MaxBitrate " 
                + porting::lexical_cast<porting::string>(maxBitrate));
        // Put the bitrate in terms of bytes per ms.
        maxBitrate = maxBitrate / 8000;
        // Calculate the number of 90kHz ticks we can accommodate in our buffer.
        if (m_sessionConfig._decrypt._drm_decrypt_buffer) {
            LOG_MESSAGE("MaxBitrate " 
                + porting::lexical_cast<porting::string>(maxBitrate) 
                + " buffer size " 
                + porting::lexical_cast<porting::string>(m_sessionConfig._decrypt._drm_decrypt_buffer_len));
            tmFifoLimit = 90 * (m_sessionConfig._decrypt._drm_decrypt_buffer_len / maxBitrate);
        } else if (m_sessionConfig._systemBuffer) {
            LOG_MESSAGE("MaxBitrate " 
                + porting::lexical_cast<porting::string>(maxBitrate) 
                + " buffer size " 
                + porting::lexical_cast<porting::string>(m_sessionConfig._systemBufferLength));
            tmFifoLimit = 90 * (m_sessionConfig._systemBufferLength / maxBitrate);
        } else {
            // Intentionally empty for MISRA compliance
        }
        char tmFifoLimitStr[32];
        const char * tmFifoLimitToSSPK = &tmFifoLimitStr[0];
        snprintf(tmFifoLimitStr, 32, "%lu", tmFifoLimit);
        m_smoothTransport->SendExtendedCommand(command, 1, &tmFifoLimitToSSPK);
        // Ensure that the trick mode request threshold is set correctly too.
        command = "esfifodeltatorequestfragmentintrickplayback90kHz";
        snprintf(tmFifoLimitStr, 32, "%lu", tmFifoLimit / 4);
        m_smoothTransport->SendExtendedCommand(command, 1, &tmFifoLimitToSSPK);
    }
}

DEPRECATED_ABR_PTS_90_KHZ AbrBridgeSmoothStream::getLastDisplayPts() {

    DEPRECATED_ABR_PTS_90_KHZ lastDisplayedPts = DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED;
    
    if(m_sessionConfig._sessionType != DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD) {
        lastDisplayedPts = execNonVoidCallback<NullCallbackInstance>("getLastDisplayPts", m_defaultCallbackReturnTimeExpectation, m_callbacks._getLastDisplayPts, DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED, this);
    }
    return lastDisplayedPts;
}

void AbrBridgeSmoothStream::setSelectedSubtitleStream(AutoRefPtr<IManifestStream>& stream) {
    m_selectedSubtitleStream = stream;
}

void AbrBridgeSmoothStream::refreshStreams() {
    porting::shared_ptr<WorkFunctor> functor(new DoStreamRefresh(this));
    m_thread->post(functor);
}

void AbrBridgeSmoothStream::collectSubtitlePes() {

    m_subtitlePes.clear();

    bool gotSomeChunkInfo = false;

    if (m_selectedSubtitleStream != NULL) {
        ChunkIterator itChunk = m_selectedSubtitleStream->GetIterator(0, 0);
        legacy_abr::porting::vector<AutoRefPtr<IManifestTrack> > selectedTracks;
        m_selectedSubtitleStream->GetSelectedTracks(&selectedTracks);

        struct LocalChunkInfoCallback : public IChunkInfoCallback {
            pkRESULT m_hrResult;
            CHUNK_INFO m_chunkInfo;

            LocalChunkInfoCallback() : m_called(false) {};

            virtual void OnChunkInfo(_In_ pkRESULT hrResult,
                                     _In_ const CHUNK_INFO* pChunk) {

                porting::mutex::scoped_lock lock(m_mutex);

                m_hrResult = hrResult;
                if (pChunk) {
                    m_chunkInfo = *pChunk;
                }
                m_called = true;
                m_conditionVariable.notify_one();
            }
            void waitForCall() {
                porting::mutex::scoped_lock lock(m_mutex);
                while (!m_called) {
                    m_conditionVariable.wait(lock);
                }
            }
        private:
            porting::mutex m_mutex;
            porting::condition m_conditionVariable;
            bool m_called;
        };

        LocalChunkInfoCallback localChunkInfoCallback;

        HRESULT tryGetChunkInfoResult = S_OK;
        HRESULT moveNextResult = S_OK;
        CHUNK_INFO chunkInfo;

        while (SUCCEEDED(moveNextResult) && SUCCEEDED(tryGetChunkInfoResult = m_selectedSubtitleStream->TryGetChunkInfo(itChunk, &chunkInfo))) {
            pkRESULT chunkInfoAsyncResult = m_selectedSubtitleStream->GetChunkInfoAsync(itChunk, &localChunkInfoCallback);
            if (!pkFAILED(chunkInfoAsyncResult)) {
                localChunkInfoCallback.waitForCall();

                _DEPRECATED_ABR_PES pes;
                pes._pts = SSPK::TimeSpan_PTS::ConvertFrom( SSPK::TimeSpan_hns::FromTicks( localChunkInfoCallback.m_chunkInfo.chunkTime ) ).Ticks();
                pes._dataCount = 1;
                pes._id = m_selectedSubtitleId;

                m_subtitlePes.push_back(pes);

                if (!gotSomeChunkInfo) {
                    gotSomeChunkInfo = true;
                }
            } else {
                LOG_ERROR("Failed to get chunk info.");
            }
            moveNextResult = itChunk.MoveNext();
        }
        if (!m_subtitlePes.empty()) {
            m_subtitleIterator = m_subtitlePes.begin();
        }
    }
    if (gotSomeChunkInfo && m_selectedSubtitleStream != NULL) {
        m_lastProcessedSubtitlePesPts = DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED;
    } else {
        LOG_ERROR("Failed to get info for ALL chunks.");
    }
}

void AbrBridgeSmoothStream::DoStreamRefresh::operator()() {

    legacy_abr::porting::vector<AutoRefPtr<IManifestStream> > availableStreams;
    getAbrBridge()->m_manifest->GetAvailableStreams(&availableStreams);

    legacy_abr::porting::vector<AutoRefPtr<IManifestStream> >::iterator streamIter = availableStreams.begin();
    legacy_abr::porting::vector<DEPRECATED_ABR_STREAM_DETAIL> streams;
    for (int streamId = 0 ; streamIter != availableStreams.end(); ++streamIter) {

        legacy_abr::porting::vector< AutoRefPtr<IManifestTrack> > streamTracks;
        (*streamIter)->GetAvailableTracks(&streamTracks);
        legacy_abr::porting::vector<unsigned int> streamCodecs;
        ABR_STREAM_TYPE type = static_cast<DEPRECATED_ABR_STREAM_TYPE>((*streamIter)->Type());
        getAbrBridge()->getCodecs(type, streamTracks, streamCodecs);
        for (legacy_abr::porting::vector<unsigned int>::iterator codecIter = streamCodecs.begin(); codecIter != streamCodecs.end(); ++codecIter) {

            DEPRECATED_ABR_STREAM_DETAIL stream;
            memset(&stream, sizeof(DEPRECATED_ABR_STREAM_DETAIL), 0);
            stream._id = streamId;
            stream._type = type;
            strncpy(stream._lang, wstringToString((*streamIter)->Language()).c_str(), sizeof stream._lang - 1);
            stream._lang [sizeof stream._lang - 1] = 0;

            if (stream._type == DEPRECATED_ABR_STREAM_AUDIO) {
                stream._audioCodec = *codecIter;
            } else if (stream._type == DEPRECATED_ABR_STREAM_VIDEO) {
                memcpy(&stream._videoCodec, &(*codecIter), sizeof(uint32_t));
            } else {
                // MISRA requirement to terminate if-else-if with an unconditional else
            }
            streams.push_back(stream);
        }
        ++streamId;
    }
    getAbrBridge()->refreshStreamsCallback(&streams.front(), streams.size());
    getAbrBridge()->doSubchannelRefresh();
}

void AbrBridgeSmoothStream::refreshStreamsCallback(DEPRECATED_ABR_STREAM_DETAIL *streams, const int noOfStreams){

    porting::mutex::scoped_lock l(m_mutexStreamSelection);

    // store details on the streams selected
    typedef legacy_abr::porting::vector<AutoRefPtr<IManifestStream> > StreamVectorType;
    StreamVectorType selectedStreams;
    StreamVectorType allStreams;
    m_manifest->GetAvailableStreams(&allStreams);

    // If we're retrying the connection after an HTTP failure we won't call back to the client with 
    // the stream selection - we will just use whatever was originally made.
    // The exception is that if we had an HTTP error on our first attempt to download a manifest then
    // there won't be an existing selection, so in this case we will make the callback.
    if (!m_inConnectionRetry || (m_videoSelected.second == 0)) {
        m_subtitleStreamPresent = false;
        execCallback<CallbackInstance>("refreshStreams", m_defaultCallbackReturnTimeExpectation, m_callbacks._refreshStreams, this, streams, noOfStreams);

        for (DEPRECATED_ABR_STREAM_DETAIL *i = streams; i != streams + noOfStreams; ++i) {

            if(i->_isSelected == DEPRECATED_USE_STREAM) {
                if (i->_type == DEPRECATED_ABR_STREAM_VIDEO) {
                    m_videoSelected.first = i->_id;
                    m_videoSelected.second = static_cast<uint32_t>( i->_videoCodec[0] );
                    m_videoSelected.second += static_cast<uint32_t>( i->_videoCodec[1] ) << 8;
                    m_videoSelected.second += static_cast<uint32_t>( i->_videoCodec[2] ) << 16;
                    m_videoSelected.second += static_cast<uint32_t>( i->_videoCodec[3] ) << 24;
                } else if (i->_type == DEPRECATED_ABR_STREAM_AUDIO) {
                    m_audioSelected.first = i->_id;
                    m_audioSelected.second = i->_audioCodec;
                } else if (i->_type == DEPRECATED_ABR_STREAM_SUBTITLE) {
                    m_selectedSubtitleId = i->_id;
                    m_subtitleStreamPresent = true;
                } else {
                    // MISRA requirement to terminate if-else-if with an unconditional else            
                }
                
                selectedStreams.push_back(allStreams[i->_id]);
            }
        }
    } else {
        selectedStreams.push_back(allStreams[m_videoSelected.first]);
        selectedStreams.push_back(allStreams[m_audioSelected.first]);
        if (m_subtitleStreamPresent) {
            selectedStreams.push_back(allStreams[m_selectedSubtitleId]);
        }
    }

    m_streamsSelected = false;

    // Unlock the lock, in case the StreamsSelectedCallback is called from this context (currently it is,
    // but no guarantee that won't change in different SSPK versions...)
    l.unlock();
    
    if (pkS_OK != m_manifest->SelectStreamsAsync(static_cast<IStreamsSelectedCallback *>(this), selectedStreams)) {

        LOG_ERROR(__FUNCTION__ + " Call to m_manifest->SelectStreamsAsync returned an error code");
    } else {
        // Wait for the StreamSelectedCallback to be made so that we know the stream selection is done with before
        // we move on to select the subchannels.
        l.lock();
        while (!m_streamsSelected) {
            m_conditionStreamSelection.wait(l);
        }
    }
}

void AbrBridgeSmoothStream::setNewTuneTime(const unsigned long newTuneTime) {
    // Doesn't map directly to SSPK
}

void AbrBridgeSmoothStream::freePesBuffer(PIPTV_HAL_BUFFER pBuffer) {
    // If this was an encrypted block then we can only free the buffer if this is the last encrypted block in the buffer list
    // since we have allocated one long block for all the encrypted data in the list.
    bool canFree = true;
    if (pBuffer->u32Flags & IPTV_HAL_BUFFER_FLAG_DECRYPT) {
        PIPTV_HAL_BUFFER pNextBuffer = pBuffer->pNext;
        while (pNextBuffer != NULL) {
            if ((pNextBuffer->u32Flags & IPTV_HAL_BUFFER_FLAG_DECRYPT) && (pNextBuffer->pBuf == pBuffer->pBuf)) {
                canFree = false;
                break;
            }
            pNextBuffer = pNextBuffer->pNext;
       } 
    }
    // We allocated the memory that the DEPRECATED_ABR_PES block is pointing to, so we can now free it. - There is only ever one portion supplied
    // at a time so only one block to free.
    if (canFree) {
        m_circularBuffer.free((char *)pBuffer->pBuf, pBuffer->u32Size);
    }
    delete pBuffer;
}

void AbrBridgeSmoothStream::handlePes(DEPRECATED_ABR_PTS_90_KHZ pts, porting::uint16_t id, PIPTV_HAL_BUFFER pBuffer) {
    if ((m_systemCounter.get() - m_lastHandleStatisticsTime) >= 1000) { // one second has passed since we sent statistics
        doHandleStatistics();
    }

    DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION portion;
    portion._data = pBuffer->pBuf + pBuffer->u32DataStart;
    portion._dataLength = pBuffer->u32DataEnd - pBuffer->u32DataStart;

    DEPRECATED_ABR_PES pes;
    pes._pts = pts;
    pes._data = &portion;
    pes._dataCount = 1;
    pes._id = id;

    if(pes._id == 1) {
        // Process subtitles when we get a new video PTS in x1 playback speed.
        if ((m_pendingSpeed == m_normalPlaybackSpeed) && (pts != DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED)) {
            handleSubtitlePes(pts);
        }
        pes._id = m_videoSelected.first;
    } else {
        pes._id = m_audioSelected.first;
    }

    porting::mutex::scoped_lock lock(m_handlePesExecCallbackMutex);

    execCallback<CallbackInstance>("handlePes", m_defaultCallbackReturnTimeExpectation, m_callbacks._smoothStreaming._handlePes, this, &pes);

    freePesBuffer(pBuffer);
}


void AbrBridgeSmoothStream::renderData(const DEPRECATED_ABR_RENDER_TYPE renderType) {
    execCallback<CallbackInstance>("renderData", m_defaultCallbackReturnTimeExpectation, m_callbacks._renderData, this, renderType);
    m_currentRenderType = renderType;
    if (renderType == DEPRECATED_ABR_RENDER_TYPE_PLAY) {
        if (m_decoderUnderflowState == UNDERFLOW_STATE_RENDERING_STOPPED) {
            m_decoderUnderflowState = UNDERFLOW_STATE_NONE;
        }
    } else if (renderType == DEPRECATED_ABR_RENDER_TYPE_STOP) {
        if (m_decoderUnderflowState == UNDERFLOW_STATE_SIGNALLED) {
            m_decoderUnderflowState = UNDERFLOW_STATE_RENDERING_STOPPED;
            porting::mutex::scoped_lock l(m_mutexRenderDataExecCallback);
            m_conditionRenderDataExecCallback.notify_one();
        }
    } else {
        // Intentionally empty to satisfy MISRA rules
    }
}



DEPRECATED_ABR_SET_TRICK_SPEED_RESULT AbrBridgeSmoothStream::setTrickSpeed(const enum DEPRECATED_ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection){

    // Initialise the return value
    DEPRECATED_ABR_SET_TRICK_SPEED_RESULT result = DEPRECATED_ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION;

    // The SSPK only supports IFrames
    if (trickModeType == DEPRECATED_ABR_TRICK_MODE_TYPE_IFRAME) {
        m_pendingSpeed = trickModeSpeedDirection;
        result = DEPRECATED_ABR_SET_TRICK_SPEED_OK;
    } else {
       LOG_ERROR("setTrickSpeed failed! Smoothstream does not support trickModeType = " +
                 porting::lexical_cast<porting::string>(trickModeType));
    }

    return result;
}

void AbrBridgeSmoothStream::DoRenderData::operator()() {
    getAbrBridge()->renderData(m_renderType);
}

void AbrBridgeSmoothStream::handleDecoderUnderflow() {
    // Enqueue the handleDecoderUnderflow to the worker thread
    porting::shared_ptr<WorkFunctor> handleDecoderUnderflowFunctor = 
        new HandleDecoderUnderflowFunctor(this);
    m_thread->post(handleDecoderUnderflowFunctor);
}

void AbrBridgeSmoothStream::doHandleDecoderUnderflow() {
    if (m_decoderUnderflowState == UNDERFLOW_STATE_NONE) {
        // Seek to the last valid PTS, and then play from there - should cause a renderStop and renderStart to
        // be sent to the client which will trigger them to flush their buffers... but it may not, so we will
        // ensure that we send a render stop callback.

        m_decoderUnderflowState = UNDERFLOW_STATE_SIGNALLED;
        m_pendingDeliveryMode = DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING;

        // Get the current position before we stop the SSPK, because that may jump the clock
        // forwards if additional buffered data gets flushed through while stopping.
        SSPK::TimeSpan_NTP currentPositionNTP;
        m_smoothTransport->GetCurrentPlaybackTime(&currentPositionNTP);

        // Pause
        m_smoothTransport->Pause();
 
        // Wait for the pause to complete
        {
            legacy_abr::porting::mutex::scoped_lock l_stateChange(m_mutexTunerStateChange);
            while (m_abrStatus != DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED) {
                m_conditionTunerStateChange.wait(l_stateChange);
            }
            // If the tuner state was already paused, we need send a "render stop" callback to tell MS to flush the
            // decoders.
            // If our call to doPause() or stop() caused a state change then the "render stop" callback will
            // already have been sent as part of that.
            // Now send the render stop to be sure
            if (m_deliveryMode != DEPRECATED_ABR_DELIVERY_MODE_DELIVERING ) {
                renderData(DEPRECATED_ABR_RENDER_TYPE_STOP);
            }
        }
        m_deliveryMode = DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING;

        // seek to the current position - the HAL layer will have clamped the current playback time
        // when the HAL clock was stopped, so we will do a seek to the current position and play from there.
        seek(SSPK::TimeSpan_ms::ConvertFrom(currentPositionNTP).Ticks(), DEPRECATED_ABR_POSITION_START_POINT);
        // And now we can start playing again.
        LOG_MILESTONE("Starting again");
        doPlay();
    }
}

void AbrBridgeSmoothStream::DoStreamingReady::operator()() {
    getAbrBridge()->doHandleStreamingReady();
}

void AbrBridgeSmoothStream::doPlay() {

    // Set m_transitionHappensNow in order for the getCurrentPostion not to
    // access m_transportStream at the same time.
    {
        porting::mutex::scoped_lock lock(m_currentPositionMutex);
        m_transitionHappensNow = true;
    }

    // Reset the last processed subtitle PTS to ensure that we find the correct position after playback starts.
    m_lastProcessedSubtitlePesPts = DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED;

    // Work out a playback speed for SSPK
    float playbackSpeed = static_cast<float>(m_pendingSpeed / m_normalPlaybackSpeed);

    // To hold the return code from SSPK Play
    pkRESULT playResult = pkE_FAIL;

    m_pendingDeliveryMode = DEPRECATED_ABR_DELIVERY_MODE_DELIVERING;
    // I see a problem here if we are called with Seek, followed by SetTrickSpeed, followed by Start:
    // The SSPK Seek function commences playback at normal speed so the SetTrickSpeed will be ignored
    // Hopefully this is not a plausible use-case...

    // Do a pending seek if required
    if (m_aSeekIsPending) {

        // Do the pending seek operation
        SSPK::TimeSpan_NTP pendingSeekPositionNTP = NTP_FROM_MS(m_pendingSeekPositionMs);
        playResult = m_smoothTransport->PlayAt(pendingSeekPositionNTP, playbackSpeed);

        // If it failed for some reason then just log an error and commence playback from the current position
        if (playResult != pkS_OK) {
            LOG_ERROR("Seek failed with a return code of " +
                    porting::lexical_cast<porting::string>(playResult) +
                    " Playback will commence from the current position.");
            playResult = m_smoothTransport->Play(playbackSpeed);
        }
    } else {
        // Otherwise just commence playback
        playResult = m_smoothTransport->Play(playbackSpeed);
    }

    // If we succeeded then launch a delivery mode change notification on the worker thread
    if (playResult == pkS_OK) {
        m_inConnectionRetry = false;
        changeDeliveryMode(DEPRECATED_ABR_DELIVERY_MODE_DELIVERING, DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING);
    }

    // Unset m_transitionHappensNow so that getCurrentPosition can access
    // the m_transportStream now.
    {
        porting::mutex::scoped_lock lock(m_currentPositionMutex);
        m_transitionHappensNow = false;
        m_aSeekIsPending = false;
    }

    m_playOnNetworkRecovery = true;
}

void AbrBridgeSmoothStream::waitForTunerStateChange(const DEPRECATED_ABR_STATUS& tunerState) {
    if (!m_inConnectionRetry) {
        // only wait for a tuner change if we've got a network connection
        legacy_abr::porting::mutex::scoped_lock l(m_mutexTunerStateChange);
        while (m_abrStatus != tunerState) {
            m_conditionTunerStateChange.wait(l);
        }
    }
}

void AbrBridgeSmoothStream::changeDeliveryMode(const DEPRECATED_ABR_DELIVERY_MODE& newDeliveryMode, const DEPRECATED_ABR_STATUS& tunerState) {
    // Wait for the tuner state to change accordingly
    waitForTunerStateChange(tunerState);

    // It's safe now to change the mode
    // Even if the delivery mode is not changed we need to send a notification
    handleDeliveryModeChangeCompleteNotification(m_deliveryMode, newDeliveryMode);
    m_deliveryMode = newDeliveryMode;
}

void AbrBridgeSmoothStream::doPause(const DEPRECATED_ABR_DELIVERY_MODE& newDeliveryMode, const DEPRECATED_ABR_STATUS& tunerState) {

    // Set m_transitionHappensNow in order for the getCurrentPostion not to
    // access m_transportStream at the same time.
    {
        porting::mutex::scoped_lock lock(m_currentPositionMutex);
        m_transitionHappensNow = true;
    }

    // We need to clear the pending speed at this point so that any subsequent call
    // to AbrResume or AbrStart will commence playback at normal speed
    m_pendingSpeed = m_normalPlaybackSpeed;
    m_pendingDeliveryMode = newDeliveryMode;

    LOG_MILESTONE("Pausing delivery");
    m_smoothTransport->Pause();
    changeDeliveryMode(newDeliveryMode, tunerState);

    // Unset m_transitionHappensNow so that getCurrentPosition can access
    // the m_transportStream now.
    {
        porting::mutex::scoped_lock lock(m_currentPositionMutex);
        m_transitionHappensNow = false;
    }

    m_playOnNetworkRecovery = false;
}

int64_t AbrBridgeSmoothStream::convertToMs(int64_t valueTimescale) const {
    return valueTimescale * 1000 / m_manifest->TimeScale();
}

void AbrBridgeSmoothStream::doPreProcess() {

    DEPRECATED_ABR_PREPROCESS_RESULT result = DEPRECATED_ABR_PREPROCESS_RESULT_FAILED;

    // We will only ever be decrypting one portion at a time
    preProcessBlockInfo thePreProcessBlockInfo = m_preProcessBlockInfoList.front();

    char ecmPolarity = 0; // DRM_CHUNK_POLARITY_INVALID
    int sectionInfoFlag = DEPRECATED_ABR_CLEAR_FLAGS_ENCRYPTED_SECTION; // this should be ignored
    const unsigned char *const initVector = const_cast<const unsigned char *const>(thePreProcessBlockInfo.m_IV);
    int initVectorLen = 16;
    const DEPRECATED_ABR_PREPROCESS_INFO preProcessInfo = {ecmPolarity, initVector, initVectorLen, sectionInfoFlag, DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED, 0, 0, 0};

    // put the next chunk of source data into the decrypt buffer
    if (thePreProcessBlockInfo.m_decryptPtr != thePreProcessBlockInfo.m_srcPtr) {
        memcpy(thePreProcessBlockInfo.m_decryptPtr, thePreProcessBlockInfo.m_srcPtr, thePreProcessBlockInfo.m_decryptBlockSize);
    }

    int decrypt_status = callPreProcessAsyncCb(&preProcessInfo,
            thePreProcessBlockInfo.m_decryptPtr,
            thePreProcessBlockInfo.m_decryptPtr,
            thePreProcessBlockInfo.m_decryptPtr,
            thePreProcessBlockInfo.m_decryptBlockSize,
            &result);

    if (decrypt_status != DEPRECATED_PREPROCESSING_SUCCESSFUL) {
        // Expectation is that we will always get an asynchronous callback so there is no need to
        // notify the conditional in the failure case.
        switch (decrypt_status) {
            case DEPRECATED_PREPROCESSING_SUCCESSFUL:
                // only output logs on errors
                break;
            case DEPRECATED_PREPROCESSING_FAILED:
                LOG_ERROR(__FUNCTION__ + " ERROR: PREPROCESSSING_FAILED");
                break;
            case DEPRECATED_PREPROCESSING_NOT_DONE:
                LOG_ERROR(__FUNCTION__ + " ERROR: PREPROCESSING_NOT_DONE");
                break;
            case DEPRECATED_PREPROCESSING_NO_CALLBACK:
                LOG_ERROR(__FUNCTION__ + " ERROR: PREPROCESSING_NO_CALLBACK");
                break;
            default:
                LOG_ERROR(__FUNCTION__ + " ERROR: unknown PREPROCESSSING return value");
                break;
        }
        // only log the the result on an unsuccessful status
        switch (result) {
            case DEPRECATED_ABR_PREPROCESS_RESULT_SUCCESS:
                LOG_ERROR(__FUNCTION__ + " result = ABR_PREPROCESS_RESULT_SUCCESS");
                break;
            case DEPRECATED_ABR_PREPROCESS_RESULT_PENDING:
                LOG_ERROR(__FUNCTION__ + " result = ABR_PREPROCESS_RESULT_PENDING");
                break;
            case DEPRECATED_ABR_PREPROCESS_RESULT_FAILED:
                LOG_ERROR(__FUNCTION__ + " result = ABR_PREPROCESS_RESULT_FAILED");
                break;
            default:
                // default case required for MISRA compliance - if this is an error it needs to be handled as such
                break;
        }
    }
}

 void AbrBridgeSmoothStream::donePreProcess(unsigned long resultantDataLength) {

    // grab the preprocessing mutex to prevent any sendDecyptedPes calls from the
    // SSPK thread context while we are finishing off the preprocess.
    porting::mutex::scoped_lock lock(m_pendOnPreProcessChunkMutex);

    if (!m_preProcessBlockInfoList.empty()) {
        preProcessBlockInfo thePreProcessBlockInfo = m_preProcessBlockInfoList.front();

        // Copy the data back into the last m_decryptedPortion element in the list (if not decrypting in-place).
        // We append the data because we may have split the block up due to preprocess block size constraints.
        if ((thePreProcessBlockInfo.m_destPayload->_data + thePreProcessBlockInfo.m_destPayload->_dataLength) != thePreProcessBlockInfo.m_decryptPtr) {
            memcpy(const_cast<unsigned char *>(thePreProcessBlockInfo.m_destPayload->_data) + thePreProcessBlockInfo.m_destPayload->_dataLength,
                    thePreProcessBlockInfo.m_decryptPtr,
                    resultantDataLength);
        }
        thePreProcessBlockInfo.m_destPayload->_dataLength += resultantDataLength;

        // We have finished processing this block.
        m_preProcessingPending = false;
        m_preProcessBlockInfoList.pop_front();

        // This chunk has now been decrypted, so we need to send it off to the decoders
        m_decryptedPortions.push_back(*thePreProcessBlockInfo.m_destPayload);
        m_pendOnPreProcessChunkCondition.notify_all();
    }
}

 void AbrBridgeSmoothStream::notifyPreProcessingComplete(const DEPRECATED_ABR_PREPROCESS_RESULT result,
                                 const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                 const unsigned long resultantDataLength) {
    // If the result indicates an error we log it, but we'll carry on regardless...
    switch (result) {
    case DEPRECATED_ABR_PREPROCESS_RESULT_PENDING:
        LOG_ERROR(__FUNCTION__ + " result = ABR_PREPROCESS_RESULT_PENDING - processing anyway");
        break;
    case DEPRECATED_ABR_PREPROCESS_RESULT_FAILED:
        LOG_ERROR(__FUNCTION__ + " result = ABR_PREPROCESS_RESULT_FAILED - processing anyway");
        break;
    default :
    break;
    }

    donePreProcess(resultantDataLength);
    
};

porting::string AbrBridgeSmoothStream::getPlayreadyCustomData(void) {
    return m_playreadyCustomData;
}

int AbrBridgeSmoothStream::addDecryptRequest(unsigned char * IV, unsigned char *source_buffer, size_t source_buffer_size) {
    int status = DEPRECATED_PREPROCESSING_SUCCESSFUL;

    // Grab the mutex to protect the preprocess queue
    porting::mutex::scoped_lock lock(m_pendOnPreProcessChunkMutex);

    preProcessBlockInfo blockInfo;

    // The copyBufferList() method should have taken care of all the alignment and block sizes, so
    // all we need to do is to add this block to our list for decryption.
    porting::shared_ptr<DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION> destPayload(new DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION);
    destPayload->_data = source_buffer;
    destPayload->_dataLength = 0;

    blockInfo.m_destPayload = destPayload;
    // Assume that the data has already been copied to the decrypt buffer and we are decypting in-place
    blockInfo.m_decryptPtr = source_buffer;
    blockInfo.m_srcPtr = source_buffer;
    // There may be a case where we need to pad the decrypt block....
    if (source_buffer_size < m_sessionConfig._decrypt._blockSizeMin) {
        blockInfo.m_decryptBlockSize = m_sessionConfig._decrypt._blockSizeMin;
    } else {
        blockInfo.m_decryptBlockSize = source_buffer_size;
    }
    memcpy(blockInfo.m_IV, IV, sizeof(blockInfo.m_IV));

    // Post the block onto our queue for processing.
    m_preProcessBlockInfoList.push_back(blockInfo);

    // avoid pre-processing the next block before a previous one has completed because it will cause a crash
    if (!m_preProcessingPending) {
        m_preProcessingPending = true;

        doPreProcess();

        while (m_preProcessingPending) {
            if (!m_pendOnPreProcessChunkCondition.timed_wait(lock, ABR_REASONABLE_TIMEOUT_MS)) {
                LOG_ERROR(__FUNCTION__ + " Failed to get response from preprocessing within "
                        + porting::lexical_cast<porting::string>(ABR_REASONABLE_TIMEOUT_MS) + " ms");

                // just give up but leave the m_preProcessingPending set to true
                // this will cause all future pre-process requests to be dropped until this request completes
                break; 
            }
        }
    } else {
        LOG_ERROR(__FUNCTION__ + " Dropping this pre-processing request because the previous request has not completed yet");
        // Take the block off the list, since it has not been processed.
        m_preProcessBlockInfoList.pop_back();
    }

    // we must must always return a success status here because an error status causes a crash.
    return status;
}

void AbrBridgeSmoothStream::handleEncryptedPes(DEPRECATED_ABR_PTS_90_KHZ pts, porting::uint16_t id, PIPTV_HAL_BUFFER pBuffer, unsigned char isEncrypted) {

    // If the chain is encrypted we need to queue up delivery of the pes blocks until all data has been decrypted.
    if (isEncrypted != IPTV_HAL_NO_DECRYPT) {
        // grab the preprocessing mutex
        porting::mutex::scoped_lock lock(m_pendOnPreProcessChunkMutex);
        // We need to store the pointer to the block so we can find it again in our list of processed data.
        decryptBlock myDecryptBlock;
        myDecryptBlock.m_id = id;
        myDecryptBlock.m_pts = pts;
        myDecryptBlock.m_theBuffer = pBuffer;
        myDecryptBlock.m_encryptionFlags = isEncrypted;

        // Each handleEncryptedPes call is for a single block of data. If there is a matching entry in our list that has finished
        // processing, then we can send it to the decoders, otherwise we need to set a flag and wait for it to finish processing.
        m_decryptedBlocks.push_back(myDecryptBlock);

        sendDecryptedPes();

    } else {
        handlePes(pts, id, pBuffer);
    }
}

void AbrBridgeSmoothStream::sendDecryptedPes() {
    decryptBlock myDecryptBlock;
    bool hasDecryptedPortions = true;

    while (!m_decryptedBlocks.empty() && hasDecryptedPortions) {
        myDecryptBlock = m_decryptedBlocks.front();
        // If we have a decrypted block that was part of a decrypt buffer chain, but did not actually need decrypting itself,
        // then we can send that straight on. Otherwise we need to have a matching decrypted portion.

        if (myDecryptBlock.m_encryptionFlags & IPTV_HAL_BLOCK_DECRYPT) {
            // Buffer chains for decrypt or decode always come in the same order, so if a block is not on the front of both
            // lists then we can't send it for decode and we stop processing. The wrinkle comes if we have decrypted multiple
            // buffers in one shot, so we track how much data is in the decrypted block and reduce it by the amount of data
            // in the buffer
            if (!m_decryptedPortions.empty()) {
                if (m_decryptedPortions.front()._dataLength >= (myDecryptBlock.m_theBuffer->u32DataEnd -  myDecryptBlock.m_theBuffer->u32DataStart)) {
                    m_decryptedPortions.front()._dataLength -= (myDecryptBlock.m_theBuffer->u32DataEnd -  myDecryptBlock.m_theBuffer->u32DataStart);
                    handlePes(myDecryptBlock.m_pts, myDecryptBlock.m_id, myDecryptBlock.m_theBuffer);
                    m_decryptedBlocks.pop_front();
                } else {
                    m_decryptedPortions.pop_front();
                }
            } else {
                // We have run out of decrypted data to send, need to pop out of the loop.
                hasDecryptedPortions = false;
            }
        } else {
            handlePes(myDecryptBlock.m_pts, myDecryptBlock.m_id, myDecryptBlock.m_theBuffer);
            m_decryptedBlocks.pop_front();
        }
    }

}

bool AbrBridgeSmoothStream::createAndFillBufferListEntry(PIPTV_HAL_BUFFER copyFromEntry,
                                                         PIPTV_HAL_BUFFER * bufferList,
                                                         unsigned char * pBuffer,
                                                         unsigned char * pDataStart,
                                                         porting::uint32_t bufferSize,
                                                         porting::uint32_t dataSize)
{
    bool allocationSuccess = true;
    PIPTV_HAL_BUFFER pOutBuff = new IPTV_HAL_BUFFER(*copyFromEntry);

    if (!pOutBuff) {
        LOG_WARNING(__FUNCTION__ + " Unable to allocate memory for buffer");
        allocationSuccess = false;
    } else {
        pOutBuff->pBuf = static_cast<PUCHAR>(pBuffer);
        pOutBuff->u32Size = bufferSize;
        pOutBuff->pNext = NULL;

        pOutBuff->u32DataStart = pDataStart - pOutBuff->pBuf;
        pOutBuff->u32DataEnd = pOutBuff->u32DataStart + dataSize;

        if (!*bufferList) {
            *bufferList = pOutBuff;
        } else {
            PIPTV_HAL_BUFFER listEnd = *bufferList;
            while (listEnd->pNext != NULL) {
                listEnd = listEnd->pNext;
            }
            listEnd->pNext = pOutBuff;
        }
    }
    return allocationSuccess;
}

bool AbrBridgeSmoothStream::copyBufferList(bool isVideo, PIPTV_HAL_BUFFER pInBufList, PIPTV_HAL_BUFFER * pOutBufList) {
    PIPTV_HAL_BUFFER pInBuff = pInBufList;
    PIPTV_HAL_BUFFER pOutBuffPrev = NULL;
    bool allocationFailure = false; // If this becomes true, exit the loop as quickly as possible
    unsigned int blockSizeStep = porting::max(static_cast<unsigned long>(AES_BLOCK_SIZE), m_sessionConfig._decrypt._blockSizeStep);
    unsigned char * copyTo = NULL;
    unsigned int dataOffset = (isVideo) ? m_videoDataOffset : m_audioDataOffset;
    int decryptDataSize = 0;
    unsigned int decryptBlockSize = 0U;
    unsigned int decryptBlockRemainder = 0U;
    unsigned char * decryptBuffer = NULL;
    unsigned char * decryptCopyPoint = NULL;

    *pOutBufList = NULL;

    // Decrypting data involves calling across IPC via a couple of other threads, so the less of it we do the better.
    // To reduce the number of decrypt calls we make we will put all encrypted data for this buffer list into one
    // contiguous area of memory so that we can decrypt it all with a single "preprocess" callback.
    // Go through the buffer list to find out how much contiguous memory to allocate for decryption.
    while (pInBuff) {
        if (pInBuff->u32Flags & IPTV_HAL_BUFFER_FLAG_DECRYPT) {
            decryptDataSize += pInBuff->u32DataEnd - pInBuff->u32DataStart;
        } 
        pInBuff = pInBuff->pNext;
    }
    pInBuff = pInBufList;

    // Go through the input buffer list, allocate memory for the buffer and give back a pointer to our new buffer list.
    while (pInBuff) {

        unsigned int dataToWrite = pInBuff->u32DataEnd - pInBuff->u32DataStart;
        unsigned char * dataReadPoint = pInBuff->pBuf + pInBuff->u32DataStart;

        if (pInBuff->u32Flags & IPTV_HAL_BUFFER_FLAG_DECRYPT) {
            // Check if we need to allocate a new block to write our encrypted data into 
            if (decryptDataSize && (dataToWrite > decryptBlockRemainder)) {
                // Allocate the block to decrypt from, taking account of any alignment restrictions we have.
                // Encrypted blocks have to fit within the configured maximum block size.
                // They need to be an integer number of block steps and they need to be at
                // least as large as the minimum block size.
                // Any split in the data has to happen on a block boundary (16 byte aligned) but
                // for AES-CTR the decrypt size does not have to be a mutliple of blocks (16 bytes).
                // Give ourselves margin for block alignment in the original buffer, to save splitting
                // buffers down more than we really need to.
                
                // We will potentially have an offset to add for encrypted blocks, if they are part of a chain of encrypted blocks.
                // that goes across multiple buffer chains
                decryptBlockSize = decryptDataSize + dataOffset;
                decryptBlockSize += m_sessionConfig._decrypt._blockAddressAlignment - 1;

                // Check we've not pushed ourselves over the maximum block size (in multiples of decryptSizeStep)
                if (decryptBlockSize > m_sessionConfig._decrypt._blockSizeMax) {
                    decryptBlockSize = m_sessionConfig._decrypt._blockSizeMax;
                } else if (decryptBlockSize < m_sessionConfig._decrypt._blockSizeMin) {
                    decryptBlockSize = m_sessionConfig._decrypt._blockSizeMin;
                } else {
                    // MISRA requirement to terminate if-else-if with an unconditional else
                }

                if (m_circularBuffer.getContiguousBlock(decryptBlockSize) < decryptBlockSize) {
                    LOG_WARNING(__FUNCTION__ + " Unable to allocate " + porting::lexical_cast<porting::string>(decryptBlockSize) + " bytes of data ");
                    allocationFailure = true; // the loop must be exited as quickly as possible
                } else {
                    int alignmentShift = 0;
                    decryptBuffer = static_cast<unsigned char *>(m_circularBuffer.alloc(decryptBlockSize));
                    decryptCopyPoint = decryptBuffer + dataOffset;

                    // Data for encrypted blocks has to be aligned to a block boundary and must be an integer number of block steps
                    if ((intptr_t)decryptCopyPoint % m_sessionConfig._decrypt._blockAddressAlignment) {
                        alignmentShift = (m_sessionConfig._decrypt._blockAddressAlignment - 1) - ((intptr_t)decryptCopyPoint % m_sessionConfig._decrypt._blockAddressAlignment);
                        decryptCopyPoint += alignmentShift;
                    }

                    // Adjust the amount of decrypted data we still have to allocate space for.
                    decryptBlockRemainder = decryptBlockSize - dataOffset - alignmentShift;

                    // PlayReady encrypted content can be split into buffers with any byte alignment, however the STB decrypt
                    // devices insist that the IV passed to them can only be block aligned. In order to ensure that encrypted
                    // data is correctly decoded we may need to add some padding to the start of a block in order to compensate
                    // for this hardware requirement.
                    // Adding padding at the start of the block is OK because the content is encrypted with AES-CTR, which is
                    // essentially a stream cipher, so as long as the byte count lines up correctly with the data we can get
                    // away with starting the count (our block aligned IV) a few bytes early.
                    // For example, a buffer list contains two buffers.
                    //  - Buffer 1 is 250 bytes
                    //  - Buffer 2 is 1024 bytes.
                    // The IV supplied for Buffer 2 can only contain a (16 byte) block offset, whereas the data in Buffer 2 actually
                    // needs a 10 byte offset from the start of the block (since 250 % 16 = 10).
                    // In order to ensure data is correctly decrypted we need to offset the data in Buffer 2 by 10 bytes, so that
                    // by the time the decrypter gets to the real data its count (formed from block offset IV and the padding bytes)
                    // matches with the expected byte count of 250 bytes.
                    // We have to maintain this data offest across calls to copyBufferList because a single IV may be used across multiple
                    // buffer lists.
                    // Separate audio and video offsets are maintained because audio and video buffer lists can be interleaved.
                }
            }
            if (!allocationFailure && !createAndFillBufferListEntry(pInBuff,
                                                                   pOutBufList,
                                                                   decryptBuffer,
                                                                   decryptCopyPoint,
                                                                   decryptBlockSize,
                                                                   dataToWrite)) {
                LOG_WARNING(__FUNCTION__ + " Unable to allocate memory for buffer");
                allocationFailure = true; // the loop must be exited as quickly as possible
            }
            if (!allocationFailure) {
                copyTo = decryptCopyPoint;
                // Track how much space we have left in our block
                decryptBlockRemainder -= dataToWrite;
                decryptDataSize -= dataToWrite;

                // Move the decrypt write pointer along by the amount of data we have copied.
                decryptCopyPoint += dataToWrite;
                if (pInBuff->u32Flags & IPTV_HAL_BUFFER_FLAG_ENDFRAME) {
                    // We can reset the data offset when we have reached the end of our frame.
                    dataOffset = 0;
                } else {
                    // Track where the end of the block was modulo blockSizeStep, so that we know
                    // how much padding needs to be added to the front of the next block for the 
                    // IV to be set correctly.
                    dataOffset = (decryptCopyPoint - decryptBuffer) % blockSizeStep;
                }
            }
        } else {

            // This call will block the calling thread until we have got a block large enough, or have
            // decided we cannot ever get one.
            if (m_circularBuffer.getContiguousBlock(dataToWrite) >= dataToWrite) {
                unsigned char * pBuffer = static_cast<unsigned char *>(m_circularBuffer.alloc(dataToWrite));
                if (!createAndFillBufferListEntry(pInBuff,
                                                  pOutBufList,
                                                  pBuffer,
                                                  pBuffer,
                                                  dataToWrite,
                                                  dataToWrite)) {
                    LOG_WARNING(__FUNCTION__ + " Unable to allocate memory for buffer");
                    allocationFailure = true; // the loop must be exited as quickly as possible
                }
                if (!allocationFailure) {
                    copyTo = pBuffer;
                }
           } else {
                LOG_WARNING(__FUNCTION__ + " Unable to allocate " + porting::lexical_cast<porting::string>(dataToWrite) + " bytes of data ");
                allocationFailure = true; // the loop must be exited as quickly as possible
            } 
        }
        if (allocationFailure) {
            break;
        }

        memcpy(copyTo, dataReadPoint, dataToWrite);

        pInBuff = pInBuff->pNext;
    }

    // Maintain any offset for subsequent loops in case the data is split over multiple buffer chains
    if (isVideo) {
        m_videoDataOffset = dataOffset;
    } else {
        m_audioDataOffset = dataOffset;
    }

    // If we couldn't copy all the data, unwind anything we did allocate
    if (allocationFailure) {
        while (*pOutBufList) {
            pOutBuffPrev = *pOutBufList;
            *pOutBufList = (*pOutBufList)->pNext;
            freePesBuffer(pOutBuffPrev);
        }
    }

    return !allocationFailure;
}

void AbrBridgeSmoothStream::CircularBuffer::init(AbrBridgeSmoothStream *pAbrBridge,
                                                 char * pBuffer,
                                                 int bufferSize) {
    m_buffer = pBuffer;
    m_bufferSize = bufferSize;

    m_bufferEnd = m_buffer + m_bufferSize;
    m_writePoint = m_buffer;
    m_readPoint = m_bufferEnd;
    m_allocations.clear();

    m_pAbrBridge = pAbrBridge;
}

unsigned int AbrBridgeSmoothStream::CircularBuffer::getContiguousBlock(unsigned int desiredSize) {
    unsigned long sizeToEnd = 0;
    unsigned long sizeFromStart = 0;
    unsigned long contiguousSize = 0xFFFFFFFF;

    porting::mutex::scoped_lock l(m_mutexAllocations);

    // For a managed buffer, check that we have enough space for the desired allocation.
    if (m_writePoint) {

        contiguousSize = 0;

        // If we're asking for more memory that we have in the buffer, fail immediately
        if (desiredSize <= static_cast<unsigned int>(m_bufferSize)) {
            // Loop round, pending on allocations being freed, until we find enough
            // memory to satisfy the request.
            while (contiguousSize < desiredSize) {
                if (m_readPoint > m_writePoint) {
                    sizeToEnd = m_readPoint - m_writePoint;
                } else {
                    sizeToEnd = m_bufferEnd - m_writePoint;
                    sizeFromStart = m_readPoint - m_buffer;
                }

                contiguousSize = porting::max(sizeFromStart, sizeToEnd);

                // Wait for a block to be freed and then loop round again to check the free space.
                if (contiguousSize < desiredSize) {
                    if (!m_conditionAllocations.timed_wait(l, CIRCULAR_BUFFER_TIMEOUT_MS)) {
                        // We timed out while waiting for a block to be freed : this is bad
                        LOG_ERROR("CircularBuffer is still full.  It's taken far too long for memory to become available in the CircularBuffer");
                        break;
                    }
                }
            }
        }
    }

    return contiguousSize;
}

void * AbrBridgeSmoothStream::CircularBuffer::alloc(int size) {
    char * allocedBuffer = NULL;

    porting::mutex::scoped_lock l(m_mutexAllocations);

    if (m_writePoint) {
        // Note that we're not checking if the allocation will fit here, because we
        // trust that we will have been smart enough to check that before we try and
        // allocate anything.

        // If we need to allocate more than can be fitted at the end of the buffer,
        // wrap the pointer back to the start.
        if ((m_readPoint <= m_writePoint) && (size > (m_bufferEnd - m_writePoint))) {
            m_writePoint = m_buffer;
        }

        m_allocations.push_back(porting::make_pair(m_writePoint, size));

        allocedBuffer = m_writePoint;
        m_writePoint += size;
        // Wrap post increment so that the write point is at the start of the buffer ready
        // for the next time it is checked.
        if (m_writePoint >= m_bufferEnd) {
            m_writePoint = m_buffer;
        }
    } else {
        allocedBuffer = static_cast<char *>(malloc(size));
    }

    return allocedBuffer;
}

void AbrBridgeSmoothStream::CircularBuffer::free(void * buffer, int size) {

    porting::mutex::scoped_lock l(m_mutexAllocations);

    if (m_writePoint) {
        porting::vector<porting::pair<char *, int> >::iterator it = m_allocations.begin();

        for (; it != m_allocations.end(); it++) {
            if ((*it).first == buffer) {
                it = m_allocations.erase(it);
                break;
            }
        }

        if (m_allocations.empty()) {
            m_readPoint = m_bufferEnd;
            m_writePoint = m_buffer;
            if (m_pAbrBridge->m_endOfDataSeen) {
                m_pAbrBridge->handleEndOfData();
                m_pAbrBridge->m_endOfDataSeen = false;
            }
        } else {
            // Make the read point the first entry in the allocations vector.
            m_readPoint = m_allocations.front().first;
            m_writePoint = m_allocations.back().first + m_allocations.back().second;

            // Wrap post increment so that the write point is at the start of the buffer ready
            // for the next time it is checked.
            if (m_writePoint >= m_bufferEnd) {
                m_writePoint = m_buffer;
            }
        }

        m_conditionAllocations.notify_one();
    } else {
        ::free(buffer);
    }
}

void AbrBridgeSmoothStream::doHandleStatistics() {
    DEPRECATED_ABR_FEEDBACK_DETAIL feedback;
    memset(&feedback, 0, sizeof(DEPRECATED_ABR_FEEDBACK_DETAIL));

    feedback._downloadedChunkBitrate = m_currentBitrate;

    handleStatistics(feedback);
    m_lastHandleStatisticsTime = m_systemCounter.get();
}

unsigned int AbrBridgeSmoothStream::CircularBuffer::getNumAllocations() {
    unsigned int numAllocations = 0U;

    if (m_writePoint) {
        numAllocations = m_allocations.size();
    }

    return numAllocations;

}

} // namespace legacy_abr

void intermediatePesHandler(void * pBridge, DEPRECATED_ABR_PTS_90_KHZ pts, legacy_abr::porting::uint16_t id, PIPTV_HAL_BUFFER pBuffer, unsigned char bufferFlags) {
    if (!pBridge) {
        LOG_ERROR("No instance");
    } else {
        if (bufferFlags & IPTV_HAL_FLUSH_ONLY) {
            ((legacy_abr::AbrBridgeSmoothStream *)pBridge)->freePesBuffer(pBuffer);
        } else {
            ((legacy_abr::AbrBridgeSmoothStream *)pBridge)->handleEncryptedPes(pts, id, pBuffer, bufferFlags);
        }
    }
}

bool callRenderData(void * pBridge, const DEPRECATED_ABR_RENDER_TYPE renderType) {

    // Checking for correct renderData calls...
    bool doRenderData = false;

    if (!pBridge) {
        LOG_ERROR("No instance");
    } else {
        const int pendingSpeed = ((legacy_abr::AbrBridgeSmoothStream *)pBridge)->getPendingSpeed();
        const int normalPlaybackSpeed = 1000;

        // Always make a callback for DEPRECATED_ABR_RENDER_TYPE_STOP
        if (renderType == DEPRECATED_ABR_RENDER_TYPE_STOP) {
            doRenderData = true;
        } else {
            // Check for incorrect DEPRECATED_ABR_RENDER_TYPE_PLAY calls. This can happen if we've just moved into trick mode
            // and IPTV_HAL_Decoder_Clock_Start makes a call to start the decoder (which we do not want)
            if (renderType == DEPRECATED_ABR_RENDER_TYPE_PLAY && pendingSpeed == normalPlaybackSpeed) {
                doRenderData = true;
            } else {
                // Check for incorrect DEPRECATED_ABR_RENDER_TYPE_STEP calls - This can happen when we have just moved from trick mode
                // to normal speed: On decoding some data, IPTV_HAL_Decoder_Decode makes an incorrect call to step the decoder
                // (because IPTV_HAL_Decoder_SetPlayMode has not yet been called to set the iframeOnly flag to false)
                if (renderType == DEPRECATED_ABR_RENDER_TYPE_STEP && pendingSpeed != normalPlaybackSpeed) {
                    doRenderData = true;
                } else {
                    // MISRA requirement to terminate if-else-if with an unconditional else
                }
            }
        }

        // If all is well, make the callback
        if (doRenderData) {
            ((legacy_abr::AbrBridgeSmoothStream *)pBridge)->renderData(renderType);
        }
    }

    return doRenderData;
}


DEPRECATED_ABR_PTS_90_KHZ getLastDisplayPts(void * pBridge)
{
    DEPRECATED_ABR_PTS_90_KHZ pts = 0;
    if (!pBridge) {
        LOG_ERROR("No instance!");
    } else {
        pts = ((legacy_abr::AbrBridgeSmoothStream *)pBridge)->getLastDisplayPts();
    }

    return pts;
}


DEPRECATED_ABR_PTS_90_KHZ getSystemTime90kHz(void * pBridge)
{
    AbsoluteTimeValue pts = 0;
    if (!pBridge) {
        LOG_ERROR("No instance!");
    } else {
        pts = ((legacy_abr::AbrBridgeSmoothStream *)pBridge)->m_systemCounter.get(true) * 90;
    }

    return pts;
}

unsigned long getTimerElapsedMS(void * pBridge)
{
    unsigned long elapsed = 0;
    if (!pBridge) {
        LOG_ERROR("No instance!");
    } else {
        elapsed = ((legacy_abr::AbrBridgeSmoothStream *)pBridge)->m_timer.elapsed();
    }

    return elapsed;
}

void resetTimer(void * pBridge)
{
    if (!pBridge) {
        LOG_ERROR("No instance!");
    } else {
        ((legacy_abr::AbrBridgeSmoothStream *)pBridge)->m_timer.restart();
    }
}

DEPRECATED_ABR_DELIVERY_MODE getCurrentDeliveryMode(void * pBridge)
{
    DEPRECATED_ABR_DELIVERY_MODE mode = DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING;

    if (!pBridge) {
        LOG_ERROR("No instance!");
    }
    else {
        if (((legacy_abr::AbrBridgeSmoothStream*)pBridge)->m_pendingDeliveryMode != DEPRECATED_ABR_DELIVERY_MODE_DELIVERING) {
            mode = ((legacy_abr::AbrBridgeSmoothStream*)pBridge)->m_pendingDeliveryMode;
        } else {
            mode = ((legacy_abr::AbrBridgeSmoothStream*)pBridge)->m_deliveryMode;
        }
    }

    return mode;    
}

bool copyBufferList(void * pBridge, bool isVideo, PIPTV_HAL_BUFFER pInBufList, PIPTV_HAL_BUFFER *pOutBufList)
{
    bool copied = false;
    if (!pBridge) {
        LOG_ERROR("No instance!");
    }
    else {
        copied = ((legacy_abr::AbrBridgeSmoothStream*)pBridge)->copyBufferList(isVideo, pInBufList, pOutBufList);
    }

    return copied;
}


void * getBridge()
{
    return legacy_abr::fp_current_instance;
}


