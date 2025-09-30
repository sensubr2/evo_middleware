/*****************************************************************************
*  Copyright (c) 2012  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Webkit Browser Media
*  File Name           :  EvoMediaPlayer.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#include <stdio.h>
#include <limits>

#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiplay.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apievent.h"
#include "apiprov.h"
#include "apidld.h"
#include "locator.h"
#include "apicontext.h"
#include "api_ffs.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appmgr.h"

#include "appbase.h"
#include "dvbsim.h"
#include "player.h"
#include "storage.h"
#include "system.h"
#include "context.h"
#include "streamstate.h"
#include "stream.h"
#ifdef __cplusplus
}
#endif

#include "wkmutex.h"
#include "wkcommon.h"
#include "wkevent.h"
#include "wkdebug.h"
#include "wkglue.h"
#include "browserconfig.h"
#include "EvoMediaPlayer.h"

#define WK_DBG(x) WK_MEDIA_DBG(x)

#define STREAM_URL_PREFIX               ("dvb://")
#define DVB_URL_SCHEME                  ("dvb")
#define HTTP_URL_SCHEME                 ("http")
#define LOCALHOST                       ("localhost")
#define PATH_FOR_SERVICE                ("/content")
#define URL_PARAM_NAME                  ("uri")
#define CURRENT_SERVICE                 ("current")

#define NUMERATOR_DIVISOR_FACTOR        (10)
#define EVO_MEDIAPLAYER_MAX_URL_LENGTH  MEDIAPLAYER_MAX_URL_LENGTH
#define PLAY_SPEED                      (1)
#define PAUSE_SPEED                     (0)
#define SPEED_CONVERSION_MULTIPLIER     (1000)
#define POSITION_CONVERSION_MULTIPLIER  (1000)
#define VOLUME_CONVERSION_MULTIPLIER    (100.0)
#define TIME_CONVERSION_DIVISOR         (1000.0f)

static const char* networkStateString(EvoMediaPlayer::NetworkState state);
static const char* readyStateString(EvoMediaPlayer::ReadyState state);
static void playerStateInfo(int plState, int plError);

/******************************EvoMediaPlayer**********************************/
EvoMediaPlayer::EvoMediaPlayer()
    : m_isFullScreen(false)
    , m_isSeeking(false)
    , m_isPaused(true)
    , m_isMain(true)
    , m_isRepaintTriggered(false)
    , m_isDvbUrl(false)
    , m_rect(QRect(0, 0, 0, 0))
    , m_naturalSize(0, 0)
    , m_playerState(State::InActive)
    , m_playerError(Error::None)
    , m_contextId(INVALID_CONTEXT_ID)
    , m_sessionId(INVALID_SESSION_ID)
    , m_networkState(NetworkState_Empty)
    , m_readyState(ReadyState_HaveNothing)
    , m_url(QLatin1String(""))
    , m_positionOffset(Position::Begining)
    , m_position(0)
    , m_speed(0)
    , m_duration(0.0)
    , m_bytesLoaded(0)
{
    WK_ENTRY_DBG();
    WK_DBG(("Creating EvoMediaPlayer() [%p]", this));
    // Get screen size for scalar computations
    m_scrSize = QApplication::desktop()->screenGeometry().size();

    // Only to avoid warning, later will be moved under debug switch
    networkStateString(EvoMediaPlayer::NetworkState_Empty);
    readyStateString(EvoMediaPlayer::ReadyState_HaveNothing);

    WK_EXIT_DBG();
}

EvoMediaPlayer::~EvoMediaPlayer()
{
    WK_ENTRY_DBG();
    WK_DBG(("Destroying: EvoMediaPlayer() [%p] url[%s]", this, m_url.toLocal8Bit().data()));
    if (m_playerState != State::InActive) {
        stopSession();
        m_playerState = State::InActive;
#ifndef FEATURE_PCM_PLAYER_SUPPORT
        EvoMediaGlue::setPlayerDetails(m_contextId, INVALID_PLAYER_INSTANCE, INVALID_SESSION_ID);
#endif
    }
    WK_EXIT_DBG();
}

void EvoMediaPlayer::setVisible(bool visible)
{
   WK_ENTRY_DBG();
   WK_DBG(("visible [%s]", visible?"true":"false"));
   //TDOD: implement ?
   WK_EXIT_DBG();
}

void EvoMediaPlayer::load(const QString& url)
{
    WK_ENTRY_DBG();

    m_url = url;
    m_naturalSize = QSize(0, 0);

    WK_DBG(("EvoMediaPlayer::load: url [%s]", m_url.toLocal8Bit().data()));

    if ((m_url.contains(QLatin1String("?bindToMain=false"), Qt::CaseSensitive)) ||
        (m_url.contains(QLatin1String("&bindToMain=false"), Qt::CaseSensitive))) {
        m_isMain = false;
        WK_DBG(("EvoMediaPlayer::load: Bind to Main is FALSE"));
    } else {
        WK_DBG(("EvoMediaPlayer::load: Bind to Main is TRUE"));
    }

    WK_DBG (("isMain [%d], size [%d], url = %s", m_isMain, m_url.size(), m_url.toLocal8Bit().data()));

    startSession();

    if (m_playerState == State::Error) {
        //TODO: Emit incase of Error, Proper handleing
        emit networkStateChanged();
    }

    //TODO: incase of DVB tune failrure, playStateChange() was emitted
    WK_EXIT_DBG();
}

void EvoMediaPlayer::cancelLoad()
{
    WK_ENTRY_DBG();
    //TODO: implement ?
    WK_EXIT_DBG();
}

void EvoMediaPlayer::prepareToPlay()
{
    WK_ENTRY_DBG();

    if (!m_url.isNull()) {
        WK_DBG(("url[%s]", m_url.toLocal8Bit().data()));
    } else {
        WK_ERROR_DBG(("m_url is null"));
    }
    WK_EXIT_DBG();
}

void EvoMediaPlayer::play()
{
    WK_ENTRY_DBG();
    WK_DBG(("EvoMediaPlayer::play"));

    if (m_playerState == State::InActive) {
        startSession();
    } else {
        if (m_playerState == State::Paused) {
            resumeSession();
        }
    }
    // Confirm
    if (m_playerState == State::Error) {
        //TODO: Emit incase of Error, Proper handleing
        emit networkStateChanged();
    }

    WK_EXIT_DBG();
}

void EvoMediaPlayer::pause()
{
    WK_ENTRY_DBG();
    if (m_playerState == State::InActive) {
        // NO active session in progress, nothing to do
        m_isPaused = true;
    } else {
        // Normal Play Sequence
        if (m_playerState == State::Playing) {
            pauseSession();
        }
    }

    if (m_playerState == State::Error) {
        //TODO: Emit incase of Error, Proper handleing
        emit networkStateChanged();
    }

    WK_EXIT_DBG();
}

void EvoMediaPlayer::stop()
{
    WK_ENTRY_DBG();

    WK_DBG ((""));
    //TODO: implement ?
    WK_EXIT_DBG();
}

void EvoMediaPlayer::startSession()
{
    WK_ENTRY_DBG();

    STATUS status = ERROR;
    MEDIAPLAYER_START_PARAM startParam;
    MEDIAPLAYER_PLAY_REQUEST requestState;

    m_isDvbUrl = false;
    m_contextId = EvoMediaGlue::getContextId(m_isMain);
    if (m_contextId != INVALID_CONTEXT_ID) {
        WK_DBG(("startSession: url size is  [%d] URL[%s]", m_url.size(), m_url.toLocal8Bit().data()));
        QString sanitizedUrl = sanitizeUrl();
        if (!sanitizedUrl.isEmpty()) {
            strcpy((char*) startParam.content_id, (const char *) sanitizedUrl.toLocal8Bit().data());
            WK_DBG(("startSession: now startParam.content_id is [%s]\n", startParam.content_id));
            startParam.context_id = m_contextId;

            //TODO: ENGAPIMEDIAPLAYERStartPlay() IPC api expecting param_type. Otherwise
            //api throwing error. Util fixing engine, we are putting below fix.
            //Once they did the fix. We can remove the below code.
            if (sanitizedUrl.contains(QLatin1String(STREAM_URL_PREFIX), Qt::CaseSensitive)) {
                startParam.param_type = MEDIAPLAYER_CONFIG_PARAM_TYPE_TUNE;
                m_isDvbUrl = true;
            } else {
                startParam.param_type = MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY;
            }

            WK_DBG(("startSession: startParam.param_type - [%d]", startParam.param_type));

            //TODO: Remove, default case to be taken care by engine
            startParam.start_param.play_control_param.origin = XPOSITION_OFFSET_START;
            startParam.start_param.play_control_param.speed = 1000;
            startParam.start_param.play_control_param.position = 0;
            // TODO: rest of the params in startParam are optional
            status = ENGAPIMEDIAPLAYERStartPlay(&startParam, &m_sessionId, &requestState);
            WK_DBG(("startSession: ENGAPIMEDIAPLAYERStartPlay status - [%d]", status));
            if (status == OK) {
                WK_DBG(("startSession: session id [%d], context id [%d], state [%d]\n", m_sessionId, m_contextId, requestState));
                // TODO: Need to handle requestState ?
                EvoMediaGlue::setPlayerDetails(m_contextId, this, m_sessionId);
                m_isPaused = false;
                m_playerState = State::Connecting;
            } else {
                m_playerState = State::Error;
                WK_ERROR_DBG(("startSession: ENGAPIMEDIAPLAYERStartPlay failed - [%d]", status));
            }
        } else {
            WK_ERROR_DBG(("startSession: Unable to Sanitize URL"));
            m_playerState = State::Error;
        }
    } else {
        // TODO: propagate error
        m_playerState = State::Error;
        WK_ERROR_DBG(("startSession: Unable to allocate context"));
    }
    WK_EXIT_DBG();
}

QString EvoMediaPlayer::sanitizeUrl()
{
    QUrl sanitizedUrl;

    // Check if the URL is within the size limits accepted.
    if ((m_url.size() + 1) > EVO_MEDIAPLAYER_MAX_URL_LENGTH) {
        WK_ERROR_DBG(("sanitizeUrl: URL Size is [%d] -> more than expected [%d]",
            m_url.size() + 1, EVO_MEDIAPLAYER_MAX_URL_LENGTH));
    } else {
        sanitizedUrl = QUrl(m_url);

#ifndef ENABLE_QT5
        QList<QPair <QString, QString> > queryList = sanitizedUrl.queryItems();
#else
        QUrlQuery  urlQuery(sanitizedUrl);
        QList<QPair <QString, QString> > queryList = urlQuery.queryItems();
#endif /* !ENABLE_QT5 */

        WK_DBG(("sanitizeUrl: scheme[%s] hasquery[%d] hasfragment[%d] host[%s] path[%s] QuerySize[%d]",
            sanitizedUrl.scheme().toLocal8Bit().data(),
            sanitizedUrl.hasQuery(),
            sanitizedUrl.hasFragment(),
            sanitizedUrl.host().toLocal8Bit().data(),
            sanitizedUrl.path().toLocal8Bit().data(),
            queryList.size()));

        //This needs to be done only for DVB URL
        if ((sanitizedUrl.scheme() == QLatin1String(DVB_URL_SCHEME)) &&
            (sanitizedUrl.hasQuery() || sanitizedUrl.hasFragment())) {
            // It is a DVB URL, remove anything after the dvb triplet,
            // if url is dvb://XX.XX.XX?param=true&param1=false
            // then new URL should be dvb://XX.XX.XX
            sanitizedUrl = QLatin1String(STREAM_URL_PREFIX) + sanitizedUrl.host();
        } else if ((sanitizedUrl.scheme() == QLatin1String(HTTP_URL_SCHEME)) &&
                   (sanitizedUrl.host() == QLatin1String(LOCALHOST)) &&
                   (sanitizedUrl.path() == QLatin1String(PATH_FOR_SERVICE)) &&
                   sanitizedUrl.hasQuery() &&
                   queryList.size()) {
            const QPair<QString, QString>& firstQuery = queryList.at(0);
            //URL Sanitization required for the below formats
            //1. Binding Video tag to current content:
            //2. Linear TV Service Selection
            //http://localhost/content?uri=current
            //http://localhost/content?uri=dvb://<original_network_id>.<transport_stream_id>.<service_id>
            WK_DBG(("sanitizeUrl: key[%s] value[%s] index[%d]",
                    firstQuery.first.toLocal8Bit().data(),
                    firstQuery.second.toLocal8Bit().data(),
                    firstQuery.second.indexOf(QLatin1String(STREAM_URL_PREFIX))));

            if ((firstQuery.first == QLatin1String(URL_PARAM_NAME)) &&
                (firstQuery.second == QLatin1String(CURRENT_SERVICE))) {
                QString dvbUrl = getCurrentDvbUrl();
                if (!dvbUrl.isEmpty()) {
                    sanitizedUrl = dvbUrl;
                }
            } else if ((firstQuery.first == QLatin1String(URL_PARAM_NAME)) &&
                       (0 == firstQuery.second.indexOf(QLatin1String(STREAM_URL_PREFIX)))) {
                sanitizedUrl = firstQuery.second;
            }
        } else {
            WK_DBG(("sanitizeUrl: No Sanitization Required"));
        }
    }
    WK_DBG(("sanitizeUrl: sanitized url is [%s]", sanitizedUrl.toString(QUrl::None).toLocal8Bit().data()));
    return sanitizedUrl.toString(QUrl::None);
}

QString EvoMediaPlayer::getCurrentDvbUrl()
{
    QUrl dvbUrl;
    XCONNECTION decoderXconn = XCONNECTION_INVALID;
    STREAM_TYPE streamType   = STREAM_TYPE_NONE;
    CONTEXT_ID contextId     = CONTEXT_ID_INVALID;
    LOCATOR locator = {0};
    STATUS  contextStatus    = ERROR;
    XSTATUS streamTypeStatus = ERROR,
            locatorStatus    = ERROR;

    WK_ENTRY_DBG();

    contextStatus = ENGAPIContextGetPrimaryContextID(&contextId);
    if (OK == contextStatus) {
        streamTypeStatus = ENGAPIStreamStateGetCurrentDecoderInfoEx(contextId,
                                                                    &decoderXconn,
                                                                    &streamType);
        if (XSTATUS_OK != streamTypeStatus) {
            WK_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfoEx Failed Status[%d]",
                          streamTypeStatus));
        } else {
            WK_DBG(("Stream Type[%d]", streamType));
        }
    } else {
        WK_ERROR_DBG(("ENGAPIContextGetPrimaryContextID Failed Status[%d]",
                      contextStatus));
    }

    locatorStatus = ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
    if (XSTATUS_OK != locatorStatus) {
        WK_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderLocator Failed Status[%d]",
                      locatorStatus));
    }

    if ((OK == contextStatus) &&
        (XSTATUS_OK == streamTypeStatus) &&
        (STREAM_TYPE_LIVE == streamType) &&
        (XSTATUS_OK == locatorStatus)) {
        dvbUrl = QString(QLatin1String("dvb://%1.%2.%3"))
                       .arg(locator.loc.srv_ref.original_network_id, 0, 16)
                       .arg(locator.loc.srv_ref.transport_stream_id, 0, 16)
                       .arg(locator.loc.srv_ref.service_id, 0, 16);
    }

    WK_DBG(("getCurrentDvbUrl is [%s]", dvbUrl.toString(QUrl::None).toLocal8Bit().data()));

    WK_EXIT_DBG();

    return dvbUrl.toString(QUrl::None);
}

void EvoMediaPlayer::stopSession()
{
    WK_ENTRY_DBG();

    STATUS status = ERROR;

    WK_ENTRY_DBG();
    WK_DBG(("stopSession: EvoMediaPlayer() [%p] session id [%d] m_playerState [%d]",
        this, m_sessionId,m_playerState));
    if (m_playerState != State::InActive) {
        if (!m_isDvbUrl) {
            // Break the connection if the player is ACTIVE for playback not for Live tuning.
            status = ENGAPIMEDIAPLAYERStopPlay(m_sessionId);
            WK_DBG(("stopSession: ENGAPIMEDIAPLAYERStopPlay Status [%d]", status));
        }
        else {
            status = OK;
        }
        if (status == OK) {
            m_playerState = State::InActive;
        } else {
            m_playerState = State::Error;
            WK_ERROR_DBG(("stopSession: ENGAPIMEDIAPLAYERStopPlay Failed [%d]", status));
        }
#ifdef FEATURE_PCM_PLAYER_SUPPORT
       EvoMediaGlue::clearPlayerDetails(m_contextId, m_sessionId);
#else
       EvoMediaGlue::setPlayerDetails(m_contextId, INVALID_PLAYER_INSTANCE, INVALID_SESSION_ID);
#endif
    }
    WK_EXIT_DBG();
}

void EvoMediaPlayer::pauseSession()
{
    WK_ENTRY_DBG();

    STATUS status = ERROR;
    MEDIAPLAYER_REQUEST_STATUS req_status = MEDIAPLAYER_REQUEST_STATUS_ERROR;

    WK_DBG(("pauseSession: EvoMediaPlayer() [%p] session id [%d]", this, m_sessionId));
    status  = ENGAPIMEDIAPLAYERSetSpeed(m_sessionId, (PAUSE_SPEED * SPEED_CONVERSION_MULTIPLIER), &req_status);
    if (status == OK) {
        // TODO: Update internal state, update state in events
        // Update the m_paused flag here, playerState will be updated based on event.
        WK_DBG(("pauseSession: ENGAPIMEDIAPLAYERSetSpeed Success"));
        m_isPaused = true;
    } else {
        WK_ERROR_DBG(("pauseSession: ENGAPIMEDIAPLAYERSetSpeed Failed [%d]", status));
        m_playerState = State::Error;
    }
    WK_EXIT_DBG();
}

void EvoMediaPlayer::resumeSession()
{
    WK_ENTRY_DBG();

    STATUS status = ERROR;
    MEDIAPLAYER_REQUEST_STATUS req_status = MEDIAPLAYER_REQUEST_STATUS_ERROR;
    // Normal Play Sequence
    status  = ENGAPIMEDIAPLAYERSetSpeed(m_sessionId, (PLAY_SPEED * SPEED_CONVERSION_MULTIPLIER), &req_status);
    if (status == OK) {
        // TODO: Update internal states
        WK_DBG(("resumeSession: ENGAPIMEDIAPLAYERSetSpeed Success [%d]", status));
        m_playerState = State::Playing;
        m_isPaused = false;
    } else {
        WK_ERROR_DBG(("resumeSession: ENGAPIMEDIAPLAYERSetSpeed Failed [%d]", status));
        m_playerState = State::Error;
    }
    WK_EXIT_DBG();
}

void EvoMediaPlayer::seek(float position)
{
    WK_ENTRY_DBG();

    STATUS status = ERROR;
    MEDIAPLAYER_OFFSET origin = (MEDIAPLAYER_OFFSET) 0;

    WK_ENTRY_DBG();
    WK_DBG (("seek position = %f", position));

    if (m_playerState == State::InActive) {
        // So nothing to do here
    } else {
        // Normal Seek
        //TODO How to get the origin ?
        if((m_playerState == State::Playing)||(m_playerState == State::Paused)) {
            status  = ENGAPIMEDIAPLAYERSetPosition(m_sessionId, origin, position * POSITION_CONVERSION_MULTIPLIER);
            if (status == OK) {
                m_isSeeking = true;
            } else {
                m_playerState = State::Error;
            }
        }
    }
    //TODO: Update internal states
    WK_EXIT_DBG();
}

void EvoMediaPlayer::setRate(float rate)
{
    STATUS status = ERROR;
    MEDIAPLAYER_REQUEST_STATUS req_status = MEDIAPLAYER_REQUEST_STATUS_ERROR;

    WK_ENTRY_DBG();
    WK_DBG (("rate = %f",rate));

    if (m_playerState == State::InActive) {
        // So nothing to do here
    } else {
        //TODO ENG does not take float ?
        if(m_playerState == State::Playing) {
            status  = ENGAPIMEDIAPLAYERSetSpeed(m_sessionId, (LONG) (rate * SPEED_CONVERSION_MULTIPLIER), &req_status);
            if (status == OK) {
            } else {
                m_playerState = State::Error;
            }
        }
    }
    WK_EXIT_DBG();
}

void EvoMediaPlayer::setPreservesPitch(bool preserve)
{
    WK_ENTRY_DBG();

    WK_DBG((""));
    // WebKit has webkitPreservesPitch for enabling between pitch-preservation
    // audio resampling when playbackrate != 1.
    // TODO: Check with MW
    WK_EXIT_DBG();
}

//TODO: Implement Context based setting in case of PIP
void EvoMediaPlayer::setVolume(float volume)
{
    WK_ENTRY_DBG();

    WK_DBG (("volume = %f",volume));
    STATUS status = ERROR;
    // TODO: Volume handling for projects where the Volume keys needs to be
    // propogaed to Application
    // Whenever SetVolume() is initiated, the new volume level will be applied
    // on the current audio volume leve and not based on the audoio decoder .
    // capability. Earlier whenever SetVolume was called, middleware use to apply
    // this volume based on the max audio decoder capability but now it will be
    // applied on the last volume set in middleare.
    if(BrowserConfig::shared().isVolumeControlAllowedByApps()) {
        status = ENGAPIStorageSetAudVolBasedOnCurrentVol(static_cast<USHORT>(
                            volume * VOLUME_CONVERSION_MULTIPLIER), (BOOLEAN)FALSE);
        if (status == ERROR)
            WK_ERROR_DBG(("ENGAPIStorageSetAudVolBasedOnCurrentVol error - status =[%d]",
                                                                            status));
    }

    WK_EXIT_DBG();
}

//TODO: Implement Context based setting in case of PIP
void EvoMediaPlayer::setMuted(bool muted)
{
    WK_ENTRY_DBG();

    WK_DBG (("muted[%d]", muted));
    STATUS status = ERROR;

    status =  ENGAPISystemSetMuteState((BOOLEAN)muted, (BOOLEAN)FALSE);
    if (status == ERROR)
        WK_DBG(("ENGAPISystemSetMuteState error - status =[%d]", status));

    WK_EXIT_DBG();
}

//TODO: Implement Context based setting in case of PIP
void EvoMediaPlayer::setClosedCaptionsVisible(bool visible)
{
    WK_ENTRY_DBG();

    WK_DBG(("close caption visible[%d]", visible));
    // TODO
    WK_EXIT_DBG();
}

void EvoMediaPlayer::setSize(const QSize &size)
{
    WK_ENTRY_DBG();

    //WK_DBG(("wxh[%dx%d]", size.width(), size.height()));
    WK_EXIT_DBG();
}

void EvoMediaPlayer::setGraphicsConfiguration(const QRect &in, const QRect &out)
{
    WK_ENTRY_DBG();

    // TODO : set input window also ?
    setOutputVideoWindow(out);
    WK_EXIT_DBG();
}

void EvoMediaPlayer::prepareForRendering()
{
    WK_ENTRY_DBG();

    WK_DBG((""));
    // TODO
    WK_EXIT_DBG();
}

void EvoMediaPlayer::setPrivateBrowsingMode(bool privatebrowsing)
{
    WK_ENTRY_DBG();

    WK_DBG((""));
    // TODO
    WK_EXIT_DBG();
}

void EvoMediaPlayer::enterFullScreenVideo()
{
    WindowRect outputVideoWindow = {0, 0, 0, 0};
    WK_ENTRY_DBG();

    ENGAPISystemEnableIOVideoWindows((BOOLEAN)FALSE, (BOOLEAN)FALSE);
    /*it is madatory to update the output video window with Graphics after updating ENGAPISystemEnableIOVideoWindows(),
        reset the output video window in Graphics if the "haveOutputWindow" is FALSE*/
    WKGLUE_UpdateGfxLayerForOutputVideoWindow(&outputVideoWindow);
    m_isFullScreen = true;
    WK_EXIT_DBG();
}

void EvoMediaPlayer::exitFullScreenVideo()
{
    WK_ENTRY_DBG();

    if(ENGAPISystemEnableIOVideoWindows((BOOLEAN)FALSE, (BOOLEAN)TRUE) == OK) {
        /*it is madatory to update the output video window with Graphics after updating ENGAPISystemEnableIOVideoWindows(),
        reset the output video window in Graphics if the "haveOutputWindow" is FALSE*/
        WindowRect outputVideoWindow = {0, 0, 0, 0};
        if(ENGAPISystemGetOutputVideoWindow((WindowArea*)&outputVideoWindow) == OK) {
            WKGLUE_UpdateGfxLayerForOutputVideoWindow(&outputVideoWindow);
        }
    }
    m_isFullScreen = false;
    WK_EXIT_DBG();
}

void EvoMediaPlayer::setOutputVideoWindow(const QRect &rect)
{
    WK_ENTRY_DBG();

    // Reverse scalar calculations in MediaPlayerPrivateQtOpenMHA::paint
    float x = (rect.x()*m_scrSize.width())/32768.0f;
    float y = (rect.y()*m_scrSize.height())/32768.0f;
    float width = (rect.width()*m_scrSize.width())/32768.0f;
    float height = (rect.height()*m_scrSize.height())/32768.0f;
    if(x<0)
    {
        x=0;
    }
    if(y<0)
    {
        y=0;
    }
    QRect newRect(x, y, width, height);

    WK_DBG(("Output Window: newRect[%d:%d:%d:%d]", newRect.x(), newRect.y(), newRect.width(), newRect.height()));
    if (m_rect != newRect) {
        STATUS engStatus;

        m_rect = newRect;
        engStatus = ENGAPISystemSetOutputVideoWindow(newRect.x(), newRect.y(), newRect.width(), newRect.height());
        WK_DBG(("ENGAPISystemSetOutputVideoWindow: engStatus[%d]", engStatus));
        if(engStatus == OK) {
            if(ENGAPISystemEnableIOVideoWindows((BOOLEAN)FALSE, (BOOLEAN)TRUE) == OK) {
                /*it is madatory to update the output video window with Graphics after updating ENGAPISystemEnableIOVideoWindows(),
                 if the "haveOutputWindow" is FALSE, then reset the output video window in Graphics,
                 if the "haveOutputWindow" is TURE, then get the output video window and set it in Graphics,
                */
                WindowRect outputVideoWindow = {0, 0, 0, 0};
                if(ENGAPISystemGetOutputVideoWindow((WindowArea*)&outputVideoWindow) == OK) {
                    WKGLUE_UpdateGfxLayerForOutputVideoWindow(&outputVideoWindow);
                }
            }
        } else {
            WK_DBG(("ENGAPISystemSetOutputVideoWindow: failed!!! engStatus[%d]", engStatus));
        }
    }
    WK_EXIT_DBG();

}

bool EvoMediaPlayer::supportsFullscreen()
{
    WK_ENTRY_DBG();

    WK_DBG((""));
    WK_EXIT_DBG();

    return true;
}

bool EvoMediaPlayer::supportsSave()
{
    WK_ENTRY_DBG();

    WK_DBG((""));
    WK_EXIT_DBG();

    return false;
}

bool EvoMediaPlayer::hasVideo() const
{
    WK_ENTRY_DBG();

    WK_DBG((""));
    // TODO
    WK_EXIT_DBG();

    return true;
}

bool EvoMediaPlayer::hasAudio() const
{
    WK_ENTRY_DBG();

    WK_DBG((""));
    // TODO
    WK_EXIT_DBG();

    return true;
}

float EvoMediaPlayer::duration() const
{
    WK_ENTRY_DBG();
    float durationValue = std::numeric_limits<float>::quiet_NaN();
    const_cast<EvoMediaPlayer *>(this)->updateDuration();
    if (m_duration != 0.0) {
        // if duration is 0.0 then pass NaN
        durationValue = m_duration;
    }
    WK_EXIT_DBG();
    WK_DBG(("EvoMediaPlayer::duration: duration [%f] ", durationValue));
    return durationValue;
}

float EvoMediaPlayer::updateDuration()
{
    WK_ENTRY_DBG();

    STATUS status = ERROR;
    ULONG time = 0;
    float dur = 0.0;

    if (m_playerState == State::InActive) {
        // No Session Exiting, Nothing to be done
    } else {
        status  = ENGAPIMEDIAPLAYERGetContentDuration(m_sessionId, (ULONG*) &time);
        //If content duration is 0.0, then consider that duration is not available
        if (status == OK && time != 0) {
           dur = time / TIME_CONVERSION_DIVISOR;
            WK_DBG(("updateDuration: ENGAPIMEDIAPLAYERGetContentDuration success - dur [%f]\n", dur));
        } else {
            WK_DBG(("updateDuration: ENGAPIMEDIAPLAYERGetContentDuration failed - dur [%f]\n", dur));
        }
    }

    WK_DBG(("updateDuration: dur [%f], m_duration [%f]\n", dur, m_duration));

    if (dur != m_duration) {
        m_duration = dur;
        emit durationChanged();
        WK_DBG(("m_duration[%f] emitting durationChanged()", m_duration));
    }

    WK_DBG(("updateDuration: m_duration is [%f]\n", m_duration));
    WK_EXIT_DBG();
    return m_duration;
}

float EvoMediaPlayer::currentTime() const
{
    WK_ENTRY_DBG();

    float position = 0.0f;
    STATUS status = ERROR;
    LONG time = 0;

    WK_DBG(("currentTime - m_playerState [%d] pos-offset[%d] ", m_playerState, m_positionOffset));

    if (m_playerState == State::InActive) {
        // Nothing to do here
    } else if (m_positionOffset == Position::End) {
        // To indentify end of playback WebKit will check currentTime >= duration
        // Last time updated by MW is few milliseconds lesser thatn duration
        // So identify the end of the playback in our layer itself and return
        // duration as current time
        // TODO: Check if this can be fixed in MW
        position = duration();
        WK_DBG(("Playback Ended - position as duration [%f]", position));
    } else {
        status  = ENGAPIMEDIAPLAYERGetPosition(m_sessionId, &time);
        if (status == OK) {
            position = time / TIME_CONVERSION_DIVISOR;
        } else {
            //TODO ?
            WK_ERROR_DBG(("ENGAPIMEDIAPLAYERGetPosition: status[%d]", status));
        }
    }

    WK_DBG(("EvoMediaPlayer::currentTime: m_duration [%f] and position [%f]", m_duration, position));

    if (m_duration && (position > m_duration + 1)) {
        // TODO: hack for XTV problem of returning junk values during the start
        // If we return junk values, then WebKit will pause the playback assuming
        // that play has ended
        position = 0.0f;
    }

    WK_DBG(("EvoMediaPlayer::currentTime: position [%f] ", position));
    WK_EXIT_DBG();

    return position;
}

bool EvoMediaPlayer::seeking() const
{
    WK_ENTRY_DBG();

    WK_DBG(("m_isSeeking [%s]", m_isSeeking?"true":"false"));
    WK_EXIT_DBG();

    return m_isSeeking;
}

float EvoMediaPlayer::startTime()
{
    WK_ENTRY_DBG();

    // TODO: Not clear
    WK_EXIT_DBG();

    return 0.0f;
}

bool EvoMediaPlayer::paused() const
{
    WK_ENTRY_DBG();
    WK_DBG(("instance[%p] isPaused[%s]", this, m_isPaused?"true":"false"));
    WK_EXIT_DBG();
    return m_isPaused;
}

bool EvoMediaPlayer::supportsMuting()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();

    return true;
}

bool EvoMediaPlayer::hasClosedCaptions()
{
    WK_ENTRY_DBG();
    WK_DBG(("hasClosedCaptions Not Implemented"));
    // TODO
    WK_EXIT_DBG();

    return false;
}

float EvoMediaPlayer::maxTimeSeekable() const
{
    WK_ENTRY_DBG();
    WK_DBG(("maxTimeSeekable is [%f]", m_duration));
    WK_EXIT_DBG();

    return m_duration;
}

MhapVideoTagPlayer::MhapTimeRange EvoMediaPlayer::buffered() const
{
    WK_ENTRY_DBG();
    // TODO: Need support from MW
    WK_DBG(("buffered Not Implemented"));
    WK_EXIT_DBG();

    return MhapTimeRange(0, 0);
}

unsigned int EvoMediaPlayer::bytesLoaded() const
{
    WK_ENTRY_DBG();
    // TODO: MW need to support
    WK_DBG(("bytesLoaded Not Implemented"));
    WK_DBG(("bytesLoaded : [%d] bytes", m_bytesLoaded));
    WK_EXIT_DBG();

    return m_bytesLoaded;
}

bool EvoMediaPlayer::canLoadPoster()
{
    WK_ENTRY_DBG();
    WK_DBG(("canLoadPoster Not Implemented"));
    WK_EXIT_DBG();

    return false;
}

bool EvoMediaPlayer::hasSingleSecurityOrigin()
{
    WK_ENTRY_DBG();
    WK_DBG(("hasSingleSecurityOrigin Not Implemented"));
    // TODO
    WK_EXIT_DBG();

    return false;
}

float EvoMediaPlayer::mediaTimeForTimeValue(float timeValue)
{
    WK_ENTRY_DBG();
    // TODO
    WK_DBG(("mediaTimeForTimeValue Not Implemented"));
    WK_EXIT_DBG();

    return timeValue;
}

double EvoMediaPlayer::maximumDurationToCacheMediaTime()
{
    WK_ENTRY_DBG();
    // TODO
    WK_DBG(("maximumDurationToCacheMediaTime Not Implemented"));
    WK_EXIT_DBG();

    return 0;
}

unsigned EvoMediaPlayer::decodedFrameCount()
{
    WK_ENTRY_DBG();
    // TODO: MW support?
    WK_DBG(("decodedFrameCount Not Implemented"));
    WK_EXIT_DBG();

    return 0;
}

unsigned EvoMediaPlayer::droppedFrameCount()
{
    WK_ENTRY_DBG();
    // TODO: MW support?
    WK_DBG(("droppedFrameCount Not Implemented"));
    WK_EXIT_DBG();

    return 0;
}

unsigned EvoMediaPlayer::audioDecodedByteCount()
{
    WK_ENTRY_DBG();
    // TODO: MW support?
    WK_DBG(("audioDecodedByteCount Not Implemented"));
    WK_EXIT_DBG();

    return 0;
}

unsigned EvoMediaPlayer::videoDecodedByteCount()
{
    WK_ENTRY_DBG();
    // TODO: MW support?
    WK_DBG(("videoDecodedByteCount Not Implemented"));
    WK_EXIT_DBG();

    return 0;
}

float EvoMediaPlayer::getVolume()
{
    WK_ENTRY_DBG();

    STATUS status = ERROR;
    float volume = 0.0;
    USHORT vol;

    status = ENGAPIStorageGetAudioVolume(&vol);
    if (status == OK) {
        volume = vol / 100.0;
        WK_DBG(("volume = %f", volume));
    } else {
        WK_ERROR_DBG(("ENGAPIStorageGetAudioVolume: status[%d]", status));
    }
    WK_EXIT_DBG();

    return volume;
}

EvoMediaPlayer::NetworkState  EvoMediaPlayer::networkState() const
{
    WK_ENTRY_DBG();

    if (m_networkState == NetworkState_Empty) {
        WK_DBG(("networkState - NetworkState_Empty"));
    } else if (m_networkState == NetworkState_Loading) {
        WK_DBG(("networkState - NetworkState_Loading"));
    } else if (m_networkState == NetworkState_Loaded) {
        WK_DBG(("networkState - NetworkState_Loaded"));
    } else if (m_networkState == NetworkState_Idle) {
        WK_DBG(("networkState - NetworkState_Idle"));
    } else if (m_networkState == NetworkState_DecodeError) {
        WK_DBG(("networkState - NetworkState_DecodeError"));
    } else if (m_networkState == NetworkState_FormatError) {
        WK_DBG(("networkState - NetworkState_FormatError"));
    } else if (m_networkState == NetworkState_NetworkError) {
        WK_DBG(("networkState - NetworkState_NetworkError"));
    } else {
        WK_DBG(("networkState - NetworkState_UNKNOWN?"));
    }
    WK_EXIT_DBG();

    return m_networkState;
}

MhapVideoTagPlayer::ReadyState  EvoMediaPlayer::readyState() const
{
    WK_ENTRY_DBG();
    if (m_readyState == ReadyState_HaveNothing) {
        WK_DBG(("readyState - ReadyState_HaveNothing"));
    } else if (m_readyState == ReadyState_HaveEnoughData) {
        WK_DBG(("readyState - ReadyState_HaveEnoughData"));
    } else if (m_readyState == ReadyState_HaveCurrentData) {
        WK_DBG(("readyState - ReadyState_HaveCurrentData"));
    } else {
        WK_DBG(("readyState - ReadyState_UNKNOWN?"));
    }
    WK_EXIT_DBG();

    return m_readyState;
}

MhapVideoTagPlayer::MovieLoadType EvoMediaPlayer::movieLoadType() const
{
    WK_ENTRY_DBG();

    // Only live stream is supported now
    WK_EXIT_DBG();

    return MovieLoadType_LiveStream;
}

QSize EvoMediaPlayer::naturalSize() const
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
    return m_naturalSize;
}

void EvoMediaPlayer::updateState(int state, int error)
{
    WK_ENTRY_DBG();
    WK_DBG(("Previous State [%d], New State [%d]", m_playerState, state));
    WK_DBG(("Previous Error [%d], New Error [%d]", m_playerError, error));

    WK_DBG(("Previous isPaused [%d]", m_isPaused));

    if (m_playerState != State::Playing && state == State::Playing) {
        // If previous state was anythng other than playing and new state is playing
        // set the paused flag to false
        m_isPaused = false;
    } else if (m_playerState != State::Paused && state == State::Paused) {
        // If previous state was anythng other than paused and new state is paused
        // set the pause flag to true
        m_isPaused = true;
    }

    WK_DBG(("Current isPaused [%d]", m_isPaused));

    m_playerState = state;
    m_playerError = error;
    handlePlayStateChange();
    WK_EXIT_DBG();
}

void EvoMediaPlayer::updatePosition(int offset, int position)
{
    WK_ENTRY_DBG();
    WK_DBG(("Previous Offset [%d], New Offset [%d]", m_positionOffset, offset));
    WK_DBG(("Previous Position [%d], New Position [%d]", m_position, position));
    m_positionOffset = offset;
    m_position = position;
    m_isSeeking = false;

    if (m_playerState != State::InActive) {
        WK_DBG(("emitting positionChanged()"));
        emit positionChanged();
    }

    WK_EXIT_DBG();
}

void EvoMediaPlayer::updateSpeed(int speed)
{
    WK_ENTRY_DBG();
    WK_DBG(("Previous Speed [%d], New Speed [%d]", m_speed, speed));
    m_speed = speed;
    //No need to emit the ratechanged().
    //If we emit this webkit will call setrate() api once again.
    //Rate changed events are handled in webkit itself.
    WK_EXIT_DBG();
}

void EvoMediaPlayer::updateNetworkState(int error)
{
    WK_ENTRY_DBG();

    WK_DBG(("Previous Error [%d], New Error [%d]", m_playerError, error));
    m_playerError = error;

    if (m_playerError != Error::None) {
        m_playerState = State::Error;
    } else {
        m_playerState = State::Playing;
    }

    handlePlayStateChange();
    WK_EXIT_DBG();
}

EvoMediaPlayer::NetworkState EvoMediaPlayer::mapNetworkState(int plState, int plError)
{
    WK_ENTRY_DBG();

    NetworkState state = NetworkState_Empty;
    switch (plState) {
        case State::Buffering:
        case State::Connecting:
            state = NetworkState_Loading;
            break;
        case State::Playing:
        case State::Paused:
        case State::Starting:
            state = NetworkState_Loaded;
            break;
        case State::Stopped:
            state = NetworkState_Idle;
            break;
        case State::Error:
            switch (plError) {
                case Error::Decode:
                    state = NetworkState_DecodeError;
                case Error::Format:
                    state = NetworkState_FormatError;
                    break;
                case Error::Network:
                case Error::NoContent:
                case Error::System:
                default:
                    state = NetworkState_NetworkError;
                    break;
            }
            break;
        default:
            state = NetworkState_Empty;
            break;
    }
    WK_EXIT_DBG();

    return state;
}

EvoMediaPlayer::ReadyState EvoMediaPlayer::mapReadyState(int plState)
{
    WK_ENTRY_DBG();

    ReadyState state = ReadyState_HaveNothing;

    switch (plState) {
        case State::Connecting:
            state = ReadyState_HaveNothing;
            break;
        case State::Buffering:
            state = ReadyState_HaveCurrentData;
            break;
        case State::Paused:
        case State::Playing:
        case State::Starting:
        case State::Stopped:
            state = ReadyState_HaveEnoughData;
            break;
        case State::Error:
#if 0
            if ((m_playerSource == PlayerSourceDvb) && (m_readyState > ReadyState_HaveCurrentData)) {
                // After played for a while and signal loss, the current data is avaialable
                // But if play is not started, then directly to error
                state = ReadyState_HaveCurrentData;
            } else {
                state = ReadyState_HaveNothing;
            }
#endif
            state = ReadyState_HaveNothing;
            break;
        default:
            state = ReadyState_HaveNothing;
            break;
    }
    WK_EXIT_DBG();
    return state;
}

void EvoMediaPlayer::handlePlayStateChange()
{
    WK_ENTRY_DBG();

    if (m_playerState != State::InActive) {

         // To simulate progress event for the video tag
        if (m_playerState <= State::Buffering) {
            m_bytesLoaded += 1;
        }

        // This api call for just display the debug prints
        playerStateInfo(m_playerState, m_playerError);

        NetworkState prevNetworkState = m_networkState;
        ReadyState prevReadyState = m_readyState;

        m_networkState = mapNetworkState(m_playerState, m_playerError);
        m_readyState = mapReadyState(m_playerState);
        //m_playerState = playerState;

        if (m_networkState != prevNetworkState) {
            WK_DBG(("emit networkStateChanged() old[%s] new[%s]",
            networkStateString(prevNetworkState), networkStateString(m_networkState)));
            emit networkStateChanged();
        }

        if (prevReadyState != m_readyState) {
            WK_DBG(("emit readyStateChanged()old[%s] new[%s]",
            readyStateString(prevReadyState), readyStateString(m_readyState)));
            emit readyStateChanged();
        }

        // Required for play <-> pause transitions
        // It should be notified only after network and ready state notification
        if ((m_playerState == State::Paused) || (m_playerState == State::Playing)) {
            WK_DBG(("emit playbackStateChanged()"));
            emit playbackStateChanged();
        }

        if ((!m_isRepaintTriggered) && (State::Paused == m_playerState)) {
            // Repaint need not be triggered for pause<->play transition
            // So added a flag (m_isRepaintTriggered) to restrict siganl on this transition
            m_isRepaintTriggered = true;
            WK_DBG(("emit repaint()"));
            emit repaint();
        }
    }

    WK_EXIT_DBG();
}

void EvoMediaPlayer::handleVideoConfigChange(ULONG xConnection)
{
    WK_ENTRY_DBG();

    STATUS status = ERROR;
    VIDEO_CONFIG vc;
    CONTEXT_ID contextId = CONTEXT_ID_INVALID;
    XCONNECTION xconnection;
    int height = 0, width = 0;
    STREAM_TYPE streamType = STREAM_TYPE_NONE;
    status = ENGAPIContextGetPrimaryContextID(&contextId);
    if (status == OK) {
       status = ENGAPIStreamStateGetCurrentDecoderInfoEx(contextId, &xconnection, &streamType);
       if ((status == OK) && (xconnection == xConnection)) {
           status = ENGAPISystemGetVideoDecoderConfig(&vc);
            if (status == OK) {
                width = vc.horiz_res;
                height = vc.vert_res;
                WK_DBG(("resolution[%dx%d] aspectRatio[%d]", width, height, vc.aspect_ratio));
                if (width && height && ((width != m_naturalSize.width()) || (height != m_naturalSize.height()))) {
                    m_naturalSize = QSize(width, height);
                    WK_DBG(("emit nativeSizeChanged()"));
                    emit nativeSizeChanged();
                }

            } else {
                WK_ERROR_DBG(("ENGAPIStreamGetVideoParameter failed - status[0x%x]", status));
            }
        } else {
            WK_ERROR_DBG(("ENGAPIStreamStateGetCurrentDecoderInfo failed - status[0x%x]", status));
        }
    }
}

void EvoMediaPlayer::handleStateChange(STATE_CHANGE_TRANSITION state, void* payload)
{
    STATUS status = ERROR;

    WK_ENTRY_DBG();

    if(state == STATE_CHANGE_TRANSITION_MIMIMIZED_TO_FOCUSSED)
    {
        status = ENGAPISystemEnableIOVideoWindows((BOOLEAN)FALSE, (BOOLEAN)TRUE);
        if(OK == status) {
            /*it is madatory to update the output video window with Graphics after updating ENGAPISystemEnableIOVideoWindows(),
             if the "haveOutputWindow" is FALSE, then reset the output video window in Graphics,
             if the "haveOutputWindow" is TURE, then get the output video window and set it in Graphics,
            */
            WindowRect outputVideoWindow = {0, 0, 0, 0};
            if(ENGAPISystemGetOutputVideoWindow((WindowArea*)&outputVideoWindow) == OK) {
                WKGLUE_UpdateGfxLayerForOutputVideoWindow(&outputVideoWindow);
            }
        }
    }
    WK_EXIT_DBG();
}

/*********************Internal Functions*************************************/
static const char* networkStateString(EvoMediaPlayer::NetworkState state)
{
    WK_ENTRY_DBG();

    const char* stateStr = 0;

    switch (state) {
        case EvoMediaPlayer::NetworkState_Empty:
            stateStr = "NetworkState_Empty";
            break;
        case EvoMediaPlayer::NetworkState_Idle:
            stateStr = "NetworkState_Idle";
            break;
        case EvoMediaPlayer::NetworkState_Loading:
            stateStr = "NetworkState_Loading";
            break;
        case EvoMediaPlayer::NetworkState_Loaded:
            stateStr = "NetworkState_Loaded";
            break;
        case EvoMediaPlayer::NetworkState_FormatError:
            stateStr = "NetworkState_FormatError";
            break;
        case EvoMediaPlayer::NetworkState_NetworkError:
            stateStr = "NetworkState_NetworkError";
            break;
        case EvoMediaPlayer::NetworkState_DecodeError:
            stateStr = "NetworkState_DecodeError";
            break;
        default:
            break;
    }

    WK_EXIT_DBG();
    return stateStr;
}

static const char* readyStateString(EvoMediaPlayer::ReadyState state)
{
    WK_ENTRY_DBG();

    const char* stateStr = 0;

    switch (state) {
        case EvoMediaPlayer::ReadyState_HaveNothing:
            stateStr = "ReadyState_HaveNothing";
            break;
        case EvoMediaPlayer::ReadyState_HaveMetadata:
            stateStr = "ReadyState_HaveMetadata";
            break;
        case EvoMediaPlayer::ReadyState_HaveCurrentData:
            stateStr = "ReadyState_HaveCurrentData";
            break;
        case EvoMediaPlayer::ReadyState_HaveFutureData:
            stateStr = "ReadyState_HaveFutureData";
            break;
        case EvoMediaPlayer::ReadyState_HaveEnoughData:
            stateStr = "ReadyState_HaveEnoughData";
            break;
        default:
            break;
    }

    WK_EXIT_DBG();
    return stateStr;
}

static void playerStateInfo(int plState, int plError)
{
    WK_ENTRY_DBG();

    switch (plState) {
        case State::Playing:
            WK_DBG(("State::Playing"));
            break;
        case State::Paused:
            WK_DBG(("State::Pause"));
            break;
        case State::Connecting:
            WK_DBG(("State::Connecting"));
            break;
        case State::Buffering:
            WK_DBG(("State::Buffering"));
            break;
        case State::Starting:
            WK_DBG(("State::Starting"));
            break;
        case State::Stopped:
            WK_DBG(("State::Stopped"));
            break;
        case State::Error:
            WK_DBG(("State::Error - m_playerError [%d]", plError));
            break;
        default:
            WK_DBG(("m_playerState[%d] not handled", plState));
            break;
    }

    WK_EXIT_DBG();
}

#include "moc_EvoMediaPlayer.cpp"

