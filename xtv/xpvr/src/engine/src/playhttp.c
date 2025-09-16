/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name       :             playhttp.c
  Originated by      : Ruchid           On  : 2017-01-09
  $Version          :           $$From:                $$By:                 $
  ==============================================================================
  \Implementation Details:
           This module is responsible for management of the PSC actions done for
           http playback and of the states the program goes through during the
           playback time.Per each playback session, a separate object is created,
           which stores the relevant data for the playback and the state - machine
           of the event. A playback session is identified by program id + destination.
\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include "pvr_common.h"
/* project include files */
#include "xinfo.h"
#include "ctlg.h"
#include "fsm.h"
#include "event.h"
#include "xca.h"
#include "pscca.h"
#include "pvr.h"
#include "rcm.h"
#include "tv_core.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "playhttp.h"
#include "pvp_playhttp.h"
#include "hnsm_api.h"
#include "apitype.h"
#include "rb.h"
#include "apisienq.h"
#include "xmalloc.h"
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
#include "meta_sublicense_index.h"
#endif

#define UPPER_16(no)    ((no>>16)&0x0000ffff)
#define LOWER_16(no)    (no&0x0000ffff)

/******************************************************************************\
\Definitions
\******************************************************************************/
typedef XULONG PLAYHTTP_SESSION_ID;

/* Playback http streaming  session structure for every playback*/
        typedef struct PLAYHTTP_SESSION_ {
        XBOOL IsInUse;                                         /* Whether the module is active or not */
        XLOCATOR_EVENT eventLocator;
        XPROGRAM_ID srcProgId;                                 /* Program ID of recording which is going to be streamed to IpClient */
        XPROGHANDLE progHandle;                                /* To avoid fetching every time from cataog, store it permenantly */
        XCATHANDLE catHandle;                                  /* Same as above */
        XUCHAR fileName [PSC_MAX_FILE_NAME];                    /* Full path of the file to be streamed to IPClient */
        XUCHAR fullPathName [XFILE_FULL_PATH_NAME_MAX_LEN];    /* playback full path name (including drive letter) */
        XPVR_DRIVE_HANDLE driveHandle;
        CONTEXT_ID contextId;                                  /* To context in which the content  should be streamed */
        XCONNECTION xcon;                                      /* XCONNECTION ID of playhttp streaming chain */
        PLAYER_STOP_MODE stopMode;                             /* After playback is ended how the presentation should be */
        XLOCATOR src;                                          /* Source locator of source program ID */
        XLOCATOR dest;                                         /* Destination locator */
        /* State machine */
        XLONG playerUniqueId;                                  /* Unique ID passed  from Uplayer*/
        XHANDLE fsm;                                           /* Handle of the state machine that manages playback */
        XULONG hnsmsSessionHdl;                                /* Handle of the  HNSM session */
        XLONG stopError;
        XULONG stopReason;                                     /* The reason for requesting the playback stop */
        XULONG partialStreamingProgId;
        CU_CONTENT_TYPE contentType;                           /* For EBR or RB */
        RB_HANDLE rbHandle;
        XBOOL isPartialStreaming;
        XDURATION startOffsetInMs;
        XDURATION endOffsetInMs;
        XBOOL isGrowing;                                       /* Used to denote whether the requested streaming content is growing one or non-growing one.
                                                                  In case of live streaming, growing_status will be 1
                                                                  In case of recorded content streaming, growing status will be 0 */
        XLONG speed;
        XBOOL isRBStopRequested;                               /* To check if Rb stop of livehttp plugin is requested or not */
        PLAYER_ERROR_REASON playerErrorReason;                 /* Error code for playback failure */
        XULONG position;                                       /* Position from where content should be played */
        } PLAYHTTP_SESSION;

/* PlayHttp streaming FSM states */
typedef enum E_PLAYHTTP_INT_ST_ {
    E_PLAYHTTP_INT_ST_NONE,                   /* Default state */
    E_PLAYHTTP_INT_ST_STARTING,               /* ALLOCATING RESOURCES  */
    E_PLAYHTTP_INT_ST_CONFIGURING,            /* Request panel to configure xconnection and move to wait for core callback */
    E_PLAYHTTP_INT_ST_STARTING_RUN,           /* After panel configuration is success proceed to panel run and wait for panel run callback */
    E_PLAYHTTP_INT_ST_RUNNING,                /* Received callback for RUN request and entered in to RUN state */
    E_PLAYHTTP_INT_ST_STOPPING_RB,            /* Stopping Rb created by livehttp pluging */
    E_PLAYHTTP_INT_ST_CLEANING_UP_RB,         /* Cleanedup Rb created by livehttp pluging */
    E_PLAYHTTP_INT_ST_FATAL,                  /* Received some error from core (irrecoverable) */
    E_PLAYHTTP_INT_ST_STOPPING,               /* Stop request received ask core to stop the xconnection */
    E_PLAYHTTP_INT_ST_RELEASING,              /* Stop completed ask core to free the xconnection */
} E_PLAYHTTP_INT_STATES;

/* Possible state machine inputs */
typedef enum E_PLAYHTTP_INP_ {
    E_PLAYHTTP_INP_NEW_REQUEST,               /* Start new playhttp streaming functionality */
    E_PLAYHTTP_INP_PANEL_CONFIGURED,          /* Panel configured successfully and move to run state */
    E_PLAYHTTP_INP_RUNNING,                   /* Callback for run request received and entered in to RUNNING state*/
    E_PLAYHTTP_INP_STOP_REQUEST,              /* Stop the playhttp streaming activity. Request core to stop the xconnection */
    E_PLAYHTTP_INP_STOPPED,                   /* Callback for stop request received and proceed to free the xconnection */
    E_PLAYHTTP_INP_WARNING,                   /* Warning raised */
    E_PLAYHTTP_INP_OFFSET_REACHED,            /* Either beginning of file or end of file reached */
    E_PLAYHTTP_INP_RELEASED,                  /* playhttp streaming XCONNECTION released and core callback received */
    E_PLAYHTTP_INP_RB_STOPPED,                /* To Stop Rb */
    E_PLAYHTTP_INP_RB_CLEANED_UP,             /* Cleanup RB files */
    E_PLAYHTTP_INP_FATAL                      /* Last/invalid input */
} E_PLAYHTTP_INPUT;

typedef enum E_PLAYHTTP_MSG_TYPE_ {
    E_PLAYHTTP_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_PLAYHTTP_MODULE_RANGE_START   /* message containing FSM input */
} E_PLAYHTTP_MSG_TYPE;

/* Illegal session identifier */
#define PLAYHTTP_SESSION_ID_ILLEGAL 0

/* Parts of a message sent to the transfer Module */
#define PLAYHTTP_MSG_TYPE XTYPE             /* The TYPE of message being sent to the playhttp streaming session */
#define PLAYHTTP_INSTANCE_HANDLE info.l[1]  /* The ID of the Transfer session to playhttp streaming the message */
#define PLAYHTTP_MSG_FSM_INPUT info.s[1]    /* The input to be sent to the the playhttp streaming session's FSM */
#define ASSERT_STAT        (XDEBUG_ASSERT (stat == X_OK));

#define PHTTP_LOCK()    {\
                if (stat == X_OK) \
                {\
                    lock_stat = PlayHttpLock ();\
                    stat = lock_stat;\
                }\
                }

#define PHTTP_UNLOCK() {\
                if (lock_stat == X_OK)\
                {\
                    lock_stat = PlayHttpUnlock ();\
                    if (stat == X_OK) \
                    {\
                        stat = lock_stat;\
                    }\
                }\
            }
/*Uplayer param*/
/* Playback streaming sessions */
static PLAYHTTP_SESSION playHttpSessions[PLAYHTTP_MAX_HANDLES_NUM];

static PLAYER_PLUGIN_PARAMS playHttpPlayerParam = { NULL };
/*  Module initialization variable */
static XBOOL isPlayHttpModuleInitialized = XFALSE;
static XLONG playHttpNoOfSessionsInUse = 0;

/******************************************************************************\
  \Function prototypes
\******************************************************************************/
PRVFUNC STATUS PlayHttpStart (PLUGIN_SESSION_START_PARAM* startParam, PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS PlayHttpStartSession (_in_ PLAYHTTP_SESSION *this );
PRVFUNC STATUS PlayHttpAllocateSession (_in_ PLUGIN_SESSION_START_PARAM* startParam, _out_ PLAYHTTP_SESSION **playHttpSession, _out_ XBOOL *pIsNew );
PRVFUNC XSTATUS PlayHttpInitializeEntry ( _in_ PLAYHTTP_SESSION *this,PLUGIN_SESSION_START_PARAM* startParam);
PRVFUNC STATUS PlayHttpStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stopMode, _in_ ULONG stopReason);
PRVFUNC XSTATUS PlayHttpFree (_in_ PLAYHTTP_SESSION * this);
PRVFUNC XSTATUS PlayHttpLock (void);
PRVFUNC XSTATUS PlayHttpUnlock (void);
PRVFUNC XSTATUS PlayHttpHandleXconnChanged (_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS PlayHttpSendMessage (_in_  XMSG *pMsg);
PRVFUNC XSTATUS PlayHttpFSMInput ( _in_ PLAYHTTP_SESSION * this, _in_ E_PLAYHTTP_INPUT fsmInput, _in_ XBOOL isAsync);
PRVFUNC void PlayHttpConfigureConnection (PLAYHTTP_SESSION *this);
PRVFUNC void PlayHttpRunConnection (PLAYHTTP_SESSION *this);
PRVFUNC void PlayHttpHandleRunning (PLAYHTTP_SESSION *this);
PRVFUNC void PlayHttpHandleStopRequest (PLAYHTTP_SESSION *this);
PRVFUNC void PlayHttpHandleFatalErrorInRun (PLAYHTTP_SESSION *this);
PRVFUNC void PlayHttpReleaseConnection (PLAYHTTP_SESSION *this);
PRVFUNC void PlayHttpHandleFatalErrorInStopping (PLAYHTTP_SESSION *this);
PRVFUNC void PlayHttpCleanup (PLAYHTTP_SESSION *this);
PRVFUNC STATUS PlayHttpConvertXstatusToPstatus (XSTATUS xStat);
PRVFUNC XSTATUS PlayHttpTurnHDDOn (PLAYHTTP_SESSION * this);
PRVFUNC XSTATUS PlayHttpTurnHDDOff (PLAYHTTP_SESSION *this );
PRVFUNC STATUS PlayHttpSetSpeed (PLAYER_SESSION_HANDLE pHandle,LONG speed);
PRVFUNC XSTATUS PlayHttpGetFSMState( _in_ PLAYHTTP_SESSION *this,
                                                  _out_ E_PLAYHTTP_INT_STATES *pInternal_play_state );
PRVFUNC XSTATUS PlayhttpHandleDrmLicenseChanged  ( _in_ E_PSC_EVENT event,
                                                      _in_ PSC_EVENT_DATA *pEventData );
PRVFUNC XSTATUS PlayHttp_ExecuteCommand( PLAYER_SESSION_HANDLE pHandle, PLAYER_COMMAND cmd, void *cmd_data);
PRVFUNC void PlayHttpHandleStoppingRB(_in_out_ PLAYHTTP_SESSION *this);
PRVFUNC void PlayHttpHandleCleaningUpRB(_in_out_ PLAYHTTP_SESSION *this);
PRVFUNC XSTATUS PlayHttpHandleRBEvent(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS PlayHttpGetFromPlayHandle( _in_ PLAYHTTP_HANDLE playHttp_handle,
                                       _out_ PLAYHTTP_SESSION **playHttp_session);

extern STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time);    /* To remove warnings */
extern META_STATUS MetaSrvGetSubLicenseByDir(META_FILE_DIR          directoryHandle,
                                      META_TIME              playPosition,
                                      SUBLICENSE_ASSIGNMENT *pAssignment);
extern XSTATUS PANEL_GetEntryByXCon(_in_ XCONNECTION xcon, _out_ XUSHORT* pCon_entry);

PUBFUNC STATUS PlayHttpGetPosition(_in_  _in_  PLAYER_SESSION_HANDLE pHandle,
                                             _out_ XLONG  *pPosition_in_ms);
PUBFUNC XSTATUS PlayHttpGetDuration(_in_ PLAYER_SESSION_HANDLE pHandle, _out_ XLONG  *pDuration);

PRVFUNC void PlayHttpHandleEnded(_in_out_ PLAYHTTP_SESSION *this);
PRVFUNC XSTATUS PlayHttpSendNotify(	_in_ PLAYHTTP_SESSION *this,
                                    _in_ E_PSC_EVENT psc_event,
                                    _in_ XBOOL is_another_on_xcon);

/***********************************************************/
/* Definitions for Debug printouts */
/* File name */
XDEBUG_DEFINE_FILE("PLAYHTTP", PVR)
/******************************************************************************\
  \Static Variables
\******************************************************************************/

/* Content streaming state machine */
static FSM_ENTRY PlayHttpEntries[] = {

    E(  E_PLAYHTTP_INT_ST_NONE,
        E_PLAYHTTP_INP_NEW_REQUEST,
        E_PLAYHTTP_INT_ST_CONFIGURING,
        (FSM_ACTION) PlayHttpConfigureConnection ),

    E(  E_PLAYHTTP_INT_ST_CONFIGURING,
        E_PLAYHTTP_INP_PANEL_CONFIGURED,
        E_PLAYHTTP_INT_ST_STARTING_RUN,
        (FSM_ACTION) PlayHttpRunConnection ),

    E(  E_PLAYHTTP_INT_ST_CONFIGURING,
        E_PLAYHTTP_INP_FATAL,
        E_PLAYHTTP_INT_ST_NONE,
        (FSM_ACTION) PlayHttpCleanup ),

    E(  E_PLAYHTTP_INT_ST_CONFIGURING,
        E_PLAYHTTP_INP_STOP_REQUEST,
        E_PLAYHTTP_INT_ST_NONE,
        (FSM_ACTION) PlayHttpCleanup ),

    E(  E_PLAYHTTP_INT_ST_STARTING_RUN,
        E_PLAYHTTP_INP_FATAL,
        E_PLAYHTTP_INT_ST_FATAL,
        (FSM_ACTION) PlayHttpHandleFatalErrorInRun ),

    E(  E_PLAYHTTP_INT_ST_STARTING_RUN,
        E_PLAYHTTP_INP_STOP_REQUEST,
        E_PLAYHTTP_INT_ST_RELEASING,
        (FSM_ACTION) PlayHttpReleaseConnection ),

    E(  E_PLAYHTTP_INT_ST_STARTING_RUN,
        E_PLAYHTTP_INP_RUNNING,
        E_PLAYHTTP_INT_ST_RUNNING,
        (FSM_ACTION) PlayHttpHandleRunning ),

    E(  E_PLAYHTTP_INT_ST_RUNNING,
        E_PLAYHTTP_INP_STOP_REQUEST,
        E_PLAYHTTP_INT_ST_STOPPING,
        (FSM_ACTION) PlayHttpHandleStopRequest ),

    E(  E_PLAYHTTP_INT_ST_FATAL,
        E_PLAYHTTP_INP_STOP_REQUEST,
        E_PLAYHTTP_INT_ST_RELEASING,
        (FSM_ACTION) PlayHttpReleaseConnection ),

    E(  E_PLAYHTTP_INT_ST_RUNNING,
        E_PLAYHTTP_INP_FATAL,
        E_PLAYHTTP_INT_ST_FATAL,
        (FSM_ACTION) PlayHttpHandleFatalErrorInRun ),

    E(  E_PLAYHTTP_INT_ST_STOPPING,
        E_PLAYHTTP_INP_STOPPED,
        E_PLAYHTTP_INT_ST_RELEASING,
        (FSM_ACTION) PlayHttpReleaseConnection ),

    E(  E_PLAYHTTP_INT_ST_STOPPING,
        E_PLAYHTTP_INP_FATAL,
        E_PLAYHTTP_INT_ST_RELEASING,
        (FSM_ACTION) PlayHttpHandleFatalErrorInStopping ),

    E(  E_PLAYHTTP_INT_ST_RELEASING,
        E_PLAYHTTP_INP_FATAL,
        E_PLAYHTTP_INT_ST_RELEASING,
        (FSM_ACTION) NULL ),

    E(  E_PLAYHTTP_INT_ST_RELEASING,              /* state */
        E_PLAYHTTP_INP_RELEASED,                  /* input */
        E_PLAYHTTP_INT_ST_STOPPING_RB,            /* new state */
        (FSM_ACTION)PlayHttpHandleStoppingRB),    /* action */

    E(  E_PLAYHTTP_INT_ST_STOPPING_RB,            /* state */
        E_PLAYHTTP_INP_RB_STOPPED,                /* input */
        E_PLAYHTTP_INT_ST_CLEANING_UP_RB,         /* new state */
        (FSM_ACTION)PlayHttpHandleCleaningUpRB),  /* action */

    E(  E_PLAYHTTP_INT_ST_CLEANING_UP_RB,         /* state */
        E_PLAYHTTP_INP_RB_CLEANED_UP,             /* input */
        E_PLAYHTTP_INT_ST_NONE,                   /* new state */
        (FSM_ACTION)PlayHttpCleanup),             /* action */
};

PUBFUNC XBOOL PlayHttp_IsInUse (_in_ XCONNECTION xconn )
{
    XDEBUG_DEFINE_FUNC("PlayHttp_IsInUse")
    XSTATUS     stat = X_OK;
    XSTATUS     lock_stat = X_ERROR;
    XBOOL inuse = XFALSE;
    XUCHAR indx;
    PHTTP_LOCK();
    /* Locate object according to Xconnection ID */
    XDEBUG_LOW_REPORT_1 (0u, "Input Xconn.xcon=[%d]", xconn );
    for (indx = 0; indx < PLAYHTTP_MAX_HANDLES_NUM; indx ++)
    {
        XDEBUG_LOW_REPORT_3 (0u, "playHttpSessions[%d].xcon=[%d] IsInUse=[%d]", indx, playHttpSessions[indx].xcon, playHttpSessions[indx].IsInUse );
        if(playHttpSessions[indx].IsInUse && (playHttpSessions[indx].xcon ==xconn))
        {
            inuse = XTRUE;
            break;
        }
    }
    XDEBUG_HIGH_REPORT_1(0u,": End inuse:%d", inuse);
    PHTTP_UNLOCK();
    return inuse;
}

PUBFUNC XSTATUS PlayHttp_Init (void)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_Init")

    XSTATUS stat = X_OK;
    FSM_INIT init; /* FSM initialization structure */
    XUSHORT indx;

    if(isPlayHttpModuleInitialized==XFALSE)
    {
        XDEBUG_LOW_REPORT_0(0u,": FIRST PLAYHTTP_INIT IN PVR MODE");
        /* Initialize the streaming instances to null values. */
        memset(playHttpSessions, 0, sizeof(PLAYHTTP_SESSION) * PLAYHTTP_MAX_HANDLES_NUM);
        /* Set the common parts of the FSM Initialization for all sessions. */
        memset( &init, 0, sizeof(FSM_INIT));
        init.num_entries = XELEMENTS(PlayHttpEntries);
        init.entries = PlayHttpEntries;
        strcpy ((char *)init.name, "PLAYHTTP_FSM" );
        for (indx = 0; indx < PLAYHTTP_MAX_HANDLES_NUM; indx++)
        {
            init.data = (void *)(&(playHttpSessions[indx]));
            playHttpSessions[indx].fsm = FSM_Init(&init);
        }
        playHttpNoOfSessionsInUse = 0;
        /*Register the play http plugin with unified player*/
        playHttpPlayerParam.fp_player_start = PlayHttpStart;
        playHttpPlayerParam.fp_player_stop = PlayHttpStop;
        playHttpPlayerParam.fp_player_setspeed = PlayHttpSetSpeed;
        playHttpPlayerParam.fp_player_setposition = PlayHttpSetPosition;
        playHttpPlayerParam.fp_player_setconfig = NULL;
        playHttpPlayerParam.fp_player_getspeed = NULL;
        playHttpPlayerParam.fp_player_getposition = PlayHttpGetPosition;
        playHttpPlayerParam.fp_player_getconfig = NULL;
        playHttpPlayerParam.fp_player_execute_cmd = PlayHttp_ExecuteCommand;
        playHttpPlayerParam.fp_player_getduration = PlayHttpGetDuration;
        stat = PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_PLAY_TO_HTTP, &playHttpPlayerParam );
        if( stat== PLAYER_STATUS_OK )
        {
            isPlayHttpModuleInitialized = XTRUE;
        }
        XDEBUG_LOW_REPORT_2 (0u, "PlayHttp ModuleInitialized:%d stat:%d", isPlayHttpModuleInitialized, stat );
    }
    else
    {
        XDEBUG_ERROR_0(0u,"PlayHttp streaming module is already initialized");
        stat= PLAYER_STATUS_OK;
    }
    XDEBUG_HIGH_REPORT_1(0u,": End Stat:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PlayHttp_Term ( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason )
{
    XDEBUG_DEFINE_FUNC("PlayHttp_Term")
    XULONG ticksPerTenthSec = 0;
    XBOOL pendingStop = XTRUE;
    XSTATUS stat = X_OK;
    XUSHORT indx = 0;
    ULONG stopReason = PLAYER_ERROR_REASON_USER_REQUESTED;


    if(isPlayHttpModuleInitialized == XTRUE)
    {
        ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;
        /* Issue stop for all sessions, and wait until all sessions have stopped. */
        while (pendingStop == XTRUE)
        {
            pendingStop = XFALSE;
            for (indx = 0 ; indx < PLAYHTTP_MAX_HANDLES_NUM; indx++)
            {
                if(playHttpSessions[indx].IsInUse)
                {
                    pendingStop = XTRUE;
                    if(StopRecReason==E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED)
                    {
                        stopReason = PLAYER_ERROR_REASON_DEVICE_ACTIVITY_STOPPED;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE)
                    {
                        stopReason = PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_THERMAL_SHUTDOWN)
                    {
                        stopReason = E_XREC_WARN_REASON_THERMAL_SHUTDOWN;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_STOPPED_FOR_SCANNING)
                    {
                        stopReason = PLAYER_ERROR_REASON_STOPPED_FOR_SCANNING;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_CARD_REMOVED)
                    {
                        stopReason = PLAYER_ERROR_REASON_CARD_REMOVED;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_FEATURE_DISABLED)
                    {
                        stopReason = PLAYER_ERROR_REASON_FEATURE_DISABLED;
                    }
                    else if(StopRecReason==E_XREC_ERR_REASON_REQUESTED)
                    {
                        stopReason = PLAYER_ERROR_REASON_USER_REQUESTED;
                    }
                    PlayHttpStop((PLAYER_SESSION_HANDLE)&playHttpSessions[indx], PLAYER_STOP_MODE_DEFAULT, stopReason);
                    XDEBUG_LOW_REPORT_1(0u,"Stopping PlayHttp Session = [%d]", &playHttpSessions[indx]);
                }
            }
            if(pendingStop == XTRUE)
                X_NDS_OS_Time_Delay(ticksPerTenthSec);
        }
        if(IsTerm==XTRUE)
        {
            /*Unregister the Play Http plugin with unfied player*/
            if(stat == X_OK)
               stat = (XSTATUS)PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_CONTENT_STREAMING);
            /* Clear finite state machines for all sessions. */
            for( indx = 0; indx < PLAYHTTP_MAX_HANDLES_NUM; indx++ )
            {
                if( 0 != playHttpSessions[ indx ].fsm ) {
                   FSM_Term( playHttpSessions[ indx ].fsm );
                   playHttpSessions[ indx ].fsm = 0;
                }
            }
            if(stat == X_OK)
            {
                playHttpNoOfSessionsInUse = 0;
                isPlayHttpModuleInitialized = XFALSE;
            }
        }
        XDEBUG_LOW_REPORT_1(0u,"PlayHttp module is terminated with status = [%d]",stat);
    }
    else
    {
        XDEBUG_ERROR_0(0u,"Module is already terminated");
        stat = X_OK;
    }
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PlayHttp_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_Notify")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    PHTTP_LOCK();
    if (stat == X_OK) {
        switch (event) {
            case  E_PSC_EVENT_XCON_PLAYHTTP_CREATED:
            case  E_PSC_EVENT_XCON_PLAYHTTP_DESTROYED:
            case  E_PSC_EVENT_XCON_PLAYHTTP_START:
            case  E_PSC_EVENT_XCON_PLAYHTTP_STOPPED:
            case  E_PSC_EVENT_XCON_PLAYHTTP_WARNING:
            case  E_PSC_EVENT_XCON_PLAYHTTP_ERROR:
            case  E_PSC_EVENT_XCON_PLAYHTTP_BOF:
            case  E_PSC_EVENT_XCON_PLAYHTTP_EOF:
            {
                stat = PlayHttpHandleXconnChanged (event, pEventData);
            }
            break;

            #ifdef XTVSER_FEATURE_PVR_WITH_DRM
            case E_PSC_EVENT_DRM_LICENSE_UPDATE:
                stat = PlayhttpHandleDrmLicenseChanged(event, pEventData);
                break;
            #endif

            case E_PSC_EVENT_RB_STOPPED:
                stat = PlayHttpHandleRBEvent(event, pEventData);
                break;

            default:
                break;
        }
    }

    PHTTP_UNLOCK();
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PlayHttp_ReceiveMsg (_in_  XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_ReceiveMsg")
    XSTATUS stat = X_OK;
    XSTATUS	lock_stat = X_ERROR;
    PLAYHTTP_SESSION *this = XNULL;
    PHTTP_LOCK();
    this = (PLAYHTTP_SESSION *) msg->PLAYHTTP_INSTANCE_HANDLE;
    if (stat == X_OK)
    {
        switch (msg ->PLAYHTTP_MSG_TYPE)
        {
            case E_PLAYHTTP_MSG_TYPE_FSM:
                stat = PlayHttpFSMInput (this, msg ->PLAYHTTP_MSG_FSM_INPUT, XFALSE);
                break;
            default:
                XDEBUG_ASSERT_ZERO ("Unknown message type");
                break;
        }
    }
    PHTTP_UNLOCK();
    return stat;
}

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS PlayHttp_GetLicense( _in_ XCONNECTION xcon, _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_GetLicense")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XUCHAR index = 0;
    XCATHANDLE catHandle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
    PLAYHTTP_SESSION *this = NULL;
    XUCHAR *license = NULL;
    XBIGDATA licenseData;
    SUBLICENSE_ASSIGNMENT subLicenseAssignment;
    XDATA sublicenseData;
    XUCHAR subLicense[MAX_DRM_SUB_LICENSE_LEN];
    META_TIME playPosition;
    XPROGRAM_ID prog_id;

    PHTTP_LOCK();
    for (index = 0; index < PLAYHTTP_MAX_HANDLES_NUM; index ++)
    {
        if(playHttpSessions[index].IsInUse && (playHttpSessions[index].xcon==xcon))
        {
            this = &playHttpSessions[index];
        }
    }

    if ( this == NULL )
    {
        stat = XSTATUS_NO_MATCH;
    }

    if ( stat == X_OK )
    {
        stat = PVR_GetCatalogHandle(&catHandle);
    }

    if ( stat == X_OK )
    {
        if ( this->contentType == CU_CONTENT_TYPE_PVR )
        {
            stat = XCATALOG_FindById( catHandle, &progHandle, this->srcProgId );
        }
        else
        {
            stat = RB_GetProgram( this->rbHandle, &prog_id);
            if(stat == X_OK)
            {
                stat = XCATALOG_FindById(catHandle,&progHandle,prog_id);
            }
         }
    }
    XDEBUG_LOW_REPORT_3 ( 0u, "catalog handle:%d progHandle:%d prog_id:%d", catHandle, progHandle ,prog_id);

    if ( stat == X_OK )
    {
        /*Fetch the License from License.dat from XTVFS*/
        if (NULL != (xconn_ext_info->INFO.drm_info.drm_license_blob))
        {
            license = (XUCHAR *)xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
            if (license != NULL)
            {
                licenseData.data = license;
                licenseData.length = MAX_DRM_LICENSE_LEN;
                stat = XPVR_GetLicenseData(catHandle, progHandle, licenseData.data, &licenseData.length);

                if (stat == X_OK)
                {
                    XDEBUG_LOW_REPORT_2 ( 0u, "LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );
                    if (licenseData.length > MAX_DRM_LICENSE_LEN)
                    {
                        XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid LICENSE_BLOB length! rounded off to MAX" );
                        licenseData.length = MAX_DRM_LICENSE_LEN;
                    }
                    memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,licenseData.data,licenseData.length);
                    xconn_ext_info->INFO.drm_info.drm_license_blob_length = (XULONG)licenseData.length;
                }
                xcfree(license);
            }
            else
            {
                XDEBUG_LOW_REPORT_0 ( 0u, "error! xcalloc fails..." );
                return X_ERROR;
            }
        }
        else
        {
            stat = XSTATUS_NULL_POINTER;
        }
        /*Fetch the Sub license from MDI, if MDI fails then try to Fetch sublicense entry from Catalog**/
        if ((NULL != (xconn_ext_info->INFO.drm_info.drm_sublicense_index)) && (stat == X_OK))
        {
            subLicenseAssignment.pData = subLicense;
            subLicenseAssignment.data_length = MAX_DRM_SUB_LICENSE_LEN;
            XI64SetLong(&playPosition,0x00,0x00);
            stat = MetaSrvGetSubLicenseByDir((META_FILE_DIR)(this->fullPathName), playPosition, &subLicenseAssignment);
            if (stat == X_OK)
            {
                if (subLicenseAssignment.data_length > MAX_DRM_SUB_LICENSE_LEN)
                {
                    XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                    subLicenseAssignment.data_length = MAX_DRM_SUB_LICENSE_LEN;
                }
                memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,subLicenseAssignment.pData,subLicenseAssignment.data_length);
                xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)subLicenseAssignment.data_length;
            }
            /*TO DO : In future we need to remove this part of code and
                Once MDI expose the APP to Set and Get both license and Sublicense in finalize*/
            else
            {
                sublicenseData.data = (XUCHAR *) &subLicense;
                sublicenseData.length = MAX_DRM_SUB_LICENSE_LEN;
                /*Try to Fetch sublicense entry from Catalog*/
                stat = XCATALOG_GetPropData(catHandle,progHandle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&sublicenseData);
                XDEBUG_LOW_REPORT_2 ( 0u, "SUB_LICENSE_BLOB stat:%d len:%d", stat, sublicenseData.length );
                if (stat == X_OK)
                {
                    if (sublicenseData.length > MAX_DRM_SUB_LICENSE_LEN)
                    {
                        XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                        sublicenseData.length = MAX_DRM_SUB_LICENSE_LEN;
                    }
                    memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,sublicenseData.data,sublicenseData.length);
                    xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)sublicenseData.length;
                }
            }
        }
        else
        {
            stat = XSTATUS_NULL_POINTER;
        }
    }

    PHTTP_UNLOCK();
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    return stat;
}

/*Getting the content encryption type property for the catalog entries while playback*/
PUBFUNC XSTATUS PlayHttp_GetEncryptionType(_in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_GetEncryptionType")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    PLAYHTTP_SESSION *this = NULL;
    XUCHAR index = 0;
    XCATHANDLE catHandle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
    XCONTENT_ENCRYPTION_TYPE encryptionType = XCONTENT_ENCRYPTION_TYPE_UNDEF;
    XPROGRAM_ID prog_id;

    PHTTP_LOCK();
    for (index = 0; index < PLAYHTTP_MAX_HANDLES_NUM; index ++)
    {
        if(playHttpSessions[index].IsInUse && (playHttpSessions[index].xcon==xcon))
        {
            this = &playHttpSessions[index];
        }
    }

    if (this == NULL)
    {
        stat = XSTATUS_NO_MATCH;
    }
    if (stat == X_OK)
    {
        stat = PVR_GetCatalogHandle(&catHandle);
    }
    if (stat == X_OK)
    {
        if (this->contentType == CU_CONTENT_TYPE_PVR)
        {
            stat = XCATALOG_FindById(catHandle, &progHandle, this->srcProgId);
        }
        else
        {
            stat = RB_GetProgram( this->rbHandle, &prog_id);
            if(stat == X_OK)
            {
                stat = XCATALOG_FindById(catHandle,&progHandle,prog_id);
            }
        }
    }

    XDEBUG_LOW_REPORT_3 ( 0u, "catalog handle:%d progHandle:%d prog_id:%d", catHandle, progHandle ,prog_id);
    if (stat == X_OK)
    {
        stat = XCATALOG_GetPropChar(catHandle, progHandle, E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE, (XUCHAR*)&encryptionType);

        XDEBUG_LOW_REPORT_2 ( 0u, "encryptionType stat:%d type:%d", stat, encryptionType );
        if (stat == X_OK)
        {
            xconn_ext_info->INFO.program.prog_info.encryption_type = encryptionType;
        }
        else
        {
            XDEBUG_LOW_REPORT_1 ( 0u, "ERROR for E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE stat:%d", stat );
        }
    }
     PHTTP_UNLOCK();
     XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
     return stat;
}

PRVFUNC XSTATUS PlayhttpHandleDrmLicenseChanged  ( _in_ E_PSC_EVENT event,
                                                      _in_ PSC_EVENT_DATA *pEventData )
{
    XDEBUG_DEFINE_FUNC("PlayhttpHandleDrmLicenseChanged")

    XSTATUS             stat = X_OK;
    XCONN_EXT_INFO      xconn_ext_info;
    PLAYHTTP_SESSION    *this = NULL;
    RB_HANDLE           rbHandle;
    XUCHAR              idx = 0;
    memset(&xconn_ext_info, 0, sizeof(XCONN_EXT_INFO));

    stat= RbFindByProgId(pEventData->drm_license_data.prog_id, &rbHandle);

    XDEBUG_LOW_REPORT_2 ( 0u, " RbFindByProgId return stat %d rb handle [%d]", stat, rbHandle);
    if (X_OK == stat)
    {
         /* locate session according to rb handle */
         for (idx = 0; idx < PLAYHTTP_MAX_HANDLES_NUM; idx ++)
         {
             XDEBUG_LOW_REPORT_1( 0u, " in loop rb handle [%d]", playHttpSessions[idx].rbHandle);
             if ((playHttpSessions[idx].IsInUse == XTRUE)
                 && (UPPER_16(playHttpSessions[idx].rbHandle) == UPPER_16(rbHandle)))
             {
                 this = &playHttpSessions[idx];
                 if(this != NULL)
                 {
                     XDEBUG_LOW_REPORT_0 ( 0u, "sending to core Notifcation:XMW_SetXconnExtendedInfo ");
                     XMW_SetXconnExtendedInfo(this->xcon, DRM_LICENSE_EXT_INFO, &xconn_ext_info);
                 }
                 else
                 {
                     stat = XSTATUS_NO_MATCH;
                     XDEBUG_LOW_REPORT_0( 0u, "not updating the core about license change");
                 }
             }
         }
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    /* Never return status as error otherwise same error is not prapogated to different module */
    return X_OK;
}

#endif

PRVFUNC STATUS PlayHttpStart(_in_ PLUGIN_SESSION_START_PARAM* startParam, _out_ PLAYER_SESSION_HANDLE* pHandle)
{
        XDEBUG_DEFINE_FUNC("PlayHttpStart")
        XSTATUS stat = X_OK;
        XSTATUS lock_stat = X_ERROR;
        PLAYHTTP_SESSION *pPlayHttpSession = XNULL;
        XBOOL isNew = XFALSE;
        XULONG play_count=0;
        XBOOL isPVREnabled = XTRUE;
        XPVR_ENABLED_INFO enabledInfo;

        *pHandle = (PLAYER_SESSION_HANDLE)PLAYHTTP_HANDLE_ILLEGAL;
        PHTTP_LOCK();
        XDEBUG_LOW_REPORT_1(0u,"<PARTIALSTREAMING> Enter with UP unique id: %d\n",startParam->unique_id);

        if (stat == X_OK)
            stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);

        if (stat == X_OK && isPVREnabled == XFALSE &&
         (enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
         enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
            stat = XSTATUS_PVR_NOT_ENABLED;

        /* Allocate a new playhttp streaming session. */
        if (stat == X_OK)
        {
            stat = PlayHttpAllocateSession (startParam, &pPlayHttpSession, &isNew);
            if (stat == X_OK)
            {
                *pHandle = (PLAYER_SESSION_HANDLE)pPlayHttpSession;
            }
            XDEBUG_LOW_REPORT_3(0u,"isNew: %d, session_id:%lu, stat: %d\n",isNew,*pHandle,stat);
        }
        /* Start the playback */
        if (stat == X_OK)
        {
            if (isNew == XTRUE)
            {
                stat = PlayHttpStartSession(pPlayHttpSession);
                if ( (stat == XSTATUS_OK) || (stat == XSTATUS_ASYNCHRONOUS) )
                {
                    if (pPlayHttpSession->contentType == CU_CONTENT_TYPE_PVR)
                    {
                        XDEBUG_LOW_REPORT_0 (0u, "CU_CONTENT_TYPE_PVR !!!" );
                        stat = XCATALOG_GetPropNumber(pPlayHttpSession ->catHandle, pPlayHttpSession->progHandle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_count );
                        XDEBUG_LOW_REPORT_3 (0u, "Before update progHandle:%d play_count:%d stat:%d", pPlayHttpSession->progHandle, play_count, stat );
                        if(stat==XSTATUS_OK)
                        {
                            play_count ++;
                            stat = XCATALOG_SetPropNumber (pPlayHttpSession->catHandle, pPlayHttpSession->progHandle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, play_count );
                            XDEBUG_LOW_REPORT_3 (0u, "After update progHandle:%d play_count:%d stat:%d", pPlayHttpSession->progHandle, play_count, stat );
                        }
                        PlayHttpTurnHDDOn(pPlayHttpSession);
                    }
                    else
                    {
                        XDEBUG_LOW_REPORT_0 (0u, "CU_CONTENT_TYPE_SERVICE !!!" );
                    }
                    XDEBUG_LOW_REPORT_0 ( 0u, "Streaming start process started" );
                }
                else
                {
                    if (pPlayHttpSession ->xcon != XCONNECTION_INVALID)
                    {
                        PANEL_StopPlayHttp(pPlayHttpSession->xcon, pPlayHttpSession->stopMode, 0);
                        PANEL_AllowRelease(pPlayHttpSession->xcon);
                    }
                    PlayHttpFree(pPlayHttpSession);
                    XDEBUG_LOW_REPORT_1 (0u, "<PARTIALSTREAMING> Failed to start streaming %d", stat );
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0 (0u, "Streaming is already running" );
                stat = PLAYHTTP_ERR_ALREADY_RUNNING;
            }
        }
        PHTTP_UNLOCK();
        return PlayHttpConvertXstatusToPstatus(stat);
    }

/*===========================================================================*/
PRVFUNC STATUS PlayHttpStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stopMode, _in_ ULONG stopReason)
{
    XDEBUG_DEFINE_FUNC("PlayHttpStop")
    XSTATUS stat = X_OK;
    XSTATUS	lock_stat = X_ERROR;
    PLAYHTTP_SESSION *this = XNULL;

    PHTTP_LOCK();
    XDEBUG_LOW_REPORT_1(0u,"Enter with session handle %d\n",pHandle);
    this = (PLAYHTTP_SESSION *) pHandle;
    if (stat == X_OK)
    {
        /*Set the stopMode and stopReason*/
        this->stopMode = stopMode;
        this->stopReason = stopReason;
    }
    /* Issue the STOP message synchronously. */
    if (stat == X_OK)
        stat = PlayHttpFSMInput (this, E_PLAYHTTP_INP_STOP_REQUEST, XFALSE);

    PHTTP_UNLOCK();
    XDEBUG_LOW_REPORT_2(0u,"stopped handle:%d, stat:%d \n", pHandle, stat);
    return PlayHttpConvertXstatusToPstatus(stat);
}

/*Setting speed for IPC clients*/
PRVFUNC STATUS PlayHttpSetSpeed(_in_ PLAYER_SESSION_HANDLE pHandle,_in_ LONG speed)
{
    XDEBUG_DEFINE_FUNC("PlayHttpSetSpeed")
    XSTATUS stat = X_OK;
    XSTATUS	lock_stat = X_ERROR;
    PLAYHTTP_SESSION *this = XNULL;
    /* internal state - (whether playback running) */
    E_PLAYHTTP_INT_STATES internal_play_state = E_PLAYHTTP_INT_ST_NONE;
    PHTTP_LOCK();
    XDEBUG_LOW_REPORT_1(0u,"Enter with session handle %d\n",pHandle);
    this = (PLAYHTTP_SESSION *) pHandle;
    stat=PlayHttpGetFSMState (this,&internal_play_state);
    if (stat == X_OK) {
        if (internal_play_state == E_PLAYHTTP_INT_ST_RUNNING) {
            stat = PANEL_PlayHttpSetSpeed (this->xcon, speed);
        }
        else {
            stat = PLAYHTTP_ERR_NOT_RUNNING;
        }
    }
    PHTTP_UNLOCK();
    XDEBUG_LOW_REPORT_2(0u,"set speed handle:%d, stat:%d \n", pHandle, stat);
    return PlayHttpConvertXstatusToPstatus(stat);
}
PRVFUNC XSTATUS PlayHttpGetFSMState( _in_ PLAYHTTP_SESSION *this,
                                                  _out_ E_PLAYHTTP_INT_STATES *pInternal_play_state )
{
    XDEBUG_DEFINE_FUNC("PlayHttpGetFSMState")
    XSTATUS stat = X_OK;
    XUSHORT short_state = E_PLAYHTTP_INT_ST_NONE; /* the internal state of the session as stored by the FSM module */
    /* get state from the FSM */
    if (stat == X_OK) {
        stat = FSM_GetState (this ->fsm, &short_state);
    }
    /* convert to enum variable size */
    if (stat == X_OK) {
        *pInternal_play_state = (E_PLAYHTTP_INT_STATES) short_state;
    }
    return stat;
}
/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHttpConfigureConnection (PLAYHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("PlayHttpConfigureConnection")
    XSTATUS stat = X_OK;

    stat = PANEL_PlayHttpConfigure(E_XCONNID_PLAY_TO_VERTICAL, &this->src, &this->dest, &this->xcon,
                                                                            this->isPartialStreaming,
                                                                            this->startOffsetInMs,
                                                                            this->endOffsetInMs,
                                                                            this->isGrowing);
    XDEBUG_LOW_REPORT_2 (0u, "stat:%d xcon:%d", stat, this->xcon );
    if(stat == XSTATUS_OK)
    {
        /* No need to wait for core's callback, proceed to next state */
        PlayHttpFSMInput (this, E_PLAYHTTP_INP_PANEL_CONFIGURED, XTRUE);

        if( this->contentType != CU_CONTENT_TYPE_PVR )
        {
            RbSetPlayParams( this->rbHandle, this->xcon, (PLAYHTTP_HANDLE)this );
            RbSetViewingFileName(this->rbHandle, this->fileName);
            XDEBUG_LOW_REPORT_1 (0u, "CU_CONTENT_TYPE_SERVICE stat: %d !!!", stat );
        }
        else
        {
            XDEBUG_LOW_REPORT_1 (0u, "CU_CONTENT_TYPE_PVR stat: %d !!!", stat );
        }
    }
    else if ( stat == XSTATUS_ASYNCHRONOUS )
    {
        /* Need to wait until callback comes from core */
        if( this->contentType != CU_CONTENT_TYPE_PVR )
        {
            RbSetPlayParams( this->rbHandle, this->xcon, (PLAYHTTP_HANDLE)this );
            RbSetViewingFileName(this->rbHandle, this->fileName);
            XDEBUG_LOW_REPORT_1 (0u, "CU_CONTENT_TYPE_SERVICE stat:%d !!!", stat );
        }
        else
        {
            XDEBUG_LOW_REPORT_1 (0u, "CU_CONTENT_TYPE_PVR stat: %d !!!", stat );
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from playhttp session %d", this );
        PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->playerUniqueId, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
        PlayHttpFSMInput (this, E_PLAYHTTP_INP_FATAL, XTRUE );
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHttpRunConnection (PLAYHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("PlayHttpRunConnection")
    XSTATUS stat = X_OK;

    if(this->contentType != CU_CONTENT_TYPE_PVR)
    {
        if (X_OK != (stat = PANEL_PlayHttpSetSpeed(this->xcon, this->speed)))
        {
            XDEBUG_LOW_REPORT_1 (0u, "Panel setspeed failed, stat:%d", stat );
        }
        if (stat == X_OK)
        {
            stat = PANEL_PlayHttpSetOffset(this->xcon, XPOSITION_OFFSET_END, XDURATION_NULL);
        }
    }
    else // if(this->contentType == CU_CONTENT_TYPE_PVR)
    {
        stat = PANEL_PlayHttpSetOffset(this->xcon, XPOSITION_OFFSET_START, this->position);
        if (X_OK != stat)
        {
            XDEBUG_LOW_REPORT_1 (0u, "Failed to set XPOSITION_OFFSET_START, stat:%d", stat );
        }
    }

    if ( stat == X_OK )
    {
        stat = PANEL_AllowRun (this->xcon);
    }
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    if(( stat == X_OK )||( stat == XSTATUS_ASYNCHRONOUS))
    {
         (void)XMW_HNSMS_NotifyTransportState(this->hnsmsSessionHdl,HNSMS_TRANSPORT_STATE_STARTED);
        /* No handling is requried. Wait for core's callback for run request and stay in STARTING state */
        XDEBUG_LOW_REPORT_0 (0u, "CORE returns ASYNCHRONOUS so Move to starting state");
    }
    else
    {
        XDEBUG_LOW_REPORT_0 (0u, "CORE returns ERROR. Move to free xcon and termination process");
        PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->playerUniqueId, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
        PlayHttpFSMInput (this, E_PLAYHTTP_INP_FATAL, XTRUE );
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHttpHandleRunning (PLAYHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("PlayHttpHandleRunning")
    XSTATUS stat = X_OK;

    if( this->contentType == CU_CONTENT_TYPE_PVR )
    {
        /* setting viewed property*/
        stat = XCATALOG_SetPropBool(this->catHandle, this->progHandle, E_XCATALOG_PROP_VIEWED, XTRUE);
        if (stat != X_OK)
        {
            XDEBUG_LOW_REPORT_1(0u,"error while setting E_XCATALOG_PROP_VIEWED, stat = %d\n", stat );
        }
    }
    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->playerUniqueId, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_RUNNING, 0);
    /*here need to call XMW_HNSMS_NotifyTransportState with the state*/
    (void)XMW_HNSMS_NotifyTransportState(this->hnsmsSessionHdl,HNSMS_TRANSPORT_STATE_PLAYING);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHttpHandleStopRequest (PLAYHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("PlayHttpHandleStopRequest")
    XSTATUS stat = X_OK;
    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->playerUniqueId, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);
    stat = PANEL_StopPlayHttp(this->xcon, this->stopMode, this->stopReason);
    if((stat == XSTATUS_OK)||(stat == XSTATUS_ASYNCHRONOUS))
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHttpReleaseConnection (PLAYHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("PlayHttpReleaseConnection")
    XSTATUS stat = X_OK;

    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->playerUniqueId, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);
    stat = PANEL_PlayHttpAllowRelease(this->xcon, this->stopReason);
    if(stat == XSTATUS_OK)
    {
        /* No handling is required. Wait until core's callback */
        /* PlayHttpFSMInput (this, E_PLAYHTTP_INP_RELEASED, XTRUE ); */
    }
    else if (stat == XSTATUS_ASYNCHRONOUS)
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHttpCleanup (PLAYHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("PlayHttpCleanup")
    XSTATUS stat = X_OK;
    XULONG play_count;
    if(this->contentType == CU_CONTENT_TYPE_PVR)
    {
        /* setting the last played position*/
        stat = XCATALOG_SetPropNumber (this->catHandle, this->progHandle, E_XCATALOG_PROP_LAST_POSITION, this->position);
        if (stat != X_OK)
        {
            XDEBUG_LOW_REPORT_1(0u,"error while setting E_XCATALOG_PROP_LAST_POSITION, stat = %d\n", stat );
        }

        stat = XCATALOG_GetPropNumber(this ->catHandle, this->progHandle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_count );
        if(stat == XSTATUS_OK)
        {
            play_count --;
            stat = XCATALOG_SetPropNumber (this->catHandle, this->progHandle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, play_count );
        }
        PlayHttpTurnHDDOff(this);
    }
    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->playerUniqueId, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);
    /*here need to call XMW_HNSMS_NotifyTransportState with the state*/
    (void)XMW_HNSMS_NotifyTransportState(this->hnsmsSessionHdl,HNSMS_TRANSPORT_STATE_STOPPED);
    PlayHttpFree(this);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHttpHandleFatalErrorInRun (PLAYHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("PlayHttpHandleFatalErrorInRun")
    XSTATUS stat = X_OK;

    XDEBUG_LOW_REPORT_3 (0u, "playhttp streaming session:%d playerUniqueId:%d posting PLAYER_EVENT_STATE_CHANGED with STATE_FATAL reason : %d to uplayer", this, this->playerUniqueId, this->playerErrorReason );
    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->playerUniqueId, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, this->playerErrorReason);
    if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHttpHandleFatalErrorInStopping (PLAYHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("PlayHttpHandleFatalErrorInStopping")
    XSTATUS stat = XSTATUS_ERROR;
    if( this->playerErrorReason == PLAYER_ERROR_REASON_HTTP_NETWORK_DOWN )
    {
        PANEL_PlayHttpAllowRelease(this->xcon, this->stopReason);
        stat = X_OK;
    }
    ASSERT_STAT
}

PRVFUNC void PlayHttpInitializeEntryDefault(PLAYHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("PlayHttpInitializeEntryDefault")
    this->xcon = XCONNECTION_INVALID;
    this->srcProgId = XPROGRAM_ID_ILLEGAL;
    this->contextId = -1;
    this->driveHandle = XPVR_DRIVE_HANDLE_ILLEGAL;

    XMW_LOCATOR_MakeNull(&this->src);
    XMW_LOCATOR_MakeNull(&this->dest);

    this->startOffsetInMs = XDURATION_NULL;
    this->endOffsetInMs = XDURATION_NULL;
    this->isPartialStreaming = XFALSE;
    this->isGrowing = XTRUE;
    this->partialStreamingProgId = XPROGRAM_ID_ILLEGAL;
    this->stopError = 0;
    this->stopMode = PLAYER_STOP_MODE_DEFAULT;
    this->position = 0;
}

PRVFUNC XSTATUS PlayHttpInitializeEntry( _in_ PLAYHTTP_SESSION *this, PLUGIN_SESSION_START_PARAM *pStartParam)
/*!<
  \Description: Initializes data for a new recorded playhttp streaming object.
  \Parameters:
        this - the object to initialize data for.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayHttpInitializeEntry")

    XCHAR                   name_str[20] = "";
    XSTATUS                 stat = X_OK;

    XDEBUG_LOW_REPORT_1 (0u, "<PlayHttpInitializeEntry> conent id :%s", pStartParam->content_id);

    /*Initialize the session to default values*/
    PlayHttpInitializeEntryDefault(this);

    this->playerUniqueId = pStartParam->unique_id;
    this->contextId = (CONTEXT_ID)pStartParam->context_id;
    this->hnsmsSessionHdl = pStartParam->start_param.livehttp.hnsmsSessionHdl;
    this->speed = pStartParam->start_param.livehttp.speed;
    this->isRBStopRequested = XFALSE;

    if (CU_GetContentType(pStartParam->content_id, &this->contentType) != OK )
    {
        XDEBUG_LOW_REPORT_0 (0u, "<PlayHttpInitializeEntry> failed to get content type" );
        stat = XSTATUS_ERROR;
    }

    if (( stat == X_OK) && (this->contentType == CU_CONTENT_TYPE_PVR))
    {
        stat = (XSTATUS)CU_GetContentReference(pStartParam->content_id, CU_GET_REF_TYPE_PROGRAM_ID, (void*)&(this->srcProgId), sizeof(XPROGRAM_ID));
        XDEBUG_LOW_REPORT_2(0u,"recorded playhttp streaming source prog ID: %d and stat: %d", this->srcProgId, stat);
        this->startOffsetInMs = XDURATION_MAX;
        this->endOffsetInMs = XDURATION_MAX;
        this->isGrowing = XFALSE;
        this->isPartialStreaming = XFALSE;
        this->position = pStartParam->start_param.livehttp.position;
        XDEBUG_LOW_REPORT_2(0u,"recorded playhttp streaming source prog ID: %d and stat: %d", this->srcProgId, stat);
    }
    else
    {
        this->rbHandle = pStartParam->start_param.livehttp.rbHandle;
        XDEBUG_LOW_REPORT_1 (0u, "<PlayHttpInitializeEntry> with rbHandle=%lu", this->rbHandle);

        if(stat==X_OK)
        {
            RB_GetProgram(this->rbHandle, &this->srcProgId);
        }

        XDEBUG_LOW_REPORT_2 (0u, "prog_id:%d stat:%d", this->srcProgId, stat );
    }

    /* set default connection */
    sprintf ((char *)name_str, "PlayHttp:%u", this->contextId);
    FSM_SetName (this ->fsm, name_str);
    FSM_SetState(this ->fsm, E_PLAYHTTP_INT_ST_NONE );

    return stat;
}

PRVFUNC XSTATUS PlayHttpTurnHDDOn ( PLAYHTTP_SESSION *this )
{
    XDEBUG_DEFINE_FUNC ("PlayHttpTurnHDDOn")
    XSTATUS stat = XSTATUS_OK;
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    XDEVMAN_LOGICAL_DEVICE_HANDLE hLDevice = XDEVMAN_ILLEGAL_HANDLE;
#endif
    XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK /* EXT 2 where full path should be given*/
    strncpy(\
        (char*)devInfo.deviceSpec.diskInfo.driveLetter,
        (char*)this ->fullPathName,
        DRIVE_LETTER_PREFIX_LEN-1);
    devInfo.deviceSpec.diskInfo.driveLetter[DRIVE_LETTER_PREFIX_LEN-1] = '\0';
    XDEBUG_LOW_REPORT_2 (0u, "stat:%d fullPathName:%s", stat, this->fullPathName );
#else
    stat = XINIT_GetPVRLogicalDeviceHandle(&hLDevice);
    XDEBUG_LOW_REPORT_1(0u,"Device Handle %d ",hLDevice);
    if(hLDevice == XDEVMAN_ILLEGAL_HANDLE)
    {
        XDEBUG_WARNING_0 (0u,"Got illegal device handle ");
        XDEBUG_ASSERT_ZERO("hLDevice == XDEVMAN_ILLEGAL_HANDLE");
        stat = X_ERROR;
    }
    if(stat == X_OK)
        stat = XDEVMAN_GetDeviceInfo(hLDevice,&devInfo);
#endif
    if(stat == X_OK)
        stat = PANEL_FindDriveHandle((XUCHAR *)devInfo.deviceSpec.diskInfo.driveLetter, &(this->driveHandle));

    if (stat == X_OK)
        stat = PANEL_PowerDeviceON(E_XPVR_DRIVE_USER_PLAY,this->driveHandle);

    XDEBUG_LOW_REPORT_2 (0u, "stat:%d driveHandle:%d", stat, this->driveHandle );
    return stat;
}

PRVFUNC XSTATUS PlayHttpTurnHDDOff (PLAYHTTP_SESSION *this )
{
    XDEBUG_DEFINE_FUNC ("PlayHttpTurnHDDOff")
    XSTATUS stat = XSTATUS_OK;

    if (stat == X_OK)
        stat = PANEL_PowerDeviceOFF(E_XPVR_DRIVE_USER_PLAY,this->driveHandle);

    XDEBUG_LOW_REPORT_2 (0u, "stat:%d driveHandle:%d", stat, this->driveHandle );
    return stat;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHttpFree (_in_ PLAYHTTP_SESSION * this)
/*!<
  \Description: Releases an entry of PLAYHTTP_SESSION session.
  \Parameters:
        this - the entry to free.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayHttpFree")

    /* Protect against duplicate counting. */
    if (this->IsInUse)
    {
        this->IsInUse = XFALSE;
        --playHttpNoOfSessionsInUse;
    }

    PlayHttpInitializeEntryDefault(this);
    return X_OK;
}

PRVFUNC STATUS PlayHttpAllocateSession (_in_ PLUGIN_SESSION_START_PARAM* startParam, _out_ PLAYHTTP_SESSION **playHttpSession, _out_ XBOOL *pIsNew )
{
    XDEBUG_DEFINE_FUNC("PlayHttpAllocateSession")

    XSTATUS stat = X_OK;
    int index = 0;
    int new_index = -1;  /* index of the new object */

    /*
       Find a free entry in  recorded playhttp streaming instance list
       Every client will have separate session.
    */
    for (index=0; index < PLAYHTTP_MAX_HANDLES_NUM; index++)
    {
        if (playHttpSessions[index].IsInUse==XFALSE)
        {
            if (new_index == -1)
            {
                new_index = index;
            }
        }
     }

    XDEBUG_LOW_REPORT_2 ( 0u, "NewIndex:%d stat:%d", new_index, stat );
    if (new_index == -1)
    {
        stat = PLAYHTTP_ERR_NOT_FOUND;
    }
    else
    {
        /* Allocate a new session and initialize its members */
        playHttpSessions[new_index].IsInUse = XTRUE;
        *pIsNew = XTRUE;

        stat = PlayHttpInitializeEntry ( &playHttpSessions[new_index], startParam);
        if (stat == X_OK)
        {
            ++playHttpNoOfSessionsInUse;
        }
        else
        {
            playHttpSessions[new_index].IsInUse = XFALSE;
        }
    }

    /* Return the session object address. */
    if (stat == X_OK)
        *playHttpSession = &(playHttpSessions[new_index]);

    XDEBUG_LOW_REPORT_2(0u,"is_new: %d, stat: %d", *pIsNew, stat);
    return stat;
}
/*----------------------------------------------------------------------------*/
PRVFUNC STATUS PlayHttpStartSession (_in_ PLAYHTTP_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("PlayHttpStartSession")
    XSTATUS stat = X_OK;
    XCATHANDLE catHandle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
    XCDATA xcdataSrc;

    if (this->contentType == CU_CONTENT_TYPE_PVR) /* for EBR */
    {
        /*Get pvr catalog handle*/
        stat = PVR_GetCatalogHandle( &catHandle );
        /* Get program handle */
        if (stat == X_OK)
        {
            stat = XCATALOG_FindById (catHandle, &progHandle, this->srcProgId);
        }
        this->progHandle = progHandle;
        this->catHandle = catHandle;
        if (stat == X_OK)
        {
            stat = CATALOG_GetProgramFileName (catHandle, progHandle, this->fileName);
            if( stat == XCATALOG_ERR_FILE_DOESNT_EXIST )
            {
                XDEBUG_LOW_REPORT_1 (0u, "File [%s] doesn't exists", this->fileName );
            }
        }
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
        if (stat == X_OK)
        {
            stat = XCATALOG_GetPropString(catHandle, progHandle, E_XCATALOG_PROP_FULL_FILE_PATH, this->fullPathName);
            if (stat != X_OK)
            {
                XDEBUG_LOW_REPORT_1(0u,"error while getting E_XCATALOG_PROP_FULL_FILE_PATH, stat = %d\n", stat );
            }
        }
#endif
        if (stat == X_OK)
        {
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
            xcdataSrc.data = this->fullPathName;
            xcdataSrc.length = strlen((char *)(this->fullPathName));
            XDEBUG_LOW_REPORT_1(0u,"Start playback with file name %s", this->fullPathName);
#else
            xcdataSrc.data   = this->fileName;
            xcdataSrc.length = strlen((char *)(this->fileName));
            XDEBUG_LOW_REPORT_1(0u,"Start playback with file name %s", this->fileName);
#endif
        }
    }
    else    /* for RB streaming in IPC */
    {
        stat = RbFindRecFileName(this->rbHandle, (XUCHAR*)this->fileName);
        stat = RbGetFullFileName(this->rbHandle, (XUCHAR*)this->fileName, (XUCHAR*)this->fullPathName);

        XDEBUG_LOW_REPORT_2(0u,
            "Start Rb palyback with rbHandle:%lu file name:%s",
            this->rbHandle, this->fileName);

        xcdataSrc.data   = (XUCHAR*)this ->fullPathName;
        xcdataSrc.length = strlen((char *)(this ->fullPathName));
    }

    /* Create the source locator based on the file name. */
    if (stat == X_OK)
    {
        stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdataSrc), XFILE_OPEN_MODE_LINEAR_APPEND, &this->src);
    }
    if (stat == X_OK)
    {
        stat = XMW_LOCATOR_MakeContext(this->contextId, &this->dest);
    }
    if (stat == X_OK)
    {
        PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this ->playerUniqueId, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STARTING, 0 );
        PlayHttpFSMInput(this, E_PLAYHTTP_INP_NEW_REQUEST, XTRUE);
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHttpSendMessage(_in_  XMSG *pMsg)
{
    XDEBUG_DEFINE_FUNC("PlayHttpSendMessage")

    XSTATUS stat = X_OK;
    /* Add general fields used for all the messages of the transcode module. */
    pMsg -> XCLASS = PSC_MSG_CLASS;
    /* send the message */
    if (stat == X_OK) {
        stat = XTV_SendMessage (pMsg);
    }
    return stat;
}

PRVFUNC XSTATUS PlayHttpHandleXconnChanged(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("PlayHttpHandleXconnChanged")
    XSTATUS stat = X_OK;
    int index = 0;
    PLAYHTTP_SESSION *xconPlayHttpSession    = XNULL;

    XDEBUG_LOW_REPORT_1 ( 0u, "Streaming module received event:%d", event );
    for (index=0; index < PLAYHTTP_MAX_HANDLES_NUM; index++)
    {
        /* If the Xconnection matches ... */
        if (playHttpSessions[index].IsInUse &&
            (playHttpSessions[index].xcon == pEventData->xcon_data.xcon))
        {
            xconPlayHttpSession = &(playHttpSessions[index]);
            XDEBUG_LOW_REPORT_1 (0u, "Streaming session index %d received the event", index );
            switch (event)
            {
                case E_PSC_EVENT_XCON_PLAYHTTP_CREATED:
                {
                    stat = PlayHttpFSMInput (xconPlayHttpSession, E_PLAYHTTP_INP_PANEL_CONFIGURED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_PLAYHTTP_DESTROYED:
                {
                    stat = PlayHttpFSMInput (xconPlayHttpSession, E_PLAYHTTP_INP_RELEASED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_PLAYHTTP_START:
                {
                    stat = PlayHttpFSMInput (xconPlayHttpSession, E_PLAYHTTP_INP_RUNNING, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_PLAYHTTP_STOPPED:
                {
                    stat = PlayHttpFSMInput (xconPlayHttpSession, E_PLAYHTTP_INP_STOPPED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_PLAYHTTP_WARNING:
                {
                    stat = PlayHttpFSMInput (xconPlayHttpSession, E_PLAYHTTP_INP_WARNING, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_PLAYHTTP_ERROR:
                {
                    xconPlayHttpSession->playerErrorReason = (PLAYER_ERROR_REASON)pEventData->xcon_data.extra;
                    XDEBUG_LOW_REPORT_1 (0u, "Posting error INP_FATAL to playhttp fsm reason:%d", xconPlayHttpSession->playerErrorReason );
                    stat = PlayHttpFSMInput (xconPlayHttpSession, E_PLAYHTTP_INP_FATAL, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_PLAYHTTP_BOF:
                case E_PSC_EVENT_XCON_PLAYHTTP_EOF:
                {
                    /* TBD */
                }
                break;
                default:
                    break;
            } /* switch */
            break;
        }
    }

    XDEBUG_HIGH_REPORT_4(0u,"xcon: %d, event:%d, extra:%d, stat:%d \n",
            pEventData ->xcon_data.xcon, event, pEventData->xcon_data.extra, stat);
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHttpFSMInput(   _in_ PLAYHTTP_SESSION * this,
                                    _in_ E_PLAYHTTP_INPUT fsmInput,
                                    _in_ XBOOL isAsync)

{
    XDEBUG_DEFINE_FUNC("PlayHttpFSMInput")
    XSTATUS stat = X_OK;
    XMSG msg;/* message to be sent in case of asynchronous handling */
    if (isAsync == XTRUE)
    {
        /* send message to handle state transitions */
        msg.PLAYHTTP_MSG_TYPE = E_PLAYHTTP_MSG_TYPE_FSM;
        msg.PLAYHTTP_INSTANCE_HANDLE = (long) this;
        msg.PLAYHTTP_MSG_FSM_INPUT = fsmInput;
        stat = PlayHttpSendMessage (&msg);
    }
    else
    {
        /* Process the input by the FSM immediately. */
        stat = FSM_Input( this->fsm, (XUSHORT)fsmInput );
    }
    return stat;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHttpLock (void)
{
    XDEBUG_DEFINE_FUNC("PlayHttpLock")
    XSTATUS stat = X_OK;
    XCATHANDLE catHandle = XCATHANDLE_ILLEGAL;

    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&catHandle);
    }
    if (stat == X_OK) {
        stat = XCATALOG_Lock (catHandle);
    }
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"PlayHttpLock");
    }
    XDEBUG_ASSERT (stat == X_OK);
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHttpUnlock (void)
{
    XDEBUG_DEFINE_FUNC("PlayHttpUnlock")
    XSTATUS stat = X_OK;
    XCATHANDLE catHandle = XCATHANDLE_ILLEGAL;
    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&catHandle);
    }
    if (stat == X_OK) {
        stat = XCATALOG_Unlock (catHandle);
    }
    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"PlayHttpUnlock");
    }
    XDEBUG_ASSERT (stat == X_OK);
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS PlayHttpConvertXstatusToPstatus(XSTATUS xStat)
/*!<
  \Description: Converts XSTATUS to STATUS
  \Parameters:
         Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayHttpConvertXstatusToPstatus")
    STATUS Pstat = PLAYER_STATUS_OK;

    switch(xStat)
    {
        case XSTATUS_OK:
            Pstat = PLAYER_STATUS_OK;
            break;
        case XSTATUS_ASYNCHRONOUS:
            Pstat = PLAYER_STATUS_ASYNCHRONOUS;
            break;
        case PLAYHTTP_ERR_ALREADY_RUNNING:
            Pstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
            break;
        case PLAYHTTP_ERR_NOT_FOUND:
            Pstat = PLAYER_ERROR_MAX_LIMIT_REACHED;
            break;
        case XINFO_WARN_NO_MATCH:
            Pstat = PLAYER_ERROR_PROG_NOT_FOUND;
            break;
        case PLAYHTTP_ERR_NOT_RUNNING:
            Pstat = PLAYER_STATUS_ERROR;
            break;
        default:
            Pstat = PLAYER_ERROR_UNKNOWN;
    }
    return Pstat;
}


PRVFUNC XSTATUS PlayHttpHandleRBEvent(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("PlayHttpHandleRBEvent")

    XSTATUS stat = X_OK;
    XULONG  index;
    PLAYHTTP_SESSION *playhttp_session;

    XDEBUG_LOW_REPORT_1(0u, "RB event [%d]", event);

    for (index = 0; index < PLAYHTTP_MAX_HANDLES_NUM; index++)
    {
        if ((playHttpSessions[index].IsInUse == XTRUE) && (playHttpSessions[index].rbHandle == pEventData->rb_data.rb_handle))
        {
            playhttp_session = &(playHttpSessions[index]);
            switch(event)
            {
                case E_PSC_EVENT_RB_STOPPED:
                    if(playhttp_session->rbHandle != pEventData ->rb_data.rb_handle)
                    {
                        break;
                    }
                    XDEBUG_LOW_REPORT_1 (0u, "Received E_PSC_EVENT_RB_STOPPED for RB %d", playhttp_session->rbHandle);
                    stat = PlayHttpFSMInput (playhttp_session,E_PLAYHTTP_INP_RB_STOPPED, XTRUE);
                    break;

                default:
                    break;
            }
        }
    }
    return stat;
}

PRVFUNC XSTATUS PlayHttpSendNotify(	_in_ PLAYHTTP_SESSION *this,
                                    _in_ E_PSC_EVENT psc_event,
                                    _in_ XBOOL is_another_on_xcon)
/*!<
  \Description: send playback module notifications to the PSC.
  \Parameters:
        this - the playback session to which the message relates.
        psc_event - the relevant event.
        is_another_on_xcon - whether there is another playback on the same xconnection
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayHttpSendNotify")

    XSTATUS stat = X_OK;
    PSC_EVENT_DATA event_data; /* data related to the notification */


    event_data.play_record_data.xcon = this -> xcon;
    event_data.play_record_data.prog_id = this->srcProgId;
    event_data.play_record_data.is_another_on_xcon = is_another_on_xcon;
    stat = XTV_Notify (psc_event, &event_data);

    return stat;
}

PRVFUNC void PlayHttpHandleEnded(_in_out_ PLAYHTTP_SESSION *this)
/*!<
  \Description: Handles a playback which has ended:
             - send message to client.
             - update catalog

  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC("PlayHttpHandleEnded")

    XSTATUS stat = X_OK;
    XBOOL is_another_on_xcon = XFALSE;

    XDEBUG_LOW_REPORT_2(0u," stat:%d is_another_on_xcon:%d",
                        stat, is_another_on_xcon);
    if((this->contentType  == CU_CONTENT_TYPE_SERVICE)
                && (this->rbHandle != RB_HANDLE_ILLEGAL ))
    {
        stat=RbSetStopPlayXconnId(this->rbHandle, this->xcon);

        /* Notify the PSC that playback stopped. */
        if (stat==X_OK) {
            /* Notify, indicating that this is the only play on the Xconn. */
            stat = PlayHttpSendNotify (this, E_PSC_EVENT_PLAY_ENDED, is_another_on_xcon);
        }
    }

    return;
}

PRVFUNC void PlayHttpHandleStoppingRB(_in_out_ PLAYHTTP_SESSION *this)
/*!<
  \Description: Calls RB_Stop()
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayHttpHandleStoppingRB")
    XSTATUS stat = X_OK;

    if (stat == X_OK)
    {
        /* send the playback stop notification to streaming module*/
        PlayHttpHandleEnded(this);

        if ((this->rbHandle != RB_HANDLE_ILLEGAL) && (this->isRBStopRequested == XTRUE))
        {
            stat = RB_Stop(this->rbHandle);
            XDEBUG_LOW_REPORT_1(0u,"RB_Stop returned stat:%d", stat);
        }
        else
        {
            stat = PlayHttpFSMInput (this, E_PLAYHTTP_INP_RB_STOPPED, XFALSE);
        }
        XDEBUG_LOW_REPORT_1(0u,"stat:%d", stat);
    }
    return;
}
/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHttpHandleCleaningUpRB(_in_out_ PLAYHTTP_SESSION *this)
/*!<
  \Description: Calls RB_Stop()
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayHttpHandleCleaningUpRB")
    XSTATUS stat = X_OK;

    if (stat == X_OK)
    {
        if ((this->rbHandle != RB_HANDLE_ILLEGAL) && (this->isRBStopRequested == XTRUE))
        {
            stat = RbcleanupRBfile( this->rbHandle, XTRUE);
            XDEBUG_LOW_REPORT_1(0u,"RbcleanupRBfile returned stat:%d", stat);
        }

        stat = PlayHttpFSMInput (this, E_PLAYHTTP_INP_RB_CLEANED_UP, XFALSE);
        XDEBUG_LOW_REPORT_1(0u,"stat:%d", stat);
    }
    return;
}

PRVFUNC XSTATUS PlayHttpGetFromPlayHandle( _in_ PLAYHTTP_HANDLE playHttp_handle,
                                       _out_ PLAYHTTP_SESSION **playHttp_session)
/*!<
  \Description: Retrieves a playback sessiop object from external handle.
  \Parameters:
        playHttp_handle     - the external play handle
        playHttp_session     - the playback session
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayHttpGetFromPlayHandle")

    XSTATUS    stat = X_OK;

    /* Verify input. */
    if ((playHttp_handle == PLAYHTTP_HANDLE_ILLEGAL) || (playHttp_session == XNULL))
    {
        stat = X_ERROR;
    }

    if (stat == X_OK)
    {
        /* Obtain a pointer to the session. */
        *playHttp_session = (PLAYHTTP_SESSION *) playHttp_handle;
    }

    return stat;
}

XSTATUS PlayHttp_ExecuteCommand( PLAYER_SESSION_HANDLE pHandle, PLAYER_COMMAND cmd, void *cmd_data)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_ExecuteCommand")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    PLAYHTTP_SESSION *this = XNULL;/* PLAYHTTP session object */

    /* Lock the PLAYHTTP module data. */
    if (stat == X_OK)
    {
        lock_stat = PlayHttpLock();
        stat = lock_stat;
    }
     if (stat == X_OK)
    {
        stat = PlayHttpGetFromPlayHandle ((PLAYHTTP_HANDLE)pHandle, &this);
    }

    switch(cmd)
    {
        case PLAYER_COMMAND_STOP_RB:
             this->isRBStopRequested = XTRUE;
             stat = X_OK;
             break;

        default:
            break;
    }

    /* Unlock the PLAYHTTP module data. */
    if (lock_stat == X_OK)
    {
        lock_stat =PlayHttpUnlock();
        if (stat == X_OK)
        {
            stat = lock_stat;
        }
    }

    return  stat;
}

PUBFUNC XSTATUS PlayHttpGetDuration( PLAYER_SESSION_HANDLE pHandle, _out_ XLONG  *real_duration)
{
    XDEBUG_DEFINE_FUNC("PlayHttpGetDuration")
    XSTATUS lock_stat = X_ERROR;
    XSTATUS stat = X_OK;
    XLONG file_cut_position = XDURATION_NULL;
    XLONG file_duration = XDURATION_MAX;
    PLAYHTTP_SESSION *this = XNULL;

    /* lock the PLAYHTTP module data */
    PHTTP_LOCK();

     /* Fetch the associated playhttp session object */
    if (stat == X_OK)
    {
        stat = PlayHttpGetFromPlayHandle ((PLAYHTTP_HANDLE)pHandle, &this);
    }

    if(stat == X_OK)
    {
        if (this->contentType != CU_CONTENT_TYPE_PVR)
        {
            stat = PvrGetFileCutPosition(this->xcon,&file_cut_position);
            if (X_OK != stat)
            {
                XDEBUG_LOW_REPORT_1 (0u, "Failed to get LastCutPosition, stat:%d", stat );
            }
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
            stat = PANEL_GetFileDuration (this->fullPathName,&file_duration);
#else
            stat = PANEL_GetFileDuration (this->fileName,&file_duration);
#endif
            if (X_OK != stat)
            {
                XDEBUG_LOW_REPORT_1 (0u, "Failed to get file_duration, stat:%d", stat );
            }
            *real_duration = file_duration-file_cut_position;
        }
    }

    /* unlock the PLAYHTTP module data */
    PHTTP_UNLOCK();

    XDEBUG_HIGH_REPORT_3(0u,"finished getting real_duration:%d, playhttp handle:0x%x, stat:%d \n",
            *real_duration, pHandle, stat);
    return PlayHttpConvertXstatusToPstatus(stat);
}

PUBFUNC STATUS PlayHttpGetPosition(_in_ PLAYER_SESSION_HANDLE pHandle,
                 _out_ XLONG  *pPosition_in_ms)
{
    XDEBUG_DEFINE_FUNC("PlayHttpGetPosition")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    PLAYHTTP_SESSION *this = XNULL;   /* playhttp session object */
    E_PLAYHTTP_INT_STATES internal_play_state = E_PLAYHTTP_INT_ST_NONE;
    *pPosition_in_ms = 0;

    /* lock the PLAYHTTP module data */
    PHTTP_LOCK();

     /* Fetch the associated playhttp session object */
    if (stat == X_OK)
    {
        stat = PlayHttpGetFromPlayHandle ((PLAYHTTP_HANDLE)pHandle, &this);
    }

    if(stat == X_OK){
        stat = PlayHttpGetFSMState (this,&internal_play_state);
    }

    if (stat == X_OK) {
        /* If currently running, call the PANEL to get offset. */
        if (internal_play_state == E_PLAYHTTP_INT_ST_RUNNING)
        {
            stat = PANEL_PlayHttpGetOffset(this->xcon,pPosition_in_ms);
            if (X_OK != stat)
            {
                XDEBUG_LOW_REPORT_1 (0u, "Failed to get position offset, stat:%d", stat );
            }
            else
            {
                this->position = *pPosition_in_ms;
            }

        } else {
            stat = PLAYHTTP_ERR_NOT_RUNNING;
        }
    }

    /* unlock the PLAYHTTP module data */
    PHTTP_UNLOCK();

    XDEBUG_HIGH_REPORT_3(0u,"finished getting position:%d, playhttp handle:0x%x, stat:%d \n",
            *pPosition_in_ms, pHandle, stat);

    return PlayHttpConvertXstatusToPstatus(stat);
}

PUBFUNC XSTATUS PlayHttpIsFileUsedByAnyOtherActiveXcon(
                                        _in_ XCONNECTION    current_xcon,
                                        _in_ XCHAR          *file_name,
                                        _out_ XBOOL          *isused,
                                        _out_ XCONNECTION   *used_xconn)
{
    XDEBUG_DEFINE_FUNC("PlayHttpIsFileUsedByAnyOtherActiveXcon")

    XSTATUS stat = X_OK;
    XUSHORT idx;
    XSTATUS     lock_stat = X_ERROR;
    PANEL_XCON_STATUS   eXconStatus = PANEL_XCON_STATUS_UNDEFINED;

    PHTTP_LOCK();

    /* locate object according to program id */
    for (idx = 0; idx < PLAYHTTP_MAX_HANDLES_NUM; idx ++)
    {
        if( playHttpSessions[idx].IsInUse \
            && (playHttpSessions[idx].xcon !=current_xcon)\
            && (strcmp((char *)playHttpSessions[idx].fileName, (char *)file_name)==0))
        {
            stat = PANEL_GetXConStatus(playHttpSessions[idx].xcon,&eXconStatus);
            stat = X_OK;

            switch (eXconStatus)
            {
                case PANEL_XCON_STATUS_CONFIGURING:
                case PANEL_XCON_STATUS_CONFIGURED:
                case PANEL_XCON_STATUS_ACTIVATING :
                case PANEL_XCON_STATUS_ACTIVE:
                case PANEL_XCON_STATUS_STOPPING:
                    *used_xconn = playHttpSessions[idx].xcon;
                    *isused = XTRUE;
                    break;

                default:
                    //*isused=XFALSE;
                    break;
            }
        }
    }
    PHTTP_UNLOCK();

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHttpGetIndexFromHandle(_in_ PLAYHTTP_HANDLE playHttp_handle,
                                       _out_ int *pIndex)
/*!<
  \Description: Returns the pvr_index in the play sessions array matching the given handle.
  \Parameters:
         play_handle - the handle querying for.
        pIndex - the pvr_index which was found.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayHttpGetIndexFromHandle")

    XSTATUS            stat = X_OK;

    PLAYHTTP_SESSION *playHttp_session;

    stat = PlayHttpGetFromPlayHandle(playHttp_handle, &playHttp_session);
    if (stat == X_OK) {
        *pIndex = playHttp_session - &(playHttpSessions[0]);
    }

    return stat;
}



PUBFUNC XSTATUS PlayHttp_FindByXcon(_in_  XCONNECTION xcon,
                         _in_  PLAYHTTP_HANDLE prev_playHttp_handle,
                        _out_ PLAYHTTP_HANDLE * pplayHttp_handle)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_FindByXcon")

    XSTATUS stat = X_OK;
    XSTATUS    lock_stat = X_ERROR;
    E_PLAYHTTP_INT_STATES internal_playHttp_state = E_PLAYHTTP_INT_ST_NONE; /* internal state of current program */
    int                    prev_index = -1;   /* pvr_index of the previous play handle in the array */
    int                    temp_found_index    = -1;  /* pvr_index of the last object found - used when
                                                        searching for the first program, since this
                                                        should be the program which is in body state
                                                        (if there is such a program) */

    int current_index = -1;  /* current pvr_index inspected while searching the array */
    int                    i = 0;

    if (pplayHttp_handle == XNULL) {
        return X_ERROR;
    }

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = PlayHttpLock ();
        stat = lock_stat;
    }



    /* There are two types of searches: a "first search", with no previous play handle,
     * and a "second search", where the previous search result is passed in as
     * prev_play_handle. A second search will match on a play session even if not
     * in running state.  A first search prefers a running play session, but if there
     * is no matching running play session, it will match on a non-running play session.
     */

    /* For a second search, retrieve the pvr_index of the previous handle */
    if ((stat == X_OK) && (prev_playHttp_handle != PLAYHTTP_HANDLE_ILLEGAL)) {
        stat = PlayHttpGetIndexFromHandle (prev_playHttp_handle, &prev_index);
    }

    if (stat == X_OK) {

        *pplayHttp_handle = PLAYHTTP_HANDLE_ILLEGAL;

        for (i=0; i < PLAYHTTP_MAX_HANDLES_NUM; i++) {

            /* start searching at the pvr_index past the previous program (zero if this is a "first search") */
            current_index = (i + prev_index + 1) % PLAYHTTP_MAX_HANDLES_NUM;

            /* If the xcon matches a valid entry (in a second search, it matches
               only if it's a different session than the previous one)... */

            if ((playHttpSessions[current_index].xcon == xcon) &&
                    (playHttpSessions[current_index].playerUniqueId != PLAYHTTP_SESSION_ID_ILLEGAL) &&
                    (current_index != prev_index)){

                stat = PlayHttpGetFSMState (&(playHttpSessions[current_index]), &internal_playHttp_state);

                /* if the match is a running play session... */
                if ((stat == X_OK) && (internal_playHttp_state == E_PLAYHTTP_INT_ST_RUNNING)) {
                    /* NOTE: !!! if more than two programs run on the same connection and
                       code is called in a loop then it will run forever. */

                    /* if a first search or a first match: item found, stop search... */
                    /* NOTE: This condition could be removed, since it's always TRUE. */
                    if ((prev_playHttp_handle == PLAYHTTP_HANDLE_ILLEGAL) || (temp_found_index == -1)) {
                        temp_found_index = current_index;
                        break;
                    }
                    /* ...but, if not a first search or first match, ignore this running playback. */
                } else {  /* not a running playback */
                    /* if this is the first match, select this one. */
                    if ((stat == X_OK) && (temp_found_index == -1)) {
                        temp_found_index = current_index;
                    }

                    /* if this is a "second search" - stop searching. */
                    if (prev_playHttp_handle != PLAYHTTP_HANDLE_ILLEGAL) {
                        break;
                    }
                    /* ...but continue searching for a better match (i.e. one that is running.) */
                }
            }
        }
    }



    /* If a match was found, set the play handle. */
    if (stat == X_OK) {
        if (temp_found_index != -1) {
            *pplayHttp_handle = (PLAYHTTP_HANDLE)&(playHttpSessions[temp_found_index]);
        } else { /* No match: indicate error */
            stat = PLAYHTTP_ERR_NOT_FOUND;
        }
    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = PlayHttpUnlock ();
    }

    XDEBUG_HIGH_REPORT_4(0u,"result: xcon: %d, play handle:0x%x, previous play handle:0x%x, stat:%d \n",
            xcon, *pplayHttp_handle, prev_playHttp_handle, stat);
    return stat;
}

PUBFUNC STATUS PlayHttpGetSpeed ( PLAYER_SESSION_HANDLE pHandle, LONG *speed )
{
    XDEBUG_DEFINE_FUNC("PlayHttpGetSpeed")

    PLAYHTTP_SESSION *this = XNULL;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    E_PLAYHTTP_INT_STATES fsmstate = E_PLAYHTTP_INT_ST_NONE;
    PANEL_XCON_STATUS panel_state = PANEL_XCON_STATUS_UNDEFINED;

    /* lock the play module data */
    PHTTP_LOCK();

    /*  Fetch the associated Play session object. */
    if (stat == X_OK)
    {
        stat = PlayHttpGetFromPlayHandle ((PLAYHTTP_HANDLE)pHandle, &this);
    }

    if (stat == X_OK)
    {
        stat = PlayHttpGetFSMState(this, &fsmstate);

        if (stat == X_OK)
        {
            switch (fsmstate)
            {
                case E_PLAYHTTP_INT_ST_RUNNING:
                stat = PANEL_PlayHttpGetSpeed(this -> xcon, speed);
                    break;

                case E_PLAYHTTP_INT_ST_STOPPING:
                    stat = PANEL_GetXConStatus (this -> xcon, &panel_state);
                    if ((stat == X_OK) && (panel_state == PANEL_XCON_STATUS_STOPPING)) {
                        stat = PANEL_PlayHttpGetSpeed(this -> xcon, speed);

                    }
                    break;

                default:
                stat = PLAYHTTP_ERR_NOT_RUNNING;
                    break;
            }

        }

    }

    /* Unlock the play module data. */
    PHTTP_UNLOCK();

    return PlayHttpConvertXstatusToPstatus(stat);
}

PUBFUNC XSTATUS PlayHttp_GetFileName(_in_  PLAYHTTP_HANDLE httpPlay_handle,
                                    _out_ XUCHAR  *pFile_name)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_GetFileName")
/*  Fetch the associated Play session object. */
    PLAYHTTP_SESSION *this = XNULL;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    E_PLAYHTTP_INT_STATES fsmstate = E_PLAYHTTP_INT_ST_NONE;

    /* lock the play module data */
    PHTTP_LOCK();

    if (stat == X_OK)
        stat = PlayHttpGetFromPlayHandle ((PLAYHTTP_HANDLE)httpPlay_handle, &this);

    if (stat == X_OK)
    {
        stat = PlayHttpGetFSMState(this, &fsmstate);

        if (stat == X_OK)
        {
            strncpy((char *)pFile_name,(char *)this->fileName, XFILE_NAME_MAX_LEN);
            pFile_name[XFILE_NAME_MAX_LEN - 1] = 0;
        }
    }

    /* Unlock the play module data. */
    PHTTP_UNLOCK();

    return stat;
}

PUBFUNC XSTATUS PlayHttp_GetProgram(_in_  PLAYHTTP_HANDLE playhhtp_handle,
                                    _out_ XPROGRAM_ID *pProg_id)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_GetProgram")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    PLAYHTTP_SESSION *this = XNULL;   /* playback session object */

    *pProg_id = XPROGRAM_ID_ILLEGAL;

    /* lock the play module data */
    PHTTP_LOCK();

    /* Fetch the associated play session object. */
    if (stat == X_OK) {
        stat = PlayHttpGetFromPlayHandle ((PLAYHTTP_HANDLE)playhhtp_handle, &this);
    }

    /* Return the program id. */
    if (stat == X_OK) {
        *pProg_id = this -> srcProgId;
    }

    /* Unlock the play module data. */
    PHTTP_UNLOCK();

    return stat;
}

PUBFUNC XSTATUS PlayHttp_UpdateRBProgId(_in_  PLAYHTTP_HANDLE playhhtp_handle,
                                        _out_ XPROGRAM_ID pProg_id)
{
    XDEBUG_DEFINE_FUNC("PlayHttp_UpdateRBProgId")

    XSTATUS stat = X_OK;
    XSTATUS	lock_stat = X_ERROR;
    PLAYHTTP_SESSION *this = XNULL;   /* playback session object */

    pProg_id = XPROGRAM_ID_ILLEGAL;

    /* lock the play module data */
    PHTTP_LOCK();

    /* Fetch the associated play session object. */
    if (stat == X_OK) {
        stat = PlayHttpGetFromPlayHandle ((PLAYHTTP_HANDLE)playhhtp_handle, &this);
    }

    /* Return the program id. */
    if (stat == X_OK) {
        this -> srcProgId = pProg_id;
    }

    /* Unlock the play module data. */
    PHTTP_UNLOCK();
    return stat;
}

PUBFUNC STATUS PlayHttpSetPosition(_in_  PLAYER_SESSION_HANDLE pHandle,
                                _in_  PLAYER_OFFSET pos_origin,
                                _in_  XLONG  pos_in_ms)
{
    XDEBUG_DEFINE_FUNC("PlayHttpSetPosition")

    PLAYHTTP_SESSION *this = XNULL;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    E_PLAYHTTP_INT_STATES fsmstate = E_PLAYHTTP_INT_ST_NONE;
    XLONG file_cut_position = XDURATION_NULL;

    /* Lock the play module data. */
    PHTTP_LOCK();

    /* Fetch the associated play session object. */
    if(stat == X_OK)
    {
        stat = PlayHttpGetFromPlayHandle ((PLAYHTTP_HANDLE)pHandle, &this);
    }

    if (stat == X_OK) {
        stat = PlayHttpGetFSMState(this, &fsmstate);
    }

    /* Check the state - offset may be set only if the connection is running. */
    if (stat == X_OK) {
        /* If currently running, call panel to set the offset. */
        if (fsmstate == E_PLAYHTTP_INT_ST_RUNNING) {
            /* If in pvr.c file in XPVR_GetXconnInfo()  file_cut_position handle
             * then remove below code,In MRDVR file cut wont happen as its playing the streaming content
             */
            if( (this->contentType == CU_CONTENT_TYPE_SERVICE) && (pos_origin == PLAYER_OFFSET_BEGINNING))
            {
                stat = PvrGetFileCutPosition(this->xcon,&file_cut_position);
                pos_in_ms += file_cut_position;
            }

            stat = PANEL_PlayHttpSetOffset (this -> xcon, pos_origin, pos_in_ms);
        } else {
            stat = PLAYHTTP_ERR_NOT_RUNNING;
        }
    }
    /* unlock the play module data */
    PHTTP_UNLOCK();


    XDEBUG_HIGH_REPORT_4(0u,"finished origin:%d, position:%d, play handle:0x%x, stat:%d \n", pos_origin, pos_in_ms, pHandle, stat);

    return PlayHttpConvertXstatusToPstatus(stat);
}
