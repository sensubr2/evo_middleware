/*
 * Copyright (c) Synamedia. All rights reserved
 */
#include "SessionCreator.h"
#include "TesterOptions.h"


#ifndef ABR_INTERNAL_DRM_HANDLING
const char* SessionCreator::VGDRM_LicenseStr = "X-VGDRM-License";
#endif
unsigned long SessionCreator::lastCount = 0;
const char* SessionCreator::captureDirectory = 0;
unsigned char SessionCreator::DefaultLocalisationByte = 65;
const char* SessionCreator::mp4AudioObjectTypes[] = {"Null", "AAC main", "AAC LC", "AAC SSR", "AAC LTP"};

SessionCreator::SessionCreator(unsigned int sessionId, ABR_SESSION_CONFIG& cfg, const unsigned long timeTesterStarted)
    : m_cfg(cfg)
    , m_sessionId(sessionId)
    , m_options(const_cast<Options&>(Config::get().option()))
    , _dumpFile(NULL)
    , _udpSocket(NULL)
    , m_timeTesterStarted(timeTesterStarted)
    , clockProvider(NULL)
{
    if (m_options.decryptBufferLength > 0) {
        m_cfg._decrypt._drm_decrypt_buffer_len = m_options.decryptBufferLength;
        m_cfg._decrypt._drm_decrypt_buffer = new unsigned char[static_cast<size_t>(m_options.decryptBufferLength)];
    } else {
        m_cfg._decrypt._drm_decrypt_buffer = 0;
        m_cfg._decrypt._drm_decrypt_buffer_len = 0;
    }

    if (!m_options.decryptKey.empty()) {
        parseDecryptKey(m_options.decryptKey, decryptKey);
    }

#ifdef ABR_USE_DECODER_CLOCK
    clockProvider = &streamPcrDrivenPts;
    AbrDeliverProxySingleton::instance().addProxy(&streamPcrDrivenPts);
    // Probably make this a .ini based configuration - could be an overkill though.
    streamPcrDrivenPts.setAddPtsAtEdgeOfSegment(true);
    streamPcrDrivenPts.addListener(&_eventQueuer);
    LOG_MILESTONE("USING DECODER CLOCK");
#else
    clockProvider = new SystemClockDrivenPts();
    LOG_MILESTONE("USING NDS-ABR SYSTEM CLOCK");
#endif
}

SessionCreator::~SessionCreator() {
    abr::ThreadObject<SessionCreator>::join();

    LOG_MILESTONE("Destroying Session");
    if (m_session) {
        ::AbrDestroySession(m_session);
    }

    if (m_cfg._decrypt._drm_decrypt_buffer_len > 0) {
        LOG_MESSAGE("Clearing up decrypt buffer");
        delete[] m_cfg._decrypt._drm_decrypt_buffer;
    }
    if (_dumpFile != NULL) {
        ::fclose(_dumpFile);
        _dumpFile = NULL;
    }
    _dumpFile_audio.close();
    _dumpFile_video.close();
}

void SessionCreator::start(ABR_CALLBACKS& callbacks) {
    m_callbacks = callbacks;
    m_session = ::AbrCreateSession(m_callbacks, m_cfg);
    _eventQueuer.setAbrSession(m_session);

    ::AbrSetUserData(m_session, this);

    abr::ThreadObject<SessionCreator>::start(*this);
}

void SessionCreator::operator()()
{
    abr::SessionLogGuard logGuard(m_session);

    if (m_session) {
        if (m_options.previousSessionBandwidth > 0) {
#pragma pack(push, 1)
            struct SavedSession
            {
                ABR_SERIALISE_SESSION_TYPE type;
                abr_uint32_t state;
                BitsPerSecond bps;
            } previousSession;
#pragma pack(pop)

            previousSession.type = ABR_SERIALISE_SESSION_TYPE_HLS;
            previousSession.state = 5;
            previousSession.bps = m_options.previousSessionBandwidth;

            int len = sizeof(previousSession);
            if (::AbrRestoreSession(m_session, reinterpret_cast<char*>(&previousSession), &len) == ABR_SERIALISE_SESSION_SUCCESS) {
                LOG_MESSAGE("Restored previous session bandwidth of " + abr::porting::lexical_cast<abr::porting::string>(m_options.previousSessionBandwidth));
            } else {
                LOG_ERROR("Failed to restore session");
            }
        }

        // start background thread to log the current position every 5 seconds
        PositionChecker checker(m_session);

        std::string uri;
        if (m_options.mUri.count(m_sessionId) > 0) {
            uri = m_options.mUri.at(m_sessionId);
        } else {
            if (m_options.mUri.count(-1) > 0) {
                uri = m_options.mUri.at(-1);
            }
        }
        if (uri.empty()) {
            LOG_ERROR("Empty URI");
        }
        _queryUriFinished = false;
        _queryUriSuccess = false;
        _queryUriActive = true;
        ::AbrQuerySourceUri(m_session, uri.c_str(), m_options.seekPosition, ABR_POSITION_START_POINT);
        {
            abr::porting::mutex::scoped_lock l(_mutex);
            _condition.wait(l, abr::porting::make_until_true(_queryUriFinished));
            _queryUriActive = false;
        }

        if (_queryUriSuccess) {
            _seekComplete = false;
            // Play an asset all the way through
            ::AbrSetSourceURI(m_session, uri.c_str(), m_options.seekPosition, ABR_POSITION_START_POINT);

            if (m_options.waitMsBeforeStreamingReady > 0) {
                unsigned long timeElapsed = abr::porting::getMillisecondCounter() - m_timeTesterStarted;
                while (!_exitMainLoop) {
                    unsigned int remaining = (timeElapsed > m_options.waitMsBeforeStreamingReady) ? 0 : (m_options.waitMsBeforeStreamingReady - timeElapsed);
                    abr::porting::sleep(abr::porting::max(remaining, 1000U));
                    timeElapsed = abr::porting::getMillisecondCounter() - m_timeTesterStarted;
                    if (m_streamingReady && timeElapsed > m_options.waitMsBeforeStreamingReady) {
                        ::AbrStart(m_session);
                        m_streamingReady = false;

                        // If we are in simple pes delivery, then we need to tell the sstsbuilder to expect data.
                        if (m_callbacks._demux._handleAllPes != 0) {
                            m_sstsBuilder.ss_updateRendering(ABR_RENDER_TYPE_PLAY);
                        }
                        break;
                    }
                }
            }

            if (m_options.seekPosition != 0) {
                abr::porting::mutex::scoped_lock l(_mutex);
                _condition.wait(l, abr::porting::make_until_true(_seekComplete));
                _seekComplete = false;
            }

            {
                abr::porting::mutex::scoped_lock l(_mutex);
                m_repetitionCount = 0;
                switch (m_options.testScenario.value()) {
                case Options::normalPlayback:
                {
                    // Just wait until playback is finished.
                    _condition.wait(l, abr::porting::make_until_true(_exitMainLoop));
                }
                break;
                case Options::testRetryingSeekAttempts:
                {
                    LOG_MESSAGE("Configured to automatically seek periodically to " + abr::porting::lexical_cast<abr::porting::string>(m_options.seekPosition));
                    while (!_exitMainLoop)
                    {
                       if(!_condition.timed_wait(l, abr::porting::milliseconds(m_options.frequencyInMs), abr::porting::make_until_true(_exitMainLoop))) {
                           LOG_MILESTONE("Auto-Seeking");
                           ::AbrSeek(m_session, m_options.seekPosition, ABR_POSITION_REVIEW_BUFFER_START);
                           if (m_options.repetitions == m_repetitionCount) {
                               break;
                           }
                        }
                        ++m_repetitionCount;
                    }
                    _condition.wait(l, abr::porting::make_until_true(_exitMainLoop));
                }
                break;
                case Options::testRetryingRelativeSeekAttempts:
                {
                    LOG_MESSAGE("Configured to automatically seek relative periodically by " + abr::porting::lexical_cast<abr::porting::string>(m_options.seekRelativePosition));
                    while (!_exitMainLoop)
                    {
                        if (!_condition.timed_wait(l, abr::porting::milliseconds(m_options.frequencyInMs), abr::porting::make_until_true(_exitMainLoop))) {
                            LOG_MILESTONE("Auto-Seeking");
                            ::AbrSeek(m_session, m_options.seekRelativePosition, ABR_POSITION_RELATIVE);
                            if (m_options.repetitions == m_repetitionCount) {
                                break;
                            }
                        }
                        ++m_repetitionCount;
                    }
                    _condition.wait(l, abr::porting::make_until_true(_exitMainLoop));
                }
                break;
                case Options::testPauseResume:
                {
                    LOG_MESSAGE("Configured to automatically pause/resume periodically");
                    bool pauseToggle = true;
                    while (!_exitMainLoop)
                    {
                        // pause after 60 seconds, then resume m_options.frequencyInMs later
                        abr::porting::milliseconds delay(m_options.frequencyInMs);
                        if (!_condition.timed_wait(l, delay, abr::porting::make_until_true(_exitMainLoop))) {
                            if (pauseToggle) {
                                pauseToggle = false;
                                LOG_MILESTONE("Auto-Pausing after, " + abr::porting::lexical_cast<abr::porting::string>(delay));
                                ::AbrPause(m_session);
                            }
                            else {
                                pauseToggle = true;
                                LOG_MILESTONE("Auto-Resuming, after, " + abr::porting::lexical_cast<abr::porting::string>(delay));
                                ::AbrResume(m_session);
                            }
                            if (m_options.repetitions == m_repetitionCount) {
                                break;
                            }
                        }
                        ++m_repetitionCount;
                    }
                    _condition.wait(l, abr::porting::make_until_true(_exitMainLoop));
                }
                break;
                case Options::testFFwd:
                case Options::testRev:
                {
                    /// @todo: detect if the content supports FFWD, otherwise play normally!
                    LOG_MESSAGE("Configured to automatically FFwd periodically");
                    bool pauseToggle = true;
                    int direction = (m_options.testScenario.value() == Options::testFFwd ? 1 : -1);

                    // @todo: Add a 'phase' option which gives us authority over which phase to start with, the
                    // trickmode or normal.
                    ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, m_options.trickModeSpeed * direction);

                    while (!_exitMainLoop)
                    {
                        // ffwd after 30 seconds, then resume m_options.frequencyInMs later
                        abr::porting::milliseconds delay(m_options.frequencyInMs);
                        if (!_condition.timed_wait(l, delay, abr::porting::make_until_true(_exitMainLoop))) {
                            if (pauseToggle) {
                                pauseToggle = false;
                                LOG_MILESTONE(((direction < 0) ? "Auto-Reverse" : "Auto-FFW"));
                                l.unlock();
                                ::AbrStop(m_session, ABR_STOP_MOSTLY);
                                ::AbrSetTrickSpeed(m_session, ABR_TRICK_MODE_TYPE_IFRAME, m_options.trickModeSpeed * direction);
                                l.lock();
                                LOG_MESSAGE("New position is " + abr::porting::lexical_cast<abr::porting::string>(::AbrGetLastSeekPosition(m_session, NULL)));
                            }
                            else {
                                pauseToggle = true;
                                LOG_MILESTONE("Auto-Play");
                                ::AbrPause(m_session);
                                ::AbrResume(m_session);
                            }
                            if (m_options.repetitions == m_repetitionCount) {
                                break;
                            }
                        }
                        ++m_repetitionCount;
                    }
                    _condition.wait(l, abr::porting::make_until_true(_exitMainLoop));
                }
                break;
                case Options::testFFwdRev:
                {
                    /// @todo: detect if the content supports FFWD, otherwise play normally!
                    LOG_MESSAGE("Configured to repeat FFW and REV periodically");
                    // Leave playback for 60 seconds, TODO: Make configurable
                    abr::porting::milliseconds delay1(60 * 1000);
                    _condition.timed_wait(l, delay1, abr::porting::make_until_true(_exitMainLoop));

                    abr::porting::milliseconds delay2(m_options.frequencyInMs);
                    enum ABR_TRICK_MODE_TYPE tmType = llabs(m_options.trickModeSpeed) < 4000 ? ABR_TRICK_MODE_TYPE_SMOOTH : ABR_TRICK_MODE_TYPE_IFRAME;
                    while (!_exitMainLoop)
                    {
                        // Start fast forward
                        LOG_MILESTONE("Auto-FFW for "+ abr::porting::lexical_cast<abr::porting::string>(m_options.frequencyInMs / 1000) +" seconds");
                        l.unlock();
                        ::AbrStop(m_session, ABR_STOP_MOSTLY);
                        ::AbrSetTrickSpeed(m_session, tmType, m_options.trickModeSpeed);

                        l.lock();
                        _condition.timed_wait(l, delay2, abr::porting::make_until_true(_exitMainLoop));
                        // after 30 seconds, start playback
                        LOG_MILESTONE("Auto-Play for " + abr::porting::lexical_cast<abr::porting::string>(m_options.frequencyInMs / 1000) + " seconds");
                        ::AbrPause(m_session);
                        ::AbrResume(m_session);

                        l.lock();
                        _condition.timed_wait(l, delay2, abr::porting::make_until_true(_exitMainLoop));
                        // After 30 seconds, start reverse
                        LOG_MILESTONE("Auto-reverse for " + abr::porting::lexical_cast<abr::porting::string>(m_options.frequencyInMs / 1000) + " seconds");
                        l.unlock();
                        ::AbrStop(m_session, ABR_STOP_MOSTLY);
                        ::AbrSetTrickSpeed(m_session, tmType, -m_options.trickModeSpeed);

                        l.lock();
                        _condition.timed_wait(l, delay2, abr::porting::make_until_true(_exitMainLoop));
                        // after 30 seconds, start playback
                        LOG_MILESTONE("Auto-Play for " + abr::porting::lexical_cast<abr::porting::string>(m_options.frequencyInMs / 1000) + " seconds");
                        ::AbrPause(m_session);
                        ::AbrResume(m_session);
                        l.lock();
                        _condition.timed_wait(l, delay2, abr::porting::make_until_true(_exitMainLoop));
                    }
                }
                break;
                case Options::testResync:
                {
                    LOG_MESSAGE("Configured to automatically re-synchronise");
                    // resync after 20 seconds
                    abr::porting::milliseconds delay(m_options.frequencyInMs);
                    _condition.timed_wait(l, delay, abr::porting::make_until_true(_exitMainLoop));
                    LOG_MILESTONE("Resynchronise");
                    ::AbrStop(m_session, ABR_STOP_RESYNC | ABR_STOP_ASYNCHRONOUS);

                    // Just wait until playback is finished.
                    _exitMainLoop = false;
                    _condition.wait(l, abr::porting::make_until_true(_exitMainLoop));
                }
                break;
                case Options::testTriggeringRefreshStreams:
                {
                    LOG_MESSAGE("Configured to automatically refresh streams periodically");
                    // TODO: configurable initial delay.
                    int frequency = m_options.frequencyInMs;;
                    while (!_exitMainLoop)
                    {
                       LOG_MILESTONE("Looping every " + abr::porting::lexical_cast<abr::porting::string>(frequency));
                       if (!_condition.timed_wait(l, abr::porting::milliseconds(frequency), abr::porting::make_until_true(_exitMainLoop))) {
                            LOG_MILESTONE("Auto-refreshing streams");
                            ::AbrTriggerStreamRefresh(m_session);
                            if (m_options.repetitions == m_repetitionCount) {
                                if(!m_options.disableSubtitlesAfterRetries && !m_options.disableAudioAfterRetries) {
                                    break;
                                }
                            } else if(m_repetitionCount > m_options.repetitions) {
                                break;
                            }
                        }
                        ++m_repetitionCount;
                    }
                    _condition.wait(l, abr::porting::make_until_true(_exitMainLoop));
                }
                default:
                    break;
                }
            }
        }
        else {
            LOG_ERROR("AbrQuerySourceUri did not succeed, not continuing");
        }

        if (_signalledToStop) {
            LOG_MILESTONE("Signalled to shutdown");
        }

        // Shutdown ABR
        //::AbrStop(m_session, ABR_STOP_MOSTLY);
        _stopCompleteNotification = false;
        LOG_MILESTONE("Requesting asynchronous stop");
        ::AbrStop(m_session, ABR_STOP_ASYNCHRONOUS | ABR_STOP_FULLY);
        LOG_MILESTONE("Waiting for stop to complete");
        // stop position queries - after AbrStop so any stuck positioning is aborted by the AbrStop request
        checker.stop();
        {
            abr::porting::mutex::scoped_lock l(_mutex);
            if (!_condition.timed_wait(l, abr::porting::milliseconds(10000), abr::porting::make_until_true(_stopCompleteNotification))) {
                LOG_ERROR("Wait not signalled after 10 seconds!");
            }
        }
        LOG_MILESTONE("Media Playback Session Finished!");
    }
    else {
        LOG_ERROR("Failed to create Session, exiting");
    }
}

void SessionCreator::catchEndChunk(ABR_SESSION s) {
    abr::porting::mutex::scoped_lock l(_mutex);
    LOG_MILESTONE("Progress: catchEndChunk().");
    if (++_chunkCount == m_options.stopChunkCount) {
        _exitMainLoop = true;
        _condition.notify_all();
    }
#ifdef ABR_USE_DECODER_CLOCK
    static_cast<StreamPcrDrivenPts*>(clockProvider)->handleEndOfChunk(s);
#endif
}

void SessionCreator::handleReviewBufferExpiring(ABR_SESSION s, const unsigned long expiringInMs) {
    LOG_MILESTONE("Notification received that the review buffer expiring in " + abr::porting::lexical_cast<abr::porting::string>(expiringInMs) + " ms");
    if (m_options.testScenario != Options::testPauseResume) {
        abr::porting::mutex::scoped_lock l(_mutex);
        _exitMainLoop = true;
        _condition.notify_all();
    }
}

void SessionCreator::catchEndTransfer(ABR_SESSION s) {
    abr::porting::mutex::scoped_lock l(_mutex);
    _assetTransferComplete = true;
}

void SessionCreator::catchEndData(ABR_SESSION s) {
    LOG_MESSAGE("Handling end of data");
    abr::porting::mutex::scoped_lock l(_mutex);
    if (_assetTransferComplete) {
        // Reverse trick mode test will bring back the position to the beginning
        // of the asset and will fail downloading more iframes when it gets to
        // index 0. That case shound be handled as a normal case so shouldn't
        // be a reason of finishing the test
        if (m_options.testScenario != Options::testFFwdRev) {
            _exitMainLoop = true;
            _condition.notify_all();
        }
    }
}

abr::porting::string ptrLenToStr(const unsigned char *v, size_t len, size_t clipLen = 32) {
    if (!v) return "(null)";
    abr::porting::string log_str(reinterpret_cast<const char*>(v), (len > clipLen ? clipLen : len));
    if (len > clipLen)
        return log_str + ".. (clipped)";
    return log_str;
}

#define ptrAndLength_To_String(sym) ptrLenToStr(sym, sym##Length)

void SessionCreator::catchStartTransfer(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo) {
    using namespace abr::porting;
    LOG_MESSAGE("Handling start of asset download.");
    switch (static_cast<ABR_ASSET_TYPE>(assetInfo->_assetType)) {
    case ABR_ASSET_TYPE_LIVE:
        LOG_MESSAGE("Asset is reported as a live asset with review buffer depth of " + abr::porting::lexical_cast<abr::porting::string>(assetInfo->_assetDurationMs) + "ms.");
        break;
    case ABR_ASSET_TYPE_VOD:
        LOG_MESSAGE("Asset is reported as a VOD asset with duration of " + abr::porting::lexical_cast<abr::porting::string>(assetInfo->_assetDurationMs) + "ms.");
        break;
    case ABR_ASSET_TYPE_GROWING_VOD:
        LOG_MESSAGE("Asset is reported as a growing VOD asset with duration of " + abr::porting::lexical_cast<abr::porting::string>(assetInfo->_assetDurationMs) + "ms.");
        break;
    }

    if (assetInfo->_dateRangeCount > 0) {
        LOG_MESSAGE("DRI: Date Range Info: " + lexical_cast<string>(assetInfo->_dateRangeCount) + " items.");
        for (unsigned int dri_i = 0; dri_i < assetInfo->_dateRangeCount; dri_i++) {
            LOG_MESSAGE("DRI[" + lexical_cast<string>(dri_i) + "]: ("
                        + lexical_cast<string>(assetInfo->_dateRangeInfo[dri_i]._startOffset) + " ms .. "
                        + lexical_cast<string>(assetInfo->_dateRangeInfo[dri_i]._endOffset) + " ms)"
                        + "id = \"" + ptrAndLength_To_String(assetInfo->_dateRangeInfo[dri_i]._id) + "\" "
                        + "classId = \"" + ptrAndLength_To_String(assetInfo->_dateRangeInfo[dri_i]._classId) + "\" "
                        + "classIdValue = \"" + ptrAndLength_To_String(assetInfo->_dateRangeInfo[dri_i]._classIdValue) + "\" ");
            for(unsigned int drip_i = 0; drip_i < assetInfo->_dateRangeInfo[dri_i]._dateRangeParamsCount; drip_i ++) {
                LOG_MESSAGE("    attrId = \"" + ptrAndLength_To_String(assetInfo->_dateRangeInfo[dri_i]._dateRangeParams[drip_i]._attrId) + "\" "
                            + " attrValue = \"" + ptrAndLength_To_String(assetInfo->_dateRangeInfo[dri_i]._dateRangeParams[drip_i]._attrValue) + "\"");
            }
        }
    }

    if (assetInfo->_iframeSegmentInitCount > 0) {
        LOG_MESSAGE("Iframe Segment Info: " + lexical_cast<string>(assetInfo->_iframeSegmentInitCount) + " items.");
        for (unsigned int iframe_i = 0; iframe_i < assetInfo->_iframeSegmentInitCount; iframe_i++) {
            LOG_MESSAGE("Iframe[" + lexical_cast<string>(iframe_i) + "]: Start:" + lexical_cast<string>(assetInfo->_iframeSegmentInitList[iframe_i]._startIndex) + " Count: " + lexical_cast<string>(assetInfo->_iframeSegmentInitList[iframe_i]._count) +" Init URI Length: "
                        + lexical_cast<string>(assetInfo->_iframeSegmentInitList[iframe_i]._initUri._uriLength) + " Init URI: "
                        + ptrLenToStr(reinterpret_cast<unsigned char*>(const_cast<char*>(assetInfo->_iframeSegmentInitList[iframe_i]._initUri._uri)),
                                      assetInfo->_iframeSegmentInitList[iframe_i]._initUri._uriLength,
                                      assetInfo->_iframeSegmentInitList[iframe_i]._initUri._uriLength) + " Duration: " + lexical_cast<string>(assetInfo->_iframeSegmentInitList[iframe_i]._duration));
        }
    }

    if (assetInfo->_iframeSegmentCount > 0) {
        LOG_MESSAGE("Iframe Segment Range : " + lexical_cast<string>(assetInfo->_iframeSegmentCount) + " items.");
        for (unsigned int iframe_i = 0; iframe_i < assetInfo->_iframeSegmentCount; iframe_i++) {
            LOG_MESSAGE("Interval[" + lexical_cast<string>(assetInfo->_iframeSegmentList[iframe_i]._targetOffset) + "]: "
                        + lexical_cast<string>(assetInfo->_iframeSegmentList[iframe_i]._segmentId) + ", TimeUntilSegment: "
                        + lexical_cast<string>(assetInfo->_iframeSegmentList[iframe_i]._timeUntilSegment));
            ABR_IFRAME_SEGMENT_INFO iframeSegmentInfo = {assetInfo->_iframeSegmentList[iframe_i]._targetOffset, assetInfo->_iframeSegmentList[iframe_i]._segmentId, assetInfo->_iframeSegmentList[iframe_i]._timeUntilSegment};
            m_iframeSegmentList.push_back(iframeSegmentInfo);
        }
    }
}

RETRIEVAL_ERROR_ACTION SessionCreator::handleIndexRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {

    RETRIEVAL_ERROR_ACTION action;
    switch (abrStatus) {
    case ABR_STATUS_DOWNLOAD_COMPLETE:
        action = ABR_DONT_RETRY;
        break;
    case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT:
        action = ABR_DONT_RETRY;
        break;
    default:
        action = ABR_RETRY;
        break;
    }

    {
        abr::porting::mutex::scoped_lock l(_mutex);
        if (_queryUriActive) {
            LOG_ERROR("index retrieval error during query");
            _queryUriFinished = true;
            _condition.notify_all();
            action = ABR_DONT_RETRY;
        }
    }

    return action;
}

RETRIEVAL_ERROR_ACTION SessionCreator::handleContentRetrievalError(ABR_SESSION session, const enum ABR_STATUS abrStatus) {
    RETRIEVAL_ERROR_ACTION action = ABR_DONT_RETRY;

    // If its a download session keep retrying
    if (m_options.sessionType == ABR_SESSION_TYPE_DOWNLOAD) {
        action = ABR_RETRY;
    }
    else {
        action = m_options.retryDownload;
    }

    return action;
}

void SessionCreator::catchStatusNotification(ABR_SESSION s, ABR_STATUS status) {
    abr::porting::mutex::scoped_lock l(_mutex);
    bool exit = false;
    switch (status) {
    case ABR_STATUS_BANDWIDTH_OK:
        LOG_MESSAGE("Message: the bandwidth is OK");
        break;
    case ABR_STATUS_BANDWIDTH_TOO_LOW:
        LOG_WARNING("Warning: the bandwidth is too low");
        break;
    case ABR_STATUS_BUFFER_HAS_DATA:
        LOG_MESSAGE("Good news: there is data in the buffer");
        break;
    case ABR_STATUS_BUFFER_IS_EMPTY:
        LOG_WARNING("Bad news: the buffer is empty");
        break;
    case ABR_STATUS_MALFORMED_URI:
        if (Options::testResync != m_options.testScenario.value()) {
            exit = true;
        }
        // otherwise we allow the network to be disconnected
        LOG_ERROR("the URI provided is unusable");
        break;
    case ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION:
        exit = true;
        LOG_ERROR("a connection to the server specified cannot be made");
        break;
    case ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT:
        exit = true;
        LOG_WARNING("Warning: a timeout occured whilst tuning to the channel");
        break;
    case ABR_STATUS_POINTER_NOT_FOUND:
        //exit = true;
        LOG_WARNING("Warning: the channel specified does not exist on that server");
        break;
    case ABR_STATUS_CONTENT_NOT_DECRYPTED:
        exit = true;
        LOG_ERROR("Warning: content not decrypted");
        break;
    case ABR_STATUS_BANDWIDTH_STARVATION:
        LOG_ERROR("Warning: Insufficient bandwidth to play content");
        break;
    case ABR_STATUS_NOT_A_PROBLEM:
        LOG_LOW("Message: Everything is going to be okay!");
        break;
    case ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE:
        LOG_ERROR("Warning: No suitable bitrates available.");
        break;
    case ABR_STATUS_POINTER_FILE_CORRUPT:
        LOG_ERROR("Warning: Pointer file corrupt.");
        break;

    case ABR_STATUS_DOWNLOAD_COMPLETE:
        exit = true;
        LOG_MILESTONE("ABR_STATUS_DOWNLOAD_COMPLETE");
        break;

    case ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST:
        exit = true;
        LOG_ERROR("ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST");
        break;

    case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT:
        exit = true;
        LOG_ERROR("ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT");
        break;

    case ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY:
        LOG_MESSAGE("Download needs more free memory to complete");
        break;

    case ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA:
        LOG_MESSAGE("Waiting for buffer space");
        break;
    case ABR_STATUS_QUERY_URI_COMPLETE:
        LOG_MILESTONE("ABR_STATUS_QUERY_URI_COMPLETE");
        _queryUriFinished = true;
        _queryUriSuccess = true;
        _condition.notify_all();
        break;
    default:
        LOG_WARNING("Warning: Status " +
            abr::porting::lexical_cast<abr::porting::string>(static_cast<int>(status)) +
            " caught but not handled.");
        break;
    }
    if (exit) {
        _exitMainLoop = true;
        _queryUriFinished = true;
        _condition.notify_all();
    }
}

#ifdef ABR_USE_STREAM_FLAGS
void SessionCreator::dumpTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength, const unsigned int streamFlags) {
#else
void SessionCreator::dumpTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength) {
#endif
    if (tsLength % 188 != 0) {
        LOG_ERROR("NonTS length: " + abr::porting::lexical_cast<abr::porting::string>(tsLength));
    }
    if (m_options.simulateBulkLocalisation) {
        localiseBuffer(reinterpret_cast<unsigned char*>(const_cast<char *>(ts)), tsLength, videoLocalisationByte);
    }

    ::fwrite(ts, 1, tsLength, _dumpFile);

    // Now call AbrHandleDecoderStart in case GetLastDisplayPts callback is not available
    if (!m_options.getLastDisplayPtsCallbackAvailable && !_decoderHasStarted) {
        ::AbrHandleDecoderStart(s);
        _decoderHasStarted = true;
    }
}

#ifdef ABR_USE_STREAM_FLAGS
void SessionCreator::streamTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength, const unsigned int streamFlags) {
#else
void SessionCreator::streamTS(ABR_SESSION s, const char* const ts, const unsigned long tsLength) {
#endif
    if (tsLength % 188 != 0) {
        LOG_ERROR("NonTS length: " + abr::porting::lexical_cast<abr::porting::string>(tsLength));
    }
    if (m_options.simulateBulkLocalisation) {
        localiseBuffer(reinterpret_cast<unsigned char*>(const_cast<char *>(ts)), tsLength, videoLocalisationByte);

        if (ts[0] != 0x47) {
            LOG_ERROR("Localisation failed with Xor = " + abr::porting::lexical_cast<abr::porting::string>(videoLocalisationByte));
        }
    }
    dumpTSOverSocket(_udpSocket, ts, tsLength);

    // Now call AbrHandleDecoderStart in case GetLastDisplayPts callback is not available
    if (!m_options.getLastDisplayPtsCallbackAvailable && !_decoderHasStarted) {
        ::AbrHandleDecoderStart(s);
        _decoderHasStarted = true;
    }
}

#ifdef ABR_USE_STREAM_FLAGS
void SessionCreator::dumpTS2Pes(ABR_SESSION s, const char* const ts, const unsigned long tsLength, const unsigned int streamFlags) {
#else
void SessionCreator::dumpTS2Pes(ABR_SESSION s, const char* const ts, const unsigned long tsLength) {
#endif

    LOG_LOW("Converting TS 2 PES");

    if (tsLength % 188 != 0) {
        LOG_ERROR("NonTS length: " + abr::porting::lexical_cast<abr::porting::string>(tsLength));
        // parsing below assumes a TS packet length
    }

    // statics to maintain state between calls, partial pes packets are stored until the next pes header is seen
    static bool pesHeaderFound = false;
    static abr::porting::vector<abr::porting::vector<unsigned char> > tempBuffer;
    abr::porting::vector<ABR_TS_PACKET_PAYLOAD_PORTION> localPortions;

    static ABR_PES localPes;
    static int targetPid = -1;

    abr::ScatterCursor cursor = abr::ScatterCursor::makeCursor(ts, tsLength);
    while (cursor.getRemainingBytes() >= iso13818_1::TS_PACKET_SIZE) {
        iso13818_1::TSPacketSC packet(cursor);
        if (packet.checkSyncByte()) {
            bool pesHeaderRetrieved = false;
            unsigned int pesHeaderDataLength = 0;

            if (packet.isPUSISet()) {
                unsigned short pesLength;
                unsigned char streamType;
                iso13818_1::PCR PTStime;

                if (packet.parsePesHeader(&pesLength, &streamType, &PTStime, 0, &pesHeaderDataLength)) {
                    pesHeaderRetrieved = true;
                    if (targetPid < 0) {
                        localPes._id = packet.getPID();
                        targetPid = localPes._id;
                    }
                    if (pesHeaderFound) {
                        pesHeaderFound = false;
                        if (!tempBuffer.empty()) {
                            abr::porting::vector<ABR_TS_PACKET_PAYLOAD_PORTION> portions;
                            for (abr::porting::vector<abr::porting::vector<unsigned char> >::iterator p = tempBuffer.begin(); p != tempBuffer.end(); ++p) {
                                ABR_TS_PACKET_PAYLOAD_PORTION portion;
                                portion._data = &(*p)[0];
                                portion._dataLength = p->size();
                                portions.push_back(portion);
                            }

                            localPes._data = &portions[0];
                            localPes._dataCount = portions.size();

                            LOG_LOW("Add video PES, PTS=" + abr::porting::lexical_cast<abr::porting::string>(localPes._pts));
                            m_sstsBuilder.ss_turnToTS(&localPes, _dumpFile, targetPid, -1, videoCodecPmt, audioCodecPmt, _udpSocket);
                            tempBuffer.clear();
                        }
                        else {
                            if (!localPortions.empty()) {
                                localPes._data = &localPortions[0];
                                localPes._dataCount = localPortions.size();

                                // convert handleData callback into handleAllPes
#ifdef ABR_USE_STREAM_FLAGS
                                m_callbacks._demux._handleAllPes(s, &localPes, streamFlags);
#else
                                m_callbacks._demux._handleAllPes(s, &localPes);
#endif
                                localPortions.clear();
                            }
                        }
                    }

                    pesHeaderFound = true;
                    localPes._pts = PTStime.getBase();
                    localPes._data = NULL;
                    localPes._dataCount = 0;
                }
            }
            if (targetPid >= 0) {
                ABR_TS_PACKET_PAYLOAD_PORTION portion;
                abr::ScatterCursor payload = packet.getPacketPayload();
                abr::ScatterListEntry block = payload.getContiguousBlock();
                if (block.m_basePointer != NULL) {
                    if (pesHeaderRetrieved) {
                        //startcode (4), pes length (2), pes flags (2), pes header length (1)
                        portion._data = block.m_basePointer + (9 + pesHeaderDataLength);
                        portion._dataLength = static_cast<unsigned long>(block.m_length - (9 + pesHeaderDataLength));
                    }
                    else {
                        portion._data = block.m_basePointer;
                        portion._dataLength = static_cast<unsigned long>(block.m_length);
                    }
                    if (tempBuffer.empty()) {
                        localPortions.push_back(portion);
                    }
                    else {
                        abr::porting::vector<unsigned char> data(portion._data, portion._data + portion._dataLength);
                        tempBuffer.push_back(data);
                    }

                    block = payload.getContiguousBlock();
                    while (block.m_basePointer != NULL) {
                        portion._data = block.m_basePointer;
                        portion._dataLength = static_cast<unsigned long>(block.m_length);
                        if (tempBuffer.empty()) {
                            localPortions.push_back(portion);
                        }
                        else {
                            abr::porting::vector<unsigned char> data(portion._data, portion._data + portion._dataLength);
                            tempBuffer.push_back(data);
                        }
                        block = payload.getContiguousBlock();
                    }
                }
            }
        }
    }

    if (!localPortions.empty()) {
        for (abr::porting::vector<ABR_TS_PACKET_PAYLOAD_PORTION>::iterator portion = localPortions.begin(); portion != localPortions.end(); ++portion)
        {
            abr::porting::vector<unsigned char> data(portion->_data, portion->_data + portion->_dataLength);
            tempBuffer.push_back(data);
        }
    }
    // make sure we are playing out content
    m_sstsBuilder.ss_updateRendering(ABR_RENDER_TYPE_PLAY);

    // Now call AbrHandleDecoderStart in case GetLastDisplayPts callback is not available
    if (!m_options.getLastDisplayPtsCallbackAvailable && !_decoderHasStarted) {
        ::AbrHandleDecoderStart(s);
        _decoderHasStarted = true;
    }
}

void SessionCreator::dataIsReady(ABR_SESSION s, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange) {
    if (chunkInfo->_pmt) {
        iso13818_1::TSPacketSC pmt(abr::ScatterCursor::makeCursor(chunkInfo->_pmt, chunkInfo->_pmtLength));
        abr::BitScatterCursor section(pmt.getSectionData());
        if (section.getRemainingBytes() == 0) {
            LOG_WARNING("No section found in PMT.");
        }
        else {
            const int tableId = abr::BitCursorReader<8>(section);
            (void)abr::BitCursorReader<16>(section); // skip over 16 bits (PMT table flags, etc)
            const unsigned short programId = abr::BitCursorReader<16>(section);
            if (tableId != iso13818_1::PMT_TABLE_ID) {
                LOG_WARNING("PMT table id not expected value.");
            }
            else {
                (void)programId; // only used for logging
                LOG_MESSAGE("Program ID = " +
                    abr::porting::lexical_cast<abr::porting::string>(programId));
                LOG_MESSAGE("PMT length is " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_pmtLength));
            }
        }
    }
    else {
        LOG_WARNING("No PMT in this chunk.");
    }
    if (chunkInfo->_ecmCount > 0) {
        LOG_MESSAGE("There are " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_ecmCount) + " ECM packets:");
        for (unsigned long x = 0; x<chunkInfo->_ecmCount; ++x) {
            LOG_MESSAGE("ECM " + abr::porting::lexical_cast<abr::porting::string>(x) +
                " length is " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_ecmLengths[x]));
        }
    }

    if (!_exitMainLoop) {
        if ((abr::porting::getMillisecondCounter() - m_timeTesterStarted) > m_options.waitMsBeforeStreamingReady) {
            ::AbrStart(s);
            m_streamingReady = false;
        } else {
            LOG_LOW("Not calling AbrStart");
            m_streamingReady = true;
        }
    }
}

int SessionCreator::checkUrlProximity(ABR_SESSION session, const char *url, int *localThreshold) {

    // Set the local threshold as zero
    *localThreshold = 0;

    //Initialise the return value to local
    int result = 0;

    //If it starts with http it's remote
    std::string strURL(url);
    if (strURL.substr(0, 4) == "http") {
        result = 1;
    }

    return result;
}

void SessionCreator::AbrRefreshSubchannels(ABR_SESSION s, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs) {
    using namespace abr::porting;

    int threshold = 1;
    if (m_options.sessionType == ABR_SESSION_TYPE_PLAYBACK && checkUrlProximity(s, const_cast<Options&>(m_options).mUri[m_sessionId].c_str(), &threshold) == 0) {
        for (int counter = 0; counter < noOfSubchans; counter++) {
            subchannels[counter]._canBeSelected = 3;
        }
    }
    else {
        // is a remote playback session
        if (m_options.testAction == "highestBitrateOnly") {
            unsigned int highestBR = 0;
            for (int counter = 0; counter < noOfSubchans; counter++) {
                if (subchannels[counter]._bitrate > highestBR) {
                    highestBR = subchannels[counter]._bitrate;
                }
            }
            for (int counter = 0; counter < noOfSubchans; counter++) {
                if (subchannels[counter]._bitrate != highestBR) {
                    subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                }
            }
        }
        else if (m_options.testAction == "lowestBitrateOnly") {
            unsigned int lowestBR = subchannels[0]._bitrate;
            for (int counter = 1; counter < noOfSubchans; counter++) {
                if (subchannels[counter]._bitrate < lowestBR) {
                    lowestBR = subchannels[counter]._bitrate;
                }
            }
            for (int counter = 0; counter < noOfSubchans; counter++) {
                if (subchannels[counter]._bitrate != lowestBR) {
                    subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                }
            }
        }
        else if (m_options.testAction.find("onlyBitrates") != std::string::npos) {
            std::string temp = m_options.testAction.substr(m_options.testAction.find(" "));
            unsigned int edgeCase = atoi(temp.c_str());
            if (m_options.testAction.find("Above") != std::string::npos) {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._bitrate <= edgeCase) {
                        subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                    }
                }
            }
            else {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._bitrate >= edgeCase) {
                        subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                    }
                }
            }
        }
        else if (m_options.testAction.find("Resolution") != std::string::npos) {
            int startOfHor = m_options.testAction.find("H") + 1;
            int startOfVer = m_options.testAction.find("V") + 1;
            std::string horResBoundaryS = m_options.testAction.substr(startOfHor, startOfVer - startOfHor - 1);
            std::string verResBoundaryS = m_options.testAction.substr(startOfVer);
            int horResBoundary = atoi(horResBoundaryS.c_str());
            int verResBoundary = atoi(verResBoundaryS.c_str());

            if (m_options.testAction.find("min") != std::string::npos) {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._horizontalRes != 0 && subchannels[counter]._verticalRes != 0) {
                        if (subchannels[counter]._horizontalRes < horResBoundary ||
                            subchannels[counter]._verticalRes < verResBoundary) {
                            subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                        }
                    }
                }
            }
            else if (m_options.testAction.find("max") != std::string::npos) {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._horizontalRes != 0 && subchannels[counter]._verticalRes != 0) {
                        if (subchannels[counter]._horizontalRes > horResBoundary ||
                            subchannels[counter]._verticalRes > verResBoundary) {
                            subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                        }
                    }
                }
            }
            else {
                for (int counter = 0; counter < noOfSubchans; counter++) {
                    if (subchannels[counter]._horizontalRes != 0 && subchannels[counter]._verticalRes != 0) {
                        if (subchannels[counter]._horizontalRes != horResBoundary ||
                            subchannels[counter]._verticalRes != verResBoundary) {
                            subchannels[counter]._canBeSelected = IGNORE_SUBCHANNEL;
                        }
                    }
                }
            }
        }
    }
    for (int counter = 0; counter < noOfSubchans; ++counter) {
        BitsPerSecond bitrate = static_cast<BitsPerSecond>(subchannels[counter]._bitrateBps);
        abr::porting::string msg;
        if (bitrate >= 1000000) {
            msg = "bitrate " + abr::porting::lexical_cast<abr::porting::string>(subchannels[counter]._bitrateBps / 1000000.0) + " Mbps ";
        }
        else if (bitrate >= 1000) {
            msg = "bitrate " + abr::porting::lexical_cast<abr::porting::string>(subchannels[counter]._bitrateBps / 1000.0) + " Kbps ";
        }
        else {
            msg = "bitrate " + abr::porting::lexical_cast<abr::porting::string>(subchannels[counter]._bitrateBps / 1.0) + " bps ";
        }
        LOG_MESSAGE("Subchannel: #" + lexical_cast<string>(counter) + "[" + (subchannels[counter]._canBeSelected ? "*" : " ") + "] " + msg);
    }
}

void SessionCreator::AbrRefreshStreams(ABR_SESSION s, ABR_STREAM_DETAIL *streams, const int noOfStreams) {
    // index will be set to value of last stream in list for each of the content types
    int video_index = -1;
    int audio_index = -1;
    int text_index = -1;

    // index will be set to last stream that matches configured favourite language
    int audio_preferred_lang = -1;
    int text_preferred_lang = -1;
    int audio_preferred_codec = -1;

    LOG_MESSAGE("Selecting active streams: noOfStreams=" + abr::porting::lexical_cast<abr::porting::string>(noOfStreams));

    m_currentPreferredLanguage = m_options.secondPreferredLanguage.empty() ? m_options.preferredLanguage : (m_currentPreferredLanguage == m_options.preferredLanguage ? m_options.secondPreferredLanguage : m_options.preferredLanguage);

    abr::porting::string preferredAudioCodec = m_options.preferredAudioCodec;
    /* Select last A/V indexes from list of streams */
    /* When a stream has more than one audio or video TS then picking the last
    fakes making a real decision about what we want to use
    */
    abr::porting::vector<abr::porting::string> stdesc;
    for (int i = 0; i < noOfStreams; i++) {
        abr::porting::string streamName = abr::porting::lexical_cast<abr::porting::string>(streams[i]._id);

        if (streams[i]._parentGroup != NULL && streams[i]._parentGroup[0] != '\0') {
            streamName += abr::porting::string(" {") + abr::porting::string(streams[i]._parentGroup) + "}";
        }
        if (streams[i]._friendlyName != NULL && streams[i]._friendlyName[0] != '\0') {
            streamName += abr::porting::string(" [") + abr::porting::string(streams[i]._friendlyName) + "]";
        }

        abr::porting::string msg = streamName;
        abr::porting::string audioCodec;
        if (streams[i]._fullCodecName != NULL && streams[i]._fullCodecName[0] != '\0') {
            audioCodec = streams[i]._fullCodecName;
            msg += ", codec = '" + abr::porting::string(streams[i]._fullCodecName) + "'";
        }
        abr::porting::string language;
        if (streams[i]._lang[0] != '\0') {
            language = streams[i]._lang;
        }
        if (streams[i]._extendedLang != NULL && streams[i]._extendedLang[0] != '\0') {
            language = streams[i]._extendedLang;
        }

        bool isPreferredCodec = false;
        if (!audioCodec.empty()) {
            isPreferredCodec = (audioCodec == preferredAudioCodec);
            msg +=  (isPreferredCodec ? " PREFERRED" : "");
        }
        bool isPreferredLanguage = false;
        if (!language.empty()) {
            isPreferredLanguage = (language == m_currentPreferredLanguage);
            msg += ", lang = '" + language + "'" + (isPreferredLanguage ? " PREFERRED" : "");
        }

        if (streams[i]._type == ABR_STREAM_VIDEO) {
            video_index = i;
        }
        else if (streams[i]._type == ABR_STREAM_AUDIO) {
            if(m_repetitionCount == (m_options.repetitions + 1) || m_options.disableAudioAfterRetries) {
                audio_index = -1;
                LOG_MESSAGE("Disabling audio");
            } else {
                audio_index = i;
                if (isPreferredCodec) {
                    if (audio_preferred_codec == -1) {
                        audio_preferred_codec = i;
                    }
                }
                if (isPreferredLanguage) {
                    if (audio_preferred_lang == -1) {
                        audio_preferred_lang = i;
                    }
                    else {
                        if (m_options.audioPreferInternalStreamAudio) {
                            // replace preferred external stream with preferred internal stream if there is an internal and external stream in the same language
                            if (streams[audio_preferred_lang]._id >= 8192 && streams[i]._id < 8192) {
                                audio_preferred_lang = i;
                            }
                        }
                        else {
                            // replace preferred internal stream with preferred external stream if there is an internal and external stream in the same language
                            if (streams[audio_preferred_lang]._id < 8192) {
                                audio_preferred_lang = i;
                            }
                        }
                    }
                }
            }
        }
        else if (streams[i]._type == ABR_STREAM_SUBTITLE) {
            if(m_repetitionCount == (m_options.repetitions + 1) && m_options.disableSubtitlesAfterRetries) {
                text_index = -1;
                LOG_MESSAGE("Disabling subtitles");
            } else {
                text_index = i;
                if (isPreferredLanguage && text_preferred_lang == -1) {
                    text_preferred_lang = i;
                }
            }
        }

        if (streams[i]._isSelected) {
            LOG_MESSAGE(streamName + " defaults to selected, ignoring");
            streams[i]._isSelected = IGNORE_STREAM;
        }
        stdesc.push_back(msg);
    }

    if (audio_preferred_codec > -1) {
        // override choice of last stream with preferred stream based on codec
        audio_index = audio_preferred_codec;
    }
    else {
        // override choice of last stream with preferred stream based on language
        if (audio_preferred_lang > -1) {
            audio_index = audio_preferred_lang;
        }
    }
    if (text_preferred_lang > -1) {
        text_index = text_preferred_lang;
    }

    if (audio_index > -1) {
        streams[audio_index]._isSelected = USE_STREAM;
        audioStreamId = streams[audio_index]._id;
        // get stream type for PMT
        audioCodecPmt = iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC;
        if (streams[audio_index]._audioCodec != 0) {
            switch (streams[audio_index]._audioCodec) {
            case abr::codecs::CODEC_AUDIO_AAC_1:
                audioCodecPmt = iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC;
                break;
            case abr::codecs::CODEC_AUDIO_AC3_2:
            case abr::codecs::CODEC_AUDIO_AC3_3:
                audioCodecPmt = iso13818_1::MPEG_ST_ATSC_A52_AC_3_AUDIO;
                break;
            case abr::codecs::CODEC_AUDIO_MPEG1_LAYER2:
            case abr::codecs::CODEC_AUDIO_MPEG1_LAYER3_1:
            case abr::codecs::CODEC_AUDIO_MPEG1_LAYER3_2:
                audioCodecPmt = iso13818_1::MPEG_ST_MPEG_2_AUDIO;
                break;
            default:
                audioCodecPmt = iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC;
                break;
            }
        }
        else {
            if (streams[audio_index]._fullCodecName != NULL) {
                if (strcmp(streams[audio_index]._fullCodecName, "mp4a.40.29") == 0) {
                    // HE-AACv2
                    audioCodecPmt = iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC;
                }
                else if (strcmp(streams[audio_index]._fullCodecName, "mp4a.40.5") == 0) {
                    // HE-AAC
                    audioCodecPmt = iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC;
                }
                else if (strcmp(streams[audio_index]._fullCodecName, "mp4a.40.2") == 0) {
                    // AAC-LC
                    audioCodecPmt = iso13818_1::MPEG_ST_MPEG_2_AUDIO_AAC;
                }
                else if (strcmp(streams[audio_index]._fullCodecName, "ac-3") == 0) {
                    // AC-3
                    audioCodecPmt = iso13818_1::MPEG_ST_ATSC_A52_AC_3_AUDIO;
                }
            }
        }
    }
    if (video_index > -1) {
        streams[video_index]._isSelected = USE_STREAM;
        if (noOfStreams > 1) {
            // Pick it up only if its non-TS - demuxed stuff. Else let it remain at -1, to be
            // updated by handleAllPes when real _id comes.
            videoStreamId = streams[video_index]._id;
        }
#ifdef ABR_USE_DECODER_CLOCK
        clockProvider->setIdToUse(videoStreamId);
#endif
        // get stream type for PMT
        if (streams[video_index]._fullCodecName != NULL) {
            if (strstr(streams[video_index]._fullCodecName, "avc1.") == streams[video_index]._fullCodecName) {
                // H264
                videoCodecPmt = iso13818_1::MPEG_ST_MPEG_4_VIDEO_AVC;
            }
            else if (strstr(streams[video_index]._fullCodecName, "hev1.") == streams[video_index]._fullCodecName) {
                // HEVC
                videoCodecPmt = iso13818_1::MPEG_ST_MPEG_VIDEO_HEVC;
            }
            else if (strstr(streams[video_index]._fullCodecName, "hvc1.") == streams[video_index]._fullCodecName) {
                // HEVC
                videoCodecPmt = iso13818_1::MPEG_ST_MPEG_VIDEO_HEVC;
            }
        }
        else {
            videoCodecPmt = iso13818_1::MPEG_ST_MPEG_4_VIDEO_AVC;
        }
    }
    if (text_index > -1) {
        streams[text_index]._isSelected = USE_STREAM;
        f_subtitleStreamId = streams[text_index]._id;
    }
    for (int i = 0; i < noOfStreams; i++) {
        using namespace abr::porting;
        LOG_MESSAGE("Stream: #"+ lexical_cast<string>(i) + " [" + (streams[i]._isSelected ? "*" : " ") + "] " + stdesc[i]);
    }
}

ABR_PTS_90_KHZ SessionCreator::getLastDisplayedPts(ABR_SESSION s) {

    ABR_PTS_90_KHZ lastDisplayedPts = clockProvider->lastDisplayedPts();
    LOG_MILESTONE("LastPTS = " + abr::porting::lexical_cast<abr::porting::string>(lastDisplayedPts));
    return lastDisplayedPts;
}

void SessionCreator::handleStartOfChunk(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
    if (ptsCounter == ABR_PTS_90_KHZ_UNDEFINED && chunkInfo) {
        ptsCounter = chunkInfo->_firstPTS;
    }

    if (chunkInfo == 0) {
        _eventQueuer.setAbrSession(s);
        // eventQueuer.stopOnEmptyBuffer();
        LOG_MILESTONE("Progress: Pickled.");
    }
    else {
        char programDateTimeString[20];
        if (chunkInfo->_programDateTime != 0) {
            time_t dateTime(chunkInfo->_programDateTime / 1000);
            strftime(programDateTimeString, sizeof(programDateTimeString), "%d-%m-%Y %H:%M:%S", gmtime(&dateTime));
        }
        else {
            sprintf(programDateTimeString, "unknown");
        }

        abr::porting::string periodId(chunkInfo->periodId ? (char*)(chunkInfo->periodId):"");

        LOG_MILESTONE("Progress: " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_msFromStart) + "ms"
            + " Stream Id: " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_info.streamId)
            + " Manifest Offset: " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_segmentStartTime) + "ms"
            + " First PTS: " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_firstPTS)
            + " Reference PTS: " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_info.referencePts)
            + " Token: " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_token)
            + " Program Date Time: " + programDateTimeString
            + " PeriodID: " + periodId);

        // async preprocess supports varying xor values
#ifdef ABR_INTERNAL_DRM_HANDLING
        if (chunkInfo->_info.initialisationVectorLength != 0) {
            if (chunkInfo->_info.streamId == videoStreamId || chunkInfo->_info.streamId == 0) {
                videoLocalisationByte = chunkInfo->_info.initialisationVector[0];
                LOG_MILESTONE("Video Xor = " + abr::porting::lexical_cast<abr::porting::string>(static_cast<int>(videoLocalisationByte)));
            }
            if (chunkInfo->_info.streamId == audioStreamId) {
                audioLocalisationByte = chunkInfo->_info.initialisationVector[0];
            }
        }
#else
        if (chunkInfo->_info.initialisationVectorOverrideLength != 0) {
            if (chunkInfo->_info.streamId == videoStreamId || chunkInfo->_info.streamId == 0) {
                videoLocalisationByte = chunkInfo->_info.initialisationVectorOverride[0];
                LOG_MILESTONE("Video Xor = " + abr::porting::lexical_cast<abr::porting::string>(static_cast<int>(videoLocalisationByte)));
            }
            if (chunkInfo->_info.streamId == audioStreamId) {
                audioLocalisationByte = chunkInfo->_info.initialisationVectorOverride[0];
            }
        }
#endif

#ifdef ABR_INTERNAL_DRM_HANDLING
#else
        if (chunkInfo->_info.drmMetadataEntries != NULL && chunkInfo->_info.drmMetadataEntriesCount > 0) {
            for (int i = 0; i < chunkInfo->_info.drmMetadataEntriesCount; ++i) {
                switch (chunkInfo->_info.drmMetadataTypes[i]) {
                case ABR_DRM_METADATA_CENC_KEYID:
                {
                    std::vector<unsigned char> keyid(chunkInfo->_info.drmMetadataEntries[i], chunkInfo->_info.drmMetadataEntries[i] + chunkInfo->_info.drmMetadataLengths[i]);
                    LOG_MILESTONE("SoC: CTR Decryption using KID: " + abr::porting::formatUUID(&keyid[0], keyid.size()));
                    break;
                }
                case ABR_DRM_METADATA_CENC_PSSH_BOX:
                {
                    LOG_LOW("SoC: PSSH " + abr::porting::lexical_cast<abr::porting::string>(i) + ":" +
                        " data len=" + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_info.drmMetadataLengths[i]) +
                        " base64=" + abr::Base64Encoder::fromArray(chunkInfo->_info.drmMetadataEntries[i], chunkInfo->_info.drmMetadataLengths[i]));
                    break;
                }
                case ABR_DRM_METADATA_CENC_ALGORITHM:
                {
                    std::string cencAlgorithm(chunkInfo->_info.drmMetadataEntries[i], chunkInfo->_info.drmMetadataEntries[i] + chunkInfo->_info.drmMetadataLengths[i]);
                    LOG_LOW("SoC: CENC_ALGORITHM " + cencAlgorithm);
                    break;
                }
                case ABR_DRM_METADATA_HLS_LICENSE:
                {
                    std::string csmLicense(chunkInfo->_info.drmMetadataEntries[i], chunkInfo->_info.drmMetadataEntries[i] + chunkInfo->_info.drmMetadataLengths[i]);
                    LOG_MILESTONE("SoC: Got new license from CSM: " + csmLicense);
                    LOG_ASSERT(csmLicense.find(VGDRM_LicenseStr) == 0, "CSM license must start with this identifier");
                    break;
                }
                case ABR_DRM_METADATA_HLS_KEY:
                {
                    std::string hlsKeyTag(chunkInfo->_info.drmMetadataEntries[i], chunkInfo->_info.drmMetadataEntries[i] + chunkInfo->_info.drmMetadataLengths[i]);
                    LOG_LOW("SoC: KeyTag " + abr::porting::lexical_cast<abr::porting::string>(i) + ": " + hlsKeyTag);
                    break;
                }
                default:
                    LOG_LOW("SoC: Unknown type " + abr::porting::lexical_cast<abr::porting::string>(i) + ": " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_info.drmMetadataTypes[i]));
                    break;
                }
            }
        }
#endif

        // stream id 0 is reserved for main video if not otherwise signalled
        if (chunkInfo->_info.streamId != 0) {
            if ((chunkInfo->_info.streamId > 0) &&
                (chunkInfo->_info.streamId == videoStreamId || chunkInfo->_info.streamId == audioStreamId || chunkInfo->_info.streamId == f_subtitleStreamId)) {
                // expected stream id, as given by refresh streams callback
            }
            else {
                // This is expected if stream selection changes during playback, otherwise is an error
                LOG_ERROR("Unknown stream id " + abr::porting::lexical_cast<abr::porting::string>(chunkInfo->_info.streamId));
            }
        }
#ifdef ABR_USE_DECODER_CLOCK
        static_cast<StreamPcrDrivenPts*>(clockProvider)->handleStartOfChunk(s, chunkInfo);
#endif
    }
}

void SessionCreator::handleStartOfChunkedCapture(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
    if (_dumpFile != 0) {
        ::fclose(_dumpFile);
    }
    char next[MAX_PATH];
    ::sprintf(next, "%s%08X.ts", captureDirectory, (int)lastCount++);
    _dumpFile = ::fopen(next, "wb");
}

void SessionCreator::handleDelayStart(ABR_SESSION s, const ABR_CHUNK_INFO *const chunkInfo) {
#ifdef ABR_USE_STREAM_FLAGS
    m_callbacks._handleData(s, (char*)chunkInfo->_ecms[0], chunkInfo->_ecmCount * 188, ABR_STREAM_INFO_CLEAR_FLAGS);
#else
    m_callbacks._handleData(s, (char*)chunkInfo->_ecms[0], chunkInfo->_ecmCount * 188);
#endif
}

#define DASH_ES

#ifdef ABR_USE_STREAM_FLAGS
void SessionCreator::turnPesIntoTS(ABR_SESSION session, const ABR_PES *const pes, const unsigned int streamFlags) {
#else
void SessionCreator::turnPesIntoTS(ABR_SESSION session, const ABR_PES *const pes) {
#endif
    int audioPesRemap = audioStreamId;
    if (audioPesRemap >= iso13818_1::INVALID_PID) {
        // map unreal pid onto real pid range, slight danger of clashes is ignored here
        audioPesRemap = 0x1500 + (audioStreamId % iso13818_1::INVALID_PID);
    }

    ABR_PES localPes = *pes;
    if (audioStreamId != audioPesRemap && localPes._id == audioStreamId) {
        // make sure ts output recognises audio ABR_PES structure as audio
        localPes._id = static_cast<abr_uint16_t>(audioPesRemap);
    }

    m_sstsBuilder.ss_turnToTS(&localPes, _dumpFile, videoStreamId, audioPesRemap, videoCodecPmt, audioCodecPmt, _udpSocket);
}

#ifdef ABR_USE_STREAM_FLAGS
struct StreamFlagsString {
    unsigned int bit;
    abr::porting::string s;
    StreamFlagsString(unsigned int p_bit, abr::porting::string p_s): bit(p_bit), s(p_s) {}
};
static abr::porting::vector<StreamFlagsString> smap = abr::porting::list_of<StreamFlagsString>
    (StreamFlagsString( ABR_STREAM_INFO_AT_START_OF_CHUNK, "SoC" ))
    (StreamFlagsString( ABR_STREAM_INFO_AT_END_OF_CHUNK, "EoC" ))
    (StreamFlagsString( ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY, "FaD" ))
    (StreamFlagsString( ABR_STREAM_INFO_INTERNAL_DISCONTINUITY, "ID" ))
    (StreamFlagsString( ABR_STREAM_INFO_MORE_DATA_TO_COME, "More" ))
    (StreamFlagsString( ABR_STREAM_INFO_LAST_OF_A_PERIOD, "PeriodEnd" ));

abr::porting::string streamFlagsToString(const unsigned int streamFlags) {
    using namespace abr::porting;
    string repr;
    bool empty=true;
    for (vector<StreamFlagsString>::iterator i=smap.begin(); i!=smap.end(); ++i) {
        if (streamFlags & i->bit) {
            if ((i != smap.begin()) && (!empty)) {
                repr += ", ";
            }
            repr += i->s;
            empty = false;
        }
    }
    return "FLAGS("+repr+")";
}
#endif

#ifdef ABR_USE_STREAM_FLAGS
void SessionCreator::handleAllPes(ABR_SESSION session, const ABR_PES* const pes, const unsigned int streamFlags) {
#else
void SessionCreator::handleAllPes(ABR_SESSION session, const ABR_PES* const pes) {
#endif

    if (pes->_cenc != NULL) {
        CencDecrypt cencDecrypt(session, pes->_cenc, pes->_cencCount, const_cast<ABR_TS_PACKET_PAYLOAD_PORTION*>(pes->_data), pes->_dataCount);
        cencDecrypt.decrypt();
    }

    {
        using namespace abr::porting;
        unsigned int bytes=0;
        for (unsigned int i=0; i<pes->_dataCount; i++) {
            bytes+=pes->_data[i]._dataLength;
        }
        std::ostringstream os;
#ifdef ABR_USE_STREAM_FLAGS
        os << " streamflags = ";
        os << std::hex << "0x" << streamFlags << "/" << streamFlagsToString(streamFlags);
#endif
        os << std::dec << " len=" << bytes << "/" << pes->_dataCount;
        os << std::dec << " cenc=" << pes->_cencCount;
        LOG_WARNING("handleAllPes: PesID = " + lexical_cast<string>(pes->_id) + os.str());
    }

    if (pes->_id != 0) {
        if (audioStreamId == -1) {
            audioStreamId = pes->_id;
        }
        else {
            if (videoStreamId == -1) {
                videoStreamId = pes->_id;
#ifdef ABR_USE_DECODER_CLOCK
                clockProvider->setIdToUse(videoStreamId);
#endif
            }
        }
    }
    if (videoStreamId == -1 && pes->_id == 0 && audioStreamId != 0) {
        videoStreamId = pes->_id;
    }

    if ((pes->_id == videoStreamId) || (pes->_id == audioStreamId) || (pes->_id == f_subtitleStreamId)) {
        if (pes->_dataCount > 0) {

            std::string pts = abr::porting::lexical_cast<std::string>(pes->_pts);
            if (pes->_id == videoStreamId) {
                fwrite("video", 5, 1, _dumpFile);
            }
            else if (pes->_id == audioStreamId) {
                fwrite("audio", 5, 1, _dumpFile);
            }
            else if (pes->_id == f_subtitleStreamId) {
                fwrite("subtitle", 8, 1, _dumpFile);
            }
            else {
                fwrite("unknown", 7, 1, _dumpFile);
            }

            uint32_t pesLength = 0;
            for (uint32_t i = 0; i<pes->_dataCount; ++i) {
                pesLength += pes->_data[i]._dataLength;
            }

            fprintf(_dumpFile, "<PTS:%s, LEN:%d>", pts.c_str(), pesLength);
            fprintf(_dumpFile, "\n");
            fflush(_dumpFile);

            std::ofstream& rawFile = (pes->_id == videoStreamId) ? _dumpFile_video : ((pes->_id == audioStreamId) ? _dumpFile_audio : _dumpFile_subtitle);
            if (rawFile.is_open() && rawFile.good()) {
                for (uint32_t i = 0; i < pes->_dataCount; ++i) {
                    rawFile.write(reinterpret_cast<const char*>(pes->_data[i]._data), pes->_data[i]._dataLength);
                }
                rawFile.flush();
            }
        }

    }

#ifdef ABR_USE_DECODER_CLOCK
    /* This code simply satisfies the clockProvider class so it doesn't grouse
    * to the console about "re-sync" of the PTS clock etc.
    */
    if ((pes->_id == videoStreamId) && (pes->_dataCount > 0)) {
        static_cast<StreamPcrDrivenPts*>(clockProvider)->handlePes(session, pes
#ifdef ABR_USE_STREAM_FLAGS
            , streamFlags
#endif
        );
    }
#endif

#ifndef DASH_ES
#ifdef ABR_USE_STREAM_FLAGS
    turnPesIntoTS(session, pes, streamFlags);
#else
    turnPesIntoTS(session, pes);
#endif
#endif
    // Now call AbrHandleDecoderStart in case GetLastDisplayPts callback is not available
    if (!m_options.getLastDisplayPtsCallbackAvailable && !_decoderHasStarted) {
        ::AbrHandleDecoderStart(session);
        _decoderHasStarted = true;
    }
}

#ifdef ABR_USE_STREAM_FLAGS
void SessionCreator::handlePes(ABR_SESSION session, const ABR_PES* const pes, const unsigned int streamFlags) {
#else
void SessionCreator::handlePes(ABR_SESSION session, const ABR_PES* const pes) {
#endif
    unsigned long now = abr::porting::getMillisecondCounter();

    // Hack to get Tester to support DASH content with synchronous client
    // Remove once async client supports DASH
    // *** HACK ***
    if (audioStreamId == -1) {
        m_sstsBuilder.ss_updateRendering(ABR_RENDER_TYPE_STEP);
    }

    if (videoStreamId == -1 && pes->_id != audioStreamId && pes->_id != f_subtitleStreamId) {
        LOG_WARNING("Missing RefreshStreams call, assuming video for id " + abr::porting::lexical_cast<abr::porting::string>(pes->_id));
        videoStreamId = pes->_id;
    }
    // *** HACK END ***

    // Decrypt
    if (pes->_cenc != NULL) {
        CencDecrypt cencDecrypt(session, pes->_cenc, pes->_cencCount, const_cast<ABR_TS_PACKET_PAYLOAD_PORTION*>(pes->_data), pes->_dataCount);
        cencDecrypt.decrypt();
    }

    // Process PES
    if (pes->_id == videoStreamId || pes->_id == audioStreamId) {
        if (m_options.simulateBulkLocalisation) {
            for (unsigned long i = 0; i < pes->_dataCount; ++i) {
                localiseBuffer(const_cast<unsigned char*>(pes->_data[i]._data), pes->_data[i]._dataLength,
                    (pes->_id == videoStreamId) ? videoLocalisationByte : audioLocalisationByte);
            }
        }
        if (m_callbacks._demux._handleTick) {
            if (_dumpFile || _udpSocket) {
                LOG_LOW("Add PES, PTS=" + abr::porting::lexical_cast<abr::porting::string>(pes->_pts));
#ifdef ABR_USE_STREAM_FLAGS
                turnPesIntoTS(session, pes, streamFlags);
#else
                turnPesIntoTS(session, pes);
#endif
            }
        }
        else {
            LOG_LOW("handlePes method received a alternative stream PES " + abr::porting::lexical_cast<abr::porting::string>(pes->_id));

            FILE *const audioFile = fopen("audio_stream.aac", "ab");
            if (audioFile != NULL) {
                for (unsigned long i = 0; i < pes->_dataCount; ++i) {
                    fwrite(pes->_data[i]._data, 1, pes->_data[i]._dataLength, audioFile);
                }
                fclose(audioFile);
            }
        }
    }
    else if (pes->_id == f_subtitleStreamId) {

        LOG_MILESTONE("handlePes method received a subtitle PES");

        std::stringstream subtitleLogFileName;
        subtitleLogFileName << "subtitle_log" << m_sessionId + 1 << ".txt";
        FILE *const subtitleFile = fopen(subtitleLogFileName.str().c_str(), "a");
        if (subtitleFile != NULL) {
            fprintf(subtitleFile, "Stream id: %i\n", pes->_id);

            fprintf(subtitleFile, "[%lu] ", now - m_timeTesterStarted);
            fprintf(subtitleFile, "%s", "PES data: ");
            fprintf(subtitleFile, "%.*s \n", static_cast<int>(pes->_data->_dataLength), pes->_data->_data);
            fprintf(subtitleFile, "PES data length: %lu\n\n", pes->_data->_dataLength);

            fclose(subtitleFile);
        }
    }
    else {
        LOG_ERROR("handlePes method received unexpected stream (" + abr::porting::lexical_cast<abr::porting::string>(pes->_id) + ")");
    }

    // Now call AbrHandleDecoderStart in case GetLastDisplayPts callback is not available
    if (!m_options.getLastDisplayPtsCallbackAvailable && !_decoderHasStarted) {
        ::AbrHandleDecoderStart(session);
        _decoderHasStarted = true;
    }
}

#ifdef ABR_USE_STREAM_FLAGS
void SessionCreator::handleAudio(ABR_SESSION s, const ABR_PES *const pes, const unsigned int streamFlags) {
#else
void SessionCreator::handleAudio(ABR_SESSION s, const ABR_PES *const pes) {
#endif
    for (unsigned long x = 0; x<pes->_dataCount; ++x) {
        ::fwrite(pes->_data[x]._data, pes->_data[x]._dataLength, 1, _dumpFile);
    }
}

void SessionCreator::handleH264(ABR_SESSION s, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount) {
    static const char sc[] = { 0, 0, 1 };
    //write the raw ES with start-codes and a leading zero for direct playback in VLC
    //(leading zero suppresses warning in reference decoder)
    ::fwrite(sc, 1, 1, _dumpFile);
    for (unsigned long x = 0; x<nalCount; ++x) {
        switch (ABR_GET_NAL_TYPE(nals[x]._nalTypeByte))
        {
        case 9:
        case 6:
            break;
        default:
            //put start code back in place
            ::fwrite(sc, 3, 1, _dumpFile);
            ::fwrite(&nals[x]._nalTypeByte, 1, 1, _dumpFile);
            for (unsigned long y = 0; y<nals[x]._dataCount; ++y) {
                ::fwrite(nals[x]._data[y]._data, nals[x]._data[y]._dataLength, 1, _dumpFile);
            }
        }
    }
}

void SessionCreator::handleDemuxReady(ABR_SESSION s, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
#ifdef ABR_ENABLE_LOGGING
    {
        LOG_LOW("Audio details: " + mp4AudioObjectTypes[audioSpecificConfig->bytes[0] >> 3] + "@" +
            abr::porting::lexical_cast<abr::porting::string>(frequencies[(audioSpecificConfig->bytes[0] & 0x7) << 1 | audioSpecificConfig->bytes[1] >> 7]) +
            "Hz");

        std::stringstream nalsStr("H264 NAL: ");
        for (unsigned long x = 0; x < nalCount; ++x) {
            nalsStr << ABR_GET_NAL_TYPE(nals[x]._nalTypeByte);
            if (x < nalCount - 1) {
                nalsStr << ", ";
            }
        }
        LOG_LOW(nalsStr.str());
    }
#endif // ABR_ENABLE_LOGGING

    if (!_exitMainLoop) {
        if ((abr::porting::getMillisecondCounter() - m_timeTesterStarted) > m_options.waitMsBeforeStreamingReady) {
            ::AbrStart(s);
            if(m_iframeSegmentList.size()) {
                ABR_URI_REQUEST_INFO uriRequestInfo;
                uriRequestInfo._requestType = ABR_URI_RANGE_REQUEST;
                uriRequestInfo.requestInfo._segmentRangeRequest._segmentStart = 0;
                uriRequestInfo.requestInfo._segmentRangeRequest._count = 10;
                AbrGetIFrameDetails(m_session, &uriRequestInfo);
            }
            m_streamingReady = false;

            // If we are in simple pes delivery, then we need to tell the sstsbuilder to expect data.
            if (m_callbacks._demux._handleAllPes != 0) {
                m_sstsBuilder.ss_updateRendering(ABR_RENDER_TYPE_PLAY);
            }
        } else {
            LOG_LOW("Not calling AbrStart");
            m_streamingReady = true;
        }
    }
}

void SessionCreator::populateKeyFromRetrievedKey(ABR_SESSION s) {
    // Check if we can populate the decryption key from any downloaded decryption key.
    const std::vector<unsigned char> &key = DecryptionKeyRetriever::instance().getRetrievedKey();

    if (!key.empty()) {
        decryptKey.resize(key.size());
        std::copy(key.begin(), key.end(), decryptKey.begin());
    }
}

int SessionCreator::preProcessAsync(ABR_SESSION s, const ABR_PREPROCESS_INFO *const preProcessInfo, const unsigned char *const sourceData,
    unsigned char *const intermediateBuffer, unsigned char *const destinationBuffer, const unsigned long dataLength, ABR_PREPROCESS_RESULT *const result) {

    abr::porting::shared_ptr<AsyncOperation> decrypt(new AsyncDecrypt(s, preProcessInfo, destinationBuffer, dataLength));
    *result = ABR_PREPROCESS_RESULT_SUCCESS;
    {
        abr::porting::mutex::scoped_lock l(_decryptMutex);
        // Kick off the job on the async preprocess thread
        _asyncDecryptThread.post(decrypt);
    }

    return PREPROCESSING_SUCCESSFUL;
}

void SessionCreator::handleKeyUriChange(ABR_SESSION s, const char *const uri) {
    LOG_MILESTONE("Received key URI change. New Key URI is '" + uri + "'.");
    latestKeyUrl = uri;
    DecryptionKeyRetriever::instance().retrieveFromKeyTagUrl(s, uri);
}

ABR_LICENSE_ACQUISITION_STATUS SessionCreator::licenseAcquisition(ABR_SESSION s, const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreprocessInfo) {

    abr::porting::shared_ptr<AsyncOperation> license(new AsyncLicense(s, preProcessInfo, numberOfPreprocessInfo));
    {
        abr::porting::mutex::scoped_lock l(_decryptMutex);
        // Kick off the job on the async preprocess thread
        _asyncDecryptThread.post(license);
    }
    // block preprocessing until the license info can be logged
    return ABR_LICENSE_ACQUISITION_WAIT;
}

void SessionCreator::handleDeliveryModeChangeCompleteNotification(ABR_SESSION s, const ABR_DELIVERY_MODE oldDeliveryMode, const ABR_DELIVERY_MODE newDeliveryMode) {
    LOG_MESSAGE("Delivery mode changed from " +
        deliveryModeString(oldDeliveryMode) +
        " to " +
        deliveryModeString(newDeliveryMode));

    if (newDeliveryMode != ABR_DELIVERY_MODE_DELIVERING) {
        _decoderHasStarted = false;
    }
}

void SessionCreator::handleFlushCompleteNotification(ABR_SESSION s) {
    LOG_MESSAGE("Received Callback handleFlushCompleteNotification");
    {
        abr::porting::mutex::scoped_lock l(_mutex);
        _stopCompleteNotification = true;
        _condition.notify_all();
    }
}

ABR_HANDLE_PROXIMITY_CHANGE_RETURNS SessionCreator::handleProximityChange(ABR_SESSION session, const int oldProximity, const int newProximity) {
    // Refuse if we were local but now are not
    if ((oldProximity == 0) && (newProximity == 1)) {
        return ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK;
    }
    return ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK;
}

void SessionCreator::flushChunkTokens(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY* tokens, const int tokenCount) {
    if (tokenCount == 0 || tokens == NULL) {
        LOG_MILESTONE("Flushing everything");
    }
    else {
        LOG_MILESTONE("Flushing tokens");
        for (int i = 0; i < tokenCount; ++i) {
            LOG_MESSAGE("Flushing token: " + abr::porting::lexical_cast<abr::porting::string>(tokens[i].value));
            tokens[i].flushResult = ABR_CHUNK_TOKEN_ENTRY::Flushed;
        }
    }
}

void SessionCreator::renderData(ABR_SESSION s, const ABR_RENDER_TYPE renderType) {
    LOG_MESSAGE("renderData callback in Tester is called");
}

void SessionCreator::seekComplete(ABR_SESSION s, const ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping, const int lastSeekPosition) {
    LOG_MESSAGE("seekComplete callback in Tester is called");
    abr::porting::mutex::scoped_lock l(_mutex);
    _seekComplete = true;
    _condition.notify_all();
}

void SessionCreator::handlePeriodTransition(ABR_SESSION session, ABR_PERIOD_TRANSITION_INFO *periodTransitionInfo) {
    using namespace abr;
    if (!periodTransitionInfo) {
        LOG_MESSAGE("handlePeriodTransition: Bad `periodTransitionInfo` ");
        return;
    }
    porting::string p1 = ptrAndLength_To_String(periodTransitionInfo->_previousNonSkippedPeriodId);
    porting::string p2 = ptrAndLength_To_String(periodTransitionInfo->_periodId);

    for (porting::vector<porting::string>::const_iterator i = m_options.dashPeriodSkipList.begin();
         i != m_options.dashPeriodSkipList.end(); ++i) {
        if (*i == p2) {
            periodTransitionInfo->_periodHandling = ABR_PERIOD_TRANSITION_SKIP;
            LOG_MESSAGE("handlePeriodTransition: " + to_string(periodTransitionInfo->_streamType) + " Period transition from (" + p1 + ") to (" + p2 + "). SKIPPING");
            return;
        }
    }

    LOG_MESSAGE("handlePeriodTransition: " + to_string(periodTransitionInfo->_streamType) + " Period transition from (" + p1 + ") to (" + p2 + "). CONTINUING");
}

void SessionCreator::handleSegmentUriDetails(ABR_SESSION session, const ABR_URI_LIST* uriList) {
    if(uriList) {
        for(unsigned long i = 0; i < uriList->_uriListCount; i++) {
            LOG_MESSAGE("Seg[" + abr::porting::lexical_cast<abr::porting::string>((uriList->_uriList[i]._segmentId)) + "]: " +
                        ptrLenToStr(reinterpret_cast<unsigned char*>(const_cast<char*>(uriList->_uriList[i]._uri)),
                        uriList->_uriList[i]._uriLength, uriList->_uriList[i]._uriLength));
        }
    }
}
