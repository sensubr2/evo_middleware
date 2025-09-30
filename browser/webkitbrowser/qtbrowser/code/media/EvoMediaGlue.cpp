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
*  File Name           :  EvoMediaGlue.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#include "wkcommon.h"
#include "EvoMediaGlue.h"
#include "wkevent.h"
#include "wkdebug.h"
#include "EvoMediaPlayer.h"
#include "wkmutex.h"
#include "browserconfig.h"

#include <QMetaType>

#define WK_DBG(x) WK_MEDIA_DBG(x)

static void appStateChangeClbk(STATE_CHANGE_TRANSITION state, void* payload);

void wkMediaInit(void)
{
    WKEVENT_RegisterAppStateChangeCallback(appStateChangeClbk);
    EvoMediaGlue::getInstance();
}

void wkTearDownActiveMediaPlayer(void)
{
    EvoMediaGlue::handlePageTransitions();
}

void wkMediaTerm(void)
{
    EvoMediaGlue::handlePageTransitions();
    EvoMediaGlue::destroyInstance();
    WKEVENT_RegisterAppStateChangeCallback(NULL);
}



/* Added to notify component running status event to Media player */
STATUS handleComponentStatus(void* payload, BOOLEAN isSync)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    PL_COMPONENT_STATUS *pl = (PL_COMPONENT_STATUS *)payload;
    if (pl && (pl->component == CT_VIDEO) && (pl->status == CS_RUNNING)) {
        status = EvoMediaGlue::handleVideoRunningStatus(isSync, pl->xconnection);
    }
    return status;
}

EvoMediaGlue* EvoMediaGlue::m_self;

EvoMediaGlue::EvoMediaGlue()
{

}

EvoMediaGlue* EvoMediaGlue::getInstance()
{
    WK_ENTRY_DBG();

    //LOCK and UNLOCK used for avoid null access of m_self object.
    //Incase of multiprocess deregister happen async mode. In mean time possible of
    //receiving the platform callback is high. So protecting purpose we are using
    //lock and unlock.
    MEDIA_MODULE_LOCK;

    if (!m_self) {
        m_self = new EvoMediaGlue();
        if (m_self) {
            // This is the first time initialization
            // Initialize the platform
            if (m_self->initializeWkGlue() && m_self->initializePlatform()) {
                qRegisterMetaType<MEDIAPLAYER_CLIENT_HANDLE>("MEDIAPLAYER_CLIENT_HANDLE");
                qRegisterMetaType<MEDIAPLAYER_NOTIFY_PAYLOAD>("MEDIAPLAYER_NOTIFY_PAYLOAD");
                qRegisterMetaType<STATE_CHANGE_TRANSITION>("STATE_CHANGE_TRANSITION");
                qRegisterMetaType<unsigned long>("unsigned long");
                connect(m_self, SIGNAL(notifyMediaEvent(MEDIAPLAYER_CLIENT_HANDLE, MEDIAPLAYER_NOTIFY_PAYLOAD)),
                        m_self, SLOT(handleMediaEvent(MEDIAPLAYER_CLIENT_HANDLE, MEDIAPLAYER_NOTIFY_PAYLOAD)));
                connect(m_self, SIGNAL(notifyVideoConfigChange(unsigned long)), m_self, SLOT(handleVideoConfigChange(unsigned long)));
                connect(m_self, SIGNAL(notifyAppStateChange(STATE_CHANGE_TRANSITION,void*)), m_self, SLOT(handleAppStateChangeNotification(STATE_CHANGE_TRANSITION,void*)));
                WK_DBG(("EvoMediaGlue: EvoMediaGlue [0x%x]", m_self));
            } else {
                delete m_self;
                m_self = 0;
            }
        } else {
            WK_ERROR_DBG(("EvoMediaGlue::getInstance() unable to create EvoMediaGlue"));
        }
    }

    MEDIA_MODULE_UNLOCK;
    WK_EXIT_DBG();
    return m_self;
}

bool EvoMediaGlue::initializeWkGlue()
{
    WK_ENTRY_DBG();

    static MHAP_QTWEBKITGLUE_ParamTable_t table;

    table.version = MHAP_QTWEBKITGLUE_VERSION;
    table.structsize = sizeof(MHAP_QTWEBKITGLUE_ParamTable_t);
    table.MHAP_QTWEBKITGLUE_CreateVideoTagPlayer = EvoMediaGlue::createMediaPlayer;
    table.MHAP_QTWEBKITGLUE_SupportedMimeTypes = EvoMediaGlue::getSupportedMimeTypes;
    table.MHAP_QTWEBKITGLUE_SupportsType = EvoMediaGlue::isCodecSupported;
    table.MHAP_QTWEBKITGLUE_Log = EvoMediaGlue::log;
    qtwebkitglue_registerOpenMHA(&table);

    WK_EXIT_DBG();
    return true;
}

bool EvoMediaGlue::initializePlatform()
{
    WK_ENTRY_DBG();

    STATUS status =  ERROR;
    bool initialized = false;

    status = ENGAPIMEDIAPLAYERRegisterClient((char *)"WEBKIT",
                                             EvoMediaGlue::platformCallback,
                                             &m_platformHandle);
    if (status == OK) {
        MEDIAPLAYER_CONTEXT_INFO platformContext[EPGE_MAX_NUMBER_OF_CONTEXTS];
        USHORT numContexts = 0;
        status = ENGAPIMEDIAPLAYERGetContextInfoList(platformContext, &numContexts);
        WK_DBG(("ENGAPIMEDIAPLAYERGetContextInfoList status [%d], numContexts [%d]",
                                status,
                                numContexts));
        if (status == OK && numContexts != 0) {
            for(int loopCount = 0; loopCount < numContexts; ++loopCount) {
                WK_DBG(("QEvoMediaPlayerPlatformGlue: contextId [%d], isMain [%d]",
                            platformContext[loopCount].context_id,
                            platformContext[loopCount].is_primary_context));
                ContextInfo* context = new ContextInfo();
                if (platformContext[loopCount].is_primary_context == TRUE) {
                    context->m_isMain = true;
                } else {
                    context->m_isMain = false;
                }
                WK_DBG(("QEvoMediaPlayerPlatformGlue: Key [%d], Value [%x]",
                            platformContext[loopCount].context_id,
                            context));
                //Add the entry to the MAP
                m_playerInfo.insert(platformContext[loopCount].context_id, context);
            }
            initialized = true;
        } else {
            WK_ERROR_DBG(("ENGAPIMEDIAPLAYERGetContextInfoList failed status [%d]", status));
        }
    } else {
        WK_ERROR_DBG(("ENGAPIMEDIAPLAYERRegisterClient failed status [%d]", status));
    }

    WK_EXIT_DBG();
    return initialized;
}

void EvoMediaGlue::destroyInstance()
{
    WK_ENTRY_DBG();

    MEDIA_MODULE_LOCK;

    if (m_self != 0) {
        STATUS status = ERROR;
        ContextInfo* contextInfo = 0;
        QMapIterator<CONTEXT_ID, ContextInfo*> iterator(m_self->m_playerInfo);
        while(iterator.hasNext()) {
            iterator.next();
            contextInfo = iterator.value();
            delete contextInfo;
            contextInfo = 0;
        }
        // Clear the MAP
        m_self->m_playerInfo.clear();
        status = ENGAPIMEDIAPLAYERDeRegisterClient(m_self->m_platformHandle);
        if (status != OK) {
            WK_ERROR_DBG(("ENGAPIMEDIAPLAYERDeRegisterClient failed status [%d]", status));
        }
        m_self->m_platformHandle = 0;
        delete m_self;
        m_self = 0;
    }

    MEDIA_MODULE_UNLOCK;
    WK_EXIT_DBG();
}

CONTEXT_ID EvoMediaGlue::getContextId(bool isMain)
{
    WK_ENTRY_DBG();
    CONTEXT_ID contextId = INVALID_CONTEXT_ID;

    if (m_self != 0) {
        ContextInfo* contextInfo = 0;
        QMapIterator<CONTEXT_ID, ContextInfo*> iterator(m_self->m_playerInfo);

        while (iterator.hasNext()) {
            iterator.next();
            contextInfo = iterator.value();
            WK_DBG(("requested is_main [%d], available is_main [%d], context id [%d]", isMain, contextInfo->m_isMain, iterator.key()));
            if (contextInfo->m_isMain == isMain) {
                contextId = iterator.key();
                break;
            }
        }
        WK_DBG(("returning context id [%d]", contextId));
    }

    WK_EXIT_DBG();
    return contextId;
}

bool EvoMediaGlue::setPlayerDetails(CONTEXT_ID contextId, EvoMediaPlayer* player, MEDIAPLAYER_SESSION_HANDLE sessionId)
{
    WK_ENTRY_DBG();
    bool returnValue = false;
    ContextInfo* contextInfo = 0;
    if (m_self) {
        contextInfo = m_self->m_playerInfo.value(contextId);
    }

    WK_DBG(("setPlayerDetails: Key [%d], Value [%x]", contextId, contextInfo));

    if(contextInfo) {
#ifdef FEATURE_PCM_PLAYER_SUPPORT
        if (  contextInfo->m_playerMap.size() < MAX_NO_PLAYER_SESSIONS ) {
            WK_DBG(("setPlayerDetails: player [0x%x], session id [%d]",
                           player,
                           sessionId));
            contextInfo->m_playerMap.insert(sessionId,player);
            returnValue = true;
        } else {
            WK_ERROR_DBG(("setPlayerDetails: Exceeded Max No. of Sessions"));
            returnValue = false;
        }
#else
        contextInfo->m_player = player;
        contextInfo->m_sessionId = sessionId;
        WK_DBG(("setPlayerDetails: player [0x%x], session id [%d]",
                           contextInfo->m_player,
                           contextInfo->m_sessionId));
        returnValue = true;
#endif
    } else {
        WK_DBG(("setPlayerDetails: ContextInfo is NULL [0x%x]: Invalid Context Id [%d]",
                           contextInfo,
                           contextId));
    }

    WK_EXIT_DBG();
    return returnValue;
}

#ifdef FEATURE_PCM_PLAYER_SUPPORT
void EvoMediaGlue::clearContextDetails(CONTEXT_ID contextId)
{
    WK_ENTRY_DBG();

    ContextInfo* contextInfo = 0;

    WK_DBG(("clearContextDetails: contextId [%x]", contextId));

    if (m_self) {
        contextInfo = m_self->m_playerInfo.value(contextId);
    }

    if (contextInfo) {
        contextInfo->m_playerMap.clear();
    }

    WK_EXIT_DBG();
}

bool EvoMediaGlue::clearPlayerDetails(CONTEXT_ID contextId, MEDIAPLAYER_SESSION_HANDLE sessionId)
{
    bool returnValue = false;

    WK_ENTRY_DBG();

    ContextInfo* contextInfo = 0;

    WK_DBG(("clearPlayerDetails: contextId [%x], sessionId [%d] ", contextId, sessionId));

    if (m_self) {
        contextInfo = m_self->m_playerInfo.value(contextId);
    }
    if (contextInfo) {
        contextInfo->m_playerMap.remove(sessionId);
        returnValue = true;
    }
    WK_EXIT_DBG();
    return returnValue;
}
#endif

bool EvoMediaGlue::getPlayerDetails(CONTEXT_ID contextId, EvoMediaPlayer** player, MEDIAPLAYER_SESSION_HANDLE* sessionId)
{
    WK_ENTRY_DBG();

    bool returnValue = false;
    ContextInfo* contextInfo = m_playerInfo.value(contextId);

    if (contextInfo) {
#ifdef FEATURE_PCM_PLAYER_SUPPORT
        QMap<MEDIAPLAYER_SESSION_HANDLE,EvoMediaPlayer*>::const_iterator playerIterator
                                       = contextInfo->m_playerMap.find(*sessionId);
        if ((playerIterator !=  contextInfo->m_playerMap.end()) && (playerIterator.key() == *sessionId)) {
            *player = playerIterator.value();
            returnValue = true;
            WK_DBG(("getPlayerDetails: Key [%d], Value [%x], player [0x%x], session id [%d]",
                            contextId,
                            contextInfo,
                            playerIterator.value(),
                            playerIterator.key()));
        }
#else
        WK_DBG(("getPlayerDetails: Key [%d], Value [%x], player [0x%x], session id [%d]",
                contextId,
                contextInfo,
                contextInfo->m_player,
                contextInfo->m_sessionId));
        *player = contextInfo->m_player;
        *sessionId = contextInfo->m_sessionId;
        returnValue = true;
#endif
    } else {
        WK_DBG(("getPlayerDetails: ContextInfo is NULL [0x%x]: Invalid Context Id [%d]",
                        contextInfo,
                        contextId));
    }

    WK_EXIT_DBG();
    return returnValue;
}

void EvoMediaGlue::handleMediaEvent(MEDIAPLAYER_CLIENT_HANDLE clientHandle, MEDIAPLAYER_NOTIFY_PAYLOAD payload)
{
    WK_ENTRY_DBG();

    WK_DBG(("EvoMediaGlue::handleMediaEvent: received notifyMediaEvent"));

    // Filter events meant for existing client handle
    if (clientHandle == m_platformHandle) {
        EvoMediaPlayer* player = INVALID_PLAYER_INSTANCE;
        MEDIAPLAYER_SESSION_HANDLE sessionId = INVALID_SESSION_ID;
#ifndef FEATURE_PCM_PLAYER_SUPPORT
        if (getPlayerDetails(payload.context_id, &player, &sessionId)) {
            if (player != INVALID_PLAYER_INSTANCE && sessionId == payload.session_handle) {
#else
        if (getPlayerDetails(payload.context_id, &player, &payload.session_handle)) {
            if (player != INVALID_PLAYER_INSTANCE) {
#endif
                switch(payload.event_type) {
                    case MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE:
                        updatePlayerState(player, payload.event_payload.state_change_data);
#ifdef FEATURE_PCM_PLAYER_SUPPORT
                        if ( payload.event_payload.state_change_data.play_state
                                                        == MEDIAPLAYER_STATE_PLAY_STOPPED) {
                            clearPlayerDetails(payload.context_id, payload.session_handle);
                        }
#endif
                        break;

                    case MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE:
                        updatePlayerPosition(player, payload.event_payload.position_change_data);
                        break;

                    case MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE:
                        updatePlayerSpeed(player, payload.event_payload.speed_change_data);
                        break;

                    case MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE:
                        updatePlayerNetworkState(player, payload.event_payload.network_status);
                        break;

                    default:
                        break;
                }
            }
        } else {
            WK_ERROR_DBG(("No Player Active for given context id [%d]", payload.context_id));
        }
    }
    WK_EXIT_DBG();
}

void EvoMediaGlue::platformCallback(MEDIAPLAYER_CLIENT_HANDLE clientHandle, MEDIAPLAYER_NOTIFY_PAYLOAD* payload)
{
    WK_ENTRY_DBG();

    MEDIA_MODULE_LOCK;

    if (m_self) {
        WK_DBG(("EvoMediaGlue::platformCallback: emitting notifyMediaEvent"));
        emit m_self->notifyMediaEvent(clientHandle, (*payload));
    } else {
        WK_ERROR_DBG(("EvoMediaGlue::platformCallback: EvoMediaGlue not initialzied"));
    }

    MEDIA_MODULE_UNLOCK;
    WK_EXIT_DBG();
}

void EvoMediaGlue::updatePlayerState(EvoMediaPlayer* player, MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA payload)
{
    WK_ENTRY_DBG();

    int state = State::Error;
    int error = Error::None;
    bool fireEvent = true;

    switch(payload.play_state) {
        case MEDIAPLAYER_STATE_PLAY_STARTING:
            WK_DBG(("State::Starting"));
            state = State::Connecting;
            break;

        case MEDIAPLAYER_STATE_PLAY_STARTED:
            WK_DBG(("State::Playing"));
            state = State::Playing;
            break;

        case MEDIAPLAYER_STATE_PLAY_STOPPED:
            WK_DBG(("State::Stopped"));
            state = State::Stopped;
            break;

        case MEDIAPLAYER_STATE_PLAY_STOPPING:
            WK_DBG(("MEDIAPLAYER_STATE_PLAY_STOPPING:false"));
            fireEvent = false;
            break;


        case MEDIAPLAYER_STATE_BUFFERING:
            WK_DBG(("State::Buffering"));
            state = State::Buffering;
            break;

        case MEDIAPLAYER_STATE_PAUSE:
            WK_DBG(("State::Paused"));
            state = State::Paused;
            break;

        case MEDIAPLAYER_STATE_ERROR:
            WK_DBG(("State::Error"));
            state = State::Error;
            break;

        default:
            WK_DBG(("Default:"));
            break;
    }

    if (state == State::Error) {
        WK_DBG(("State::Error - MW ERROR [%d]", payload.failure_reason_data.failure_reason));
        switch(payload.failure_reason_data.failure_reason) {
            case MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE:
            case MEDIAPLAYER_ERR_REASON_ILLEGAL_FEATURE:
                WK_DBG(("Error::Decode"));
                error = Error::Decode;
                break;

            case MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND:
                WK_DBG(("Error::NoContent"));
                error = Error::NoContent;
                break;

            case MEDIAPLAYER_ERR_REASON_UNKNOWN:
               WK_DBG(("Error::System"));
               error = Error::System;
               break;

            case MEDIAPLAYER_ERR_REMOTE_ERROR:
            case MEDIAPLAYER_ERR_REASON_REQUEST_TIMED_OUT:
            case MEDIAPLAYER_ERR_REASON_NETWORK_ERROR:
                WK_DBG(("Error::Network"));
                error = Error::Network;
                break;

            default:
                break;
        }
    }

    WK_DBG(("updatePlayerState: fireEvent [%d]", fireEvent));

    if (fireEvent) {
        player->updateState(state, error);
    }

    WK_EXIT_DBG();
}

void EvoMediaGlue::updatePlayerPosition(EvoMediaPlayer* player, MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA payload)
{
    WK_ENTRY_DBG();

    int offset = Position::Begining;
    WK_DBG(("updatePlayerPosition: positon [%d]", payload.position));

    switch(payload.position_offset) {
        case MEDIAPLAYER_POSITION_BOF:
            WK_DBG(("Offset: Position::Begining"));
            offset = Position::Begining;
            break;

        case MEDIAPLAYER_POSITION_EOF:
            WK_DBG(("Offset: Position::End"));
            offset = Position::End;
            break;

        case MEDIAPLAYER_POSITION_CURRENT:
            WK_DBG(("Offset: Position::Current"));
            offset = Position::Current;
            break;

        default:
            break;
    }
    player->updatePosition(offset, payload.position);

    WK_EXIT_DBG();
}

void EvoMediaGlue::updatePlayerSpeed(EvoMediaPlayer* player, MEDIAPLAYER_NOTIFY_SPEED_CHANGE_DATA payload)
{
    WK_ENTRY_DBG();
    WK_DBG(("updatePlayerSpeed: speed [%d]", payload.speed));
    player->updateSpeed(payload.speed);
    WK_EXIT_DBG();
}

void EvoMediaGlue::updatePlayerNetworkState(EvoMediaPlayer* player, MEDIAPLAYER_NOTIFY_NETWORK_STATUS_DATA payload)
{
    WK_ENTRY_DBG();

    int error = Error::None;
    if (FALSE == payload.connected) {
        error = Error::Network;
        WK_DBG(("updatePlayerNetworkState: Error::Network"));
    } else {
        WK_DBG(("updatePlayerNetworkState: Error::None"));
    }

    player->updateNetworkState(error);
    WK_EXIT_DBG();
}

void EvoMediaGlue::handlePageTransitions()
{
    WK_ENTRY_DBG();

    if (m_self) {
        // Iterate through the Map and close all the existing sessions
        QMapIterator<CONTEXT_ID, ContextInfo*> iterator(m_self->m_playerInfo);

        while(iterator.hasNext()) {
            EvoMediaPlayer* player = INVALID_PLAYER_INSTANCE;
            MEDIAPLAYER_SESSION_HANDLE sessionId = INVALID_SESSION_ID;
            iterator.next();

#ifdef FEATURE_PCM_PLAYER_SUPPORT
            if(m_self->m_playerInfo.value((iterator.key()))) {
                QMapIterator<MEDIAPLAYER_SESSION_HANDLE,EvoMediaPlayer*>
                    playerIterator(m_self->m_playerInfo.value(iterator.key())->m_playerMap);
                while (playerIterator.hasNext()) {
                    playerIterator.next();
                    playerIterator.value()->stopSession();
                }
                clearContextDetails(iterator.key());
            }
#else
            m_self->getPlayerDetails(iterator.key(), &player, &sessionId);
            WK_DBG(("Context [%d], Session [%d], Player [0x%x]", iterator.key(), sessionId, player));
            if (player != INVALID_PLAYER_INSTANCE) {
                player->stopSession();
            }
#endif
        }
    }

    WK_EXIT_DBG();
}

MhapVideoTagPlayer* EvoMediaGlue::createMediaPlayer()
{
    WK_ENTRY_DBG();
    //Nothing to do
    WK_EXIT_DBG();
    return new EvoMediaPlayer();
}

QStringList EvoMediaGlue::getSupportedMimeTypes()
{
    WK_ENTRY_DBG();
    QStringList cache;

    /* Default TS mime-types supported */
    cache += QLatin1String("audio/mpeg");
    cache += QLatin1String("video/x-m2ts");

#ifdef FEATURE_NONTS_PLAYBACK
    /* Non-TS  mime-types supported */
    cache += QLatin1String("video/mp4");

    /* Addtional mime-types supported from client configs */
    cache += BrowserConfig::shared().getAdditionalMimeTypesSupported();
#endif

    WK_EXIT_DBG();
    return cache;
}

CodecSupport EvoMediaGlue::isCodecSupported(QString type, QString codec)
{
    WK_ENTRY_DBG();
    QStringList codecList;

    WK_DBG(("supportsType type = %s, codec = %s",
                    type.toLocal8Bit().data(),
                    codec.toLocal8Bit().data()));

    if (type.isNull() || type.isEmpty() ||
        (!type.startsWith(QLatin1String("audio/")) &&
#ifdef FEATURE_ABR_CLEAR
         !(type == QLatin1String("application/x-mpegurl")) &&
         !(type == QLatin1String("application/vnd.apple.mpegurl")) &&
#endif
         !type.startsWith(QLatin1String("video/")))) {
        return CodecSupport_NotSupported;
    }

    /* Default TS codecs supported */
    codecList += QLatin1String("x-m2ts");
    codecList += QLatin1String("MP2T");
    codecList += QLatin1String("mpeg");
    codecList += QLatin1String("aac");
    codecList += QLatin1String("aacp");
    codecList += QLatin1String("x-wav");
#ifdef FEATURE_NONTS_PLAYBACK
    /* Non-TS  codecs supported */
    codecList += QLatin1String("mp4");

    /* Addtional codecs supported from client configs*/
    codecList += BrowserConfig::shared().getAdditionalCodecsSupported();
#endif
    CodecSupport supType = CodecSupport_NotSupported;
    for (int i = 0; i < codecList.size(); ++i){
         if(type.contains(codecList.at(i))){
            supType = CodecSupport_Supported;
            break;
        }
    }

    WK_DBG(("supportsType: supType = %d", supType));

    WK_EXIT_DBG();
    return supType ;
}

void EvoMediaGlue::log(int loglevel, const char *logstr)
{
    WK_ENTRY_DBG();

    switch(loglevel) {
        case 0: // ERROR
            WK_ERROR_DBG(("ERROR: ")); WK_ERROR_DBG((logstr)); WK_ERROR_DBG(("\n"));
            break ;
        case 1: // WARNING
            WK_FATAL_DBG(("WARNING: ")); WK_FATAL_DBG((logstr)); WK_FATAL_DBG(("\n"));
            break ;
        case 2: // INFO
        default:
            WK_INFO_DBG(("INFO: ")); WK_INFO_DBG((logstr)); WK_INFO_DBG(("\n"));
            break ;
    }

    WK_EXIT_DBG();
}

STATUS EvoMediaGlue::handleVideoRunningStatus(BOOLEAN isSync, ULONG xConnection)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    WK_ENTRY_DBG();

    MEDIA_MODULE_LOCK;
    if (m_self) {
        // Iterate through the Map and close all the existing sessions
        QMapIterator<CONTEXT_ID, ContextInfo*> iterator(m_self->m_playerInfo);
        ContextInfo* contextInfo = 0;
        while(iterator.hasNext()) {
            EvoMediaPlayer* player = INVALID_PLAYER_INSTANCE;
            MEDIAPLAYER_SESSION_HANDLE sessionId = INVALID_SESSION_ID;
            iterator.next();
            contextInfo = iterator.value();
#ifndef FEATURE_PCM_PLAYER_SUPPORT
            m_self->getPlayerDetails(iterator.key(), &player, &sessionId);
            WK_DBG(("Context [%d], Session [%d], Player [0x%x] IsMainContext<%d> IsSyncHndlr<%d>",
                iterator.key(), sessionId, player, contextInfo->m_isMain, isSync));
            if ((player != INVALID_PLAYER_INSTANCE) && (contextInfo->m_isMain == true)) {
                if (!isSync) {
                    emit m_self->notifyVideoConfigChange(xConnection);
                }
                status = OK;
                break;
            }
#else
            if (!isSync) {
                emit m_self->notifyVideoConfigChange(xConnection);
            }
            status = OK;
            break;
#endif
        }
    }
    MEDIA_MODULE_UNLOCK;

    WK_EXIT_DBG();

    return (status);
}

void EvoMediaGlue::handleVideoConfigChange(ULONG xConnection)
{
    WK_ENTRY_DBG();

    if (m_self) {
        // Iterate through the Map and close all the existing sessions
        QMapIterator<CONTEXT_ID, ContextInfo*> iterator(m_self->m_playerInfo);
        ContextInfo* contextInfo = 0;
        while(iterator.hasNext()) {
            EvoMediaPlayer* player = INVALID_PLAYER_INSTANCE;
            MEDIAPLAYER_SESSION_HANDLE sessionId = INVALID_SESSION_ID;
            iterator.next();
            contextInfo = iterator.value();
#ifndef FEATURE_PCM_PLAYER_SUPPORT
            m_self->getPlayerDetails(iterator.key(), &player, &sessionId);
            WK_DBG(("Context [%d], Session [%d], Player [0x%x] IsMainContext<%d>",
                iterator.key(), sessionId, player, contextInfo->m_isMain));
            if ((player != INVALID_PLAYER_INSTANCE) && (contextInfo->m_isMain == true)) {
                player->handleVideoConfigChange(xConnection);
                break;
            }
#else
            QMapIterator<MEDIAPLAYER_SESSION_HANDLE,EvoMediaPlayer*> playerIterator(contextInfo->m_playerMap);
            while (playerIterator.hasNext()) {
                playerIterator.next();
                playerIterator.value()->handleVideoConfigChange(xConnection);
            }
#endif
        }
    }
    WK_EXIT_DBG();
}

void EvoMediaGlue::handleAppStateChange(STATE_CHANGE_TRANSITION state, void* payload)
{
    WK_ENTRY_DBG();

    if (m_self) {
        emit m_self->notifyAppStateChange(state,payload);
    }

    WK_EXIT_DBG();
}


void EvoMediaGlue::handleAppStateChangeNotification(STATE_CHANGE_TRANSITION state, void* payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;

    WK_ENTRY_DBG();

    if (m_self) {
        QMapIterator<CONTEXT_ID, ContextInfo*> iterator(m_self->m_playerInfo);
        ContextInfo* contextInfo = 0;
        while (iterator.hasNext()) {
            EvoMediaPlayer* player = INVALID_PLAYER_INSTANCE;
            MEDIAPLAYER_SESSION_HANDLE sessionId = INVALID_SESSION_ID;
            iterator.next();
            contextInfo = iterator.value();
#ifdef FEATURE_PCM_PLAYER_SUPPORT
            if(m_self->m_playerInfo.value((iterator.key()))) {
                QMapIterator<MEDIAPLAYER_SESSION_HANDLE,EvoMediaPlayer*>
                    playerIterator(m_self->m_playerInfo.value(iterator.key())->m_playerMap);
                while (playerIterator.hasNext()) {
                    playerIterator.next();
                    playerIterator.value()->handleStateChange(state,payload);
                }
            }
#else
            m_self->getPlayerDetails(iterator.key(), &player, &sessionId);
            WK_DBG(("Context [%d], Session [%d], Player [0x%x] IsMainContext<%d>",
                iterator.key(), sessionId, player, contextInfo->m_isMain));
            if ((player != INVALID_PLAYER_INSTANCE) && (contextInfo->m_isMain == true)) {
                player->handleStateChange(state,payload);
                break;
            }
#endif
            status = OK;
        }
    }

    WK_EXIT_DBG();
}

static void appStateChangeClbk(STATE_CHANGE_TRANSITION state, void* payload)
{
    WK_ENTRY_DBG();

    EvoMediaGlue::handleAppStateChange(state, payload);
    WK_EXIT_DBG();
}


#include "moc_EvoMediaGlue.cpp"

