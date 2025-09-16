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
#include "livetohorizontal.h"
#include "pvp_livetohorizontal.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "uplayer.h"
#include "uplugin.h"
#include "apicontext.h"
#include "xca.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif
#include "alarm.h"
#include "apisienq.h"
#include "content_util.h"
/******************************************************************************\
  \Macros
\******************************************************************************/
#define UPPER_16(no)    ((no>>16)&0x0000ffff)
#define LOWER_16(no)    (no&0x0000ffff)

#define LTHS_LOCK() {\
                if (stat == X_OK) \
                {\
                    lock_stat = LiveToHorizontalLock ();\
                    stat = lock_stat;\
                }\
                }

#define LTHS_UNLOCK() {\
                if (lock_stat == X_OK)\
                {\
                    lock_stat = LiveToHorizontalUnlock ();\
                    if (stat == X_OK) \
                    {\
                        stat = lock_stat;\
                    }\
                }\
            }

/* Parts of a message sent to the transfer Module */
#define LIVETOHORIZONTAL_MSG_TYPE XTYPE             /* The TYPE of message being sent to the Live to horizontal  streaming session */
#define LIVETOHORIZONTAL_INSTANCE_HANDLE info.l[1]  /* The ID of the Transfer session to  Live to horizontal  the message */
#define LIVETOHORIZONTAL_MSG_FSM_INPUT info.s[1]    /* The input to be sent to the the  Live to horizontal  streaming session's FSM */
#define TIME_GAP_TO_START_RB (10*1000)

/******************************************************************************\
  \Definitions
\******************************************************************************/

/* Possible state machine inputs */
typedef enum E_LIVETOHORIZONTAL_INP_ {

    E_LIVETOHORIZONTAL_INP_NEW_REQUEST,                 /* Start new  Live to horizontal  streaming functionality */
    E_LIVETOHORIZONTAL_INP_RCM_ACQUIRE_RESOURCES,       /* Call RCM to allocate resources for  Live to horizontal  streaming (CODEC)*/
    E_LIVETOHORIZONTAL_INP_RCM_RESOURCES_ACQUIRED,      /* Resources for  Live to horizontal  streaming (CODEC) acquired */
    E_LIVETOHORIZONTAL_INP_WAIT_FOR_RETRY,              /* Resources are not available so wait for resources to be available again */
    E_LIVETOHORIZONTAL_INP_RETRY_RESOURCE_ALLOCATION,   /* From RCM the resources becomes available and now PVR can retry the resource allocation */
    E_LIVETOHORIZONTAL_INP_PANEL_CONFIGURED,            /* Panel configured successfully and move to run state */
    E_LIVETOHORIZONTAL_INP_RUNNING,                     /* Callback for run request received and entered in to RUNNING state*/
    E_LIVETOHORIZONTAL_INP_CONFIGURE_TIMER,
    E_LIVETOHORIZONTAL_INP_TIMERCB,                     /*== TEMP ===*/
    E_LIVETOHORIZONTAL_INP_RB_START_FAILED,             /*== TEMP ===*/
    E_LIVETOHORIZONTAL_INP_RB_STARTED,                  /*== TEMP ===*/
    E_LIVETOHORIZONTAL_INP_RB_STOP_REQUEST,                  /*== TEMP ===*/
    E_LIVETOHORIZONTAL_INP_RB_STOPPED,                  /*== TEMP ===*/
    E_LIVETOHORIZONTAL_INP_RB_CLEANE_UP,                /*== TEMP ===*/
    E_LIVETOHORIZONTAL_INP_STOP_REQUEST,                /* Stop the  Live to horizontal  streaming activity. Request core to stop the xconnection */
    E_LIVETOHORIZONTAL_INP_STOPPED,                     /* Callback for stop request received and proceed to free the xconnection */
    E_LIVETOHORIZONTAL_INP_WARNING,                     /* Warning raised */
    E_LIVETOHORIZONTAL_INP_OFFSET_REACHED,              /* Either beginning of file or end of file reached */
    E_LIVETOHORIZONTAL_INP_RELEASED,                    /* Live to horizontal  streaming XCONNECTION released and core callback received */
    E_LIVETOHORIZONTAL_INP_FATAL                        /* Last/invalid input */

} E_LIVETOHORIZONTAL_INPUT;

/*  Live to horizontal  streaming FSM states */
typedef enum E_LIVETOHORIZONTAL_INT_ST_ {

    E_LIVETOHORIZONTAL_INT_ST_NONE,                     /* Default state */
    E_LIVETOHORIZONTAL_INT_ST_STARTING,                 /* Create RCM job and move to ALLOCATING RESOURCES  */
    E_LIVETOHORIZONTAL_INT_ST_ALLOCATING_RESOURCES,     /* Call RCM to allocate resources once allocated move to xconnection configuring state */
    E_LIVETOHORIZONTAL_INT_ST_WAIT_FOR_RCM_RETRY,       /* Resource allocation failed and waiting for RCM to retry the use case once resource is available */
    E_LIVETOHORIZONTAL_INT_ST_CONFIGURING,              /* Request panel to configure xconnection and move to wait for core callback */
    E_LIVETOHORIZONTAL_INT_ST_STARTING_RUN,             /* After panel configuration is success proceed to panel run and wait for panel run callback */
    E_LIVETOHORIZONTAL_INT_ST_RUNNING,                  /* Received callback for RUN request and entered in to RUN state */
    E_LIVETOHORIZONTAL_INT_ST_FATAL,                    /* Received some error from core (irrecoverable) */
    E_LIVETOHORIZONTALINT_ST_STOPPING,
    E_LIVETOHORIZONTAL_INT_ST_TIMER_CONFIGURE,
    E_LIVETOHORIZONTAL_INT_ST_STARTING_RB,
    E_LIVETOHORIZONTAL_INT_ST_RUNNING_RB,
    E_LIVETOHORIZONTAL_INT_ST_STOPPING_RB,
    E_LIVETOHORIZONTAL_INT_ST_STOPPED_RB,
    E_LIVETOHORIZONTAL_INT_ST_CLEANING_UP,
    E_LIVETOHORIZONTAL_INT_ST_STOPPING,                 /* Stop request received ask core to stop the xconnection */
    E_LIVETOHORIZONTAL_INT_ST_RELEASING,                /* Stop completed ask core to free the xconnection */
} E_LIVETOHORIZONTAL_INT_STATES;

/* Content streaming structure */
typedef struct LIVETOHORIZONTAL_SESSION_ {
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
    MW_EVENT_REF        event_ref;  
    XLOCATOR            rb_rec_src;
    LIVE_HANDLE         live_handle;
    RB_HANDLE           rb_handle;
    BOOLEAN             rb_callback_came;
    ALARM_REL           timer;
    XPROGRAM_ID         prog_id;
    SERVICE_REF         service_info;
    XLOCATOR_EVENT      event_locator;
    XCHAR               file_name [XFILE_FULL_PATH_NAME_MAX_LEN];
    XLOCATOR            rb_dest;                    /* Destination where RB to be streamed*/
} LIVETOHORIZONTAL_SESSION;

#define LIVE_HANDLE_ID_ILLEGAL (0XFEE)

/* Message TYPEs sent to Transcode Sessions (as of writing, there is only one: FSM Input) */
typedef enum E_LIVETOHORIZONTAL_MSG_TYPE_ {
    E_LIVETOHORIZONTAL_MSG_TYPE_FSM = E_PSC_NOTIFIY_INTERNAL_LIVETOHORIZONTAL_MODULE_RANGE_START   /* message containing FSM input */
} E_LIVETOHORIZONTAL_MSG_TYPE;


/******************************************************************************\
  \Function prototypes
\******************************************************************************/

PRVFUNC STATUS LiveToHorizontalStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS LiveToHorizontalStartNew (_in_ LIVETOHORIZONTAL_SESSION *this );
PRVFUNC STATUS LiveToHorizontalAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ LIVETOHORIZONTAL_SESSION **ppNew_LiveToHorizontal_session, _out_ XBOOL *pIs_new );
PRVFUNC XSTATUS LiveToHorizontalInitializeEntry( _in_ LIVETOHORIZONTAL_SESSION *this);
PRVFUNC STATUS LiveToHorizontalStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);
PRVFUNC XSTATUS LiveToHorizontalFree(_in_ LIVETOHORIZONTAL_SESSION * this);
PRVFUNC XSTATUS LiveToHorizontalLock(void);
PRVFUNC XSTATUS LiveToHorizontalUnlock(void);
PRVFUNC XSTATUS LiveToHorizontalHandleXconnChanged(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS LiveToHorizontalSendMessage(_in_  XMSG *pMsg);
PRVFUNC XSTATUS LiveToHorizontalFSMInput(   _in_ LIVETOHORIZONTAL_SESSION * this,   _in_ E_LIVETOHORIZONTAL_INPUT fsm_input, _in_ XBOOL is_async);
PRVFUNC void LiveToHorizontalCreateRCMJob (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalAllocateResources (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalConfigureConnection (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalWaitForRCMToRetry (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalRunConnection (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalHandleErrorOnConfiguring  (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalHandleRunning (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalHandleStopRequest (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalHandleFatalErrorInRun (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalReleaseConnection (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalCleanup (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC STATUS LiveToHorizontalConvertXstatusToPstatus(XSTATUS Xstat);
/*========================================================================*/
PRVFUNC void LiveToHorizontalStartingRB (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalTimerCB(ALARM_REL *pTimer);
PRVFUNC void LiveToHorizontalConfiguringTimer(LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalStopRB (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC XSTATUS LiveToHorizontal_HandleRBEvent (_in_ E_PSC_EVENT event,
               _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS LiveToHorizontalNotifyXTV(  _in_ LIVETOHORIZONTAL_SESSION *this,
                                            _in_ E_PSC_EVENT psc_event );

PUBFUNC XSTATUS LiveToHorizontal_FindByXcon ( _in_ XCONNECTION xcon,
                                              _out_ PLAYER_SESSION_HANDLE *handle );
PUBFUNC XSTATUS LiveToHorizontal_GetPlayingProgid ( _in_ PLAYER_SESSION_HANDLE handle,
                                                    _out_ XPROGRAM_ID *playing_prog_id );

PUBFUNC XSTATUS LiveToHorizontal_SetPlayingProgid ( _in_ PLAYER_SESSION_HANDLE handle,
                                                    _in_ XPROGRAM_ID playing_prog_id );
PRVFUNC void LiveToHorizontalStopRequestRB (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalRBStopped (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC void LiveToHorizontalHandleRunningRB (LIVETOHORIZONTAL_SESSION *this);
PRVFUNC XULONG LiveToHorizontalGetUniqueLiveHandle(void);
PRVFUNC XSTATUS LiveToHorizontalInitializeEntryForRB( _in_ LIVETOHORIZONTAL_SESSION *this);
/* File name */
XDEBUG_DEFINE_FILE("LiveToHorizontal", PVR)

/*----------------------------------------------------*/
/*  Unified player plug-in functions */
/*----------------------------------------------------*/
PRVFUNC STATUS LiveToHorizontalStart(_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS LiveToHorizontalStop(_in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);


/******************************************************************************\
  \Static variables
\******************************************************************************/



/* Content streaming state machine */
static FSM_ENTRY LivetohorizontalEntries[] = {

    E(  E_LIVETOHORIZONTAL_INT_ST_NONE,
        E_LIVETOHORIZONTAL_INP_NEW_REQUEST,
        E_LIVETOHORIZONTAL_INT_ST_STARTING,
        (FSM_ACTION) LiveToHorizontalCreateRCMJob ),

    E(  E_LIVETOHORIZONTAL_INT_ST_STARTING,
        E_LIVETOHORIZONTAL_INP_RCM_ACQUIRE_RESOURCES,
        E_LIVETOHORIZONTAL_INT_ST_ALLOCATING_RESOURCES,
        (FSM_ACTION) LiveToHorizontalAllocateResources ),

    E(  E_LIVETOHORIZONTAL_INT_ST_ALLOCATING_RESOURCES,
        E_LIVETOHORIZONTAL_INP_WAIT_FOR_RETRY,
        E_LIVETOHORIZONTAL_INT_ST_WAIT_FOR_RCM_RETRY,
        (FSM_ACTION) LiveToHorizontalWaitForRCMToRetry ),

    E(  E_LIVETOHORIZONTAL_INT_ST_ALLOCATING_RESOURCES,
        E_LIVETOHORIZONTAL_INP_FATAL,
        E_LIVETOHORIZONTAL_INT_ST_NONE,
        (FSM_ACTION) LiveToHorizontalCleanup ),

    E(  E_LIVETOHORIZONTAL_INT_ST_ALLOCATING_RESOURCES,
        E_LIVETOHORIZONTAL_INP_RCM_RESOURCES_ACQUIRED,
        E_LIVETOHORIZONTAL_INT_ST_CONFIGURING,
        (FSM_ACTION) LiveToHorizontalConfigureConnection ),

    E(  E_LIVETOHORIZONTAL_INT_ST_WAIT_FOR_RCM_RETRY,
        E_LIVETOHORIZONTAL_INP_RETRY_RESOURCE_ALLOCATION,
        E_LIVETOHORIZONTAL_INT_ST_ALLOCATING_RESOURCES,
        (FSM_ACTION) LiveToHorizontalAllocateResources ),

    E(  E_LIVETOHORIZONTAL_INT_ST_CONFIGURING,
        E_LIVETOHORIZONTAL_INP_PANEL_CONFIGURED,
        E_LIVETOHORIZONTAL_INT_ST_STARTING_RUN,
        (FSM_ACTION) LiveToHorizontalRunConnection ),

    E(  E_LIVETOHORIZONTAL_INT_ST_CONFIGURING,
        E_LIVETOHORIZONTAL_INP_FATAL,
        E_LIVETOHORIZONTAL_INT_ST_NONE,
        (FSM_ACTION) LiveToHorizontalHandleErrorOnConfiguring ),

    E(  E_LIVETOHORIZONTAL_INT_ST_STARTING_RUN,
        E_LIVETOHORIZONTAL_INP_FATAL,
        E_LIVETOHORIZONTAL_INT_ST_FATAL,
        (FSM_ACTION) LiveToHorizontalHandleFatalErrorInRun ),

    E(  E_LIVETOHORIZONTAL_INT_ST_STARTING_RUN,
        E_LIVETOHORIZONTAL_INP_RUNNING,
        E_LIVETOHORIZONTAL_INT_ST_RUNNING,
        (FSM_ACTION) LiveToHorizontalHandleRunning ),

    E(  E_LIVETOHORIZONTAL_INT_ST_RUNNING,
        E_LIVETOHORIZONTAL_INP_CONFIGURE_TIMER,
        E_LIVETOHORIZONTAL_INT_ST_TIMER_CONFIGURE,
        (FSM_ACTION) LiveToHorizontalConfiguringTimer ),

    E(  E_LIVETOHORIZONTAL_INT_ST_TIMER_CONFIGURE,
        E_LIVETOHORIZONTAL_INP_TIMERCB,
        E_LIVETOHORIZONTAL_INT_ST_STARTING_RB,
        (FSM_ACTION) LiveToHorizontalStartingRB ),

    E(  E_LIVETOHORIZONTAL_INT_ST_STARTING_RB,
        E_LIVETOHORIZONTAL_INP_RB_STARTED,
        E_LIVETOHORIZONTAL_INT_ST_RUNNING_RB,
        (FSM_ACTION) LiveToHorizontalHandleRunningRB ),

    E(  E_LIVETOHORIZONTAL_INT_ST_RUNNING_RB,
        E_LIVETOHORIZONTAL_INP_RB_STOP_REQUEST,
        E_LIVETOHORIZONTAL_INT_ST_STOPPING_RB,
        (FSM_ACTION) LiveToHorizontalStopRequestRB ),

    E(  E_LIVETOHORIZONTAL_INT_ST_STOPPING_RB,
        E_LIVETOHORIZONTAL_INP_RB_STOPPED,
        E_LIVETOHORIZONTAL_INT_ST_STOPPED_RB,
        (FSM_ACTION) LiveToHorizontalRBStopped ),

    E(  E_LIVETOHORIZONTAL_INT_ST_STOPPED_RB,
        E_LIVETOHORIZONTAL_INP_RB_CLEANE_UP,
        E_LIVETOHORIZONTAL_INT_ST_CLEANING_UP,
        (FSM_ACTION) LiveToHorizontalCleanup ),

    E(  E_LIVETOHORIZONTAL_INT_ST_RUNNING,
        E_LIVETOHORIZONTAL_INP_STOP_REQUEST,
        E_LIVETOHORIZONTAL_INT_ST_STOPPING,
        (FSM_ACTION) LiveToHorizontalHandleStopRequest ),

    E(  E_LIVETOHORIZONTAL_INT_ST_FATAL,
        E_LIVETOHORIZONTAL_INP_STOP_REQUEST,
        E_LIVETOHORIZONTAL_INT_ST_RELEASING,
        (FSM_ACTION) LiveToHorizontalReleaseConnection ),

    E(  E_LIVETOHORIZONTAL_INT_ST_RUNNING,
        E_LIVETOHORIZONTAL_INP_FATAL,
        E_LIVETOHORIZONTAL_INT_ST_FATAL,
        (FSM_ACTION) LiveToHorizontalHandleFatalErrorInRun ),

    E(  E_LIVETOHORIZONTAL_INT_ST_STOPPING,
        E_LIVETOHORIZONTAL_INP_STOPPED,
        E_LIVETOHORIZONTAL_INT_ST_RELEASING,
        (FSM_ACTION) LiveToHorizontalReleaseConnection ),

    E(  E_LIVETOHORIZONTAL_INT_ST_RELEASING,
        E_LIVETOHORIZONTAL_INP_RELEASED,
        E_LIVETOHORIZONTAL_INT_ST_NONE,
        (FSM_ACTION) LiveToHorizontalCleanup ),
};


/* content streaming sessions */
static  LIVETOHORIZONTAL_SESSION LiveToHorizontalSession[LIVETOHORIZONTAL_MAX_SESSIONS];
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
PUBFUNC XSTATUS LiveToHorizontal_Init(void)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontal_Init")
    XSTATUS                 stat = X_OK;
    FSM_INIT                init; /* FSM initialization structure */
    int                     i;
    PLAYER_PLUGIN_PARAMS    player_parm = {NULL};

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    if(IsModuleInitialized==XFALSE)
    {
        /* Initialize the entire content streaming instances to null values. */
        memset(LiveToHorizontalSession, 0, sizeof(LIVETOHORIZONTAL_SESSION) * LIVETOHORIZONTAL_MAX_SESSIONS);
        /* Set the common parts of the FSM Initialization for all content streaming Sessions. */
        memset( &init, 0, sizeof(FSM_INIT));

        init.num_entries  = XELEMENTS(LivetohorizontalEntries);
        init.entries      = LivetohorizontalEntries;
        strcpy (init.name, "LIVETOHORIZONTAL_FSM" );

        for (i = 0; i < LIVETOHORIZONTAL_MAX_SESSIONS; i++) {
            init.data = (void *)(&(LiveToHorizontalSession[i]));
            LiveToHorizontalSession[i].fsm = FSM_Init(&init);
        }

        NoOfSessionsInUse = 0;
        if(stat == X_OK)
        {
            /*Register the content streaming plugin with unfied player*/
            player_parm.fp_player_start = LiveToHorizontalStart;
            player_parm.fp_player_stop = LiveToHorizontalStop;
            stat = (XSTATUS)PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE_TO_HORIZONTAL_DEVICE, &player_parm );
        }

        if(stat==X_OK/*PLAYER_STATUS_OK*/)
        {
            IsModuleInitialized = XTRUE;
        }

        XDEBUG_LOW_REPORT_2 (0u, "ModuleInitialized:%d stat:%d", IsModuleInitialized, stat );

    }
    else
    {
        XDEBUG_ERROR_0(0u,"LiveToHorizontal streaming module is already initialized");
        stat=XSTATUS_OK;
    }
    XDEBUG_HIGH_REPORT_1(0u,": End Stat:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason )
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontal_Term")

    XULONG    ticksPerTenthSec = 0;
    XBOOL     PendingStop = XTRUE;
    XSTATUS   stat       = X_OK;
    XUSHORT   i = 0;
    ULONG     StopReason=PLAYER_ERROR_REASON_USER_REQUESTED;
    if(IsModuleInitialized == XTRUE)
    {
        ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

        /* Issue stop orders for all LiveToHorizontal streaming sessions, and wait until all have stopped. */
        while (PendingStop == XTRUE)
        {
            PendingStop = XFALSE;
            for (i = 0 ; i < LIVETOHORIZONTAL_MAX_SESSIONS; i++)
            {
                if(LiveToHorizontalSession[i].IsInUse)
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
                    LiveToHorizontalStop((PLAYER_SESSION_HANDLE)&LiveToHorizontalSession[i], PLAYER_STOP_MODE_DEFAULT, StopReason);

                    XDEBUG_LOW_REPORT_1(0u,"Stopping LiveToHorizontal streaming session = %d ", &LiveToHorizontalSession[i]);
                }
            }
            if(PendingStop == XTRUE)
                X_NDS_OS_Time_Delay(ticksPerTenthSec);
        }

        if(IsTerm==XTRUE)
        {
            /*Unregister the LiveToHorizontal streaming plugin with unfied player*/
            if(stat == X_OK)
               stat = (XSTATUS)PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_LIVE_TO_HORIZONTAL_DEVICE);


            /* Clear finite state machines for all content streaming sessions. */
            for( i = 0; i < LIVETOHORIZONTAL_MAX_SESSIONS; i++ )
            {
                if( 0 != LiveToHorizontalSession[ i ].fsm ) {
                   FSM_Term( LiveToHorizontalSession[ i ].fsm );
                   LiveToHorizontalSession[ i ].fsm = 0;
                }
            }
            if(stat == X_OK)
            {

                NoOfSessionsInUse = 0;
                IsModuleInitialized = XFALSE;
            }
        }

        XDEBUG_LOW_REPORT_1(0u,"LiveToHorizontal streaming module is terminated with status =   %d",stat);
    }
    else
    {
        XDEBUG_ERROR_0(0u,"Module is already terminated");
        stat = X_OK;
    }

    return stat;

}


/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_DebugDisplay(void)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontal_DebugDisplay")
    XSTATUS stat    =   XSTATUS_OK;
    XSTATUS lock_stat = XSTATUS_OK;
    int     i;
    XUSHORT tc_state;

    /* Lock the LiveToHorizontal streaming module data. */
    LTHS_LOCK();

    XDEBUG_LOW_REPORT_0(0u,"========== LiveToHorizontal streaming sessions =========\n");

    /* Print session count. */
    XDEBUG_LOW_REPORT_1(0u, "Sessions in use: %d\n", NoOfSessionsInUse );
    XDEBUG_LOW_REPORT_0(0u,"======================================\n");

    /* Print information on each valid session. */
    for (i=0; i<LIVETOHORIZONTAL_MAX_SESSIONS; i++) {
        if (LiveToHorizontalSession[i].IsInUse) {

            /* get state from the FSM */
            if (stat == X_OK) {
                stat = FSM_GetState (LiveToHorizontalSession[i].fsm, (XUSHORT*)&tc_state);
            }

            /* Print the session information. */
            XDEBUG_LOW_REPORT_3 (0u, "%d) handle[%d] state [%d] \n", i, &LiveToHorizontalSession[i], tc_state);
        }
    }

    XDEBUG_LOW_REPORT_0(0u,"======================================\n");

    LTHS_UNLOCK();
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontal_Notify")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    /* Lock the LiveToHorizontal streaming module data. */
    LTHS_LOCK();

    if (stat == X_OK) {
        /* Pass notification to the appropriate function according to type of change */
        switch (event) {
            case  E_PSC_EVENT_XCON_LIVETOHORIZONTAL_CREATED:
            case  E_PSC_EVENT_XCON_LIVETOHORIZONTAL_DESTROYED:
            case  E_PSC_EVENT_XCON_LIVETOHORIZONTAL_START:
            case  E_PSC_EVENT_XCON_LIVETOHORIZONTAL_STOPPED:
            case  E_PSC_EVENT_XCON_LIVETOHORIZONTAL_WARNING:
            case  E_PSC_EVENT_XCON_LIVETOHORIZONTAL_ERROR:
            case  E_PSC_EVENT_XCON_LIVETOHORIZONTAL_BOF:
            case  E_PSC_EVENT_XCON_LIVETOHORIZONTAL_EOF:
                stat = LiveToHorizontalHandleXconnChanged (event, pEventData);
                break;
#if 0
            case E_PSC_EVENT_RB_STARTED:
            case E_PSC_EVENT_RB_STOPPED:                
                stat = LiveToHorizontal_HandleRBEvent (event, pEventData );
#endif
            default:
                break;
        } /* switch */
    }

    /* Unlock the LiveToHorizontal streaming module data. */
    LTHS_UNLOCK();

    return stat;
}

PRVFUNC XSTATUS LiveToHorizontal_HandleRBEvent (_in_ E_PSC_EVENT event,
               _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontal_HandleRBEvent")
    XSTATUS stat=X_OK;

#if 0
    int i=0;
    LIVETOHORIZONTAL_SESSION *pLiveToHorizontalSession;
    XCDATA xcdata_src;

    
    for (i=0; i < LIVETOHORIZONTAL_MAX_SESSIONS; i++) 
    {
        /* If the Xconnection matches ... */
        if (LiveToHorizontalSession[i].IsInUse &&
            (UPPER_16(LiveToHorizontalSession[i].rb_handle)== UPPER_16(pEventData ->rb_data.rb_handle))) 
        {
            pLiveToHorizontalSession = &(LiveToHorizontalSession[i]);
            
            if(event==E_PSC_EVENT_RB_STARTED)
            {
                XDEBUG_LOW_REPORT_1 (0u, "Received E_PSC_EVENT_RB_STARTED for RB %d", pLiveToHorizontalSession->rb_handle );

                stat = RbFindRecFullFileName(
                            pLiveToHorizontalSession->rb_handle,
                            &pLiveToHorizontalSession->file_name);
                XDEBUG_LOW_REPORT_1 (0u, "File name:%s", pLiveToHorizontalSession->file_name );

                xcdata_src.data   = pLiveToHorizontalSession ->file_name;
                xcdata_src.length = strlen((char *)(pLiveToHorizontalSession ->file_name));
                
                /* Create the source locator based on the file name. */
                if (stat==X_OK) 
                {
                    stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_src), XFILE_OPEN_MODE_LINEAR_APPEND, &pLiveToHorizontalSession->src);

                }

                LiveToHorizontalFSMInput(pLiveToHorizontalSession, E_LIVETOHORIZONTAL_INP_RB_STARTED,XTRUE);
            }
            if(event==E_PSC_EVENT_RB_STOPPED)
            {
                XDEBUG_LOW_REPORT_1 (0u, "Received E_PSC_EVENT_RB_STOPPED for RB %d", pLiveToHorizontalSession->rb_handle );
                LiveToHorizontalFSMInput(pLiveToHorizontalSession,E_LIVETOHORIZONTAL_INP_RB_STOPPED,XTRUE);
            }
        }
    }
#endif
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LiveToHorizontal_ReceiveMsg (_in_  XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontal_ReceiveMsg")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    LIVETOHORIZONTAL_SESSION *this = XNULL; /* LiveToHorizontal session to receive the message */

    /* lock the LiveToHorizontal streaming module data */
    LTHS_LOCK();

    this = (LIVETOHORIZONTAL_SESSION *)msg ->LIVETOHORIZONTAL_INSTANCE_HANDLE;

    /* Dispatch the message to the appropriate handler. */
    if (stat == X_OK)
    {
        switch (msg ->LIVETOHORIZONTAL_MSG_TYPE)
        {
            case E_LIVETOHORIZONTAL_MSG_TYPE_FSM:
                stat = LiveToHorizontalFSMInput (this, msg ->LIVETOHORIZONTAL_MSG_FSM_INPUT, XFALSE);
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
PUBFUNC XSTATUS LiveToHorizontal_ResourceRetry(_in_  PSC_RCM_JOB_HANDLE rcm_job_handle)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontal_ResourceRetry")

    XSTATUS     stat = X_OK;
    XSTATUS     lock_stat = X_ERROR;
    LIVETOHORIZONTAL_SESSION *this = XNULL;
    XUCHAR idx;

    /* lock the LiveToHorizontal module data */
    LTHS_LOCK();

    /* locate object according to program id */
    for (idx = 0; idx < LIVETOHORIZONTAL_MAX_SESSIONS; idx ++)
    {
        if(LiveToHorizontalSession[idx].IsInUse && (LiveToHorizontalSession[idx].job_handle==rcm_job_handle))
        {
            this = &LiveToHorizontalSession[idx];
        }
    }
    if(this!=XNULL)
    {
        PLAYER_Notify(this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STARTING, 0 );
        LiveToHorizontalFSMInput(this, E_LIVETOHORIZONTAL_INP_RETRY_RESOURCE_ALLOCATION,XTRUE);
    }

    LTHS_UNLOCK();

    return stat;
}

PUBFUNC XSTATUS LiveToHorizontal_GetInfo(
                _in_  XCONNECTION xconnection,
                _in_  XCONN_EXT_INFO_TYPE xcon_type,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XSTATUS stat = X_OK;
    LIVETOHORIZONTAL_SESSION *this = XNULL;
    int idx = -1;
    XSTATUS     lock_stat = X_ERROR;

    XDEBUG_DEFINE_FUNC("LiveToHorizontal_GetInfo")

    /* lock the Liveto horizontal module data */
    LTHS_LOCK();

        /* locate object according to program id */
    for (idx = 0; idx < LIVETOHORIZONTAL_MAX_SESSIONS; idx ++)
    {
        if(LiveToHorizontalSession[idx].IsInUse && (LiveToHorizontalSession[idx].xcon==xconnection))
        {
            this = &LiveToHorizontalSession[idx];
        }
    }

    if(this==NULL)
    {
        stat = XSTATUS_NO_MATCH;
    }

    // Currently implementaion is not required 
    LTHS_UNLOCK();

    return stat;
}

/*==============================================================================*/
/*                              Local functions                                 */
/*==============================================================================*/

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS LiveToHorizontalStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalStart")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    LIVETOHORIZONTAL_SESSION    *pLiveToHorizontalSession = XNULL; /* the content streaming session object */
    XBOOL               is_new = XFALSE; /* whether this is a new content streaming or not */
    *pHandle = (PLAYER_SESSION_HANDLE)LIVETOHORIZONTAL_HANDLE_ILLEGAL;

    /* lock the LiveToHorizontal streaming module data */
    LTHS_LOCK();

    XDEBUG_LOW_REPORT_1(0u,"Enter with UP unique id: %d\n",st_param->unique_id);

    /* Allocate a new LiveToHorizontal streaming session. */
    if (stat == X_OK) {
        stat = LiveToHorizontalAllocateNew (st_param, &pLiveToHorizontalSession, &is_new);
        if (stat == X_OK)
        {
            *pHandle = (PLAYER_SESSION_HANDLE)pLiveToHorizontalSession;
        }
        XDEBUG_LOW_REPORT_3(0u,"is_new: %d, session_id:%lu, stat: %d\n",is_new,*pHandle,stat);
    }

    /* Start the playback */
    if(stat==X_OK)
    {
        if(is_new==XTRUE)
    {
        stat = LiveToHorizontalStartNew(pLiveToHorizontalSession);

        if((stat!=XSTATUS_OK)||(stat!=XSTATUS_ASYNCHRONOUS))
        {
            XDEBUG_LOW_REPORT_1 (0u, " streaming  should start %d", stat );
        }
        else
        {
            if(pLiveToHorizontalSession ->xcon !=XCONNECTION_INVALID)
            {
                PANEL_StopLiveToHorizontal(pLiveToHorizontalSession->xcon, pLiveToHorizontalSession->stop_mode, 0);
                PANEL_AllowRelease(pLiveToHorizontalSession->xcon);
            }

            LiveToHorizontalFree(pLiveToHorizontalSession);

            XDEBUG_LOW_REPORT_1 (0u, "Failed to start content streaming %d", stat );
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_0 (0u, "LiveToHorizontal streaming is already running" );
        stat = LIVETOHORIZONTAL_ERR_ALREADY_RUNNING;
    }
    }

    LTHS_UNLOCK();
    return LiveToHorizontalConvertXstatusToPstatus(stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC STATUS LiveToHorizontalStartNew (_in_ LIVETOHORIZONTAL_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalStartNew")

    return LiveToHorizontalFSMInput(this, E_LIVETOHORIZONTAL_INP_NEW_REQUEST,XTRUE);;
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS LiveToHorizontalAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, 
                                            _out_ LIVETOHORIZONTAL_SESSION **ppNew_LiveToHorizontal_session,
                                            _out_ XBOOL *pIs_new )
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalAllocateNew")

    XSTATUS stat = X_OK;
    int i = 0;
    int new_idx = -1;  /* idx of the new object */
    int old_idx = -1;  /* idx of the old object (if found) */
    SERVICE_REF temp_service_info;
    MW_EVENT_REF event_ref;
    XLOCATOR tempSrc;
    XLOCATOR tempDestn;


    /*Get source program id from source content id*/

       /*interaction with content util to get service reference from content id*/ 
       stat = CU_GetContentReference(st_param->content_id,
               CU_GET_REF_TYPE_SERVICE_REF,&temp_service_info,sizeof(temp_service_info));
       XDEBUG_LOW_REPORT_1 ( 0u, " CU_GetContentReferencestat:%d",  stat );
       
   
       if (stat == X_OK)
       {
            /*convert the service reference to event reference*/
             event_ref.event_id =0;
             event_ref.service_id = temp_service_info.service_id;
             event_ref.transport_stream_id = temp_service_info.transport_stream_id;
             event_ref.original_network_id= temp_service_info.original_network_id;

             stat = XMW_LOCATOR_EVENT_Make(XTRUE,event_ref,&tempSrc);
             XDEBUG_LOW_REPORT_1 ( 0u, " XMW_LOCATOR_EVENT_Make:%d", stat);

            stat = XMW_LOCATOR_MakeContext(st_param->context_id,&tempDestn);
            XDEBUG_LOW_REPORT_1 ( 0u, " XMW_LOCATOR_MakeContext:%d", stat);
        }

    /*
       Find a free entry in LiveToHorizontal streaming instance list and check if the requested LiveToHorizontal streaming
       exists already
       new_idx is free entry
       old_idx is matching content streaming entry
    */
    if(stat == X_OK)
    {
        for (i=0; i < LIVETOHORIZONTAL_MAX_SESSIONS; i++)
        {
            if (LiveToHorizontalSession[i].IsInUse==XFALSE)
            {
                if (new_idx == -1)
                {
                    new_idx = i;
                }
            }
            /*Need to compare the locator */
            else if(/*(LiveToHorizontalSession[i].src == tempSrc)&&*/\
                        (LiveToHorizontalSession[i].context_id == st_param->context_id))
            {
                old_idx = i;
                break;
            }

        }
    }

    XDEBUG_LOW_REPORT_3 ( 0u, "NewIndex:%d OldIndex:%d stat:%d", new_idx, old_idx, stat );
    if (stat == X_OK)
    {
        /* if there was no LiveToHorizontal streaming entry matching */
        if (old_idx == -1)
        {
            /* If there is no free slot for a new session return error. */
            if (new_idx == -1)
            {
                stat = LIVETOHORIZONTAL_ERR_NOT_FOUND;
            }
            else
            {
                /* Allocate a new session and initialize its members */
                LiveToHorizontalSession[new_idx].IsInUse = XTRUE;
                *pIs_new = XTRUE;

                /*Initialize the session to default values*/
                stat = LiveToHorizontalInitializeEntry ( &LiveToHorizontalSession[new_idx] );
                if(stat == X_OK)
                {
                    LiveToHorizontalSession[new_idx].dest = tempDestn;
                    LiveToHorizontalSession[new_idx].src = tempSrc;
                    LiveToHorizontalSession[new_idx].service_info = temp_service_info;
                    LiveToHorizontalSession[new_idx].unique_id = st_param->unique_id;
                    LiveToHorizontalSession[new_idx].context_id = (CONTEXT_ID)st_param->context_id;
                    LiveToHorizontalSession[new_idx].live_handle = LiveToHorizontalGetUniqueLiveHandle();
                }
                else
                {
                    LiveToHorizontalSession[new_idx].IsInUse = XFALSE;
                    ++NoOfSessionsInUse;
                }

            }

        }
        else /* There was a match - return its idx. */
        {
            *pIs_new  = XFALSE;
            new_idx = old_idx;
        }

        /* Return the session object address. */
        if (stat == X_OK)
        *ppNew_LiveToHorizontal_session = &(LiveToHorizontalSession[new_idx]);
    }

    XDEBUG_LOW_REPORT_2(0u,"is_new: %d, stat: %d", *pIs_new,stat);
    return stat;

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveToHorizontalInitializeEntry( _in_ LIVETOHORIZONTAL_SESSION *this)
/*!<
  \Description: Initializes data for a new content streaming object.
  \Parameters:
        this - the object to initialize data for.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalInitializeEntry")

    XCHAR name_str[20] = "";

    /* set default connection */
    this->xcon = XCONNECTION_INVALID;

    /* set to default values */
    this ->context_id = -1;
    this ->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    sprintf ((char *)name_str, "LiveToHorizantal");
    FSM_SetName (this ->fsm, name_str);
    FSM_SetState(this ->fsm, E_LIVETOHORIZONTAL_INT_ST_NONE );

    return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveToHorizontalInitializeEntryForRB( _in_ LIVETOHORIZONTAL_SESSION *this)
/*!<
  \Description: Initializes data for a new content streaming object.
  \Parameters:
        this - the object to initialize data for.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalInitializeEntryForRB")

    XSTATUS                 stat = X_OK;
    GENRE_SCH_GRID_EVENT    event_info={0};
    XUCHAR                  max_events=1;
    MW_EVENT_REF            mw_event_ref;
    XBOOL                   valid_event_id = XFALSE;
    NDS_TIME                current_time;

    
    stat = GetUtcNdsCurrentTime(&current_time);
    
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if(stat==XSTATUS_OK)
    {
        event_info.event_start_day = current_time.mjd;
        event_info.event_start_time = current_time.mutc;        

        if ( APISchEventServiceGroup(
                                &this->service_info,
                                0,
                                0,
                                &event_info,
                                &max_events,
                                XTRUE)!=X_OK)
        {
            XDEBUG_LOW_REPORT_0 (0u, "<TAG1>schedule information is not ready yet. Proceeding with invalid event ID" );
            event_info.event_id = 0xFFFF;
            //stat = XSTATUS_RECORD_UNKOWN_SERVICE;
        }
        else
        {
            XDEBUG_LOW_REPORT_0 (0u, "<TAG1> schedule information is available" );
        }
    }
    
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    
    if(stat==XSTATUS_OK)
    {
        this->event_ref.service_id = this->service_info.service_id;
        this->event_ref.transport_stream_id = this->service_info.transport_stream_id;
        this->event_ref.original_network_id = this->service_info.original_network_id;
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


        /*printf ( 
            "\nMY_DEBUG %s %d > After creating locator event_id=%x%x\n", 
            __FUNCTION__, 
            __LINE__, 
            this->event_locator.event_id[0],
            this->event_locator.event_id[1]);*/
        

    }
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if(stat==X_OK)
    {
        if ( XMW_LOCATOR_MakeFromLocatorEvent(
                                    &this->event_locator,
                                    &this->rb_rec_src)==XNULL )
        {
            stat = XSTATUS_ERROR;
        }
    }

    XMW_LOCATOR_EVENT_Read(&(this->rb_rec_src.type.event),&valid_event_id,&mw_event_ref);
    XDEBUG_LOW_REPORT_2 (0u, "<TAG1> valid_event_id:%d event_id:%d", valid_event_id, mw_event_ref.event_id );


    if(stat == X_OK )
    {
        stat = XMW_LOCATOR_MakeContext(this->context_id,&this->rb_dest);
    }

    XDEBUG_LOW_REPORT_1 (0u, " Exit stat:%d", stat );
    return stat;
}


/*===========================================================================*/
PRVFUNC STATUS LiveToHorizontalStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalStop")

    XSTATUS                 stat = X_OK;
    XSTATUS                 lock_stat = X_ERROR;
    LIVETOHORIZONTAL_SESSION        *this = XNULL;   /* LiveToHorizontal streaming session object */

    LTHS_LOCK();

    XDEBUG_LOW_REPORT_1(0u,"Enter with session handle %d\n",pHandle);

    /* Fetch the associated LiveToHorizontal streaming session object. */
    this = (LIVETOHORIZONTAL_SESSION *) pHandle;

    if (stat==X_OK)
    {
        /*Set the stop_mode and stop_error*/
        this->stop_mode = stop_mode;
        this->stop_error = stop_error;
    }

    /* Issue the STOP message synchronously. */
    if (stat == X_OK)
        stat = LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_STOP_REQUEST, XFALSE);

    LTHS_UNLOCK();

    XDEBUG_LOW_REPORT_2(0u,"stopped handle:%d, stat:%d \n", pHandle, stat);

    return LiveToHorizontalConvertXstatusToPstatus(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveToHorizontalFree(_in_ LIVETOHORIZONTAL_SESSION * this)
/*!<
  \Description: Releases an entry of LIVETOHORIZONTAL_SESSION session.
  \Parameters:
        this - the entry to free.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalFree")

    /* Protect against duplicate counting. */
    if (this->IsInUse)
    {
        this->IsInUse = XFALSE;
        --NoOfSessionsInUse;
    }
    LiveToHorizontalInitializeEntry(this);

    return X_OK;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveToHorizontalLock(void)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalLock")
    XSTATUS stat = X_OK;

#if 0
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    /* Obtain a catalog handle. */
    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }
    if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
    }

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"LiveToHorizontalLock");
    }
    XDEBUG_ASSERT (stat == X_OK);
#endif
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveToHorizontalUnlock(void)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalUnlock")
    XSTATUS stat = X_OK;

#if 0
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
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"LiveToHorizontalUnlock");
    }
    XDEBUG_ASSERT (stat == X_OK);
#endif
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveToHorizontalHandleXconnChanged(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalHandleXconnChanged")

    XSTATUS  stat = X_OK;
    int     i = 0;
    LIVETOHORIZONTAL_SESSION *xcon_livetohorizontal_session    = XNULL;

    XDEBUG_LOW_REPORT_1 ( 0u, "LiveToHorizontal streaming module received event:%d", event );

    for (i=0; i < LIVETOHORIZONTAL_MAX_SESSIONS; i++) {

        /* If the Xconnection matches ... */
        if (LiveToHorizontalSession[i].IsInUse &&
            (LiveToHorizontalSession[i].xcon == pEventData ->xcon_data.xcon)) {

            xcon_livetohorizontal_session = &(LiveToHorizontalSession[i]);

            XDEBUG_LOW_REPORT_1 (0u, "LiveToHorizontal streaming session idx %d received the event", i );

            switch (event) {

                case E_PSC_EVENT_XCON_LIVETOHORIZONTAL_CREATED:
                {
                    stat = LiveToHorizontalFSMInput (xcon_livetohorizontal_session, E_LIVETOHORIZONTAL_INP_PANEL_CONFIGURED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LIVETOHORIZONTAL_DESTROYED:
                {
                    stat = LiveToHorizontalFSMInput (xcon_livetohorizontal_session, E_LIVETOHORIZONTAL_INP_RELEASED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LIVETOHORIZONTAL_START:
                {
                    stat = LiveToHorizontalFSMInput (xcon_livetohorizontal_session, E_LIVETOHORIZONTAL_INP_RUNNING, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LIVETOHORIZONTAL_STOPPED:
                {
                    stat = LiveToHorizontalFSMInput (xcon_livetohorizontal_session, E_LIVETOHORIZONTAL_INP_STOPPED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LIVETOHORIZONTAL_WARNING:
                {
                    stat = LiveToHorizontalFSMInput (xcon_livetohorizontal_session, E_LIVETOHORIZONTAL_INP_WARNING, XTRUE);
                }
                break;


                case E_PSC_EVENT_XCON_LIVETOHORIZONTAL_ERROR:
                {
                    xcon_livetohorizontal_session->player_reason = (PLAYER_ERROR_REASON)pEventData ->xcon_data.extra;
                    XDEBUG_LOW_REPORT_1 (0u, "Posting error INP_FATAL to LiveToHorizontal fsm reason:%d", xcon_livetohorizontal_session->player_reason );
                    stat = LiveToHorizontalFSMInput (xcon_livetohorizontal_session, E_LIVETOHORIZONTAL_INP_FATAL, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_LIVETOHORIZONTAL_BOF:
                case E_PSC_EVENT_XCON_LIVETOHORIZONTAL_EOF:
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
            pEventData ->xcon_data.xcon, event, pEventData ->xcon_data.extra, stat);

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveToHorizontalSendMessage(_in_  XMSG *pMsg)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalSendMessage")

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
PRVFUNC XSTATUS LiveToHorizontalFSMInput(   _in_ LIVETOHORIZONTAL_SESSION * this,
                                    _in_ E_LIVETOHORIZONTAL_INPUT fsm_input,
                                    _in_ XBOOL is_async)

{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalFSMInput")

    XSTATUS stat = X_OK;
    XMSG msg;     /* message to be sent in case of asynchronous handling */

    if (is_async == XTRUE) {
        /* send message to handle state transitions */
        msg.LIVETOHORIZONTAL_MSG_TYPE = E_LIVETOHORIZONTAL_MSG_TYPE_FSM;
        msg.LIVETOHORIZONTAL_INSTANCE_HANDLE = this;
        msg.LIVETOHORIZONTAL_MSG_FSM_INPUT = fsm_input;
        stat = LiveToHorizontalSendMessage (&msg);
    } else {
        /* Process the input by the FSM immediately. */
        stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalCreateRCMJob (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalCreateRCMJob")
#if 0
    XSTATUS stat = X_OK;

    stat = PSC_RCM_CreateLiveJobForClient(this->live_handle, &this->job_handle, XTRUE);
    if(stat!=XSTATUS_OK)
    {
        XDEBUG_LOW_REPORT_2 ( 0u, "Failed to create RCM job for prog ID :%d stat:%d", this->live_handle, stat );
        LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_FATAL, XTRUE);
    }
    else
    {
        XDEBUG_LOW_REPORT_2 ( 0u, "RCM job for prog ID :%d is:%d", this->live_handle, this->job_handle );
    LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_RCM_ACQUIRE_RESOURCES, XTRUE);
}
#else
    LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_RCM_ACQUIRE_RESOURCES, XTRUE);
#endif
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalAllocateResources (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalAllocateResources")
#if 0
    XSTATUS     stat = X_OK;
    XCONNID     conn_id;

    XDEBUG_LOW_REPORT_1 ( 0u, "Allocating CODEC resource for job:%d", this->job_handle );
        
    stat = PSC_RCM_AssignLiveToHorizontalResources(this->job_handle, &this->con_id);

    XDEBUG_LOW_REPORT_2 (0u, "Resource allocation status of job %d is %d", this->job_handle, stat );
    
    if(stat==PSC_RCM_ERR_WAIT_CODEC_RETRY)
    {
        LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_WAIT_FOR_RETRY, XTRUE);
    }
    else if(stat==XSTATUS_OK)
    {
       LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_RCM_RESOURCES_ACQUIRED, XTRUE);
    }
    else
    {
        LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_FATAL, XTRUE);
    }
#else
    LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_RCM_RESOURCES_ACQUIRED, XTRUE);
#endif
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalConfigureConnection (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalConfigureConnection")
    XSTATUS     stat = X_OK;

    this->con_id = E_XCONNID_LIVE_TO_HORIZONTAL;
    stat = PANEL_LiveToHorizontalConfigure(this->con_id , &this->src, &this->dest, &this->xcon);

    XDEBUG_LOW_REPORT_2 (0u, "stat:%d xcon:%d", stat, this->xcon );

    if(stat==XSTATUS_OK)
    {
        /* No need to wait for core's callback, proceed to next state */
        LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_PANEL_CONFIGURED, XTRUE);
    }
    else if (stat==XSTATUS_ASYNCHRONOUS)
    {
        /* Need to wait until callback comes from core */
    }
    else
    {
        XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from cstreaming session %d", this );
        PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
        LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_FATAL, XTRUE );
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalWaitForRCMToRetry (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalWaitForRCMToRetry")

    PLAYER_Notify(this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_START_SUSPENDED, 0 );

    XDEBUG_LOW_REPORT_1 (0u, "Wait for RCM's retry instruction for job:%d", this->job_handle);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalRunConnection (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalRunConnection")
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
        PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
        LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_FATAL, XTRUE );
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalHandleErrorOnConfiguring(LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalHandleErrorOnConfiguring")
#if 0
    XSTATUS stat = X_OK;
    if(stat==X_OK)
    {
        stat = PSC_RCM_ReleaseLiveToHorizontalResources(this ->job_handle,XTRUE);
    }
    /* We don't see any requirement to call begin and end seperately */
    if(stat==X_OK)
    {
        stat = PSC_RCM_ReleaseLiveToHorizontalResources(this ->job_handle,XFALSE);
    }
#endif
    PSC_RCM_DestroyJob(this ->job_handle);
    XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from cstreaming session %d", this );
    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);
    LiveToHorizontalFree(this);
}


/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalHandleRunning (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalHandleRunning")

    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_RUNNING, 0);
#if 0 
    LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_CONFIGURE_TIMER, XTRUE );
#endif
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalHandleRunningRB (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalHandleRunningRB")

#if 0 
    XSTATUS stat = X_OK;

    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_RUNNING, 0);
   XDEBUG_LOW_REPORT_1 (0u, " Exit %d", stat);
#endif
}
/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalRBStopped (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalHandleRunning")

    LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_RB_CLEANE_UP, XTRUE );
}
/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalHandleStopRequest (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalHandleStopRequest")
    XSTATUS     stat = X_OK;

    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);

#if 0
    ALARM_ClearABS(&this->timer);
#endif

    stat = PANEL_StopLiveToHorizontal(this->xcon, this->stop_mode, this->stop_error);
   XDEBUG_LOW_REPORT_1 (0u, " Exit %d", stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalHandleFatalErrorInRun (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalHandleFatalErrorInRun")

    XDEBUG_LOW_REPORT_3 (0u, "content streaming session:%d unique_id:%d posting PLAYER_EVENT_STATE_CHANGED with STATE_FATAL reason : %d to uplayer", this, this->unique_id, this->player_reason );

    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, this->player_reason);
}


/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalReleaseConnection (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalReleaseConnection")
    XSTATUS     stat = X_OK;

    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);

    //stat = PANEL_AllowRelease(this ->xcon);
    stat = PANEL_LiveToHorizontalAllowRelease(this->xcon, this->stop_error);

    if(stat==XSTATUS_OK)
    {
        /* No handling is required. Wait until core's callback */
        /* LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_RELEASED, XTRUE ); */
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
PRVFUNC void LiveToHorizontalStartingRB (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalStartingRB")
#if 0
    XSTATUS stat = X_OK;
    XSTATUS pbag_stat = X_OK;
    XCONNID conn_id;
    PBAG_HANDLE hRbPbag;
    XPVR_RB_CONFIG  RbConfig;

    /*Clear the timer entry */
    
    ALARM_ClearABS(&this->timer);
    RB_GetDefaultRBConfigValues(&RbConfig);

    stat = LiveToHorizontalInitializeEntryForRB(this);

    RbConfig.ClientProfile = XPVR_RB_CLIENT_PROFILE_CD;
    /* call RB module to start */
    if (stat == X_OK) 
    {
        pbag_stat = Rb_Pbag_CreateFromRbConfig( &hRbPbag, &RbConfig);
        stat = pbag_stat;
    }

    XDEBUG_LOW_REPORT_2 (0u, "Rb_Pbag_CreateFromRbConfig return status %d  pbag %d", stat, pbag_stat);

    if(stat==X_OK)
    {
        stat = RB_Start( &this->rb_rec_src,
                         &this->rb_dest,
                         hRbPbag,
                         &this->rb_handle);

        XDEBUG_LOW_REPORT_1 (0u, "Calling RB_Start", stat);
        if( X_OK == pbag_stat )
        {
            pbag_stat = Rb_Pbag_Destroy( hRbPbag );
        }
    }

   XDEBUG_LOW_REPORT_1 (0u, " Exit %d", stat);
#endif
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalTimerCB(ALARM_REL *pTimer)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalTimerCB")
        
    LIVETOHORIZONTAL_SESSION *this;
    
    this = pTimer ->userdata;
    this->rb_callback_came = TRUE;

    XDEBUG_LOW_REPORT_0 (0u, "Timer notification arrived" );

    LiveToHorizontalFSMInput (this, E_LIVETOHORIZONTAL_INP_TIMERCB, XTRUE );
}
/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalConfiguringTimer(LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalConfiguringTimer")
        
    XSTATUS stat;

    XDEBUG_LOW_REPORT_0 (0u, "RB start notification arrive. So setting timer" );

    this->timer.timer_proc = (ALARM_REL_PROC)LiveToHorizontalTimerCB;
    this->timer.userdata = this;
    this->timer.milli = TIME_GAP_TO_START_RB;
    
    stat = ALARM_SetREL(&this->timer);
    XDEBUG_LOW_REPORT_1(0u, "stat %d", stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalStopRequestRB (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalStopRequestRB")
    XSTATUS     stat = X_OK;
    XULONG      play_count;

    XDEBUG_LOW_REPORT_1 ( 0u, "this:%d ", this );

    stat = LiveToHorizontalNotifyXTV(this,E_PSC_EVENT_PLAY_ENDED );
    XDEBUG_LOW_REPORT_1 (0u, "Notifying E_PSC_EVENT_PLAY_ENDED stat:%d", stat );

    stat = RB_Stop(this->rb_handle);
    XDEBUG_LOW_REPORT_1(0u, "stat %d", stat);

}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveToHorizontalCleanup (LIVETOHORIZONTAL_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalCleanup")
#if 0
    XSTATUS     stat = X_OK;
    XULONG      play_count;
    XPVR_RB_HANDLE  rbHandle;

    stat = XCATALOG_GetPropNumber(this ->cat_handle, this->prog_handle, 
        E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_count );

    if(stat==XSTATUS_OK)
    {
        play_count --;
        stat = XCATALOG_SetPropNumber (this->cat_handle, this->prog_handle,
            E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, play_count );
    }

    if(this->job_handle!=PSC_RCM_JOB_HANDLE_ILLEGAL)
    {
        PSC_RCM_ReleaseLiveToHorizontalResources(this->job_handle, XTRUE);
        PSC_RCM_ReleaseLiveToHorizontalResources(this->job_handle, XFALSE);

        XDEBUG_LOW_REPORT_1 (0u, "Cleaning the RB %d", this->rb_handle );

        RB_GetPvrRbHandle(this->rb_handle, &rbHandle );
        RbcleanupRBfile( this->rb_handle, XTRUE);
        PSC_RCM_DestroyJob(this->job_handle);
    }
#endif

    this->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);
    LiveToHorizontalFree(this);
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS LiveToHorizontalConvertXstatusToPstatus(XSTATUS Xstat)
/*!<
  \Description: Converts XSTATUS to STATUS
  \Parameters:
         Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalConvertXstatusToPstatus")
    STATUS Pstat = PLAYER_STATUS_OK;

    switch(Xstat)
    {
        case XSTATUS_OK:
            Pstat = PLAYER_STATUS_OK;
            break;
        case XSTATUS_ASYNCHRONOUS:
            Pstat = PLAYER_STATUS_ASYNCHRONOUS;
            break;
        case LIVETOHORIZONTAL_ERR_ALREADY_RUNNING:
            Pstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
            break;
        case LIVETOHORIZONTAL_ERR_NOT_FOUND:
            Pstat = PLAYER_ERROR_MAX_LIMIT_REACHED;
            break;
        case XINFO_WARN_NO_MATCH:
            Pstat = PLAYER_ERROR_PROG_NOT_FOUND;
            break;
        case LIVETOHORIZONTAL_ERR_XTV_NOT_ENTITLED:
            Pstat = PLAYER_ERROR_NOT_ENTITLED;
            break;
        default:
             Pstat = PLAYER_ERROR_UNKNOWN;
    }
    XDEBUG_LOW_REPORT_2(0u, " Pstat %d Xstat %d", Pstat , Xstat);
    return Pstat;
}

PUBFUNC XSTATUS LiveToHorizontal_SetPlayingProgid ( _in_ PLAYER_SESSION_HANDLE handle,
                                                    _in_ XPROGRAM_ID playing_prog_id )
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontal_SetPlayingProgid")

    XSTATUS                 stat = X_OK;
    LIVETOHORIZONTAL_SESSION     *this;
    XSTATUS                 lock_stat = X_ERROR;

    this = (LIVETOHORIZONTAL_SESSION*) handle;
    
    if(this==NULL)
    {
        return XSTATUS_INVALID_PARAMS;
    }
    
    /* lock the transcode module data */
    LTHS_LOCK();
    XDEBUG_LOW_REPORT_3 (0u, "handle:%d old_prog_id:%d new_prog_id:%d", handle, this->prog_id, playing_prog_id );

    this->prog_id = playing_prog_id;
    
    LTHS_UNLOCK();

    return stat;

}

PUBFUNC XSTATUS LiveToHorizontal_GetPlayingProgid ( 
                        _in_    PLAYER_SESSION_HANDLE   handle,
                        _out_   XPROGRAM_ID             *playing_prog_id )
{
    XDEBUG_DEFINE_FUNC("RBStreaming_GetPlayingProgid")

    XSTATUS                 stat = X_OK;
    LIVETOHORIZONTAL_SESSION        *this;
    XSTATUS                 lock_stat = X_ERROR;

    this = (LIVETOHORIZONTAL_SESSION*) handle;
    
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

PUBFUNC XSTATUS LiveToHorizontal_FindByXcon(_in_ XCONNECTION xcon,
                                             _out_ PLAYER_SESSION_HANDLE *handle )
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontal_FindByXcon")

    XSTATUS     stat = XSTATUS_NOT_AVAILABLE;
    XSHORT      idx;
    XSTATUS     lock_stat = X_ERROR;
    /* lock the transcode module data */
    LTHS_LOCK();

    /* locate object according to program id */
    for (idx = 0; idx < LIVETOHORIZONTAL_MAX_SESSIONS; idx ++)
    {
        if(LiveToHorizontalSession[idx].IsInUse && (LiveToHorizontalSession[idx].xcon ==xcon))
        {
            *handle = (PLAYER_SESSION_HANDLE *)&(LiveToHorizontalSession[idx]);
            stat = XSTATUS_OK;
            break;
        }
    }
    
    LTHS_UNLOCK();

    XDEBUG_LOW_REPORT_3 (0u, "xcon:%d handle:%d stat:%d", xcon, *handle, stat );
    return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS LiveToHorizontal_GetLiveInfo(_in_ LIVE_HANDLE live_handle,
                                             _out_ XLOCATOR *pSrc,
                                             _out_ XLOCATOR *pDest,
                                             _out_ XPVR_LIVE_CONFIG *xpvrLiveConfig,
                                             _out_ XBOOL *pIsRunningPriorityValid,
                                             _out_ E_JOB_PRIORITY *pRunningPriority,
                                             _out_ XULONG *plive_type)
{
    XSTATUS stat = XSTATUS_NOT_AVAILABLE;
    XSHORT idx;
    XSTATUS lock_stat = X_ERROR;

    XDEBUG_DEFINE_FUNC("LiveToHorizontal_GetLiveInfo")
    LTHS_LOCK();

    /* locate object according to program id */
    for (idx = 0; idx < LIVETOHORIZONTAL_MAX_SESSIONS; idx ++)
    {
        if(LiveToHorizontalSession[idx].IsInUse && (LiveToHorizontalSession[idx].live_handle == live_handle))
        {
            *pSrc = LiveToHorizontalSession[idx].src;
            *pDest = LiveToHorizontalSession[idx].dest;
            xpvrLiveConfig->action = F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_CONFIGURE | F_XPVR_LIVE_TUNER_RUN;
            xpvrLiveConfig->priority = E_XPRIORITY_MID;
            xpvrLiveConfig->strategy = F_XPVR_LIVE_STRATEGY_MONITOR | F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION;
            xpvrLiveConfig->version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1;
            xpvrLiveConfig->specific_physical_tuner = 0;
            *pIsRunningPriorityValid = XFALSE;
            *pRunningPriority = E_JOB_PRIORITY_LIVE_VIEWING;
            *plive_type = XPVR_LIVE_TYPE_MAIN;
            stat = XSTATUS_OK;
            break;
        }
    }
    LTHS_UNLOCK();

    XDEBUG_LOW_REPORT_1 (0u, " stat:%d", stat);
    return stat;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveToHorizontalNotifyXTV(  _in_ LIVETOHORIZONTAL_SESSION *this,
                                            _in_ E_PSC_EVENT psc_event )
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalNotifyXTV")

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

/*----------------------------------------------------------------------------*/
PRVFUNC XULONG LiveToHorizontalGetUniqueLiveHandle(void)
/*!<
  \Description: Gets Unique  XSTATUS to STATUS
  \Parameters:
         Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveToHorizontalGetUniqueLiveHandle")
    /* running counter for unique store ids */
    static XULONG last_live_handle_id = LIVE_HANDLE_ID_ILLEGAL;
    
    last_live_handle_id++;
    if( LIVE_HANDLE_ID_ILLEGAL == last_live_handle_id )
    {
        XDEBUG_HIGH_REPORT_0(0u, "Next RequestID loop started!" );
        last_live_handle_id++;
    }

    XDEBUG_LOW_REPORT_1(0u, " last_request_id  %d", last_live_handle_id);
    return last_live_handle_id;
}


