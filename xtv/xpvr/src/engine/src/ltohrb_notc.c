/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name       :           content streaming XTV plug-in
  Originated by     :           On  : 15/06/2013
  $Version          :
  $$From            :
  $$By              :
  ==============================================================================
  \Implementation Details:
        This module is responsible for management of the PSC actions done for streaming
        the recorded contend to remove companion device.
        The number of sessions supported by content streaming
        must be equal to the number of companion devices supported
        by the STB

\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include "pvr_common.h"
/* project include files */
#include "fsm.h"
#include "xinfo.h"
#include "xsetup.h"
#include "ctlg.h"
#include "event.h"
#include "pvr.h"
#include "tv_core.h"
#include "record.h"
#include "pvp_ltohrb_notc.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "uplayer.h"
#include "uplugin.h"
#include "ltohrb_notc.h"
#include "content_util.h"
#include "apicontext.h"
#include "xca.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif

#include "apisienq.h"


/******************************************************************************\
  \Macros
\******************************************************************************/

#define LTHS_LOCK() {\
                if (stat == X_OK) \
                {\
                    lock_stat = Ltohrb_NotcLock ();\
                    stat = lock_stat;\
                }\
                }

#define LTHS_UNLOCK() {\
                if (lock_stat == X_OK)\
                {\
                    lock_stat = Ltohrb_NotcUnlock ();\
                    if (stat == X_OK) \
                    {\
                        stat = lock_stat;\
                    }\
                }\
            }

/* Parts of a message sent to the transfer Module */
#define LTOHRB_NOTC_MSG_TYPE XTYPE             /* The TYPE of message being sent to the Live to horizontal  streaming session */
#define LTOHRB_NOTC_INSTANCE_HANDLE info.l[1]  /* The ID of the Transfer session to  Live to horizontal  the message */
#define LTOHRB_NOTC_MSG_FSM_INPUT info.s[1]    /* The input to be sent to the the  Live to horizontal  streaming session's FSM */
#define TIME_GAP_TO_START_STREAMING_IN_MS   (3500)

#define UPPER_16(no)    ((no>>16)&0x0000ffff)
#define LOWER_16(no)    (no&0x0000ffff)

/******************************************************************************\
  \Definitions
\******************************************************************************/

/* Possible state machine inputs */
typedef enum E_LTOHRB_NOTC_INP_ {

    E_LTOHRB_NOTC_INP_NEW_REQUEST,                 /* Start new  Live to horizontal  streaming functionality */
    E_LTOHRB_NOTC_INP_RCM_ACQUIRE_RESOURCES,       /* Call RCM to allocate resources for  Live to horizontal  streaming (CODEC)*/
    E_LTOHRB_NOTC_INP_RCM_RESOURCES_ACQUIRED,      /* Resources for  Live to horizontal  streaming (CODEC) acquired */
    E_LTOHRB_NOTC_INP_WAIT_FOR_RETRY,              /* Resources are not available so wait for resources to be available again */
    E_LTOHRB_NOTC_INP_RETRY_RESOURCE_ALLOCATION,   /* From RCM the resources becomes available and now PVR can retry the resource allocation */
    E_LTOHRB_NOTC_INP_RB_STARTED,                   /* From RB module, the corresponding handling should initiate a timer  */
    E_LTOHRB_NOTC_INP_TIMERCB,                      /* RB timer expired, coresponding handling should initiate the RB playback */
    E_LTOHRB_NOTC_INP_PANEL_CONFIGURED,            /* Panel configured successfully and move to run state */
    E_LTOHRB_NOTC_INP_RUNNING,                     /* Callback for run request received and entered in to RUNNING state*/
    E_LTOHRB_NOTC_INP_STOP_REQUEST,                /* Stop the  Live to horizontal  streaming activity. Request core to stop the xconnection */
    E_LTOHRB_NOTC_INP_RB_STOPPED,
    E_LTOHRB_NOTC_INP_STOPPED,                     /* Callback for stop request received and proceed to free the xconnection */
    E_LTOHRB_NOTC_INP_WARNING,                     /* Warning raised */
    E_LTOHRB_NOTC_INP_OFFSET_REACHED,              /* Either beginning of file or end of file reached */
    E_LTOHRB_NOTC_INP_RELEASED,                    /* Live to horizontal  streaming XCONNECTION released and core callback received */
    E_LTOHRB_NOTC_INP_FATAL                        /* Last/invalid input */

} E_LTOHRB_NOTC_INPUT;

/*  Live to horizontal  streaming FSM states */
typedef enum E_LTOHRB_NOTC_INT_ST_ {

    E_LTOHRB_NOTC_INT_ST_NONE,                     /* Default state */
    E_LTOHRB_NOTC_INT_ST_STARTING,                 /* Create RCM job and move to ALLOCATING RESOURCES  */
    E_LTOHRB_NOTC_INT_ST_ALLOCATING_RESOURCES,     /* Call RCM to allocate resources once allocated move to xconnection configuring state */
    E_LTOHRB_NOTC_INT_ST_WAIT_FOR_RCM_RETRY,       /* Resource allocation failed and waiting for RCM to retry the use case once resource is available */
    E_LTOHRB_NOTC_INT_ST_STARTING_RB,               /* Requested RB start */
    E_LTOHRB_NOTC_INT_ST_CONFIGURING_TIMER,     /* Waiting for RB and play start gap */
    E_LTOHRB_NOTC_INT_ST_CONFIGURING,              /* Request panel to configure xconnection and move to wait for core callback */
    E_LTOHRB_NOTC_INT_ST_STARTING_RUN,             /* After panel configuration is success proceed to panel run and wait for panel run callback */
    E_LTOHRB_NOTC_INT_ST_RUNNING,                  /* Received callback for RUN request and entered in to RUN state */
    E_LTOHRB_NOTC_INT_ST_FATAL,                    /* Received some error from core (irrecoverable) */
    E_LTOHRB_NOTC_INT_ST_STOPPING,                 /* Stop request received ask core to stop the xconnection */
    E_LTOHRB_NOTC_INT_ST_RELEASING,                /* Stop completed ask core to free the xconnection */
    E_LTOHRB_NOTC_INT_ST_STOPPING_RB,
    E_LTOHRB_NOTC_INT_ST_CLEANING_UP

} E_LTOHRB_NOTC_INT_STATES;

/* Content streaming structure */
typedef struct LTOHRB_NOTC_SESSION_ {
    XBOOL               IsInUse;                /* Whether the module is active or not */
    XPROGHANDLE         prog_handle;            /* To avoid fetching every time from cataog, store it permenantly [Need to clean up]*/
    XCATHANDLE          cat_handle;             /* Same as above [Need to clean up]*/
    CONTEXT_ID          context_id;             /* To which companion device the content should be streamed to */
    XCONNECTION         xcon;                   /* XCONNECTION ID of content streaming chain */
    PSC_RCM_JOB_HANDLE  job_handle;             /* RCM job handle */
    XHANDLE             fsm;                    /* Handle to content streaming state machine */
    PLAYER_STOP_MODE    stop_mode;              /* After playback is ended how the presentation should be */
    XLOCATOR            src;                    /* Source locator of source program ID */
    XLOCATOR            dest;                   /* Destination locator */
    XCONNID             con_id;                 /* RCM connection ID for content streaming job */
    LONG                unique_id;              /* Unique ID passed */
    LONG                stop_error;
    PLAYER_ERROR_REASON player_reason;
    XLOCATOR            RBRecSrc;
    XLOCATOR            ContentStreamingSrc;    /* Source locator of the event */
    RB_HANDLE           rb_handle;
    ALARM_REL           timer;
    XDURATION           PlayStartOffset;
    MW_EVENT_REF        event_ref;
    XLOCATOR_EVENT      event_locator;
    XPROGRAM_ID         prog_id;
    XCHAR               file_name [XFILE_FULL_PATH_NAME_MAX_LEN];                   /* Full path of the file to be streamed to CD */

} LTOHRB_NOTC_SESSION;



/* Message TYPEs sent to Transcode Sessions (as of writing, there is only one: FSM Input) */
typedef enum E_LTOHRB_NOTC_MSG_TYPE_ {
    E_LTOHRB_NOTC_MSG_TYPE_FSM = E_PSC_NOTIFIY_INTERNAL_LTOHRB_NOTC_MODULE_RANGE_START   /* message containing FSM input */
} E_LTOHRB_NOTC_MSG_TYPE;


/******************************************************************************\
  \Function prototypes
\******************************************************************************/

PRVFUNC STATUS Ltohrb_NotcStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS Ltohrb_NotcStartNew (_in_ LTOHRB_NOTC_SESSION *this );
PRVFUNC STATUS Ltohrb_NotcAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ LTOHRB_NOTC_SESSION **ppNew_Ltohrb_Notc_session, _out_ XBOOL *pIs_new );
PRVFUNC XSTATUS Ltohrb_NotcInitializeEntry( _in_ LTOHRB_NOTC_SESSION *this);
PRVFUNC STATUS Ltohrb_NotcStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);
PRVFUNC XSTATUS Ltohrb_NotcFree(_in_ LTOHRB_NOTC_SESSION * this);
PRVFUNC XSTATUS Ltohrb_NotcLock(void);
PRVFUNC XSTATUS Ltohrb_NotcUnlock(void);
PRVFUNC XSTATUS Ltohrb_NotcHandleXconnChanged(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS Ltohrb_NotcSendMessage(_in_  XMSG *pMsg);
PRVFUNC XSTATUS Ltohrb_NotcFSMInput(   _in_ LTOHRB_NOTC_SESSION * this,   _in_ E_LTOHRB_NOTC_INPUT fsm_input, _in_ XBOOL is_async);
PRVFUNC void Ltohrb_NotcCreateRCMJob (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcAllocateResources (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcStartingRB (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcConfiguringTimer(LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcConfigureConnection (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcWaitForRCMToRetry (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcRunConnection (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcHandleErrorOnConfiguring  (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcHandleRunning (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcHandleStopRequest (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcHandleFatalErrorInRun (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcReleaseConnection (LTOHRB_NOTC_SESSION *this);
PRVFUNC void Ltohrb_NotcCleanup (LTOHRB_NOTC_SESSION *this);
PRVFUNC STATUS Ltohrb_NotcConvertXstatusToPstatus(XSTATUS Xstat);
PRVFUNC XSTATUS RBHandleRBEvent ( E_PSC_EVENT event, PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS Ltohrb_NotcNotifyXTV ( LTOHRB_NOTC_SESSION *this, E_PSC_EVENT psc_event );
PRVFUNC void Ltohrb_NotcStopRB (LTOHRB_NOTC_SESSION *this);
PRVFUNC XSTATUS TimerCB(ALARM_REL *pTimer);


/* File name */
XDEBUG_DEFINE_FILE("Ltohrb_Notc", PVR)

/*----------------------------------------------------*/
/*  Unified player plug-in functions */
/*----------------------------------------------------*/
PRVFUNC STATUS Ltohrb_NotcStart(_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS Ltohrb_NotcStop(_in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);


/******************************************************************************\
  \Static variables
\******************************************************************************/


/* Content streaming state machine */
static FSM_ENTRY LivetohorizontalEntries[] = {

    E(  E_LTOHRB_NOTC_INT_ST_NONE,
        E_LTOHRB_NOTC_INP_NEW_REQUEST,
        E_LTOHRB_NOTC_INT_ST_STARTING,
        (FSM_ACTION) Ltohrb_NotcCreateRCMJob ),

    E(  E_LTOHRB_NOTC_INT_ST_STARTING,
        E_LTOHRB_NOTC_INP_RCM_ACQUIRE_RESOURCES,
        E_LTOHRB_NOTC_INT_ST_ALLOCATING_RESOURCES,
        (FSM_ACTION) Ltohrb_NotcAllocateResources ),

    E(  E_LTOHRB_NOTC_INT_ST_ALLOCATING_RESOURCES,
        E_LTOHRB_NOTC_INP_WAIT_FOR_RETRY,
        E_LTOHRB_NOTC_INT_ST_WAIT_FOR_RCM_RETRY,
        (FSM_ACTION) Ltohrb_NotcWaitForRCMToRetry ),

    E(  E_LTOHRB_NOTC_INT_ST_ALLOCATING_RESOURCES,
        E_LTOHRB_NOTC_INP_FATAL,
        E_LTOHRB_NOTC_INT_ST_NONE,
        (FSM_ACTION) Ltohrb_NotcCleanup ),

    E(  E_LTOHRB_NOTC_INT_ST_ALLOCATING_RESOURCES,
        E_LTOHRB_NOTC_INP_RCM_RESOURCES_ACQUIRED,
        E_LTOHRB_NOTC_INT_ST_STARTING_RB,
        (FSM_ACTION) Ltohrb_NotcStartingRB ),

    E(  E_LTOHRB_NOTC_INT_ST_STARTING_RB,
        E_LTOHRB_NOTC_INP_RB_STARTED,
        E_LTOHRB_NOTC_INT_ST_CONFIGURING_TIMER,
        (FSM_ACTION) Ltohrb_NotcConfiguringTimer ),

    E(  E_LTOHRB_NOTC_INT_ST_CONFIGURING_TIMER,
        E_LTOHRB_NOTC_INP_TIMERCB,
        E_LTOHRB_NOTC_INT_ST_CONFIGURING,
        (FSM_ACTION) Ltohrb_NotcConfigureConnection  ),

    E(  E_LTOHRB_NOTC_INT_ST_WAIT_FOR_RCM_RETRY,
        E_LTOHRB_NOTC_INP_RETRY_RESOURCE_ALLOCATION,
        E_LTOHRB_NOTC_INT_ST_ALLOCATING_RESOURCES,
        (FSM_ACTION) Ltohrb_NotcAllocateResources ),

    E(  E_LTOHRB_NOTC_INT_ST_CONFIGURING,
        E_LTOHRB_NOTC_INP_PANEL_CONFIGURED,
        E_LTOHRB_NOTC_INT_ST_STARTING_RUN,
        (FSM_ACTION) Ltohrb_NotcRunConnection ),

    E(  E_LTOHRB_NOTC_INT_ST_CONFIGURING,
        E_LTOHRB_NOTC_INP_FATAL,
        E_LTOHRB_NOTC_INT_ST_NONE,
        (FSM_ACTION) Ltohrb_NotcHandleErrorOnConfiguring ),

    E(  E_LTOHRB_NOTC_INT_ST_STARTING_RUN,
        E_LTOHRB_NOTC_INP_FATAL,
        E_LTOHRB_NOTC_INT_ST_FATAL,
        (FSM_ACTION) Ltohrb_NotcHandleFatalErrorInRun ),

    E(  E_LTOHRB_NOTC_INT_ST_STARTING_RUN,
        E_LTOHRB_NOTC_INP_RUNNING,
        E_LTOHRB_NOTC_INT_ST_RUNNING,
        (FSM_ACTION) Ltohrb_NotcHandleRunning ),

    E(  E_LTOHRB_NOTC_INT_ST_RUNNING,
        E_LTOHRB_NOTC_INP_STOP_REQUEST,
        E_LTOHRB_NOTC_INT_ST_STOPPING,
        (FSM_ACTION) Ltohrb_NotcHandleStopRequest ),

    E(  E_LTOHRB_NOTC_INT_ST_FATAL,
        E_LTOHRB_NOTC_INP_STOP_REQUEST,
        E_LTOHRB_NOTC_INT_ST_RELEASING,
        (FSM_ACTION) Ltohrb_NotcReleaseConnection ),

    E(  E_LTOHRB_NOTC_INT_ST_RUNNING,
        E_LTOHRB_NOTC_INP_FATAL,
        E_LTOHRB_NOTC_INT_ST_FATAL,
        (FSM_ACTION) Ltohrb_NotcHandleFatalErrorInRun ),

    E(  E_LTOHRB_NOTC_INT_ST_STOPPING,
        E_LTOHRB_NOTC_INP_STOPPED,
        E_LTOHRB_NOTC_INT_ST_RELEASING,
        (FSM_ACTION) Ltohrb_NotcReleaseConnection ),

    E(  E_LTOHRB_NOTC_INT_ST_RELEASING,
        E_LTOHRB_NOTC_INP_RELEASED,
        E_LTOHRB_NOTC_INT_ST_STOPPING_RB,
        (FSM_ACTION) Ltohrb_NotcStopRB ),

    E(  E_LTOHRB_NOTC_INT_ST_STOPPING_RB,
        E_LTOHRB_NOTC_INP_RB_STOPPED,
        E_LTOHRB_NOTC_INT_ST_CLEANING_UP,
        (FSM_ACTION) Ltohrb_NotcCleanup ),

};

/* content streaming sessions */
static  LTOHRB_NOTC_SESSION Ltohrb_NotcSession[LTOHRB_NOTC_MAX_SESSIONS];
static  XLONG                    NoOfSessionsInUse = 0;

/*  Module initialization variable */
static XBOOL IsModuleInitialized = XFALSE;

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_Init(void)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_Notc_Init")
    XSTATUS                 stat = X_OK;
    FSM_INIT                init; /* FSM initialization structure */
    int idx;
    PLAYER_PLUGIN_PARAMS    player_parm = {NULL};

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    if(IsModuleInitialized==XFALSE)
    {
        /* Initialize the entire content streaming instances to null values. */
        memset(Ltohrb_NotcSession, 0, sizeof(LTOHRB_NOTC_SESSION) * LTOHRB_NOTC_MAX_SESSIONS);
        /* Set the common parts of the FSM Initialization for all content streaming Sessions. */
        memset( &init, 0, sizeof(FSM_INIT));

        init.num_entries  = XELEMENTS(LivetohorizontalEntries);
        init.entries      = LivetohorizontalEntries;
        strcpy (init.name, "LTOHRB_NOTC_FSM" );

        for (idx = 0; idx < LTOHRB_NOTC_MAX_SESSIONS; idx++)
        {
            init.data = (void *)(&(Ltohrb_NotcSession[idx]));
            Ltohrb_NotcSession[idx].fsm = FSM_Init(&init);
        }

        NoOfSessionsInUse = 0;
        if(stat == X_OK)
        {
            /*Register the content streaming plugin with unfied player*/
            player_parm.fp_player_start = Ltohrb_NotcStart;
            player_parm.fp_player_stop = Ltohrb_NotcStop;
            stat = (XSTATUS)PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE_TO_HORIZONTAL_DEVICE,
                &player_parm );
        }

        if(stat==X_OK/*PLAYER_STATUS_OK*/)
        {
            IsModuleInitialized = XTRUE;
        }

        XDEBUG_LOW_REPORT_2 (0u, "ModuleInitialized:%d stat:%d", IsModuleInitialized, stat );

    }
    else
    {
        XDEBUG_ERROR_0(0u,"Ltohrb_Notc streaming module is already initialized");
        stat=XSTATUS_OK;
    }
    XDEBUG_HIGH_REPORT_1(0u,": End Stat:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason )
{
    XDEBUG_DEFINE_FUNC("Ltohrb_Notc_Term")

    XULONG    ticksPerTenthSec = 0;
    XBOOL     PendingStop = XTRUE;
    XSTATUS   stat       = X_OK;
    XUSHORT   idx = 0;
    ULONG     StopReason=PLAYER_ERROR_REASON_USER_REQUESTED;
    if(IsModuleInitialized == XTRUE)
    {
        ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

        /* Issue stop orders for all Ltohrb_Notc streaming sessions, and wait until all have stopped. */
        while (PendingStop == XTRUE)
        {
            PendingStop = XFALSE;
            for (idx = 0 ; idx < LTOHRB_NOTC_MAX_SESSIONS; idx++)
            {
                if(Ltohrb_NotcSession[idx].IsInUse)
                {
                    PendingStop = XTRUE;

                    if(StopRecReason==E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED)
                    {
                        StopReason = PLAYER_ERROR_REASON_DEVICE_ACTIVITY_STOPPED;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE)
                    {
                        StopReason = PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_THERMAL_SHUTDOWN)
                    {
                        StopReason = E_XREC_WARN_REASON_THERMAL_SHUTDOWN;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_STOPPED_FOR_SCANNING)
                    {
                        StopReason = PLAYER_ERROR_REASON_STOPPED_FOR_SCANNING;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_CARD_REMOVED)
                    {
                        StopReason = PLAYER_ERROR_REASON_CARD_REMOVED;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_FEATURE_DISABLED)
                    {
                        StopReason = PLAYER_ERROR_REASON_FEATURE_DISABLED;
                    }
                    else if(StopRecReason==E_XREC_ERR_REASON_REQUESTED)
                    {
                        StopReason = PLAYER_ERROR_REASON_USER_REQUESTED;
                    }
                    Ltohrb_NotcStop((PLAYER_SESSION_HANDLE)&Ltohrb_NotcSession[idx], PLAYER_STOP_MODE_DEFAULT, StopReason);

                    XDEBUG_LOW_REPORT_1(0u,"Stopping Ltohrb_Notc streaming session = %d ", &Ltohrb_NotcSession[idx]);
                }
            }
            if(PendingStop == XTRUE)
                X_NDS_OS_Time_Delay(ticksPerTenthSec);
        }

        if(IsTerm==XTRUE)
        {
            /*Unregister the Ltohrb_Notc streaming plugin with unfied player*/
            if(stat == X_OK)
               stat = (XSTATUS)PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_LIVE_TO_HORIZONTAL_DEVICE);


            /* Clear finite state machines for all content streaming sessions. */
            for( idx = 0; idx < LTOHRB_NOTC_MAX_SESSIONS; idx++ )
            {
                if( 0 != Ltohrb_NotcSession[ idx ].fsm ) {
                   FSM_Term( Ltohrb_NotcSession[ idx ].fsm );
                   Ltohrb_NotcSession[ idx ].fsm = 0;
                }
            }
            if(stat == X_OK)
            {

                NoOfSessionsInUse = 0;
                IsModuleInitialized = XFALSE;
            }
        }

        XDEBUG_LOW_REPORT_1(0u,"Ltohrb_Notc streaming module is terminated with status =   %d",stat);
    }
    else
    {
        XDEBUG_ERROR_0(0u,"Module is already terminated");
        stat = X_OK;
    }

    return stat;

}


/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_DebugDisplay(void)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_Notc_DebugDisplay")
    XSTATUS stat    =   XSTATUS_OK;
    XSTATUS lock_stat = XSTATUS_OK;
    int     idx;
    XUSHORT tc_state;

    /* Lock the content streaming module data. */
    LTHS_LOCK();

    XDEBUG_LOW_REPORT_0(0u,"========== content streaming sessions =========\n");

    /* Print session count. */
    XDEBUG_LOW_REPORT_1(0u, "Sessions in use: %d\n", NoOfSessionsInUse );
    XDEBUG_LOW_REPORT_0(0u,"======================================\n");

    /* Print information on each valid session. */
    for (idx=0; idx<LTOHRB_NOTC_MAX_SESSIONS; idx++) {
        if (Ltohrb_NotcSession[idx].IsInUse) {

            /* get state from the FSM */
            if (stat == X_OK) {
                stat = FSM_GetState (Ltohrb_NotcSession[idx].fsm, (XUSHORT*)&tc_state);
            }

            /* Print the session information. */
            XDEBUG_LOW_REPORT_3 (0u, "%d) handle[%d] state [%d] \n", idx, &Ltohrb_NotcSession[idx], tc_state);
        }
    }

    XDEBUG_LOW_REPORT_0(0u,"======================================\n");

    LTHS_UNLOCK();
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_Notc_Notify")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    /* Lock the Ltohrb_Notc streaming module data. */
    LTHS_LOCK();

    if (stat == X_OK) {
        /* Pass notification to the appropriate function according to type of change */
        switch (event) {
            case  E_PSC_EVENT_XCON_LTOHRB_NOTC_CREATED:
            case  E_PSC_EVENT_XCON_LTOHRB_NOTC_DESTROYED:
            case  E_PSC_EVENT_XCON_LTOHRB_NOTC_START:
            case  E_PSC_EVENT_XCON_LTOHRB_NOTC_STOPPED:
            case  E_PSC_EVENT_XCON_LTOHRB_NOTC_WARNING:
            case  E_PSC_EVENT_XCON_LTOHRB_NOTC_ERROR:
            case  E_PSC_EVENT_XCON_LTOHRB_NOTC_BOF:
            case  E_PSC_EVENT_XCON_LTOHRB_NOTC_EOF:
                stat = Ltohrb_NotcHandleXconnChanged (event, pEventData);
                break;

            case E_PSC_EVENT_RB_STARTED:
            case E_PSC_EVENT_RB_STOPPED:
                stat = RBHandleRBEvent (event, pEventData );

            default:
                break;
        } /* switch */
    }

    /* Unlock the Ltohrb_Notc streaming module data. */
    LTHS_UNLOCK();

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_ReceiveMsg (_in_  XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_Notc_ReceiveMsg")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    LTOHRB_NOTC_SESSION *this = XNULL; /* Ltohrb_Notc session to receive the message */

    /* lock the Ltohrb_Notc streaming module data */
    LTHS_LOCK();

    this = (LTOHRB_NOTC_SESSION *)msg ->LTOHRB_NOTC_INSTANCE_HANDLE;

    /* Dispatch the message to the appropriate handler. */
    if (stat == X_OK)
    {
        switch (msg ->LTOHRB_NOTC_MSG_TYPE)
        {
            case E_LTOHRB_NOTC_MSG_TYPE_FSM:
                stat = Ltohrb_NotcFSMInput (this, msg ->LTOHRB_NOTC_MSG_FSM_INPUT, XFALSE);
                break;
            default:
                XDEBUG_ASSERT_ZERO ("Unknown message type");
                break;
        }
    }

    LTHS_UNLOCK();

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Ltohrb_Notc_ResourceRetry(_in_  PSC_RCM_JOB_HANDLE rcm_job_handle)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_Notc_ResourceRetry")

    XSTATUS     stat = X_OK;
    XSTATUS     lock_stat = X_ERROR;
    LTOHRB_NOTC_SESSION *this = XNULL;
    XUCHAR idx;

    /* lock the Ltohrb_Notc module data */
    LTHS_LOCK();

    /* locate object according to program id */
    for (idx = 0; idx < LTOHRB_NOTC_MAX_SESSIONS; idx ++)
    {
        if(Ltohrb_NotcSession[idx].IsInUse && (Ltohrb_NotcSession[idx].job_handle==rcm_job_handle))
        {
            this = &Ltohrb_NotcSession[idx];
        }
    }
    if(this!=XNULL)
    {
        PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STARTING, 0 );
        Ltohrb_NotcFSMInput(this, E_LTOHRB_NOTC_INP_RETRY_RESOURCE_ALLOCATION,XTRUE);
    }

    LTHS_UNLOCK();
    return stat;
}

PUBFUNC XSTATUS Ltohrb_Notc_GetInfo(
                _in_  XCONNECTION xconnection,
                _in_  XCONN_EXT_INFO_TYPE xcon_type,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XSTATUS stat = X_OK;
    LTOHRB_NOTC_SESSION *this = XNULL;
    int idx = -1;
    XSTATUS     lock_stat = X_ERROR;
    XUCHAR      *license = NULL;
    XUCHAR      sub_license[MAX_DRM_SUB_LICENSE_LEN];
    XBIGDATA       licenseData;

    XDEBUG_DEFINE_FUNC("Ltohrb_Notc_GetInfo")

    /* lock the Liveto horizontal module data */
    LTHS_LOCK();

        /* locate object according to program id */
    for (idx = 0; idx < LTOHRB_NOTC_MAX_SESSIONS; idx ++)
    {
        if(Ltohrb_NotcSession[idx].IsInUse && (Ltohrb_NotcSession[idx].xcon==xconnection))
        {
            this = &Ltohrb_NotcSession[idx];
        }
    }

    if(this==NULL)
    {
        stat = XSTATUS_NO_MATCH;
    }

    if (stat == X_OK)
    {
        stat = PVR_GetCatalogHandle (&this->cat_handle);
    }

    if (stat == X_OK)
    {
            /* Get a handle to the program associated with the session */
        stat = XCATALOG_FindById (this->cat_handle, &this->prog_handle, this->prog_id);
    }

    if(stat == X_OK)
    {
        if(((xconn_ext_info->INFO.drm_info.drm_license_blob)!=NULL)
            && ((xconn_ext_info->INFO.drm_info.drm_sublicense_index)!=NULL))
        {
            license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
            if(license == NULL)
            {
                return X_ERROR;
            }
            licenseData.data = license;
            licenseData.length = MAX_DRM_LICENSE_LEN;
            stat = XPVR_GetLicenseData(this->cat_handle, this->prog_handle, licenseData.data, &licenseData.length);
            XDEBUG_LOW_REPORT_2 ( 0u, "LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );

            if(licenseData.length > MAX_DRM_LICENSE_LEN)
            {
                XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid LICENSE_BLOB length! rounded off to MAX" );
                licenseData.length = MAX_DRM_LICENSE_LEN;
            }

            if(stat == X_OK)
            {
                memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,licenseData.data,licenseData.length);
                xconn_ext_info->INFO.drm_info.drm_license_blob_length = (XULONG)licenseData.length;

                licenseData.data = sub_license;
                licenseData.length = MAX_DRM_SUB_LICENSE_LEN;
                stat = XCATALOG_GetPropData(this->cat_handle,this->prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&licenseData);
                XDEBUG_LOW_REPORT_2 ( 0u, "SUB_LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );

                if(licenseData.length > MAX_DRM_SUB_LICENSE_LEN)
                {
                    XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                    licenseData.length = MAX_DRM_SUB_LICENSE_LEN;
                }
                if(stat == X_OK)
                {
                    memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,licenseData.data,licenseData.length);
                    xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)licenseData.length;
                }
            }
            if(license != NULL)
            {
                xcfree(license);
            }
        }
        else
        {
            stat = XSTATUS_NULL_POINTER;
        }
    }

    // Currently implementaion is not required
    LTHS_UNLOCK();

    return stat;
}

PUBFUNC XSTATUS Ltohrb_NotcFindByXcon ( _in_ XCONNECTION xcon,
                        _out_   PLAYER_SESSION_HANDLE   *handle )
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcFindByXcon ")

    XSTATUS     stat = XSTATUS_NOT_AVAILABLE;
    XSHORT      idx;
    XSTATUS     lock_stat = X_ERROR;

    /* lock the transcode module data */
    LTHS_LOCK();

    /* locate object according to program id */
    for (idx = 0; idx < LTOHRB_NOTC_MAX_SESSIONS; idx ++)
    {
        if(Ltohrb_NotcSession[idx].IsInUse && (Ltohrb_NotcSession[idx].xcon ==xcon))
        {
            *handle = (PLAYER_SESSION_HANDLE *)&(Ltohrb_NotcSession[idx]);
            stat = XSTATUS_OK;
            break;
        }
    }

    LTHS_UNLOCK();

    XDEBUG_LOW_REPORT_3 (0u, "xcon:%d handle:%d stat:%d", xcon, *handle, stat );

    return stat;

}

PUBFUNC XSTATUS Ltohrb_NotcSetPlayingProgid (
                        _in_    PLAYER_SESSION_HANDLE   handle,
                        _in_    XPROGRAM_ID             playing_prog_id )
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcSetPlayingProgid")

    XSTATUS                 stat = X_OK;
    LTOHRB_NOTC_SESSION     *this;
    XSTATUS                 lock_stat = X_ERROR;

    this = (LTOHRB_NOTC_SESSION*) handle;

    if(this==NULL)
    {
        return XSTATUS_INVALID_PARAMS;
    }

    /* lock the transcode module data */
    LTHS_LOCK();

    XDEBUG_LOW_REPORT_3 (0u, "handle:%d old_prog_id:%d new_prog_id:%d",
        handle, this->prog_id, playing_prog_id );

    this->prog_id = playing_prog_id;

    LTHS_UNLOCK();

    return stat;

}


PUBFUNC XSTATUS Ltohrb_NotcGetPlayingProgid (
                        _in_    PLAYER_SESSION_HANDLE   handle,
                        _out_   XPROGRAM_ID             *playing_prog_id )
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcGetPlayingProgid")

    XSTATUS                     stat = X_OK;
    LTOHRB_NOTC_SESSION *this;
    XSTATUS                     lock_stat = X_ERROR;

    this = (LTOHRB_NOTC_SESSION*) handle;

    if(this==NULL)
    {
        return XSTATUS_INVALID_PARAMS;
    }

    /* lock the transcode module data */
    LTHS_LOCK();

    XDEBUG_LOW_REPORT_3 (0u, "handle:%d old_prog_id:%d new_prog_id:%d", handle, this->prog_id, playing_prog_id );

    *playing_prog_id = this->prog_id;

    LTHS_UNLOCK();

    return stat;

}

PRVFUNC XSTATUS RBHandleRBEvent (
                _in_ E_PSC_EVENT event,
                _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("RBHandleRBEvent")
    XSTATUS stat=X_OK;
    int i=0;
    LTOHRB_NOTC_SESSION *this;
    XCDATA xcdata_src;

    for (i=0; i < LTOHRB_NOTC_MAX_SESSIONS; i++)
    {
        /* If the Xconnection matches ... */
        if (Ltohrb_NotcSession[i].IsInUse &&
            (UPPER_16(Ltohrb_NotcSession[i].rb_handle)== UPPER_16(pEventData ->rb_data.rb_handle)))
        {
            this = &(Ltohrb_NotcSession[i]);

            if(event==E_PSC_EVENT_RB_STARTED)
            {
                XDEBUG_LOW_REPORT_1 (0u, "Received E_PSC_EVENT_RB_STARTED for RB %d", this->rb_handle );

                stat = RbFindRecFileName(
                            this->rb_handle,
                            &this->file_name);

                XDEBUG_LOW_REPORT_1 (0u, "File name:%s", this->file_name );

                xcdata_src.data   = this ->file_name;
                xcdata_src.length = strlen((char *)(this ->file_name));

                /* Create the source locator based on the file name. */
                if (stat==X_OK)
                {
                    stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_src), XFILE_OPEN_MODE_LINEAR_APPEND, &this->ContentStreamingSrc);

                }

                Ltohrb_NotcFSMInput(this,E_LTOHRB_NOTC_INP_RB_STARTED,XTRUE);
            }
            if(event==E_PSC_EVENT_RB_STOPPED)
            {
                XDEBUG_LOW_REPORT_1 (0u, "Received E_PSC_EVENT_RB_STOPPED for RB %d", this->rb_handle );
                Ltohrb_NotcFSMInput(this,E_LTOHRB_NOTC_INP_RB_STOPPED,XTRUE);
            }
        }
    }

    return stat;
}


/*==============================================================================*/
/*                              Local functions                                 */
/*==============================================================================*/

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS Ltohrb_NotcStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcStart")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    LTOHRB_NOTC_SESSION    *pLtohrb_NotcSession = XNULL; /* the content streaming session object */
    XBOOL               is_new = XFALSE; /* whether this is a new content streaming or not */
    *pHandle = (PLAYER_SESSION_HANDLE)LTOHRB_NOTC_HANDLE_ILLEGAL;

    /* lock the Ltohrb_Notc streaming module data */
    LTHS_LOCK();

    XDEBUG_LOW_REPORT_1(0u,"Enter with UP unique id: %d\n",st_param->unique_id);

    /* Allocate a new Ltohrb_Notc streaming session. */
    if (stat == X_OK) {
        stat = Ltohrb_NotcAllocateNew (st_param, &pLtohrb_NotcSession, &is_new);
        if (stat == X_OK)
        {
            *pHandle = (PLAYER_SESSION_HANDLE)pLtohrb_NotcSession;
        }
        XDEBUG_LOW_REPORT_3(0u,"is_new: %d, session_id:%lu, stat: %d\n",is_new,*pHandle,stat);
    }

    /* Start the playback */
    if(stat==X_OK)
    {
        if(is_new==XTRUE)
        {
            stat = Ltohrb_NotcStartNew(pLtohrb_NotcSession);

            if((stat!=XSTATUS_OK)||(stat!=XSTATUS_ASYNCHRONOUS))
            {
                XDEBUG_LOW_REPORT_1 (0u, " streaming  should start %d", stat );
            }
            else
            {
                if(pLtohrb_NotcSession ->xcon !=XCONNECTION_INVALID)
                {
                    PANEL_StopLtohrb_Notc(pLtohrb_NotcSession->xcon, pLtohrb_NotcSession->stop_mode, 0);
                    PANEL_AllowRelease(pLtohrb_NotcSession->xcon);
                }

                Ltohrb_NotcFree(pLtohrb_NotcSession);

                XDEBUG_LOW_REPORT_1 (0u, "Failed to start content streaming %d", stat );
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_0 (0u, "Ltohrb_Notc streaming is already running" );
            stat = LTOHRB_NOTC_ERR_ALREADY_RUNNING;
        }
    }

    LTHS_UNLOCK();
    return Ltohrb_NotcConvertXstatusToPstatus(stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC STATUS Ltohrb_NotcStartNew (_in_ LTOHRB_NOTC_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcStartNew")

    return Ltohrb_NotcFSMInput(this, E_LTOHRB_NOTC_INP_NEW_REQUEST,XTRUE);;
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS Ltohrb_NotcAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param,
                                            _out_ LTOHRB_NOTC_SESSION **ppNew_Ltohrb_Notc_session,
                                            _out_ XBOOL *pIs_new )
{

    XDEBUG_DEFINE_FUNC("Ltohrb_NotcAllocateNew")

    XSTATUS                     stat = X_OK;
    int                         i = 0;
    int                         new_idx = -1;  /* idx of the new object */
    int                         old_idx = -1;  /* idx of the old object (if found) */
    XLOCATOR                    tempDestn;
    SERVICE_REF                 service_info;
    NDS_TIME                    current_time;
    GENRE_SCH_GRID_EVENT        event_info={0};
    XUCHAR                      max_events=1;
    LTOHRB_NOTC_SESSION     *this;

    /*
       Find a free entry in Ltohrb_Notc streaming instance list and check if the requested Ltohrb_Notc streaming
       exists already
       new_idx is free entry
       old_idx is matching content streaming entry
    */


    if(stat==X_OK)
    {
        stat = XMW_LOCATOR_MakeContext(st_param->context_id,&tempDestn);
    }

    if(stat == X_OK)
    {
        for (i=0; i < LTOHRB_NOTC_MAX_SESSIONS; i++)
        {
            if (Ltohrb_NotcSession[i].IsInUse==XFALSE)
            {
                if (new_idx == -1)
                {
                    new_idx = i;
                }
            }
            /*Need to compare the locator */
            else if(/*(Ltohrb_NotcSession[i].src == tempSrc)&&*/\
                        (Ltohrb_NotcSession[i].context_id == st_param->context_id))
            {
                old_idx = i;
                break;
            }

        }
    }

    XDEBUG_LOW_REPORT_3 ( 0u, "NewIndex:%d OldIndex:%d stat:%d", new_idx, old_idx, stat );
    if (stat == X_OK)
    {
        /* if there was no Ltohrb_Notc streaming entry matching */
        if (old_idx == -1)
        {
            /* If there is no free slot for a new session return error. */
            if (new_idx == -1)
            {
                stat = LTOHRB_NOTC_ERR_NOT_FOUND;
            }
            else
            {
                XDEBUG_LOW_REPORT_1 (0u, "Found a new free instance at index %d", new_idx );
                /* Allocate a new session and initialize its members */
                Ltohrb_NotcSession[new_idx].IsInUse = XTRUE;
                *pIs_new = XTRUE;

                /*Initialize the session to default values*/
                stat = Ltohrb_NotcInitializeEntry ( &Ltohrb_NotcSession[new_idx] );
                if(stat == X_OK)
                {
                    Ltohrb_NotcSession[new_idx].dest = tempDestn;
                    //Ltohrb_NotcSession[new_idx].src = tempSrc;
                    Ltohrb_NotcSession[new_idx].unique_id = st_param->unique_id;
                    Ltohrb_NotcSession[new_idx].context_id = (CONTEXT_ID)st_param->context_id;
                    this = &Ltohrb_NotcSession[new_idx];
                    XDEBUG_LOW_REPORT_1 (0u, "Initialized free instance at index %d", new_idx );

                }
                else
                {
                    Ltohrb_NotcSession[new_idx].IsInUse = XFALSE;
                    ++NoOfSessionsInUse;
                }

            }

        }
        else /* There was a match - return its idx. */
        {
            *pIs_new  = XFALSE;
            new_idx = old_idx;

            XDEBUG_LOW_REPORT_1 (0u, "Reusing already existing instance at index %d", new_idx );
            this = &Ltohrb_NotcSession[new_idx];
        }

        /* Return the session object address. */
        if (stat == X_OK)
        *ppNew_Ltohrb_Notc_session = &(Ltohrb_NotcSession[new_idx]);
    }

    if(stat==XSTATUS_OK)
    {
        stat = CU_GetContentReference(
                        st_param->content_id,
                        CU_GET_REF_TYPE_SERVICE_REF,
                        &service_info,
                        sizeof(service_info));
    }

    XDEBUG_LOW_REPORT_1 ( 0u, " CU_GetContentReferencestat:%d",  stat );

    if(stat==XSTATUS_OK)
    {
        stat = GetUtcNdsCurrentTime(&current_time);
    }

    XDEBUG_LOW_REPORT_1 ( 0u, " GetUtcNdsCurrentTime stat:%d",  stat );

    if(stat==XSTATUS_OK)
    {
        event_info.event_start_day = current_time.mjd;
        event_info.event_start_time = current_time.mutc;

        if ( APISchEventServiceGroup(
                                &service_info,
                                0,
                                0,
                                &event_info,
                                &max_events,
                                XTRUE)!=X_OK)
        {
            XDEBUG_LOW_REPORT_0 (0u, "Failed to get event info" );
            stat = XSTATUS_ERROR;
        }
        XDEBUG_LOW_REPORT_1 ( 0u, " APISchEventServiceGroup stat:%d",  stat );
    }

    if(stat==XSTATUS_OK)
    {
        this->event_ref.service_id = service_info.service_id;
        this->event_ref.transport_stream_id = service_info.transport_stream_id;
        this->event_ref.original_network_id = service_info.original_network_id;
        this->event_ref.event_id = event_info.event_id;

        XDEBUG_LOW_REPORT_4 (
            0u,
            "<TAG1> service_id:%d transport_stream_id:%d original_network_id:%d event_id:%d\n",
            this->event_ref.service_id,
            this->event_ref.transport_stream_id,
            this->event_ref.original_network_id,
            this->event_ref.event_id );


        stat = XMW_LOCATOR_EVENT_Make(
                            XTRUE,
                            this->event_ref,
                            &this->event_locator);

        XDEBUG_LOW_REPORT_1 (0u, "XMW_LOCATOR_EVENT_Make stat:%d", stat );
    }

    if(stat==X_OK)
    {
        this->con_id = E_XCONNID_PLAY_TO_HORIZONTAL;

        if ( XMW_LOCATOR_MakeFromLocatorEvent(
                                    &this->event_locator,
                                    &this->RBRecSrc)==XNULL )
        {
            XDEBUG_LOW_REPORT_0 ( 0u, "Failed to make event locator for RB" );
            stat = XSTATUS_ERROR;
        }
    }


    XDEBUG_LOW_REPORT_2(0u,"is_new: %d, stat: %d", *pIs_new,stat);
    return stat;
}

PUBFUNC XSTATUS Ltohrb_Notc_GetLicense(
                _in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_Notc_GetLicense")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    XUCHAR              idx = 0;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;
    LTOHRB_NOTC_SESSION *this;
    XUCHAR      *license = NULL;
    XUCHAR      sub_license[MAX_DRM_SUB_LICENSE_LEN];
    XBIGDATA       licenseData;

    /* lock the transcode module data */
    LTHS_LOCK();

        /* locate object according to program id */
    for (idx = 0; idx < LTOHRB_NOTC_MAX_SESSIONS; idx ++)
    {
        if(Ltohrb_NotcSession[idx].IsInUse && (Ltohrb_NotcSession[idx].xcon==xcon))
        {
            this = &Ltohrb_NotcSession[idx];
        }
    }

    if(this==NULL)
    {
        stat = XSTATUS_NO_MATCH;
    }

    if(stat==X_OK)
    {
        stat = PVR_GetCatalogHandle(&cat_handle);
    }

    if(stat == X_OK)
    {
        stat = XCATALOG_FindById(cat_handle,&prog_handle,this->prog_id);
    }

    XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );

    if(stat == X_OK)
    {
        if(((xconn_ext_info->INFO.drm_info.drm_license_blob)!=NULL)
            && ((xconn_ext_info->INFO.drm_info.drm_sublicense_index)!=NULL)){
            license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
            if(license == NULL)
            {
                return X_ERROR;
            }
            licenseData.data = license;
            licenseData.length = MAX_DRM_LICENSE_LEN;
            stat = XPVR_GetLicenseData(cat_handle, prog_handle, licenseData.data, &licenseData.length);
            XDEBUG_LOW_REPORT_2 ( 0u, "LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );

            if(licenseData.length > MAX_DRM_LICENSE_LEN)
            {
                XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid LICENSE_BLOB length! rounded off to MAX" );
                licenseData.length = MAX_DRM_LICENSE_LEN;
            }

            if(stat == X_OK)
            {
                memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,licenseData.data,licenseData.length);
                xconn_ext_info->INFO.drm_info.drm_license_blob_length = (XULONG)licenseData.length;

                licenseData.data = sub_license;
                licenseData.length = MAX_DRM_SUB_LICENSE_LEN;
                stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&licenseData);
                XDEBUG_LOW_REPORT_2 ( 0u, "SUB_LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );

                if(licenseData.length > MAX_DRM_SUB_LICENSE_LEN)
                {
                    XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                    licenseData.length = MAX_DRM_SUB_LICENSE_LEN;
                }
                if(stat == X_OK)
                {
                    memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,licenseData.data,licenseData.length);
                    xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)licenseData.length;
                }
            }
            if(license != NULL)
            {
                xcfree(license);
            }
        }
        else
        {
            stat = XSTATUS_NULL_POINTER;
        }
    }

    /* Unlock the play module data. */
    LTHS_UNLOCK();

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    return stat;
}

/*Getting the content encryption type property for the catalog entries while playback*/
PUBFUNC XSTATUS Ltohrb_Notc_GetEncryptionType(_in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    LTOHRB_NOTC_SESSION *this;
    XUCHAR              idx = 0;
    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

    XDEBUG_DEFINE_FUNC("Ltohrb_Notc_GetEncryptionType")
   /* lock the transcode module data */
    LTHS_LOCK();

        /* locate object according to program id */
    for (idx = 0; idx < LTOHRB_NOTC_MAX_SESSIONS; idx ++)
    {
        if(Ltohrb_NotcSession[idx].IsInUse && (Ltohrb_NotcSession[idx].xcon==xcon))
        {
            this = &Ltohrb_NotcSession[idx];
        }
    }

    if(this==NULL)
    {
        stat = XSTATUS_NO_MATCH;
    }

    if(stat==X_OK)
    {
        stat = PVR_GetCatalogHandle(&this ->cat_handle);
    }

    if(stat == X_OK)
    {
        stat = XCATALOG_FindById(this ->cat_handle,&this ->prog_handle,this->prog_id);
    }

    XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", this ->cat_handle, this ->prog_handle );
    if(stat == X_OK)
    {
        stat = XCATALOG_GetPropChar(this ->cat_handle,this ->prog_handle,E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE,&encryption_type);

        XDEBUG_LOW_REPORT_2 ( 0u, "encryption_type stat:%d type:%d", stat, encryption_type );

        if(stat == X_OK)
        {
            xconn_ext_info->INFO.program.prog_info.encryption_type = encryption_type;
        }
        else
        {
            XDEBUG_LOW_REPORT_1 ( 0u, "ERROR for E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE stat:%d", stat );
        }
    }

     /* Unlock the play module data. */
     LTHS_UNLOCK();

     XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

     return stat;

}
PUBFUNC XBOOL Ltohrb_Notc_IsInUse (_in_ XCONNECTION xconn )
{
	XDEBUG_DEFINE_FUNC("Ltohrb_Notc_IsInUse")
    XSTATUS     stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	XUCHAR		indx;

	/* lock the transcode module data */
	LTHS_LOCK();

	/* locate object according to program id */
	for (indx = 0; indx < LTOHRB_NOTC_MAX_SESSIONS; indx ++)
	{
		if(Ltohrb_NotcSession[indx].IsInUse && (Ltohrb_NotcSession[indx].xcon ==xconn))
		{
			LTHS_UNLOCK();
			return XTRUE;
		}
	}


	LTHS_UNLOCK();
	return XFALSE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ltohrb_NotcInitializeEntry( _in_ LTOHRB_NOTC_SESSION *this)
/*!<
  \Description: Initializes data for a new content streaming object.
  \Parameters:
        this - the object to initialize data for.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcInitializeEntry")

    XCHAR name_str[20] = "";

    /* set default connection */
    this->xcon = XCONNECTION_INVALID;

    /* set to default values */
    this ->context_id = -1;
    this->con_id = E_XCONNID_UNDEF;
    this ->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    this ->cat_handle = XCATHANDLE_ILLEGAL;
    this ->prog_handle = XPROGHANDLE_ILLEGAL;

    sprintf ((char *)name_str, "LiveToHorizantal");
    FSM_SetName (this ->fsm, name_str);
    FSM_SetState(this ->fsm, E_LTOHRB_NOTC_INT_ST_NONE );

    return X_OK;
}


/*===========================================================================*/
PRVFUNC STATUS Ltohrb_NotcStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcStop")

    XSTATUS                 stat = X_OK;
    XSTATUS                 lock_stat = X_ERROR;
    LTOHRB_NOTC_SESSION        *this = XNULL;   /* Ltohrb_Notc streaming session object */

    LTHS_LOCK();

    XDEBUG_LOW_REPORT_1(0u,"Enter with session handle %d\n",pHandle);

    /* Fetch the associated Ltohrb_Notc streaming session object. */
    this = (LTOHRB_NOTC_SESSION *) pHandle;

    if (stat==X_OK)
    {
        /*Set the stop_mode and stop_error*/
        this->stop_mode = stop_mode;
        this->stop_error = stop_error;
    }

    /* Issue the STOP message synchronously. */
    if (stat == X_OK)
        stat = Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_STOP_REQUEST, XTRUE);

    LTHS_UNLOCK();

    XDEBUG_LOW_REPORT_2(0u,"stopped handle:%d, stat:%d \n", pHandle, stat);

    return Ltohrb_NotcConvertXstatusToPstatus(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ltohrb_NotcFree(_in_ LTOHRB_NOTC_SESSION * this)
/*!<
  \Description: Releases an entry of LTOHRB_NOTC_SESSION session.
  \Parameters:
        this - the entry to free.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcFree")

    /* Protect against duplicate counting. */
    if (this->IsInUse)
    {
        this->IsInUse = XFALSE;
        --NoOfSessionsInUse;
    }
    Ltohrb_NotcInitializeEntry(this);

    return X_OK;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ltohrb_NotcLock(void)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcLock")

#if 0
    XSTATUS stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    /* Obtain a catalog handle. */
    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }
    if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
    }

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"Ltohrb_NotcLock");
    }
    XDEBUG_ASSERT (stat == X_OK);
#endif

    return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ltohrb_NotcUnlock(void)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcUnlock")

#if 0
    XSTATUS stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    /* Obtain a catalog handle. */
    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }
    /* Unlock the module data. */
    if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
    }

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"Ltohrb_NotcUnlock");
    }
    XDEBUG_ASSERT (stat == X_OK);
#endif

    return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ltohrb_NotcHandleXconnChanged(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcHandleXconnChanged")

    XSTATUS  stat = X_OK;
    int     i = 0;
    LTOHRB_NOTC_SESSION *xcon_livetohorizontal_session    = XNULL;

    XDEBUG_LOW_REPORT_1 ( 0u, "Ltohrb_Notc streaming module received event:%d", event );

    for (i=0; i < LTOHRB_NOTC_MAX_SESSIONS; i++) {

        /* If the Xconnection matches ... */
        if (Ltohrb_NotcSession[i].IsInUse &&
            (Ltohrb_NotcSession[i].xcon == pEventData ->xcon_data.xcon)) {

            xcon_livetohorizontal_session = &(Ltohrb_NotcSession[i]);

            XDEBUG_LOW_REPORT_1 (0u, "Ltohrb_Notc streaming session idx %d received the event", i );

            switch (event) {

                case E_PSC_EVENT_XCON_LTOHRB_NOTC_CREATED:
                {
                    stat = Ltohrb_NotcFSMInput (xcon_livetohorizontal_session, E_LTOHRB_NOTC_INP_PANEL_CONFIGURED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LTOHRB_NOTC_DESTROYED:
                {
                    stat = Ltohrb_NotcFSMInput (xcon_livetohorizontal_session, E_LTOHRB_NOTC_INP_RELEASED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LTOHRB_NOTC_START:
                {
                    stat = Ltohrb_NotcFSMInput (xcon_livetohorizontal_session, E_LTOHRB_NOTC_INP_RUNNING, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LTOHRB_NOTC_STOPPED:
                {
                    stat = Ltohrb_NotcFSMInput (xcon_livetohorizontal_session, E_LTOHRB_NOTC_INP_STOPPED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LTOHRB_NOTC_WARNING:
                {
                    stat = Ltohrb_NotcFSMInput (xcon_livetohorizontal_session, E_LTOHRB_NOTC_INP_WARNING, XTRUE);
                }
                break;


                case E_PSC_EVENT_XCON_LTOHRB_NOTC_ERROR:
                {
                    //xcon_livetohorizontal_session->player_reason = (PLAYER_ERROR_REASON)pEventData ->xcon_data.extra;
                    xcon_livetohorizontal_session->player_reason = (PLAYER_ERROR_REASON)PLAYER_ERROR_REASON_MGW_NETWORK_ERROR;
                    XDEBUG_LOW_REPORT_1 (0u, "Posting error INP_FATAL to Ltohrb_Notc fsm reason:%d", xcon_livetohorizontal_session->player_reason );
                    stat = Ltohrb_NotcFSMInput (xcon_livetohorizontal_session, E_LTOHRB_NOTC_INP_FATAL, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LTOHRB_NOTC_BOF:
                case E_PSC_EVENT_XCON_LTOHRB_NOTC_EOF:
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

    XDEBUG_LOW_REPORT_4(0u,"xcon: %d, event:%d, extra:%d, stat:%d \n",
            pEventData ->xcon_data.xcon, event, pEventData ->xcon_data.extra, stat);

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ltohrb_NotcSendMessage(_in_  XMSG *pMsg)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcSendMessage")

    XSTATUS stat = X_OK;

    /* Add general fields used for all the messages of the transcode module. */
    pMsg -> XCLASS = PSC_MSG_CLASS;

    /* send the message */
    if (stat == X_OK) {
        stat = XTV_SendMessage (pMsg);
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ltohrb_NotcFSMInput(   _in_ LTOHRB_NOTC_SESSION * this,
                                    _in_ E_LTOHRB_NOTC_INPUT fsm_input,
                                    _in_ XBOOL is_async)

{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcFSMInput")

    XSTATUS stat = X_OK;
    XMSG msg;     /* message to be sent in case of asynchronous handling */

    if (is_async == XTRUE) {
        /* send message to handle state transitions */
        msg.LTOHRB_NOTC_MSG_TYPE = E_LTOHRB_NOTC_MSG_TYPE_FSM;
        msg.LTOHRB_NOTC_INSTANCE_HANDLE = this;
        msg.LTOHRB_NOTC_MSG_FSM_INPUT = fsm_input;
        stat = Ltohrb_NotcSendMessage (&msg);
    } else {
        /* Process the input by the FSM immediately. */
        stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcCreateRCMJob (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcFSMInput")

    XDEBUG_LOW_REPORT_0 (0u, "Entered" );
    Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_RCM_ACQUIRE_RESOURCES, XTRUE);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcAllocateResources (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcAllocateResources")
    XDEBUG_LOW_REPORT_0 (0u, "Entered" );

    Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_RCM_RESOURCES_ACQUIRED, XTRUE);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void  Ltohrb_NotcStartingRB (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcStartingRB")

    XSTATUS     stat = X_OK;
    XSTATUS     pbag_stat = X_OK;
    PBAG_HANDLE hRbPbag;
    XPVR_RB_CONFIG  RbConfig;

    RB_GetDefaultRBConfigValues(&RbConfig);

    RbConfig.ClientProfile = XPVR_RB_CLIENT_PROFILE_CD;
    /* call RB module to start */
    if (stat == X_OK)
    {
        pbag_stat = Rb_Pbag_CreateFromRbConfig( &hRbPbag, &RbConfig);
        stat = pbag_stat;
    }

    XDEBUG_LOW_REPORT_1 (0u, "After create param bag for RB stat:%d", stat );

    if(stat==X_OK)
    {
        XDEBUG_LOW_REPORT_1 (0u, "Calling RB_StartCD", stat);

        stat = RB_Start(
                    &this->RBRecSrc,
                    &this->dest,
                    hRbPbag,
                    &this->rb_handle);

        if( X_OK == pbag_stat )
        {
            pbag_stat = Rb_Pbag_Destroy( hRbPbag );
        }
    }

    if(stat==X_OK)
    {
        this->PlayStartOffset = TIME_GAP_TO_START_STREAMING_IN_MS;
    }
}

PRVFUNC void Ltohrb_NotcConfiguringTimer(LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcConfiguringTimer")

    XSTATUS stat;

    XDEBUG_LOW_REPORT_0 (0u, "RB start notification arrive. So setting timer" );

    this->timer.timer_proc = (ALARM_REL_PROC)TimerCB;
    this->timer.userdata = this;
    this->timer.milli = this->PlayStartOffset;

    stat = ALARM_SetREL(&this->timer);

    if(stat!=OK)
    {
        Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_TIMERCB, XTRUE );
        XDEBUG_LOW_REPORT_0 (0u, "ALARM_SetREL set failed , sending the callback" );
    }
}

PRVFUNC XSTATUS TimerCB(ALARM_REL *pTimer)
{
    XDEBUG_DEFINE_FUNC("TimerCB")
     XSTATUS stat = X_OK;
    LTOHRB_NOTC_SESSION *this;

    this = pTimer ->userdata;

    XDEBUG_LOW_REPORT_0 (0u, "Timer notification arrived" );

    Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_TIMERCB, XTRUE );
    return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcConfigureConnection (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcConfigureConnection")
    XSTATUS     stat = X_OK;

    RB_GetProgram( this->rb_handle, &this->prog_id);

    stat = PANEL_Ltohrb_NotcConfigure(this->con_id,
        &this->ContentStreamingSrc, &this->dest, &this->xcon);

    XDEBUG_LOW_REPORT_2 (0u, "stat:%d xcon:%d", stat, this->xcon );

    if(stat==XSTATUS_OK)
    {
        /* No need to wait for core's callback, proceed to next state */
        Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_PANEL_CONFIGURED, XTRUE);
    }
    else if (stat==XSTATUS_ASYNCHRONOUS)
    {
        /* Need to wait until callback comes from core */
    }
    else
    {
        XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from cstreaming session %d", this );
        PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
        Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_FATAL, XTRUE );
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcWaitForRCMToRetry (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcWaitForRCMToRetry")

    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_START_SUSPENDED, 0 );

    XDEBUG_LOW_REPORT_1 (0u, "Wait for RCM's retry instruction for job:%d", this->job_handle);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcRunConnection (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcRunConnection")
    XSTATUS     stat = X_OK;

    if (stat==X_OK)
    {
        stat = PANEL_AllowRun (this->xcon);
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if((stat==X_OK)||(stat==XSTATUS_ASYNCHRONOUS))
    {
        /* No handling is requried. Wait for core's callback for run request and stay in STARTING state */
        XDEBUG_LOW_REPORT_0 (0u, "CORE returns ASYNCHRONOUS so Move to starting state");
    }
    else
    {
        XDEBUG_LOW_REPORT_0 (0u, "CORE returns ERROR. Move to free xcon and termination process");
        PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
        Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_FATAL, XTRUE );
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcHandleErrorOnConfiguring(LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcRunConnection")
#if 0
    XSTATUS stat = X_OK;
    if(stat==X_OK)
    {
        stat = PSC_RCM_ReleaseLtohrb_NotcResources(this ->job_handle,XTRUE);
    }
    /* We don't see any requirement to call begin and end seperately */
    if(stat==X_OK)
    {
        stat = PSC_RCM_ReleaseLtohrb_NotcResources(this ->job_handle,XFALSE);
    }
#endif
    PSC_RCM_DestroyJob(this ->job_handle);
    XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from cstreaming session %d", this );
    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);
    Ltohrb_NotcFree(this);
}


/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcHandleRunning (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcHandleRunning")

    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_RUNNING, 0);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcHandleStopRequest (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcHandleStopRequest")
    XSTATUS     stat = X_OK;

    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);

    stat = PANEL_StopLtohrb_Notc(this->xcon, this->stop_mode, this->stop_error);
#if 0
    if(stat==XSTATUS_OK)
    {   /* No handling is required. Wait until core's callback */

        /* Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_STOPPED, XTRUE ); */
    }
    else if (stat==XSTATUS_ASYNCHRONOUS)
#else
    if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
#endif
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcHandleFatalErrorInRun (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcHandleFatalErrorInRun")

    XDEBUG_LOW_REPORT_3 (0u, "content streaming session:0x0%08X unique_id:%d posting PLAYER_EVENT_STATE_CHANGED with STATE_FATAL reason : %d to uplayer", this, this->unique_id, this->player_reason );

    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, this->player_reason);

}


/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcReleaseConnection (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcReleaseConnection")
    XSTATUS     stat = X_OK;

    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);

    XDEBUG_LOW_REPORT_1(0u, "xcon:%d releasing", this->xcon );

    //stat = PANEL_AllowRelease(this ->xcon);
    stat = PANEL_Ltohrb_NotcAllowRelease(this->xcon, this->stop_error);

    if(stat==XSTATUS_OK)
    {
        /* No handling is required. Wait until core's callback */
        /* Ltohrb_NotcFSMInput (this, E_LTOHRB_NOTC_INP_RELEASED, XTRUE ); */
    }
    else if (stat==XSTATUS_ASYNCHRONOUS)
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void Ltohrb_NotcStopRB (LTOHRB_NOTC_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcStopRB")
    XSTATUS     stat = X_OK;
    XULONG      play_count;

    XDEBUG_LOW_REPORT_1 ( 0u, "this:%d ", this );

    stat = Ltohrb_NotcNotifyXTV (this, E_PSC_EVENT_PLAY_ENDED );

    XDEBUG_LOW_REPORT_1 (0u, "Notifying E_PSC_EVENT_PLAY_ENDED stat:%d", stat );

    stat = RB_Stop(this->rb_handle);

    this->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
}



/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS Ltohrb_NotcNotifyXTV( _in_ LTOHRB_NOTC_SESSION  *this, _in_ E_PSC_EVENT psc_event )

/*!<
  \Description: send playback module notifications to the PSC.
  \Parameters:
        this - the playback session to which the message relates.
        psc_event - the relevant event.
        is_another_on_xcon - whether there is another playback on the same xconnection
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcNotifyXTV")

    XSTATUS stat = X_OK;
    PSC_EVENT_DATA event_data; /* data related to the notification */

    XDEBUG_LOW_REPORT_1 (0u, "Notifying event (%d)", psc_event );

    event_data.play_record_data.xcon = this ->xcon;
    event_data.play_record_data.is_another_on_xcon = XFALSE;
    /* NOTE: On CD RB, we may not get valid program id */
    event_data.play_record_data.prog_id = this->prog_id;

    stat = XTV_Notify (psc_event, &event_data);

    XDEBUG_LOW_REPORT_3 (0u, "After notifying event %d prog_id:%d stat:%d", psc_event, this->prog_id, stat );
    return stat;
}

PRVFUNC void Ltohrb_NotcCleanup (LTOHRB_NOTC_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcCleanup")
    XPVR_RB_HANDLE  rbHandle;
    XULONG      play_count;
    XDEBUG_LOW_REPORT_1 (0u, "Cleaning the RB %d", this->rb_handle );
    XSTATUS stat;

    RB_GetPvrRbHandle(this->rb_handle, &rbHandle );
    RbcleanupRBfile( this->rb_handle, XTRUE);

    stat = XCATALOG_GetPropNumber(this ->cat_handle, this->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_count );

    if(stat==XSTATUS_OK)
    {
        play_count --;
        stat = XCATALOG_SetPropNumber (this->cat_handle, this->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, play_count );
    }

    if(this->job_handle!=PSC_RCM_JOB_HANDLE_ILLEGAL)
    {
        PSC_RCM_DestroyJob(this->job_handle);
    }
    this->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);
    Ltohrb_NotcFree(this);
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS Ltohrb_NotcConvertXstatusToPstatus(XSTATUS Xstat)
/*!<
  \Description: Converts XSTATUS to STATUS
  \Parameters:
         Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Ltohrb_NotcConvertXstatusToPstatus")
    STATUS Pstat = PLAYER_STATUS_OK;

    switch(Xstat)
    {
        case XSTATUS_OK:
            Pstat = PLAYER_STATUS_OK;
            break;
        case XSTATUS_ASYNCHRONOUS:
            Pstat = PLAYER_STATUS_ASYNCHRONOUS;
            break;
        case LTOHRB_NOTC_ERR_ALREADY_RUNNING:
            Pstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
            break;
        case LTOHRB_NOTC_ERR_NOT_FOUND:
            Pstat = PLAYER_ERROR_MAX_LIMIT_REACHED;
            break;
        case XINFO_WARN_NO_MATCH:
            Pstat = PLAYER_ERROR_PROG_NOT_FOUND;
            break;
        case LTOHRB_NOTC_ERR_XTV_NOT_ENTITLED:
            Pstat = PLAYER_ERROR_NOT_ENTITLED;
            break;
        default:
             Pstat = PLAYER_ERROR_UNKNOWN;
    }
    XDEBUG_LOW_REPORT_2(0u, " Pstat %d Xstat %d", Pstat , Xstat);
    return Pstat;
}

