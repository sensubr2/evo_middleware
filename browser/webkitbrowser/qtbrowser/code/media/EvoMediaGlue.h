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
*  File Name           :  EvoMediaGlue.h
*  Author              :
*
*  Description         :
*
******************************************************************************/
#ifndef __EVOMEDIAGLUE_H__
#define __EVOMEDIAGLUE_H__

#include <stdio.h>
#include <limits>

#ifdef __cplusplus
extern "C" {
#endif
#include "type.h"
#include "device.h"

#include "xtv1_037.h"

#include "wkcfg.h"
#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiplay.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apievent.h"
#include "apiprov.h"
#include "apidld.h"
#include "locator.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apierror.h"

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
#include "mediaplayer.h"
#ifdef __cplusplus
}
#endif

#include <QMap>
#include <QStringList>
#include "qtwebkitglue.h"


#ifdef ENABLE_QT5
#define MhapVideoTagPlayer                      LegacyVideoTagPlayer
#define MhapTimeRange                           LegacyVideoTagPlayerTimeRange
#define MHAP_QTWEBKITGLUE_ParamTable_t          MP_LEGACY_QTWEBKITGLUE_ParamTable_t
#define MHAP_QTWEBKITGLUE_VERSION               MP_LEGACY_QTWEBKITGLUE_VERSION
#define MHAP_QTWEBKITGLUE_CreateVideoTagPlayer  MP_LEGACY_QTWEBKITGLUE_CreateVideoTagPlayer
#define MHAP_QTWEBKITGLUE_SupportedMimeTypes    MP_LEGACY_QTWEBKITGLUE_SupportedMimeTypes
#define MHAP_QTWEBKITGLUE_SupportsType          MP_LEGACY_QTWEBKITGLUE_SupportsType
#define MHAP_QTWEBKITGLUE_Log                   MP_LEGACY_QTWEBKITGLUE_Log
#define qtwebkitglue_registerOpenMHA            qtwebkitglue_registerLegacyVideoTagPlayer
#endif /* ENABLE_QT5 */

#define INVALID_CONTEXT_ID             (0XFFFF)
#define INVALID_SESSION_ID             (0xFFFFFFFF)
#define INVALID_PLAYER_INSTANCE        (NULL)

namespace Position {
    enum {
        Begining,
        Current,
        End
    };
}

namespace State {
    enum {
        Connecting,
        Buffering,
        Playing,
        Stopped,
        InActive = Stopped,
        Paused,
        Starting,
        Error
    };
}

namespace Error {
    enum  {
        None,
        Network,
        NoContent,
        Decode,
        Format,
        System
    };
}

class EvoMediaPlayer;

class ContextInfo {

public:
#ifdef FEATURE_PCM_PLAYER_SUPPORT
    ContextInfo() { };
    ~ContextInfo() { };
    bool m_isMain;
    QMap<MEDIAPLAYER_SESSION_HANDLE, EvoMediaPlayer*> m_playerMap;
#else
    ContextInfo(): m_player(INVALID_PLAYER_INSTANCE)
                  , m_sessionId(INVALID_SESSION_ID) { };
    ~ContextInfo() { };
    bool m_isMain;
    EvoMediaPlayer* m_player;
    MEDIAPLAYER_SESSION_HANDLE m_sessionId;
#endif
};

class EvoMediaGlue : public QObject {

    Q_OBJECT

public:
    // Initialize & Terminate
    static EvoMediaGlue* getInstance();
    static void destroyInstance();

    // Map Management Interfaces
    static CONTEXT_ID getContextId(bool);
    static bool setPlayerDetails(CONTEXT_ID, EvoMediaPlayer*, MEDIAPLAYER_SESSION_HANDLE);
#ifdef FEATURE_PCM_PLAYER_SUPPORT
    static bool clearPlayerDetails(CONTEXT_ID,MEDIAPLAYER_SESSION_HANDLE);
    static void clearContextDetails(CONTEXT_ID);
#endif

    // Glue Functions
    static MhapVideoTagPlayer* createMediaPlayer();
    static QStringList getSupportedMimeTypes();
    static CodecSupport isCodecSupported(QString, QString);
    static void log(int, const char *);

    // Platform Callback
    static void platformCallback(MEDIAPLAYER_CLIENT_HANDLE, MEDIAPLAYER_NOTIFY_PAYLOAD*);

    // Handle Page transitions
    static void handlePageTransitions();

    // To handle Video config change
    static STATUS handleVideoRunningStatus(BOOLEAN isSync, ULONG xConnection);

    // To handle App State Change Notification
    static void handleAppStateChange(STATE_CHANGE_TRANSITION state, void* payload);


private:
    Q_SIGNAL void notifyMediaEvent(MEDIAPLAYER_CLIENT_HANDLE, MEDIAPLAYER_NOTIFY_PAYLOAD);
    Q_SLOT void handleMediaEvent(MEDIAPLAYER_CLIENT_HANDLE, MEDIAPLAYER_NOTIFY_PAYLOAD);
    Q_SIGNAL void notifyVideoConfigChange(unsigned long);
    Q_SLOT void handleVideoConfigChange(unsigned long);
    Q_SIGNAL void notifyAppStateChange(STATE_CHANGE_TRANSITION,void*);
    Q_SLOT void handleAppStateChangeNotification(STATE_CHANGE_TRANSITION,void*);

    bool getPlayerDetails(CONTEXT_ID, EvoMediaPlayer**, MEDIAPLAYER_SESSION_HANDLE*);
    bool initializeWkGlue();
    bool initializePlatform();

    void updatePlayerState(EvoMediaPlayer*, MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA);
    void updatePlayerPosition(EvoMediaPlayer*, MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA);
    void updatePlayerSpeed(EvoMediaPlayer*, MEDIAPLAYER_NOTIFY_SPEED_CHANGE_DATA);
    void updatePlayerNetworkState(EvoMediaPlayer*, MEDIAPLAYER_NOTIFY_NETWORK_STATUS_DATA);

    EvoMediaGlue();

    QMap<CONTEXT_ID, ContextInfo*> m_playerInfo;
    MEDIAPLAYER_CLIENT_HANDLE m_platformHandle;
    static EvoMediaGlue* m_self;
};

#ifdef __cplusplus
extern "C" {
#endif
/* Handling of component status event from Engine */
STATUS handleComponentStatus(void* payload, BOOLEAN isSync);
#ifdef __cplusplus
}
#endif

#endif /* __EVOMEDIAGLUE_H__ */
