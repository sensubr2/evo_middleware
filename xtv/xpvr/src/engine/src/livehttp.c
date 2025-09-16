/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name       :             liveHttp.c
  Originated by      : Sabitha           On  : 2013-10-29
  $Version          :           $$From:                $$By:                 $
  ==============================================================================
  \Implementation Details:
           This module is responsible for management of the PSC actions done for playback
     and of the states the program goes through during the playback time.
        Per each playback session, a separate object is created, which stores the
     relevant data for the playback and the state - machine of the event. A playback
    session is identified by program id + destination.
\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include "pvr_common.h"
/* project include files */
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
#include "livehttp.h"
#include "pvp_livehttp.h"
#include "hnsm_api.h"
#include "apitype.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#include "alarm.h"
#include "apisienq.h"
#include "content_util.h"
#include "xmalloc.h"
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
#include "meta_sublicense_index.h"
#endif


/*PLAY will be replace by  new module name*/

/******************************************************************************\
  \Definitions
\******************************************************************************/
/* Possible state machine inputs */
typedef enum E_LIVEHTTP_INP_ {
    E_LIVEHTTP_INP_NEW_REQUEST,                 /* Start new Live to Vertical streaming functionality (IPClient BOX)*/
    E_LIVEHTTP_INP_RCM_ACQUIRE_RESOURCES,       /* Call RCM to allocate resources for  Live to Vertical  streaming (CODEC)*/
    E_LIVEHTTP_INP_RCM_RESOURCES_ACQUIRED,      /* Resources for  Live to Vertical  streaming (CODEC) acquired */
    E_LIVEHTTP_INP_WAIT_FOR_RETRY,              /* Resources are not available so wait for resources to be available again */
    E_LIVEHTTP_INP_RETRY_RESOURCE_ALLOCATION,   /* From RCM the resources becomes available and now PVR*/
    E_LIVEHTTP_INP_CONFIGURE_PANEL,
    E_LIVEHTTP_INP_RUN,             /* Occurs when a request is issued to PANEL to start program LIVEHTTP */
    E_LIVEHTTP_INP_ABORT,           /* Occurs when a request is issued to PANEL to stop LIVEHTTP */
    E_LIVEHTTP_INP_ERROR,           /* Occurs when an error is received from PANEL or MW */
    E_LIVEHTTP_INP_RUNNING,         /* Occurs when PANEL or MW reports LIVEHTTP is running */
    E_LIVEHTTP_INP_STOPPED,         /* Occurs when PANEL or MW reports that LIVEHTTP stopped normally */
    E_LIVEHTTP_INP_RELEASED,        /* Occurs when LIVEHTTP PANEL & MW resources have been released */
    E_LIVEHTTP_INP_FATAL,           /* Occurs when a fatal error is received from PANEL or MW */
    E_LIVEHTTP_INP_RB_STARTED,
    E_LIVEHTTP_INP_RB_STOPPED,
    E_LIVEHTTP_INP_RB_CLEANED_UP,
    E_LIVEHTTP_INP_RBSTREAMING_CONFIGURE_PANEL,
    E_LIVEHTTP_INP_RBSTREAMING_RUN,
    E_LIVEHTTP_INP_RBSTREAMING_RUNNING,
    E_LIVEHTTP_INP_RBSTREAMING_ABORT,
    E_LIVEHTTP_INP_RBSTREAMING_STOPPED,
    E_LIVEHTTP_INP_RBSTREAMING_RELEASED
} E_LIVEHTTP_INPUT;


/* State machine states */

/* LIVEHTTP states reflect the state and interaction of the LIVEHTTP module
 * with the underlying (software) machinery used to manage and LIVEHTTP the program. */

typedef enum E_LIVEHTTP_INT_ST_ {
    E_LIVEHTTP_INT_ST_NULL,         /* Idle. (Resources released) */
    E_LIVEHTTP_INT_ST_STARTING,                 /* Create RCM job and move to ALLOCATING RESOURCES  */
    E_LIVEHTTP_INT_ST_ALLOCATING_RESOURCES,     /* Call RCM to allocate resources once allocated */
    E_LIVEHTTP_INT_ST_WAIT_FOR_RCM_RETRY,       /* Resource allocation failed and waiting for */
    E_LIVEHTTP_INT_ST_CONFIGURING_PANEL,             /* Call pannel to configuration*/
    E_LIVEHTTP_INT_ST_WAIT_RUN,                 /* After panel configuration is success proceed */
    E_LIVEHTTP_INT_ST_RUNNING,      /* Play is active and Running. */
    E_LIVEHTTP_INT_ST_WAIT_STOP,    /* Stop of Play requested. (Waiting/Check for "Stopped" response) */
    E_LIVEHTTP_INT_ST_WAIT_RELEASE,  /* Release of Xconnection requested. (Waiting/Check for Release) */
    E_LIVEHTTP_INT_ST_FATAL,         /* Fatal error received from MW */
    E_LIVEHTTP_INT_ST_CHECK_FOR_RESTART,
    E_LIVEHTTP_INT_ST_STOPPING_RB,
    E_LIVEHTTP_INT_ST_CLEANING_UP_RB,
    E_LIVEHTTP_INT_ST_RBSTREAMING_CONFIGURING_PANEL,
    E_LIVEHTTP_INT_ST_RBSTREAMING_WAIT_RUN,
    E_LIVEHTTP_INT_ST_RBSTREAMING_RUNNING,
    E_LIVEHTTP_INT_ST_RBSTREAMING_WAIT_STOP,
    E_LIVEHTTP_INT_ST_RBSTREAMING_WAIT_RELEASE,
    E_LIVEHTTP_INT_ST_RB_RUNNING
} E_LIVEHTTP_INT_STATES;

/* maximum length of the string describing a state */
#define MAX_STATE_STRING_LEN 30

#define UPPER_16(no)    ((no>>16)&0x0000ffff)
#define LOWER_16(no)    (no&0x0000ffff)

#define TIME_GAP_TO_RETRY_STREAMING_IN_MS   (1000) /*Wait for 1 sec and then try for streaming again*/

#define MAX_STREAMING_RETRIES               (1)    /* Number of times we can retry streaming if RB_Start has failed with RB_ERR_CANT_SHARE */

typedef XULONG LIVEHTTP_SESSION_ID;

/* structure stored per playback */
typedef struct LIVEHTTP_SESSION_ {
    LIVEHTTP_SESSION_ID        session_id;                 /* id of the current playback session */
    XPROGRAM_ID                prog_id;
    XLOCATOR_EVENT      event_locator;
    XLOCATOR            src;                               /* Source  Locator*/
    XLOCATOR            dest;                              /* playback destination */
    XCONNECTION         xcon;                              /* Xconnection on which the program is playing */
    XRECORD_REASON      last_xcon_reason;                  /* Status: reason for (last) stop/error/warning. */
    XSTOP_MODE          stop_mode;                         /* Selection: stop mode (freeze/black/default) */
    XBOOL               has_been_stopped;                  /* Flag: whether the playback is requested to stop. */
    PSC_RCM_JOB_HANDLE  job_handle;             /* RCM job handle */
    XCONNID             con_id;                 /* RCM connection ID for content streaming job */
    LONG                unique_id;              /* Unique ID passed */
    /* State machine */
    XLONG                player_unique_id;
    XHANDLE             fsm;                                /* Handle of the state machine that manages playback */
    XULONG              hnsmsSessionHdl;
    XULONG              stop_reason;
    PLAYER_ERROR_REASON player_reason;
    RB_HANDLE           rb_handle;
    LONG                speed;
    USHORT              retry_count;
    ALARM_REL           timer;
    XDURATION           initial_play_position; /* Initial playback position from where the playback should start */
    XBOOL               IsInUse;                                         /* Whether the module is active or not */
    XLOCATOR            ContentStreamingSrc;                    /* Source locator of the event */
    XCHAR               file_name[XFILE_NAME_MAX_LEN];
    XCHAR               full_file_name [XFILE_FULL_PATH_NAME_MAX_LEN];                  /* Full path of the file to be streamed to CD */
    XBOOL               is_RBStop_requested;    /* Whether Rb stop and cleanup requested/allowed */
} LIVEHTTP_SESSION;

/* Illegal session identifier */
#define LIVEHTTP_SESSION_ID_ILLEGAL 0

/* Message TYPEs sent to transfer Sessions (as of writing, there is only one: FSM Input) */

static PLAYER_PLUGIN_PARAMS function_table = { XNULL };



/* Message TYPEs sent to Playback Sessions (as of writing, there is only one: FSM Input) */
typedef enum E_LIVEHTTP_MSG_TYPE_ {
    E_LIVEHTTP_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_LIVEHTTP_MODULE_RANGE_START   /* message containing FSM input */
} E_LIVEHTTP_MSG_TYPE;


/* Parts of a message sent to the LIVEHTTP Module */
#define LIVEHTTP_MSG_TYPE XTYPE           /* The TYPE of message being sent to the LIVEHTTP session */
#define LIVEHTTP_MSG_SESSION_ID info.l[1] /* The ID of the LIVEHTTP session to receive the message */
#define LIVEHTTP_MSG_FSM_INPUT info.s[1]  /* The input to be sent to the the LIVEHTTP session's FSM */

/***********************************************************/
/* Definitions for Debug printouts */
/* File name */
XDEBUG_DEFINE_FILE("LIVEHTTP", PVR)

/* Exception Processing Macros */

/* Error return */
#define EXIT_ON_ERROR {XDEBUG_ASSERT (stat == X_OK); if (stat != X_OK) {return;}}

/* To remove warnings for functions used only in */
/* DEBUG builds. See "pvr_utils.h"                 */
DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif


/******************************************************************************\
  \Constants
\******************************************************************************/

/******************************************************************************\
      \Function prototypes
\******************************************************************************/

/*----------------------------------------------------*/
/*  State transition functions */
/*----------------------------------------------------*/
PRVFUNC void LiveHttpWaitRunState     (_in_out_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpRunningState     (_in_out_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpHandleRBStarted   (_in_out_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpWaitStopState     (_in_out_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpWaitReleaseState(_in_out_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpHandleStoppingRB     (_in_out_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpHandleCleaningUpRB   (_in_out_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpHandleEnded      (_in_out_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpHandleFatalError(_in_out_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpStartPlay(_in_ LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpCreateRCMJob (LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpAllocateResources (LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpWaitForRCMToRetry (LIVEHTTP_SESSION *this);
PRVFUNC XSTATUS LiveHttpStartRB (LIVEHTTP_SESSION *this);
PRVFUNC void LiveHttpConfiguringRetryTimer(LIVEHTTP_SESSION *this);
PRVFUNC XSTATUS LiveHttpRetryTimerCB(ALARM_REL *pTimer);
PUBFUNC XSTATUS LiveHttp_GetDuration( PLAYER_SESSION_HANDLE pHandle, LONG *duration );



/*----------------------------------------------------*/
/*             Session management functions           */
/*----------------------------------------------------*/

PRVFUNC XSTATUS LiveHttpSendNotify     ( _in_ LIVEHTTP_SESSION *this,
                                        _in_ E_PSC_EVENT psc_event,
                                        _in_ XBOOL is_another_on_xcon);

PRVFUNC XSTATUS LiveHttpAllocateNew(_in_ PLUGIN_SESSION_START_PARAM *st_param,
                                        _out_ LIVEHTTP_SESSION **ppNew_liveHttp_session,
                                        _out_ XBOOL *pIs_new);

PRVFUNC XSTATUS LiveHttpFree (_in_ LIVEHTTP_SESSION * this);

PRVFUNC XSTATUS LiveHttpInitializeEntry ( _in_ LIVEHTTP_SESSION *this,
                                            _in_ PLUGIN_SESSION_START_PARAM *st_param);

PRVFUNC XSTATUS LiveHttpHandleDrmLicenseChanged ( _in_ E_PSC_EVENT event,
                                                      _in_ PSC_EVENT_DATA *pEventData );

/*----------------------------------------------------*/
/*    Handles, session, and pvr_index lookup functions    */
/*----------------------------------------------------*/

PRVFUNC XSTATUS LiveHttpGetPlayHandle      (_in_ LIVEHTTP_SESSION * this,
                                           _out_ LIVEHTTP_HANDLE *pliveHttp_handle);
PRVFUNC XSTATUS LiveHttpFindThisBySessionId(_in_  LIVEHTTP_SESSION_ID session_id,
                                       	   _out_ LIVEHTTP_SESSION **ppliveHttp_session);

PRVFUNC XSTATUS LiveHttpGetFSMState	  (_in_ LIVEHTTP_SESSION * this,
                                          _out_ E_LIVEHTTP_INT_STATES *pInternal_liveHttp_state);
PRVFUNC XSTATUS LiveHttpGetFromPlayHandle ( _in_ LIVEHTTP_HANDLE liveHttp_handle,
                                          _out_ LIVEHTTP_SESSION **pliveHttp_session);




/*----------------------------------------------------*/
/*              Module locking functions              */
/*----------------------------------------------------*/

PRVFUNC XSTATUS LiveHttpUnlock(void);
PRVFUNC XSTATUS LiveHttpLock(void);


/*----------------------------------------------------*/
/*          Session data retrieval functions          */
/*----------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpGetPlayState(LIVEHTTP_SESSION *this, _out_ LIVEHTTP_STATE *pPlay_state);
PRVFUNC XSTATUS LiveHttpGetStateStr(_in_ LIVEHTTP_STATE  liveHttp_state, _out_ char *state_str);





/*----------------------------------------*/
/* Message Parsing/Construction functions */
/*----------------------------------------*/

PRVFUNC void                setMsgFsmInput  (XMSG *pMsg, E_LIVEHTTP_INPUT fsm_input) ;
PRVFUNC E_LIVEHTTP_INPUT    getMsgFsmInput  (XMSG *pMsg);
PRVFUNC void                setMsgSessionId (XMSG *pMsg, LIVEHTTP_SESSION_ID session_id) ;
PRVFUNC LIVEHTTP_SESSION_ID getMsgSessionId (XMSG *pMsg);
PRVFUNC void                setMsgType      (XMSG *pMsg, E_LIVEHTTP_MSG_TYPE type) ;
PRVFUNC E_LIVEHTTP_MSG_TYPE getMsgType      (XMSG *pMsg);



/*----------------------------------------------------*/
/*             Message sending functions              */
/*----------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpHandleFSMInput(_in_ LIVEHTTP_SESSION * this,
                                              _in_ E_LIVEHTTP_INPUT fsm_input,
                                              _in_ XBOOL is_async);
PRVFUNC XSTATUS LiveHttpSendMessage(_in_  XMSG *pMsg);


/*----------------------------------------------------*/
/*             Message handling functions             */
/*----------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpHandleXconnChanged  (_in_ E_PSC_EVENT event,
                                             _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS LiveHttpHandleRBEvent(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData);

PRVFUNC XSTATUS LiveHttp_StopInternal       (_in_  LIVEHTTP_HANDLE liveHttp_handle);
PRVFUNC XSTATUS LiveHttpGetIndexFromHandle  (_in_ LIVEHTTP_HANDLE liveHttp_handle,
                                            _out_ int *pIndex);

/*----------------------------------------------------*/
/*             conversion to   PLAYER types          */
/*----------------------------------------------------*/

PRVFUNC PLAYER_ERROR_REASON LiveHttpToPlayerReason(XRECORD_REASON rReason);
PRVFUNC STATUS LiveHttpConvertXstatusToPstatus(XSTATUS Xstat);

extern STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time);

extern XSTATUS PSC_RCM_ReleaseTranscodeResources( _in_ PSC_RCM_JOB_HANDLE job_handle, XBOOL is_begin);

extern XSTATUS PSC_RCM_DestroyJob( _in_ PSC_RCM_JOB_HANDLE job_handle);

extern META_STATUS MetaSrvGetSubLicenseByDir(META_FILE_DIR          directoryHandle,
                                      META_TIME              playPosition,
                                      SUBLICENSE_ASSIGNMENT *pAssignment);
/******************************************************************************\
  \Variables
\******************************************************************************/
static FSM_ENTRY liveHttpEntries[] = {

    /* Normal termination (1 entry) */
    E(  FSM_ALL_STATES,                         /* state */
        E_LIVEHTTP_INP_ABORT,                   /* input */
        E_LIVEHTTP_INT_ST_WAIT_STOP,            /* new state */
        (FSM_ACTION)LiveHttpWaitStopState ),    /* action */

    /* Abnormal termination (1 entry) */
    E(  FSM_ALL_STATES,                         /* state */
        E_LIVEHTTP_INP_ERROR,                   /* input */
        E_LIVEHTTP_INT_ST_WAIT_RELEASE,         /* new state */
        (FSM_ACTION)LiveHttpWaitReleaseState),  /* action */

    E(  E_LIVEHTTP_INT_ST_NULL,                  /* state */
        E_LIVEHTTP_INP_NEW_REQUEST,               /* input */
        E_LIVEHTTP_INT_ST_STARTING,               /* new state */
        (FSM_ACTION) LiveHttpCreateRCMJob ),      /* action */

    E(  E_LIVEHTTP_INT_ST_STARTING,               /* state */
        E_LIVEHTTP_INP_RCM_ACQUIRE_RESOURCES,     /* input */
        E_LIVEHTTP_INT_ST_ALLOCATING_RESOURCES,   /* new state */
        (FSM_ACTION) LiveHttpAllocateResources ), /* action */

    E(  E_LIVEHTTP_INT_ST_ALLOCATING_RESOURCES,   /* state */
        E_LIVEHTTP_INP_WAIT_FOR_RETRY,            /* input */
        E_LIVEHTTP_INT_ST_WAIT_FOR_RCM_RETRY,     /* new state */
        (FSM_ACTION) LiveHttpWaitForRCMToRetry ), /* action */

    E(  E_LIVEHTTP_INT_ST_ALLOCATING_RESOURCES,   /* state */
        E_LIVEHTTP_INP_FATAL,                     /* input */
        E_LIVEHTTP_INT_ST_NULL,                   /* new state */
        (FSM_ACTION) LiveHttpWaitReleaseState ),  /* action */

    E(  E_LIVEHTTP_INT_ST_WAIT_FOR_RCM_RETRY,     /* state */
        E_LIVEHTTP_INP_RETRY_RESOURCE_ALLOCATION, /* input */
        E_LIVEHTTP_INT_ST_ALLOCATING_RESOURCES,   /* new state */
        (FSM_ACTION) LiveHttpAllocateResources ), /* action */

    E(  E_LIVEHTTP_INT_ST_ALLOCATING_RESOURCES,
        E_LIVEHTTP_INP_RCM_RESOURCES_ACQUIRED,
        E_LIVEHTTP_INT_ST_CONFIGURING_PANEL,
        (FSM_ACTION) LiveHttpStartPlay ),

    E(  E_LIVEHTTP_INT_ST_CONFIGURING_PANEL,     /* state */
        E_LIVEHTTP_INP_RUN,                      /* input */
        E_LIVEHTTP_INT_ST_WAIT_RUN,              /* new state */
        (FSM_ACTION)LiveHttpWaitRunState ),      /* action */

    E(  E_LIVEHTTP_INT_ST_WAIT_RUN,               /* state */
        E_LIVEHTTP_INP_RUNNING,                   /* input */
        E_LIVEHTTP_INT_ST_RUNNING,                /* new state */
        (FSM_ACTION)LiveHttpRunningState ),       /* action */

    E(  E_LIVEHTTP_INT_ST_RUNNING,                /* state */
        E_LIVEHTTP_INP_RB_STARTED,                /* input */
        E_LIVEHTTP_INT_ST_RB_RUNNING,             /* new state */
        (FSM_ACTION)LiveHttpHandleRBStarted ),    /* action */

    E(  E_LIVEHTTP_INT_ST_WAIT_RUN,             /* state */
        E_LIVEHTTP_INP_STOPPED,                   /* input */
        E_LIVEHTTP_INT_ST_WAIT_RELEASE,           /* new state */
        (FSM_ACTION)LiveHttpWaitReleaseState),    /* action */

    E(  E_LIVEHTTP_INT_ST_WAIT_STOP,              /* state */
        E_LIVEHTTP_INP_STOPPED,                   /* input */
        E_LIVEHTTP_INT_ST_WAIT_RELEASE,           /* new state */
        (FSM_ACTION)LiveHttpWaitReleaseState),    /* action */

    E(  E_LIVEHTTP_INT_ST_WAIT_RELEASE,           /* state */
        E_LIVEHTTP_INP_RELEASED,                  /* input */
        E_LIVEHTTP_INT_ST_STOPPING_RB,            /* new state */
        (FSM_ACTION)LiveHttpHandleStoppingRB),    /* action */

    E(  E_LIVEHTTP_INT_ST_STOPPING_RB,            /* state */
        E_LIVEHTTP_INP_RB_STOPPED,                /* input */
        E_LIVEHTTP_INT_ST_CLEANING_UP_RB,         /* new state */
        (FSM_ACTION)LiveHttpHandleCleaningUpRB),  /* action */

    E(  E_LIVEHTTP_INT_ST_CLEANING_UP_RB,         /* state */
        E_LIVEHTTP_INP_RB_CLEANED_UP,             /* input */
        E_LIVEHTTP_INT_ST_NULL,                   /* new state */
        (FSM_ACTION)LiveHttpHandleEnded),         /* action */

    /* Null effects (4 entries) */
    E(  E_LIVEHTTP_INT_ST_NULL,                   /* state */
        E_LIVEHTTP_INP_ABORT,                     /* input */
        E_LIVEHTTP_INT_ST_NULL,                   /* new state */
        (FSM_ACTION)XNULL ),                      /* action */

    E(  E_LIVEHTTP_INT_ST_WAIT_STOP,              /* state */
        E_LIVEHTTP_INP_ABORT,                     /* input */
        E_LIVEHTTP_INT_ST_WAIT_STOP,              /* new state */
        (FSM_ACTION) XNULL),                      /* action */

    E(  E_LIVEHTTP_INT_ST_WAIT_RELEASE,           /* state */
        E_LIVEHTTP_INP_ABORT,                     /* input */
        E_LIVEHTTP_INT_ST_WAIT_RELEASE,           /* new state */
        (FSM_ACTION)XNULL),                       /* action */

    E(  E_LIVEHTTP_INT_ST_WAIT_RELEASE,           /* state */
        E_LIVEHTTP_INP_ERROR,                     /* input */
        E_LIVEHTTP_INT_ST_WAIT_RELEASE,           /* new state */
        (FSM_ACTION) XNULL),                      /* action */

    E(  FSM_ALL_STATES,                           /* state */
        E_LIVEHTTP_INP_FATAL,                     /* input */
        E_LIVEHTTP_INT_ST_FATAL,                  /* new state */
        (FSM_ACTION) LiveHttpHandleFatalError),   /* action */

    E(  E_LIVEHTTP_INT_ST_FATAL,               /* state */
        E_LIVEHTTP_INP_ABORT,                     /* input */
        E_LIVEHTTP_INT_ST_WAIT_RELEASE,            /* new state */
        (FSM_ACTION) LiveHttpWaitReleaseState),    /* action */

    E(  E_LIVEHTTP_INT_ST_WAIT_RELEASE,           /* state */
        E_LIVEHTTP_INP_FATAL,                  /* input */
        E_LIVEHTTP_INT_ST_NULL,                   /* new state */
        (FSM_ACTION)LiveHttpHandleEnded)         /* action */
};



/* Play sessions */
static LIVEHTTP_SESSION liveHttpSessions[LIVEHTTP_MAX_HANDLES_NUM];

/* Number of "living" Play sessions */
static XUSHORT liveHttp_num_sessions_in_use=0;

/* Running counter for allocating session ids */
static XULONG liveHttp_next_session_id = 0;


/* Message status counters. */
static  XULONG   liveHttp_sent_int_msg =0;         /* Count of internal messages sent */
static  XULONG   liveHttp_received_int_msg=0;      /* Count of internal messages received */
static  XULONG   liveHttp_delivered_int_msg=0;     /* Count of internal messages delivered */
static  XBOOL    is_liveHttp_initialised = XFALSE; /*introduced during MRDVR transfer. */


/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_Init(void)
{
    XDEBUG_DEFINE_FUNC("LiveHttp_Init")

        XSTATUS    stat = X_OK;
    int        i = 0;

    FSM_INIT    init; /* FSM initialization structure */



    if(is_liveHttp_initialised == XFALSE){

        XDEBUG_LOW_REPORT_0(0u,"FIRST LIVEHTTP_INIT IN LIVE MODE ");

        /* Initialize the entire PlaySessions list to null values. */
        memset(liveHttpSessions, 0, sizeof(LIVEHTTP_SESSION) * LIVEHTTP_MAX_HANDLES_NUM);

        /* Set the common parts of the FSM Initialization for all Play Sessions. */
        memset( &init, 0, sizeof(FSM_INIT));

        init.num_entries  = XELEMENTS(liveHttpEntries);
        init.entries      = liveHttpEntries;
        init.data          = (void *)(&(liveHttpSessions[i]));
        strcpy((char *)init.name, "");

        /* For each potential Play Session create   */
        /* an associated finite state machine.     */

        for (i = 0; i < LIVEHTTP_MAX_HANDLES_NUM; i++) {
            init.data                        = (void *)(&liveHttpSessions[i]);
            liveHttpSessions[i].fsm = FSM_Init(&init);
            liveHttpSessions[i].session_id     = LIVEHTTP_SESSION_ID_ILLEGAL;   /* Initially unused */
        }

        liveHttp_num_sessions_in_use = 0;


        function_table.fp_player_start       = LiveHttp_Start;
        function_table.fp_player_stop        = LiveHttp_Stop;
        function_table.fp_player_setspeed    = NULL;
        function_table.fp_player_setposition = NULL;
        function_table.fp_player_setconfig   = NULL;
        function_table.fp_player_getspeed    = NULL;
        function_table.fp_player_getposition = NULL;
        function_table.fp_player_getconfig   = NULL;
        function_table.fp_player_execute_cmd = LiveHttp_ExecuteCommand;
	function_table.fp_player_getduration = LiveHttp_GetDuration;
        stat = PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE_TO_HTTP,&function_table);

        if(stat == X_OK)
            is_liveHttp_initialised = XTRUE;
    }
    else
    {

        XDEBUG_ERROR_0(0u,"liveHttp module is already initialized");
        stat = X_OK;
    }
    return stat;
 }


/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_Term(_in_ XBOOL term_fsm) {
    /* This Function must not be called by PSC itself */
    XDEBUG_DEFINE_FUNC("LiveHttp_Term")

    LIVEHTTP_HANDLE   liveHttpHandles[LIVEHTTP_MAX_HANDLES_NUM];
    unsigned long    ticksPerTenthSec;
    XBOOL           PendingStop = XTRUE;
    XSTATUS            stat         = X_OK;
    XULONG          num = 0;
    XUSHORT         i = 0;

    if(is_liveHttp_initialised == XTRUE){

        ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

        /* Issue stop orders for all Plays, and wait until all have stopped. */
        while (PendingStop == XTRUE) {
            PendingStop = XFALSE;
            stat = LiveHttp_GetHandles(LIVEHTTP_MAX_HANDLES_NUM, liveHttpHandles, &num);
            if (stat == X_OK) {
                PendingStop = (num > 0) ? XTRUE : XFALSE;

                for (i = 0 ; i < num ; i++) {
                    stat = LiveHttp_StopInternal(liveHttpHandles[i]);
                    /* Ignore Play_Stop status */
                    stat = X_OK;
                }
            }


            X_NDS_OS_Time_Delay(ticksPerTenthSec);
        }
        if (term_fsm == XTRUE)
        {
             /* Clear finite state machines for all Play sessions. */
             for( i = 0; i < LIVEHTTP_MAX_HANDLES_NUM; i++ )
             {
                  if( 0 != liveHttpSessions[ i ].fsm ) {
                  FSM_Term( liveHttpSessions[ i ].fsm );
                  liveHttpSessions[ i ].fsm = 0;
                  }
              }
         }


        if(stat == X_OK)
            stat = PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_LIVE_TO_HTTP);

        if(stat == X_OK)
            is_liveHttp_initialised = XFALSE;

    }
    else
    {
        XDEBUG_ERROR_0(0u,"liveHttp module is already terminated");
                stat = X_OK;

    }
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_DebugDisplay(void)
{
    XDEBUG_DEFINE_FUNC("")

        XSTATUS    stat = X_OK;

#ifdef PSC_DEBUG_ON

    XSTATUS    lock_stat = X_ERROR;
    LIVEHTTP_HANDLE liveHttp_handle = LIVEHTTP_HANDLE_ILLEGAL;                /* current entry's handle */
    LIVEHTTP_STATE  liveHttp_state    = E_LIVEHTTP_STATE_UNDEF;

    int            i             = 0;
    int            count        = 0;                              /* count of active sessions */

    char state_str [MAX_STATE_STRING_LEN] = "";         /* string representing entry state*/
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
    XUCHAR            file_name[PSC_MAX_FILE_NAME] = "";            /* rec file name */

    /* Lock the liveHttp module data. */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }

    XDEBUG_LOW_REPORT_0(0u,"========== playing sessions =========\n");

    /* Print internal message counters. */
    XDEBUG_LOW_REPORT_3(0u, "--- Internal messages sent/received/delivered = %lu/%lu/%lu ---",
            liveHttp_sent_int_msg, liveHttp_received_int_msg, liveHttp_delivered_int_msg );
    if( (liveHttp_sent_int_msg >= 0x7FFFFFFF)     ||
            (liveHttp_received_int_msg >= 0x7FFFFFFF) ||
            (liveHttp_delivered_int_msg >= 0x7FFFFFFF) )    {
        XDEBUG_LOW_REPORT_0(0u, "------ Resetting Internal message counters -------" );
        liveHttp_sent_int_msg       = 0;
        liveHttp_received_int_msg  = 0;
        liveHttp_delivered_int_msg = 0;
    }

    /* Print session count. */
    XDEBUG_LOW_REPORT_2(0u, "Sessions in use (used): %d (%d)\n",
            liveHttp_num_sessions_in_use, liveHttp_next_session_id);

    /* Print information on each valid session. */
    for (i=0; i<LIVEHTTP_MAX_HANDLES_NUM; i++) {
        if (liveHttpSessions[i].session_id != LIVEHTTP_SESSION_ID_ILLEGAL) {
            count++;
            stat = LiveHttpGetPlayHandle (&(liveHttpSessions[i]), &liveHttp_handle);

            /* Obtain the external state and convert it to string. */
            if (stat == X_OK) {
                stat = LiveHttpGetPlayState (&(liveHttpSessions[i]), &liveHttp_state);
            }

            if (stat == X_OK) {
                stat = LiveHttpGetStateStr (liveHttp_state, state_str);
            }

            /* Convert the item's destination to a string. */
            if (stat == X_OK) {
                stat = TYPE2STR_Xlocator (&(liveHttpSessions[i].dest), dest_str);
            }

            if (stat == X_OK) {
              //  stat = LiveHttp_GetFileName (liveHttp_handle, file_name);
            }

            /* Print the session information. */
            XDEBUG_LOW_REPORT_7
                (0u, "%d] liveHttp_handle:0x%x, session: %lu,"
                 "xcon: %d, state: %s, dest: %s, file name: %s\n",
                 i, liveHttp_handle,    liveHttpSessions[i].session_id,liveHttpSessions[i].xcon,
                 state_str, dest_str, file_name);
        }
    }

    if (count != liveHttp_num_sessions_in_use) {
        XDEBUG_LOW_REPORT_2(0u,"Critical error: should be %d sessions in use, but found %d.\n",
                liveHttp_num_sessions_in_use, count);
    }

    XDEBUG_LOW_REPORT_0(0u,"======================================\n");

    /* Unlock the liveHttp module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

#endif /* PSC_DEBUG_ON */

    return stat;
 }



/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
    XDEBUG_DEFINE_FUNC("LiveHttp_Notify")

        XSTATUS    stat = X_OK;
    XSTATUS    lock_stat = X_ERROR;

    /* Lock the Play module data. */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }

    if (stat == X_OK) {
        /* Pass notification to the appropriate function according to type of change */
        switch (event) {

            case  E_PSC_EVENT_XCON_LIVEHTTP_CREATED:
            case  E_PSC_EVENT_XCON_LIVEHTTP_DESTROYED:
            case  E_PSC_EVENT_XCON_LIVEHTTP_START:
            case  E_PSC_EVENT_XCON_LIVEHTTP_STOPPED:
            case  E_PSC_EVENT_XCON_LIVEHTTP_WARNING:
            case  E_PSC_EVENT_XCON_LIVEHTTP_ERROR:
                stat = LiveHttpHandleXconnChanged (event, pEventData);
                break;
            case E_PSC_EVENT_RB_STARTED:
            case E_PSC_EVENT_RB_STOPPED:
                stat = LiveHttpHandleRBEvent(event, pEventData);
                break;
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
            case E_PSC_EVENT_DRM_LICENSE_UPDATE:
                XDEBUG_LOW_REPORT_0 ( 0u, "E_PSC_EVENT_DRM_LICENSE_UPDATE ");
                stat = LiveHttpHandleDrmLicenseChanged(event, pEventData);
                break;
#endif
            default:
                break;
        } /* switch */
    }

    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    return stat;
 }


PUBFUNC XSTATUS LiveHttp_ReceiveMsg (_in_  XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("LiveHttp_ReceiveMsg")

      XSTATUS    stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
      LIVEHTTP_SESSION *this = XNULL; /* Play session to receive the message */

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }

    if (stat == X_OK) {
        liveHttp_received_int_msg++;  /* Count the internal message as received. */
    }

    /* Locate the message target. */
    if (stat == X_OK) {
        stat = LiveHttpFindThisBySessionId (getMsgSessionId(msg), &this);
    }

    /* Dispatch the message to the appropriate handler. */
    if (stat == X_OK) {
          switch (getMsgType(msg)) {
            case E_LIVEHTTP_MSG_TYPE_FSM:
                stat = LiveHttpHandleFSMInput (this, getMsgFsmInput(msg), XFALSE);
                if (stat == X_OK) {
                    liveHttp_delivered_int_msg++;  /* Count the internal message as delivered */
                }

                break;
            default:
                XDEBUG_ASSERT_ZERO ("Unknown message type");
                break;
          }
    }

    /* unlock the play module data */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

      return stat;
}



/*----------------------------------------------------------------------------*\
  Begin External functions -called by Unified player
\*----------------------------------------------------------------------------*/


/*===========================================================================*/
PUBFUNC STATUS LiveHttp_Start(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *phandlePlugin )
{
    XDEBUG_DEFINE_FUNC("LiveHttp_Start")

        XSTATUS                stat = X_OK;
    XSTATUS                lock_stat = X_ERROR;
    LIVEHTTP_SESSION *        pliveHttpSession = XNULL;    /* the play session object */
    XBOOL                is_new = XFALSE; /* whether this is a new playback or not */


    *phandlePlugin = (PLAYER_SESSION_HANDLE)LIVEHTTP_HANDLE_ILLEGAL;


    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }


    /* Allocate a new playback (or return existing playback session). */
    if (stat == X_OK) {
        stat = LiveHttpAllocateNew (st_param, &pliveHttpSession, &is_new);
    }

    /* If this is a new playback configure and start it. */
    if ((stat == X_OK) && (is_new == XTRUE)) {

        if (stat == X_OK) {

             pliveHttpSession->player_unique_id = st_param->unique_id;
             pliveHttpSession->hnsmsSessionHdl = st_param->start_param.livehttp.hnsmsSessionHdl;

                /*  Return the play handle .*/
                stat = LiveHttpGetPlayHandle (pliveHttpSession, (LIVEHTTP_HANDLE*)phandlePlugin);
             if (stat == X_OK) {
                 LiveHttpHandleFSMInput (pliveHttpSession, E_LIVEHTTP_INP_NEW_REQUEST, XTRUE);
            }
        }

        /* If the play start failed... */
        if (stat != X_OK) {
            /* Release the play session. */
            LiveHttpFree (pliveHttpSession);
        }

    } else {
        /* If playback already exists return an error. */
        if (stat == X_OK) {
            stat = LIVEHTTP_ERR_ALREADY_PLAYING;
        }
    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
    }

    XDEBUG_LOW_REPORT_2(0u,"started playing  play handle:0x%x, stat:%d \n", *phandlePlugin, stat);
    return LiveHttpConvertXstatusToPstatus(stat);
}

PUBFUNC XBOOL LiveHttp_IsInUse (_in_ XCONNECTION xconn )
{
    XDEBUG_DEFINE_FUNC("LiveHttp_IsInUse")
    XSTATUS     stat = X_OK;
    XSTATUS     lock_stat = X_ERROR;
    XBOOL inuse = XFALSE;
    XUCHAR indx;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }

    /* Locate object according to Xconnection ID */
    XDEBUG_LOW_REPORT_1 (0u, "Input Xconn.xcon=[%d]", xconn );
    for (indx = 0; indx < LIVEHTTP_MAX_HANDLES_NUM; indx ++)
    {
        XDEBUG_LOW_REPORT_3 (0u, "playHttpSessions[%d].xcon=[%d] IsInUse=[%d]", indx, liveHttpSessions[indx].xcon, liveHttpSessions[indx].IsInUse );
        if(liveHttpSessions[indx].IsInUse && (liveHttpSessions[indx].xcon == xconn))
        {
            inuse = XTRUE;
            break;
        }
    }
    XDEBUG_HIGH_REPORT_1(0u,": End inuse:%d", inuse);
    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
    }
    return inuse;
}

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS LiveHttp_GetLicense(
                _in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("LiveHttp_GetLicense")
    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    XUCHAR              index = 0;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;
    LIVEHTTP_SESSION      *this;
    XUCHAR      *license = NULL;
    XUCHAR      sub_license[MAX_DRM_SUB_LICENSE_LEN];
    XBIGDATA       licenseData;
    XPROGRAM_ID         prog_id;
    SUBLICENSE_ASSIGNMENT subLicenseAssignment;
    XDATA      sublicenseData;
    META_TIME play_position;
    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }

    for (index = 0; index < LIVEHTTP_MAX_HANDLES_NUM; index ++)
    {
        if(liveHttpSessions[index].IsInUse && (liveHttpSessions[index].xcon==xcon))
        {
            this = &liveHttpSessions[index];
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
        stat = RB_GetProgram( this->rb_handle, &prog_id);

        if(stat == X_OK)
        {
            stat = XCATALOG_FindById(cat_handle,&prog_handle,prog_id);
        }
    }

    XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );

    if(stat == X_OK)
    {
        /*Fetch the License from License.dat from XTVFS*/
        if(NULL != (xconn_ext_info->INFO.drm_info.drm_license_blob))
        {
            license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
            if(license != NULL)
            {
                licenseData.data = license;
                licenseData.length = MAX_DRM_LICENSE_LEN;
                stat = XPVR_GetLicenseData(cat_handle, prog_handle, licenseData.data, &licenseData.length);
                if(stat == X_OK)
                {
                    XDEBUG_LOW_REPORT_2 ( 0u, "LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );
                    if(licenseData.length > MAX_DRM_LICENSE_LEN)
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
        if((NULL != (xconn_ext_info->INFO.drm_info.drm_sublicense_index)) && (stat == X_OK))
        {
            subLicenseAssignment.pData = sub_license;
            subLicenseAssignment.data_length= MAX_DRM_SUB_LICENSE_LEN;
            XI64SetLong(&play_position,0x00,this->initial_play_position);
            stat = MetaSrvGetSubLicenseByDir(this->full_file_name,play_position,&subLicenseAssignment);
            if(stat == X_OK)
            {
                if(subLicenseAssignment.data_length > MAX_DRM_SUB_LICENSE_LEN)
                {
                    XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                    subLicenseAssignment.data_length = MAX_DRM_SUB_LICENSE_LEN;
                }
                memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,subLicenseAssignment.pData,subLicenseAssignment.data_length);
                xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)subLicenseAssignment.data_length;
            }
            /*TO DO : In future we need to remove this part of code and
                Once MDI expose the APi to Set and Get both license and Sublicense in finalize*/
            else
            {
                sublicenseData.data = sub_license;
                sublicenseData.length= MAX_DRM_SUB_LICENSE_LEN;
                /*Try to Fetch sublicense entry from Catalog*/
                stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&sublicenseData);
                XDEBUG_LOW_REPORT_2 ( 0u, "SUB_LICENSE_BLOB stat:%d len:%d", stat, sublicenseData.length );
                if(stat == X_OK)
                {
                    if(sublicenseData.length > MAX_DRM_SUB_LICENSE_LEN)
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
    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    return stat;
}


PUBFUNC XSTATUS LiveHttp_GetEncryptionType(_in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("LiveHttp_GetEncryptionType")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    LIVEHTTP_SESSION        *this;
    XUCHAR              index = 0;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGRAM_ID         prog_id;

    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

   /* lock the play module data */
   if (stat == X_OK) {
       lock_stat = LiveHttpLock ();
       stat = lock_stat;
   }


        /* locate object according to program id */
    for (index = 0; index < LIVEHTTP_MAX_HANDLES_NUM; index ++)
    {
        if(liveHttpSessions[index].IsInUse && (liveHttpSessions[index].xcon==xcon))
        {
            this = &liveHttpSessions[index];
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
        stat = RB_GetProgram( this->rb_handle, &prog_id);
        if(stat == X_OK)
        {
            stat = XCATALOG_FindById(cat_handle,&prog_handle,prog_id);
        }
    }

    XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );

    if(stat == X_OK)
    {
        stat = XCATALOG_GetPropChar(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE,(XUCHAR *)(&encryption_type));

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
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
    }

     XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
     return stat;

}


PRVFUNC XSTATUS LiveHttpHandleDrmLicenseChanged  ( _in_ E_PSC_EVENT event,
                                                      _in_ PSC_EVENT_DATA *pEventData )
{
    XDEBUG_DEFINE_FUNC("LiveHttpHandleDrmLicenseChanged")

    XSTATUS             stat = X_OK;
    XCONN_EXT_INFO      xconn_ext_info = {0};
    LIVEHTTP_SESSION *this = NULL;
    RB_HANDLE           rbHandle;
    XUCHAR              idx = 0;

    stat= RbFindByProgId(pEventData->drm_license_data.prog_id, &rbHandle);
    XDEBUG_LOW_REPORT_2 ( 0u, " RbFindByProgId return stat %d rb handle [%d]", stat, rbHandle);
    if (X_OK == stat)
    {
         /* locate session according to rb handle */
         for (idx = 0; idx < LIVEHTTP_MAX_HANDLES_NUM; idx ++)
         {
             XDEBUG_LOW_REPORT_1( 0u, " in loop rb handle [%d]", liveHttpSessions[idx].rb_handle);
             if(liveHttpSessions[idx].IsInUse &&
                 (UPPER_16(liveHttpSessions[idx].rb_handle)== UPPER_16(rbHandle)))
             {
                 this = &liveHttpSessions[idx];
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

PUBFUNC STATUS LiveHttp_Stop( PLAYER_SESSION_HANDLE pHandle,PLAYER_STOP_MODE stop_mode, ULONG stop_reason )
{
    XDEBUG_DEFINE_FUNC("LiveHttp_Stop")

        XSTATUS stat = X_OK;
        XSTATUS lock_stat = X_ERROR;
        LIVEHTTP_SESSION        *this = XNULL;   /* transfer session object */

        /* Lock the transfer module data. */
        if (stat == X_OK) {
            lock_stat = LiveHttpLock();
            stat = lock_stat;
        }

        /* Fetch the associated transfer session object. */
        if (stat == X_OK) {
            stat = LiveHttpGetFromPlayHandle ((LIVEHTTP_HANDLE)pHandle, &this);
        }
            if(stat == X_OK){
            this->stop_reason = stop_reason;
            this->stop_mode = stop_mode;
        }

        if(this->has_been_stopped == XFALSE)
        {
            /* Set the reason as "requested". */
            this -> has_been_stopped = XTRUE;
            if ((stat==X_OK) && (PVR_IsReasonOK (this->last_xcon_reason) == XTRUE)) {
                this ->last_xcon_reason = E_REC_ERR_REASON_REQUESTED;
            }
            /* Check for another transfer on the same xconnection, even one that has stopped. */


            /* Send an internal message to initiate the stop process. */
            if (stat == X_OK) {
                /* Send an internal message to initiate the requested stop process. */

                /* If there is another transfer on the same xconnection, then the abort
                   request needs to be executed synchronously to avoid a race condition. */


                    /* Issue the ABORT message synchronously. */
                    /* Issue the ABORT message asynchronously. */
                    stat = LiveHttpHandleFSMInput(this, E_LIVEHTTP_INP_ABORT, XTRUE);
            }
        }

        /* Unlock the transfer module data. */
        if (lock_stat == X_OK) {
            lock_stat =LiveHttpUnlock();
            if (stat == X_OK) {
                stat = lock_stat;
            }
        }

        if (stat == X_OK) {
            XDEBUG_MILESTONE_3( 0u,
                "stopped transfering xcon:%d,  handle:0x%x, stat:%d \n",
                 this->xcon, (LIVEHTTP_HANDLE)pHandle, stat);
        }

        XDEBUG_HIGH_REPORT_2(0u,"stopped ,  handle:0x%x, stat:%d \n",(LIVEHTTP_HANDLE)pHandle, stat);

        return  LiveHttpConvertXstatusToPstatus(stat);
}

STATUS LiveHttp_ExecuteCommand( PLAYER_SESSION_HANDLE pHandle, PLAYER_COMMAND cmd, void *cmd_data)
{
    XDEBUG_DEFINE_FUNC("LiveHttp_ExecuteCommand")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    LIVEHTTP_SESSION *this = XNULL;/* LIVEHTTP session object */

    /* Lock the LIVEHTTP module data. */
    if (stat == X_OK)
    {
        lock_stat = LiveHttpLock();
        stat = lock_stat;
    }

    /* Fetch the associated LIVEHTTP session object. */
    if (stat == X_OK)
    {
        stat = LiveHttpGetFromPlayHandle ((LIVEHTTP_HANDLE)pHandle, &this);
    }

    if (stat == X_OK)
    {
        switch(cmd)
        {
            case PLAYER_COMMAND_START_RB:
                stat = LiveHttpStartRB(this);
                if(stat == X_OK)
                {
                    *(ULONG*)cmd_data = this->rb_handle;
                }
                break;

            case PLAYER_COMMAND_STOP_RB:
                 this->is_RBStop_requested = XTRUE;
                 break;

            default:
                break;
        }
    }

    /* Unlock the LIVEHTTP module data. */
    if (lock_stat == X_OK)
    {
        lock_stat = LiveHttpUnlock();
        if (stat == X_OK)
        {
            stat = lock_stat;
        }
    }

    return  LiveHttpConvertXstatusToPstatus(stat);
}

PUBFUNC XSTATUS LiveHttp_GetDuration( PLAYER_SESSION_HANDLE pHandle, LONG *duration )
{
    XDEBUG_DEFINE_FUNC("LiveHttp_GetDuration")
    XSTATUS lock_stat = X_ERROR;
    XSTATUS stat = X_OK;
    XLONG file_cut_position = XDURATION_NULL;
    XLONG file_duration = XDURATION_MAX;
    LIVEHTTP_SESSION *this = XNULL;

    /* Lock the LIVEHTTP module data. */
    if (stat == X_OK)
    {
        lock_stat = LiveHttpLock();
        stat = lock_stat;
    }

    /* By default, duration is set as zero*/
    *duration = 0;

    /* Fetch the associated playhttp session object */
    if (stat == X_OK)
    {
        stat = LiveHttpGetFromPlayHandle( (LIVEHTTP_HANDLE )pHandle,&this);
    }

    stat = PvrGetFileCutPosition(this->xcon,&file_cut_position);

    if (X_OK != stat)
    {
        XDEBUG_LOW_REPORT_1 (0u, "Failed to get LastCutPosition, stat:%d", stat );
    }
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    stat = PANEL_GetFileDuration ((XUCHAR*)this->full_file_name,&file_duration);
#else
    stat = PANEL_GetFileDuration (this->fileName,&file_duration);
#endif

    if (X_OK != stat)
    {
        XDEBUG_LOW_REPORT_1 (0u, "Failed to get file_duration, stat:%d", stat );
    }

    if (X_OK == stat)
    {
        *duration = file_duration-file_cut_position;
    }

    /* unlock the PLAYHTTP module data */
    if (lock_stat == X_OK)
    {
        lock_stat = LiveHttpUnlock();
        if (stat == X_OK)
        {
            stat = lock_stat;
        }
    }

    XDEBUG_HIGH_REPORT_3(0u,"finished getting real_duration:%d, playhttp handle:0x%x, stat:%d \n",
	*duration, pHandle, stat);

    return LiveHttpConvertXstatusToPstatus(stat);
}

/*----------------------------------------------------------------------------*\
  End External functions -called by Unified player
\*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS LiveHttpStartRB (LIVEHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveHttpStartRB")
    XSTATUS     stat = X_OK;
    XSTATUS     pbag_stat = X_OK;
    PBAG_HANDLE hRbPbag;
    XPVR_RB_CONFIG  RbConfig;
    XCHAR       src_locator_string[50];

    RB_GetDefaultRBConfigValues(&RbConfig);

    /* CSCvm59658:
     * Using CD profile for IPC also as rb_enhanced.c seprates RB notification sent to
     * MGW and clients based on this profile.
     */
    RbConfig.ClientProfile = XPVR_RB_CLIENT_PROFILE_CD;
    RbConfig.rb_access_mode = XPVR_RB_ACCESS_MODE_RECORD_AND_PLAYBACK;

    /* call RB module to start */
    if (stat == X_OK)
    {
        pbag_stat = Rb_Pbag_CreateFromRbConfig( &hRbPbag, &RbConfig);
        stat = pbag_stat;
    }

    XDEBUG_LOW_REPORT_1 (0u, "Calling RB_StartCD", stat);
    if(stat==X_OK)
    {
        TYPE2STR_Xlocator(&this->src, (XUCHAR*)src_locator_string);

        XDEBUG_LOW_REPORT_1 (
                    0u,
                    "Starting RB on event:%s",
                    src_locator_string);

        stat = RB_Start(
                    &this->src,
                    &this->dest,
                    hRbPbag,
                    &this->rb_handle);

        XDEBUG_LOW_REPORT_2 (
                    0u,
                    "RB_Start returned %d rb handle:%lu ",
                    stat, this->rb_handle);

        if(stat!=OK)
        {
            if((stat==RB_ERR_CANT_SHARE) && (this->retry_count < MAX_STREAMING_RETRIES))
            {
                XDEBUG_LOW_REPORT_0 (0u,"RB_Start has returned RB_ERR_CANT_SHARE. So retrying RB_Start after 1s");
                LiveHttpConfiguringRetryTimer(this);
            }
            else if(stat==RB_ERR_NOT_FOUND)
            {
                XDEBUG_LOW_REPORT_0(0u, "No free RB instance found" );
            }
        }

        if( X_OK == pbag_stat )
        {
            pbag_stat = Rb_Pbag_Destroy( hRbPbag );
        }
    }
    XDEBUG_LOW_REPORT_1 (0u,"stat = %d",stat);
    return stat;
}

PRVFUNC void LiveHttpConfiguringRetryTimer(LIVEHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveHttpConfiguringRetryTimer")
    XSTATUS stat=X_OK;

    this->retry_count++;
    this->timer.timer_proc = (ALARM_REL_PROC)LiveHttpRetryTimerCB;
    this->timer.userdata = this;
    this->timer.milli = TIME_GAP_TO_RETRY_STREAMING_IN_MS;
    stat = ALARM_SetREL(&this->timer);

    XDEBUG_LOW_REPORT_1 (0u,"stat = %d",stat);
    if(stat != X_OK)
    {
        stat = LiveHttpStartRB(this);
        XDEBUG_LOW_REPORT_1 (0u,"LiveHttpStartRB has returned stat = %d",stat);
    }
}

PRVFUNC XSTATUS LiveHttpRetryTimerCB(ALARM_REL *pTimer)
{
    XDEBUG_DEFINE_FUNC("LiveHttpRetryTimerCB")
    LIVEHTTP_SESSION *this;
    XSTATUS     stat = X_OK;

    this = pTimer ->userdata;
    ALARM_ClearREL(&this->timer);

    XDEBUG_LOW_REPORT_0 (0u, "Timer notification arrived" );

    stat = LiveHttpStartRB(this);
    XDEBUG_LOW_REPORT_1 (0u,"LiveHttpStartRB has returned stat = %d",stat);

    return X_OK;
}

PRVFUNC void LiveHttpCreateRCMJob (LIVEHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveHttpCreateRCMJob")

    XSTATUS stat = X_OK;

    /* TODO: CURRENTLY REUSING CD LIVE STREAMING JOB. NEED TO INTRODUCE PROPER JOBS IN FUTURE SPRINTS
     *
     * If this job is not created, the tuner associated with RB will be released in case of conflicts
     * occur since RB has the least priority.
     *
     * E_RCM_JOB_TYPE_STREAMING job type with E_RCM_STREAMING_TYPE_RAW_LIVE as streaming type can be
     * used for IP-Client.
     * NOTE: This combination is not tested. Need to implemented properly and tested in future sprints
     */
    stat = PSC_RCM_CreateLiveHttpStreamingJob(
                        &(this->src),
                        &(this->dest),
                        XSATELLITE_FRONTEND,
                        &(this->job_handle));

    if((stat==X_OK)&&(PSC_RCM_JOB_HANDLE_ILLEGAL!=this->job_handle))
    {
    XDEBUG_LOW_REPORT_0 ( 0u, "Moving to next step (Acquire resources)" );
    LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_RCM_ACQUIRE_RESOURCES, XTRUE);
    }
    else
    {
        XDEBUG_LOW_REPORT_1 ( 0u, "Failed to create RCM job stat:%d", stat  );
        LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_RCM_ACQUIRE_RESOURCES, XTRUE);
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpAllocateResources (LIVEHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveHttpAllocateResources")

    XSTATUS                             stat = X_OK;
    XCONNID                             conn_id;
    RCM_RESOURCE_USES_ASSIGNMENT_SET    rcm_resource_assignment = { 0 };
    RCM_JOB_FAIL_REASON_INFO            rcm_failure_info = { 0 };
    RCM_ASSIGNMENT_REQUEST_STATUS       rcm_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF;

    /* NOTE: CURRENTLY REUSING CD LIVE STREAMING JOB. NEED TO INTRODUCE PROPER JOBS IN FUTURE SPRINTS */
    stat = RCM_AssignJobResources(
                        this->job_handle,
                        &rcm_resource_assignment,
                        &rcm_result,
                        &rcm_failure_info );

    if(stat==XSTATUS_OK)
    {
        if(E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS==rcm_result)
        {
            XDEBUG_LOW_REPORT_0 ( 0u, "Allocated resource for RB streaming so moving to next step");
            LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_RCM_RESOURCES_ACQUIRED, XTRUE);
        }
        else if(E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING==rcm_result)
        {
            XDEBUG_LOW_REPORT_0 (0u, "Resources can be allocated, but not immediately. Need to wait until RCM sends retry notification" );
            LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_WAIT_FOR_RETRY, XTRUE);
        }
        RCM_JobGetConId(this->job_handle, &conn_id);
        XDEBUG_LOW_REPORT_2 (0u, "conn_id:%d rcm_result:%d", conn_id, rcm_result );
        this->con_id = conn_id;
    }
    else
    {
        XDEBUG_LOW_REPORT_1 ( 0u, "Failed to allocate resource stat:%d", stat );
        XDEBUG_ASSERT_ZERO ("Failed to allocate resource");
    }
}


/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpWaitForRCMToRetry (LIVEHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveHttpWaitForRCMToRetry")
    LIVEHTTP_HANDLE liveHttp_handle;
    XSTATUS stat = XSTATUS_ERROR;

    stat = LiveHttpGetPlayHandle(this,(LIVEHTTP_HANDLE*)&liveHttp_handle);
    if(stat == X_OK)
    {
        PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_START_SUSPENDED, 0 );
    }

    XDEBUG_LOW_REPORT_2 (0u, "Wait for RCM's retry instruction for job:%d, stat:%d", this->job_handle,stat);
}

PUBFUNC XSTATUS LiveHttpRCMResourceRetry(_in_  PSC_RCM_JOB_HANDLE rcm_job_handle)
{
    XDEBUG_DEFINE_FUNC("LiveHttpRCMResourceRetry")

    XSTATUS     stat = X_OK;
    XSTATUS     lock_stat = X_ERROR;
    LIVEHTTP_SESSION *this = XNULL;
    XUCHAR      index;

    /* Lock the LIVEHTTP module data. */
    if (stat == X_OK)
    {
        lock_stat = LiveHttpLock();
        stat = lock_stat;
    }

    /* locate object according to rcm job handle */
    for (index = 0; index < LIVEHTTP_MAX_HANDLES_NUM; index ++)
    {
        if(liveHttpSessions[index].IsInUse && (liveHttpSessions[index].job_handle==rcm_job_handle))
        {
            this = &liveHttpSessions[index];
            break;
        }
    }

    if(this!=XNULL)
    {
        PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STARTING, 0 );
        LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_RETRY_RESOURCE_ALLOCATION, XTRUE);
    }

    /* Lock the LIVEHTTP module data */
    if (lock_stat == X_OK)
    {
        lock_stat = LiveHttpUnlock();
        if (stat == X_OK)
        {
            stat = lock_stat;
        }
    }

    return stat;
}

PRVFUNC XSTATUS LiveHttpAllocateNew(_in_ PLUGIN_SESSION_START_PARAM *st_param,
                                        _out_ LIVEHTTP_SESSION **ppNew_liveHttp_session,
                                        _out_ XBOOL *pIs_new)
{

    XDEBUG_DEFINE_FUNC(" LiveHttpAllocateNew")

    XSTATUS    stat = X_OK;
    int i = 0;
    int new_index = -1;  /* pvr_index of the new object */
    int old_index = -1;  /* pvr_index of the old object (if found) */

    /* Search for an open slot in the Play session list and for an */
    /* existing play session (if any) which matches the new one.   */

    for (i=0; i < LIVEHTTP_MAX_HANDLES_NUM; i++)
    {
         if (liveHttpSessions[i].session_id == LIVEHTTP_SESSION_ID_ILLEGAL) {

             if (new_index == -1)
             {
                 new_index = i;  /* Save the open slot; continue search for a match. */
             }
         }


     } /* Search loop (for) */

    if (stat == X_OK)
    {

         if (old_index == -1)
         {  /* if there was no match */
              if (new_index == -1) {
                  /* If there is no free slot for a new session return error. */
                  stat = X_ERROR;
              }

              else
               {
                   /* Allocate a new session source id. */
                   liveHttp_next_session_id++;
                   liveHttpSessions[new_index].session_id = liveHttp_next_session_id;
                   liveHttp_num_sessions_in_use++;

                   *pIs_new = XTRUE;

                   if (stat == X_OK) {
                       stat = LiveHttpInitializeEntry ( &liveHttpSessions[new_index], st_param);
                   }

                   if (stat != X_OK) {
                       LiveHttpFree( &liveHttpSessions[new_index] );
                   }
               }
          }
          else
          { /* There was a match - return its pvr_index. */
              *pIs_new  = XFALSE;
              new_index = old_index;
          }

          /* Return the session object address. */
          if (stat == X_OK) {
             *ppNew_liveHttp_session = &(liveHttpSessions[new_index]);
          }
     }

    return stat;
}

PRVFUNC void LiveHttpStartPlay(_in_ LIVEHTTP_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("LiveHttpStartPlay")
    XSTATUS stat= X_OK;
    XULONG  tuner_id;

    stat = PSC_RCM_GetTunerId(this->job_handle, &tuner_id);
    /*configuration the XCON*/

     stat = PANEL_LiveHttpConfigure (this->con_id,
                                         &(this->src),
                                         &(this->dest),
                                         tuner_id,
                                         &(this->xcon));
       XDEBUG_EXTAFTER_1(0u, "PANEL_LiveHttpConfigure . status:%d, ", stat);

     if(stat == X_OK)
     {
         stat = PANEL_AllowRun (this ->xcon);
        XDEBUG_EXTAFTER_1(0u, "PANEL_AllowRun . status:%d, ", stat);

         if(stat == X_OK)
         {
         (void)XMW_HNSMS_NotifyTransportState(this->hnsmsSessionHdl,HNSMS_TRANSPORT_STATE_STARTED);
     }

     if (stat == X_OK) {
         /* Generate a synchronous FSM event to begin the play back. */
             stat = LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_RUN, XFALSE);
     }
    }
   XDEBUG_EXTAFTER_1(0u, " exit. status:%d, ", stat);
}



PRVFUNC XSTATUS LiveHttpInitializeEntry( _in_ LIVEHTTP_SESSION *this, _in_ PLUGIN_SESSION_START_PARAM *st_param)
/*!<
  \Description: Initializes data for a new playback object.
  \Parameters:
        this - the object to initialize data for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpInitializeEntry")

    XSTATUS    stat = X_OK;
    XCHAR name_str[20] = "";
    MW_EVENT_REF event_ref;
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    SERVICE_REF service_info;
    NDS_TIME current_time;
    XUCHAR max_events=1;
    GENRE_SCH_GRID_EVENT event_info={0};

    /* set default connection */
    this->xcon = XCONNECTION_INVALID;
    this->has_been_stopped = XFALSE;
    this->last_xcon_reason = E_REC_ERR_REASON_OKAY;
    this->stop_mode = PLAYER_STOP_MODE_DEFAULT;;
    this->initial_play_position = XDURATION_NULL;
    this->rb_handle = RB_HANDLE_ILLEGAL;
    XMW_LOCATOR_MakeNull(&this->src);
    XMW_LOCATOR_MakeNull(&this->dest);
    this->IsInUse = XTRUE;
    this->retry_count = 0;
    this->is_RBStop_requested = XFALSE;
    sprintf ((char *)name_str, "liveHttp:%lu", this->session_id);
    FSM_SetName (this -> fsm, name_str);

    /*interaction with content util to get service reference from content id*/
    stat = CU_GetContentReference(st_param->content_id,
            CU_GET_REF_TYPE_SERVICE_REF,&service_info,sizeof(service_info));

    if(stat==XSTATUS_OK)
    {
        stat = GetUtcNdsCurrentTime(&current_time);
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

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
            XDEBUG_LOW_REPORT_0 (0u, "schedule information is not ready yet. Proceeding with invalid event ID" );
            event_info.event_id = 0xFFFF;
        }
        else
        {
            XDEBUG_LOW_REPORT_0 (0u, "schedule information is available" );
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if (stat == X_OK)
    {
        event_ref.event_id = event_info.event_id;
        event_ref.service_id = service_info.service_id;
        event_ref.transport_stream_id = service_info.transport_stream_id;
        event_ref.original_network_id= service_info.original_network_id;

        XDEBUG_LOW_REPORT_4 (
            0u,
            "service_id:%d transport_stream_id:%d original_network_id:%d event_id:%d\n",
            event_ref.service_id,
            event_ref.transport_stream_id,
            event_ref.original_network_id,
            event_ref.event_id );

        /*convert the service reference to event reference*/
        /* RB IPC does not give valid eventid */
        stat = XMW_LOCATOR_EVENT_Make( XTRUE, event_ref, &(this->event_locator));

        XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

        if(stat==X_OK)
        {
            if ( XMW_LOCATOR_MakeFromLocatorEvent(
                                        &this->event_locator,
                                        &this->src)==XNULL )
            {
                stat = XSTATUS_ERROR;
            }
        }

        /* while catch up to live, IPC won't send RB start request so getting old rb handle */
        if((stat == X_OK) && (st_param->start_param.livehttp.speed == PLUGIN_CATCHUP_TO_LIVE_SPEED))
        {
            this->rb_handle = st_param->start_param.livehttp.rbHandle;
            stat = RbGetRecordingFileName(this->rb_handle, (XUCHAR*)this->file_name);
            stat = RbGetFullFileName(this->rb_handle, (XUCHAR*)this->file_name,
                                                (XUCHAR*)this->full_file_name);

            XDEBUG_LOW_REPORT_3 (0u,
                "Catch up to live with rbHandle=%lu file name:%s full file name: %s",
                this->rb_handle, this->file_name, this->full_file_name);
        }

        TYPE2STR_EAPI_XLOCATOR(&(this->src), src_str);
        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_Make. status:%d, src:%s", stat, src_str);
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    if (stat == X_OK)
    {
        stat = XMW_LOCATOR_MakeContext(st_param->context_id,&(this->dest));
    }

    TYPE2STR_EAPI_XLOCATOR(&(this->dest), dest_str);
    XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeContext. status:%d, dest:%s", stat, dest_str);

    FSM_SetState(this ->fsm, E_LIVEHTTP_INT_ST_NULL );

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpFree(_in_ LIVEHTTP_SESSION * this)
/*!<
  \Description: Releases an  entry of playback session.
  \Parameters:
        this - the entry to free.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpFree")

    /* Protect against duplicate counting. */
    if (this->session_id != LIVEHTTP_SESSION_ID_ILLEGAL)
    {
        this->xcon = XCONNECTION_INVALID;
        this->has_been_stopped = XFALSE;
        this->last_xcon_reason = E_REC_ERR_REASON_OKAY;
        this->stop_mode = PLAYER_STOP_MODE_DEFAULT;;
        this->initial_play_position = XDURATION_NULL;
        this->rb_handle = RB_HANDLE_ILLEGAL;
        XMW_LOCATOR_MakeNull(&this->src);
        XMW_LOCATOR_MakeNull(&this->dest);
        this->IsInUse=XFALSE;
        liveHttp_num_sessions_in_use--;
    }

    this->session_id = LIVEHTTP_SESSION_ID_ILLEGAL;

    return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpLock(void)
/*!<
  \Description: Locks the play module internal data, using the catalog lock.
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpLock")

    XSTATUS    stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;


    /* Lock the play module. */
    if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
    }

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"LiveHttpLock");
    }
    XDEBUG_ASSERT (stat == X_OK);
    return stat;
}



/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpUnlock(void)
/*!<
  \Description: Unlocks the play module internal data, using the catalog lock, to avoid dead-locks
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttplock")

    XSTATUS    stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;


    /* Unlock the module data. */
    if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
    }

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"LiveHttpUnlock");
    }
    XDEBUG_ASSERT (stat == X_OK);
    return stat;
}


/*===========================================================================*/
PRVFUNC XSTATUS LiveHttp_StopInternal(_in_  LIVEHTTP_HANDLE liveHttp_handle)
{
    XDEBUG_DEFINE_FUNC("LiveHttp_StopInternal")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    LIVEHTTP_SESSION        *this = XNULL;   /* playback session object */


    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }

    /* Fetch the associated Play session object. */
    if (stat == X_OK) {
        stat = LiveHttpGetFromPlayHandle (liveHttp_handle, &this);
    }

    /* Set the reason as "requested". */
    if ((stat==X_OK) && (PVR_IsReasonOK (this->last_xcon_reason) == XTRUE)) {
        this->last_xcon_reason = E_REC_ERR_REASON_REQUESTED;
    }

    /* Send an internal message to initiate the stop process. */
    if (stat == X_OK) {

        /* Issue the ABORT message synchronously. */
        stat = LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_ABORT, XTRUE);

    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    if (stat == X_OK) {
        XDEBUG_MILESTONE_3( 0u,
            "stopped playing  xcon:%d, play handle:0x%x, stat:%d \n",
             this->xcon, liveHttp_handle, stat);
    }
    else {
        XDEBUG_MILESTONE_2( 0u,
            "stopped Play  play handle:0x%x, stat:%d \n",
             liveHttp_handle, stat);
    }

    XDEBUG_HIGH_REPORT_2(0u,"stopped playing , play handle:0x%x, stat:%d \n",    liveHttp_handle, stat);

    return LiveHttpConvertXstatusToPstatus(stat);
}




/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpGetFromPlayHandle( _in_ LIVEHTTP_HANDLE liveHttp_handle,
                                       _out_ LIVEHTTP_SESSION **pliveHttp_session)
/*!<
  \Description: Retrieves a playback sessiop object from external handle.
  \Parameters:
        play_handle     - the external play handle
        ppPlay_session     - the playback session
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpGetFromPlayHandle")

      XSTATUS    stat = X_OK;

    /* Verify input. */
    if ((liveHttp_handle == LIVEHTTP_HANDLE_ILLEGAL) || (pliveHttp_session == XNULL)) {
        stat = X_ERROR;
            }

    if (stat == X_OK) {
        /* Obtain a pointer to the session. */
        *pliveHttp_session = (LIVEHTTP_SESSION *) liveHttp_handle;

        /* Verify and indicate whether the Play handle & session are valid. */

        /* Do this in two steps:
            1. Check that the input handle was legal.
            2. Check that the resulting session ID is legal.
        */

        if ((*pliveHttp_session) -> session_id == LIVEHTTP_SESSION_ID_ILLEGAL) {
            stat = X_ERROR;
        }
    }

    return stat;
}



/*----------------------------------------------------------------------------*\
  FSM Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpHandleFSMInput(_in_ LIVEHTTP_SESSION * this,
                                     _in_ E_LIVEHTTP_INPUT fsm_input, _in_ XBOOL is_async)
/*!<
  \Description: Handles input to the FSM of the playback session.
  \Parameters:
        this - the session to handle input for.
        fsm_input - the input for the program.
        is_async - whether to forward the message in a synchronous way or via a message call.
  \Returns:
\*----------------------------------------------------------------------------*/
/* WARNING: if is_asynch is set to XFALSE this function will change the state of the FSM,
             so no actions which are state-dependent may be done by the calling function
             after this function has been called. */
{
    XDEBUG_DEFINE_FUNC("LiveHttpHandleFSMInput")

    XSTATUS stat = X_OK;
    XMSG msg;     /* message to be sent in case of asynchronous handling */

    if (is_async == XTRUE) {
        /* send message to handle state transitions */
          setMsgType(&msg, E_LIVEHTTP_MSG_TYPE_FSM);
        setMsgSessionId(&msg, this -> session_id);
        setMsgFsmInput(&msg, fsm_input);
        stat = LiveHttpSendMessage (&msg);
    } else {
        /* Process the input by the FSM immediately. */
        stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpGetFSMState(_in_ LIVEHTTP_SESSION * this,
                                     _out_ E_LIVEHTTP_INT_STATES *pInternal_liveHttp_state)
/*!<
  \Description: Returns internal state of playback session.
  \Parameters:
        this - the session to query its state.
        pInternal_play_state - the current internal state of the session.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpGetFSMState")

    XSTATUS stat = X_OK;
    XUSHORT short_state = 0; /* the internal state of the session as stored by the FSM module */

    /* get state from the FSM */
    if (stat == X_OK) {
        stat = FSM_GetState (this -> fsm, &short_state);
    }
    /* convert to enum variable size */
    if (stat == X_OK) {
        *pInternal_liveHttp_state = (E_LIVEHTTP_INT_STATES) short_state;
    }

    return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC E_LIVEHTTP_MSG_TYPE getMsgType(XMSG *pMsg) {
/*!<
  \Description: Extracts the message type from a play message.
  \Parameters:
        pMsg - the message.
  \Returns:
        the Play message type from the message.
\*----------------------------------------------------------------------------*/
    return (E_LIVEHTTP_MSG_TYPE) pMsg->LIVEHTTP_MSG_TYPE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgType(XMSG *pMsg, E_LIVEHTTP_MSG_TYPE type) {
/*!<
  \Description: Sets the message type of a message.
  \Parameters:
        pMsg - the message to be sent.
        type - the message type
  \Returns:
        none.
\*----------------------------------------------------------------------------*/
    pMsg->LIVEHTTP_MSG_TYPE = type;
}

/*----------------------------------------------------------------------------*/
PRVFUNC LIVEHTTP_SESSION_ID getMsgSessionId(XMSG *pMsg) {
/*!<
  \Description: Extracts the session Id from a message.
  \Parameters:
        pMsg - the message.
  \Returns:
        the session id.
\*----------------------------------------------------------------------------*/
    return (LIVEHTTP_SESSION_ID) pMsg->LIVEHTTP_MSG_SESSION_ID;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgSessionId(XMSG *pMsg, LIVEHTTP_SESSION_ID session_id) {
/*!<
  \Description: Sets the session Id of a message.
  \Parameters:
        pMsg - the message to be sent.
        session_id - the session id.
  \Returns:
        none.
\*----------------------------------------------------------------------------*/
    pMsg->LIVEHTTP_MSG_SESSION_ID = session_id;
}

/*----------------------------------------------------------------------------*/
PRVFUNC E_LIVEHTTP_INPUT getMsgFsmInput(XMSG *pMsg) {
/*!<
  \Description: Extracts the fsm input from a play message.
  \Parameters:
        pMsg - the message.
  \Returns:
        the fsm input from the message.
\*----------------------------------------------------------------------------*/
    return (E_LIVEHTTP_INPUT) pMsg->LIVEHTTP_MSG_FSM_INPUT;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgFsmInput(XMSG *pMsg, E_LIVEHTTP_INPUT fsm_input) {
/*!<
  \Description: Sets the fsm input of a message.
  \Parameters:
        pMsg - the message to be sent
        fsm_input - the play fsm input
  \Returns:
\*----------------------------------------------------------------------------*/
    pMsg->LIVEHTTP_MSG_FSM_INPUT = fsm_input;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpSendMessage(_in_  XMSG *pMsg)
/*!<
  \Description: Sends an internal message to the play module.
  \Parameters:
        pMsg - the message to be sent.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpSendMessage")

    XSTATUS    stat = X_OK;

    /* Add general fields used for all the messages of the play module. */
    pMsg -> XCLASS = PSC_MSG_CLASS;

    /* send the message */
    if (stat == X_OK) {
        stat = XTV_SendMessage (pMsg);
        if (stat == X_OK) {
            liveHttp_sent_int_msg++;  /* Count the internal message as sent. */
        }
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpFindThisBySessionId(_in_  LIVEHTTP_SESSION_ID session_id,
                                        _out_ LIVEHTTP_SESSION **ppliveHttp_session)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpFindThisBySessionId")

        XSTATUS            stat = X_OK;
    XBOOL is_found = XFALSE;  /* whether object was found */
    int                i = 0;

    /* Search for the playback object. */
    if (stat == X_OK) {
          for (i = 0; i < LIVEHTTP_MAX_HANDLES_NUM; i++) {
            if (liveHttpSessions[i].session_id == session_id) {
                *ppliveHttp_session = &(liveHttpSessions[i]);
                is_found = XTRUE;
                break;
            }
        }
    }

    /* If not found - set return object to null and return error. */
    if ((stat == X_OK) && (is_found == XFALSE)) {
        *ppliveHttp_session = XNULL;
        stat = LIVEHTTP_ERR_NOT_FOUND;
    }

        return stat;
}

/*----------------------------------------------------------------------------*\
  Notification handling functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpHandleXconnChanged(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData)
/*!<
  \Description: Handles changes to xconnection status:
  \Parameters:
        event - the type of the change.
        pEventData - data of the change
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpHandleXconnChanged")

      XSTATUS    stat = X_OK;
    E_LIVEHTTP_INT_STATES internal_liveHttp_state = E_LIVEHTTP_INT_ST_NULL;
    int                    i = 0;
    LIVEHTTP_SESSION        *xcon_liveHttp_session    = XNULL;
    PLAYER_SESSION_HANDLE pliveHttp_handle;

    XDEBUG_HIGH_REPORT_2(0u, "Received Event:%d Xconn:%d",event,pEventData -> xcon_data.xcon);

    /* Find all the Play sessions on the Xconnection. */
    for (i=0; i < LIVEHTTP_MAX_HANDLES_NUM; i++)
    {

        /* If the Xconnection matches ... */
        if ((liveHttpSessions[i].session_id != LIVEHTTP_SESSION_ID_ILLEGAL) &&
        (liveHttpSessions[i].xcon == pEventData -> xcon_data.xcon))
        {

            xcon_liveHttp_session = &(liveHttpSessions[i]);
            stat = LiveHttpGetPlayHandle(&(liveHttpSessions[i]),
                                          (LIVEHTTP_HANDLE*)&pliveHttp_handle);

            XDEBUG_ASSERT (stat == X_OK);
            switch (event)
            {

                case E_PSC_EVENT_XCON_LIVEHTTP_START:
                    /* Asynchronous start */
                    stat =  LiveHttpHandleFSMInput (xcon_liveHttp_session,
                                                     E_LIVEHTTP_INP_RUNNING,
                                                     XTRUE);
                    break;

                case  E_PSC_EVENT_XCON_LIVEHTTP_STOPPED:
                        {
                        /* If stop was not requested set reason to "error" */
                        if ((PVR_IsReasonOK (liveHttpSessions[i].last_xcon_reason) == XTRUE) &&
                            (liveHttpSessions[i].last_xcon_reason != E_REC_ERR_REASON_REQUESTED))
                        {

                            liveHttpSessions[i].last_xcon_reason = E_XREC_ERR_REASON_UNKNOWN;

                        }
                        /* Assert a precondition: the current state is WAIT_STOP. */
                        stat = LiveHttpGetFSMState (&(liveHttpSessions[i]), &internal_liveHttp_state);
                        XDEBUG_ASSERT ((stat == X_OK) && (internal_liveHttp_state == E_LIVEHTTP_INT_ST_WAIT_STOP));
                        /* Asynchronous final stop */
                        stat = PLAYER_Notify(pliveHttp_handle,
                                        liveHttpSessions[i].player_unique_id,
                                        PLAYER_EVENT_STATE_CHANGED,
                                        PLAYER_SESSION_STATE_STOPPING,
                                        LiveHttpToPlayerReason(liveHttpSessions[i].last_xcon_reason));

                        /* Asynchronous final stop */
                        stat = LiveHttpHandleFSMInput (xcon_liveHttp_session,
                                                        E_LIVEHTTP_INP_STOPPED, XTRUE);
                        }
                     break;

               case  E_PSC_EVENT_XCON_LIVEHTTP_CREATED:
                       stat = PLAYER_Notify(pliveHttp_handle,
                               liveHttpSessions[i].player_unique_id,
                               PLAYER_EVENT_STATE_CHANGED,
                               PLAYER_SESSION_STATE_STARTING,0);

                    break;

                case  E_PSC_EVENT_XCON_LIVEHTTP_DESTROYED:
                    /* Asynchronous release */
                    stat = LiveHttpHandleFSMInput (xcon_liveHttp_session,
                                                E_LIVEHTTP_INP_RELEASED, XTRUE);

                    break;

                case  E_PSC_EVENT_XCON_LIVEHTTP_WARNING:
                        /* Set warning reason. */
                    stat = PLAYER_Notify(pliveHttp_handle,
                            liveHttpSessions[i].player_unique_id,
                            PLAYER_EVENT_NOTIFY_WARNING,
                            (PLAYER_ERROR_REASON)pEventData -> xcon_data.extra,
                            0);
                    break;
               case  E_PSC_EVENT_XCON_LIVEHTTP_ERROR:
                    /* Asynchronous error handling */
                    /*communication error separately handled as Gateway disconnect, if required in future we can handle
                      PLAYER_ERROR_REASON_MGW_COMMUNICATION_ERROR case also*/
                    if(liveHttpSessions[i].has_been_stopped != XTRUE)
                    {
                        /*|----------- SHIM error    ------|  |----------- core error    -----------|  |----------- Uplayer error    -----|
                        * HDISHIM_CLIENT_CONNECTION_LOST -->  XCONN_CONNECT_RESULT_ERROR_NETWORK --->  PLAYER_ERROR_REASON_MGW_NETWORK_ERROR  error,
                        * can not be handled here if handled it will impact below cases
                        * 1. Rb stop will happen for live to RB playback transition in HNSM.Relying on keepalive timeout for cleanup.
                        * 2. New streaming request will get delayed.
                        */
                        if(PLAYER_ERROR_REASON_MGW_NETWORK_ERROR != (PLAYER_ERROR_REASON)pEventData->xcon_data.extra)
                        {
                            /* Allowing rb to be stopped and cleaned up in error case also */
                            liveHttpSessions[i].is_RBStop_requested = XTRUE;
                            liveHttpSessions[i].last_xcon_reason = (XRECORD_REASON) pEventData -> xcon_data.extra;
                            liveHttpSessions[i].player_reason = pEventData -> xcon_data.extra;
                            stat = LiveHttpHandleFSMInput (xcon_liveHttp_session, E_LIVEHTTP_INP_FATAL, XTRUE);
                        }
                    }
                    else
                    {
                        XDEBUG_LOW_REPORT_1 (0u, "already one stop in progress, so no action for player error : %d", pEventData -> xcon_data.extra);
                    }
                    break;
               default:
                    break;


            }
        }
    }

    return stat;
}

PRVFUNC XSTATUS LiveHttpHandleRBEvent(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("LiveHttpHandleRBEvent")

    XSTATUS stat = X_OK;
    XULONG  index;
    XCDATA xcdata_src;
    LIVEHTTP_SESSION *plivehttp_session;

    XDEBUG_LOW_REPORT_1(0u, "RB event [%d]", event);

    for(index = 0; index < LIVEHTTP_MAX_HANDLES_NUM; index++)
    {
        if((liveHttpSessions[index].IsInUse == XTRUE) && (liveHttpSessions[index].rb_handle == pEventData ->rb_data.rb_handle))
        {

            plivehttp_session = &(liveHttpSessions[index]);
            switch(event)
            {
                case E_PSC_EVENT_RB_STARTED:
                    XDEBUG_LOW_REPORT_2 (0u, "Received E_PSC_EVENT_RB_STARTED for RB %d Xconn:%d ", liveHttpSessions[index].rb_handle, plivehttp_session->xcon);

                    stat = RbGetPlayFileName(
                                plivehttp_session->rb_handle,
                                (XUCHAR*)plivehttp_session->file_name);

                    stat = RbGetFullFileName(
                                plivehttp_session->rb_handle,
                                (XUCHAR*)plivehttp_session->file_name,
                                (XUCHAR*)plivehttp_session->full_file_name);

                    XDEBUG_LOW_REPORT_2(0u, "File name:%s, full file name:[%s]",
                        plivehttp_session->file_name,
                        plivehttp_session->full_file_name);

                    xcdata_src.data   = (XUCHAR*)plivehttp_session->full_file_name;
                    xcdata_src.length = strlen((char *)(plivehttp_session->full_file_name));

                    /* Create the source locator based on the file name. */
                    if (stat==X_OK)
                    {
                            stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_src),
                                XFILE_OPEN_MODE_LINEAR_APPEND, &plivehttp_session->ContentStreamingSrc);
                    }
                    stat = LiveHttpHandleFSMInput (plivehttp_session,E_LIVEHTTP_INP_RB_STARTED, XTRUE);
                    break;

                case E_PSC_EVENT_RB_STOPPED:
                    if(plivehttp_session->rb_handle != pEventData ->rb_data.rb_handle)
                    {
                        break;
                    }
                    XDEBUG_LOW_REPORT_2 (0u, "Received E_PSC_EVENT_RB_STOPPED for RB %d xconn=%d", plivehttp_session->rb_handle,  plivehttp_session->xcon);
                    stat = LiveHttpHandleFSMInput (plivehttp_session,E_LIVEHTTP_INP_RB_STOPPED, XTRUE);
                    break;

                default:
                    break;
            }
        }
    }
    return stat;
}
#if 0
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpNotifyWarning(_in_out_ LIVEHTTP_SESSION *this,
                                        PLAYER_ERROR_REASON reason)
/*!<
  \Description: Handles warning on xconnection.
  \Parameters:
              this - the transcode session.
              reason - warning reason
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpHandleWarning")

    XSTATUS stat = X_OK;

    if(stat == X_OK)
        stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this,
                                    this->player_unique_id,PLAYER_EVENT_NOTIFY_WARNING,
                                    reason, 0);

    XDEBUG_HIGH_REPORT_2(0u,"session: %lu, stat:%d \n",this->session_id, stat);

    return stat;
}
#endif

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpGetPlayHandle( _in_ LIVEHTTP_SESSION * this,
                                        _out_ LIVEHTTP_HANDLE *pliveHttp_handle)
/*!<
  \Description: Returns the external handle of a playback session.
  \Parameters:
        this - the session to get handle for.
        pPlay_handle - the external playback handle.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpGetPlayHandle")

    XSTATUS    stat = X_OK;

    if (this != XNULL) {
        *pliveHttp_handle = (LIVEHTTP_HANDLE) this;
    } else {
        *pliveHttp_handle = LIVEHTTP_HANDLE_ILLEGAL;
        stat = X_ERROR;
    }

    return stat;
}

#if 0
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpSendNotify(    _in_ LIVEHTTP_SESSION *this,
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
    XDEBUG_DEFINE_FUNC("LiveHttpSendNotify")

    XSTATUS stat = X_OK;
    PSC_EVENT_DATA event_data; /* data related to the notification */


    event_data.play_record_data.xcon = this -> xcon;
    event_data.play_record_data.prog_id = this -> prog_id;
    event_data.play_record_data.is_another_on_xcon = is_another_on_xcon;
    stat = XTV_Notify (psc_event, &event_data);

    return stat;
}
#endif
PRVFUNC XSTATUS LiveHttpGetPlayState(LIVEHTTP_SESSION *this, _out_ LIVEHTTP_STATE *pPlay_state)
{
    XDEBUG_DEFINE_FUNC("LiveHttpGetPlayState")

    XSTATUS    stat = X_OK;
    E_LIVEHTTP_INT_STATES internal_play_state;

    *pPlay_state = E_LIVEHTTP_STATE_UNDEF;

    /* Get external state according to internal state. */
    LiveHttpGetFSMState (this, &internal_play_state);

    /*TODO*/

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_GetHandles(_in_  XULONG max_num,
                                     _out_ LIVEHTTP_HANDLE * pliveHttp_handles,
                                     _out_ XULONG *pNum_handles)
{
    XDEBUG_DEFINE_FUNC("LiveHttp_GetHandles")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    int i = 0;
    *pNum_handles = 0;

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }

    /* Iterate through sessions data structure to find all valid entries. */
    for (i = 0; (stat == X_OK) && (i < LIVEHTTP_MAX_HANDLES_NUM); i++) {
        if (liveHttpSessions[i].session_id != LIVEHTTP_SESSION_ID_ILLEGAL) {
            /* If past the size limit - stop and return error. */
            if (*pNum_handles >=  max_num) {
                stat = XSTATUS_ERROR;
                break;
            }

            /* Place the valid playback handle in the return array */
            stat = LiveHttpGetPlayHandle (&(liveHttpSessions[i]), &(pliveHttp_handles[*pNum_handles]));
            if (stat == X_OK) {
                (*pNum_handles)++;
            }
        }
    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
    }

    return stat;
}

#if 0

/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_GetXcon(_in_  LIVEHTTP_HANDLE liveHttp_handle,
                               _out_ XCONNECTION *pXcon)
{
    XDEBUG_DEFINE_FUNC("LiveHttpGetXcon")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    LIVEHTTP_SESSION *this = XNULL;   /* playback session object */

    *pXcon = XCONNECTION_INVALID;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }

    /* Fetch the associated play session object. */
    if (stat == X_OK) {
        stat = LiveHttpGetFromPlayHandle (liveHttp_handle, &this);
    }

    /* Retrieve the XConnection. */
    if (stat == X_OK) {
        *pXcon = this -> xcon;
    }

    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    return stat;
}
#endif
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpGetStateStr(_in_ LIVEHTTP_STATE  liveHttp_state, _out_ char *state_str)
/*!<
  \Description: Converts a playback state to a string (for debug purposes).
  \Parameters:
         play_state - playback state.
        state_str - string describing that state
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpGetStateStr")

    XSTATUS stat = X_OK;

    switch (liveHttp_state) {

        case E_LIVEHTTP_STATE_UNDEF:
            strncpy (state_str, "E_LIVEHTTP_STATE_UNDEF", MAX_STATE_STRING_LEN);
            break;

        case E_LIVEHTTP_STATE_STARTING:
            strncpy (state_str, "E_LIVEHTTP_STATE_STARTING", MAX_STATE_STRING_LEN);
            break;

        case E_LIVEHTTP_STATE_RUNNING:
            strncpy (state_str, "E_LIVEHTTP_STATE_RUNNING", MAX_STATE_STRING_LEN);
            break;

        case E_LIVEHTTP_STATE_STOPPING:
            strncpy (state_str, "E_LIVEHTTP_STATE_STOPPING", MAX_STATE_STRING_LEN);
            break;

        case E_LIVEHTTP_STATE_STOPPED:
            strncpy (state_str, "E_LIVEHTTP_STATE_STOPPED", MAX_STATE_STRING_LEN);
            break;

        case E_LIVEHTTP_STATE_LAST:
            strncpy (state_str, "E_LIVEHTTP_STATE_LAST", MAX_STATE_STRING_LEN);
            break;

        default:
            strncpy (state_str, "", MAX_STATE_STRING_LEN);
            break;
    }

    REMOVE_UNUSED_FUNCTION_WARNING(LiveHttpGetStateStr);

    return stat;
}

#if 0
PUBFUNC XSTATUS LiveHttp_GetFileName(_in_  LIVEHTTP_HANDLE liveHttp_handle,
                                     _out_ XUCHAR  *pFile_name)
{

    XDEBUG_DEFINE_FUNC("LiveHttp_GetFileName")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    LIVEHTTP_SESSION *this = XNULL;   /* playback session object */

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }

    /* Fetch the play session object according to the play handle. */
    if (stat == X_OK) {
        stat = LiveHttpGetFromPlayHandle (liveHttp_handle, &this);
    }

    /* Return the file name. */
    if (stat == X_OK) {
        memcpy (pFile_name, this -> file_name, PSC_MAX_FILE_NAME);
    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
    }

    return stat;
}
#endif

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  State transition functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpWaitRunState(_in_out_ LIVEHTTP_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the Wait Run state:
                - check whether need to move immediately to the running state.
    WaitRun State represents waiting for the PANEL (and underlying
    middleware) to configure and run the requested XConnection. In some
    cases (user ABORT or PANEL STOPPED), this will never happen. In such a case
    this function issues a corresponding event to the state machine which will
    cause a transition to a new state (ABORT leads to WaitStop, STOPPED leads to
    WaitRelease).
  \Parameters:
        this - the Play session which was waiting for its associated Xconnection to run.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpWaitRunState")

    XSTATUS stat = X_OK;
    PANEL_XCON_STATUS con_status = PANEL_XCON_STATUS_UNDEFINED; /* status of the current playing connection */

    /* if the connection is already running - go to the next state synchronously*/
    if (stat == X_OK) {
        stat = PANEL_GetXConStatus(this -> xcon, &con_status);
    }

    XDEBUG_HIGH_REPORT_3(0u,"current conn status prog_id:%d, con_status:%d, stat:%d \n",
        this -> prog_id, con_status, stat);
    EXIT_ON_ERROR;

    switch (con_status) {
        case PANEL_XCON_STATUS_CONFIGURING:
        case PANEL_XCON_STATUS_CONFIGURED:
        case PANEL_XCON_STATUS_ACTIVATING:
            /* Do nothing but wait for connection to start. */
            break;
        case PANEL_XCON_STATUS_ACTIVE:
            /* If connection is already running then move to running state synchronously. */
            stat = LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_RUNNING, XFALSE);
            break;
        case PANEL_XCON_STATUS_STOPPING:
            /* If connection is already stopping then move to wait stopping state synchronously. */
            stat = LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_ABORT, XFALSE);
            break;
        case PANEL_XCON_STATUS_STOPPED:
        case PANEL_XCON_STATUS_RELEASING:
            /* If connection is already stopped then move to stopped state synchronously. */
            stat = LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_STOPPED, XFALSE);
            break;
        default:
            XDEBUG_ASSERT_ZERO ("Unknown conn state");
            break;
    }

    return;
}
/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpRunningState(_in_out_ LIVEHTTP_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the running state:
                - update catalog relevant properties.
                - Store last viewed program.
                - set led.
                - notify clients about the playback
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpRunningState")

    XSTATUS stat = X_OK;

    LIVEHTTP_HANDLE liveHttp_handle;



    if (stat==X_OK) {
        stat = LiveHttpGetPlayHandle(this,(LIVEHTTP_HANDLE*)&liveHttp_handle);
        if(stat == X_OK)
        stat = PLAYER_Notify(liveHttp_handle,this->player_unique_id,
                             PLAYER_EVENT_STATE_CHANGED,
                             PLAYER_SESSION_STATE_RUNNING,0);

        /*here need to call XMW_HNSMS_NotifyTransportState with the state*/

        (void)XMW_HNSMS_NotifyTransportState(this->hnsmsSessionHdl,HNSMS_TRANSPORT_STATE_PLAYING);

        XDEBUG_MILESTONE_3( 0u,
             "E_XPVR_NOTIFY_START_PLAY prog_id:%d, xcon:%d, reason:%d\n",
             this ->prog_id, this -> xcon, this -> last_xcon_reason);

        /* Mark all other transfer sessions using the same Xconnection as "start msg sent". */
    }

    return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpHandleRBStarted (_in_out_ LIVEHTTP_SESSION *this)
/*!<
  \Description: Handles sending notification to IP-Client that rb has started.
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("LiveHttpHandleRBStarted")

    XDEBUG_LOW_REPORT_2(0u,"Notifying rb started to IP-Client with xcon:%d, rb_handle:%d", this->xcon, this->rb_handle);

    (void)XMW_HNSMS_NotifyRBStatus(this->hnsmsSessionHdl,HNSMS_RB_STATUS_RB_STARTED);

    return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpWaitStopState(_in_out_ LIVEHTTP_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the wait stop state:
                - stop the xconnection or move to the stop state immediately.
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpWaitStopState")

    XSTATUS stat = X_OK;
    PANEL_XCON_STATUS con_status = PANEL_XCON_STATUS_UNDEFINED; /* status of the current playing connection */
    EXIT_ON_ERROR;

    /* Mark that we are stopping, not starting. */

    /* Last playback on the xconnection - call the PANEL for stop. */
    if (this ->xcon != XCONNECTION_INVALID)
    {
        stat = PANEL_GetXConStatus(this->xcon, &con_status);

        XDEBUG_HIGH_REPORT_3(0u,"current conn status prog_id:%d, con_status:%d, stat:%d \n",
                    this ->prog_id, con_status, stat);

        if(con_status==PANEL_XCON_STATUS_STOPPED)
        {
            stat = LiveHttpHandleFSMInput(this, E_LIVEHTTP_INP_ERROR, XFALSE);//Its already stopped so enter in ERROR FSM
        }
        else
        {
            stat = PANEL_Stop (this ->xcon, this ->stop_mode);
        }
    }
    else
    {
        stat = LiveHttpHandleFSMInput(this, E_LIVEHTTP_INP_RELEASED, XTRUE);
    }
    XDEBUG_HIGH_REPORT_2(0u,"after calling panel stop xcon:%d, stat:%d", this -> xcon, stat);

    EXIT_ON_ERROR;

    return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpWaitReleaseState(_in_out_ LIVEHTTP_SESSION *this)
/*!<
  \Description: Handles entering the wait released state:
                - if this is the last playback on the xconnection - request release.
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpWaitReleaseState")

    XSTATUS stat = X_OK;

    /* If this is the last event on the xconnection then permit the xconnection's release. */
    if (stat==X_OK) {
        stat = PANEL_AllowRelease (this->xcon);
    }

    XDEBUG_HIGH_REPORT_2(0u,"after calling PANEL_AllowRelease xcon:%d, stat:%d", this -> xcon, stat);


}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpHandleStoppingRB(_in_out_ LIVEHTTP_SESSION *this)
/*!<
  \Description: Calls RB_Stop()
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpHandleStoppingRB")

    XSTATUS stat = X_OK;
    XDEBUG_LOW_REPORT_2 ( 0u, "this:%d xconn %d", this , this->xcon);

    if ( (this->rb_handle != RB_HANDLE_ILLEGAL) && (this->is_RBStop_requested == XTRUE) )
    {
        XDEBUG_LOW_REPORT_0(0u, "calling RB_Stop" );
        stat = RB_Stop(this->rb_handle);
        XDEBUG_LOW_REPORT_1(0u,"RB_Stop returned stat:%d", stat);
    }
    else
    {
        stat = LiveHttpHandleFSMInput ( this, E_LIVEHTTP_INP_RB_STOPPED, XFALSE );
    }
    XDEBUG_LOW_REPORT_1(0u,"stat:%d", stat);

    return;
}
/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpHandleCleaningUpRB(_in_out_ LIVEHTTP_SESSION *this)
/*!<
  \Description: Calls RB_Stop()
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpHandleCleaningUpRB")

    XSTATUS stat = X_OK;
    XDEBUG_LOW_REPORT_2 ( 0u, "this:%d xconn %d", this , this->xcon);

    if ( (this->rb_handle != RB_HANDLE_ILLEGAL) && (this->is_RBStop_requested == XTRUE) )
    {
        XDEBUG_LOW_REPORT_0(0u, "calling RbcleanupRBfile" );
        stat = RbcleanupRBfile( this->rb_handle, XTRUE);
        XDEBUG_LOW_REPORT_1(0u,"RbcleanupRBfile returned stat:%d", stat);
    }

    stat = LiveHttpHandleFSMInput (this, E_LIVEHTTP_INP_RB_CLEANED_UP, XFALSE);
    XDEBUG_LOW_REPORT_1(0u,"stat:%d", stat);

    return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpHandleEnded(_in_out_ LIVEHTTP_SESSION *this)
/*!<
  \Description: Handles a playback which has ended:
                - send message to client.
                 - update catalog

  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpHandleEnded")

    XSTATUS stat =X_OK;
    LIVEHTTP_HANDLE liveHttp_handle;

    /* TODO: NEED TO FREE THE RESOURCES APPROPRIATELY
     *
     * Since we are currently using CD LIVE STREAMING JOB (with streaming type as E_RCM_STREAMING_TYPE_ENCODED_LIVE),
     * we are freeing the transcode resources.
     */

    if(PSC_RCM_JOB_HANDLE_ILLEGAL!=this->job_handle)
    {
        stat = PSC_RCM_ReleaseTranscodeResources(this->job_handle,XTRUE);
        XDEBUG_LOW_REPORT_2(0u,"PSC_RCM_ReleaseTranscodeResources, job_handle:0x%x, stat:%d \n",this->job_handle, stat);

        if(stat == X_OK)
        {
            stat = PSC_RCM_ReleaseTranscodeResources(this->job_handle,XFALSE);
            XDEBUG_LOW_REPORT_2(0u,"PSC_RCM_ReleaseTranscodeResources, job_handle:0X%x, stat:%d \n",this->job_handle, stat);
        }

        PSC_RCM_DestroyJob(this->job_handle);
        this->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    }

    stat = LiveHttpGetPlayHandle(this,(LIVEHTTP_HANDLE*)&liveHttp_handle);

    if(stat == X_OK)
        stat = PLAYER_Notify(liveHttp_handle,this->player_unique_id,
                                PLAYER_EVENT_STATE_CHANGED,
                                PLAYER_SESSION_STATE_NONE,0);

    XDEBUG_LOW_REPORT_2(0u,"after calling PLAYER_Notify xcon:%d, stat:%d", this->xcon, stat);

    /*here need to call XMW_HNSMS_NotifyTransportState with the state*/

    (void)XMW_HNSMS_NotifyTransportState(this->hnsmsSessionHdl,HNSMS_TRANSPORT_STATE_STOPPED);

    /* release the entry - to be reused */
    LiveHttpFree (this);

}

/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
PRVFUNC void LiveHttpHandleFatalError(_in_out_ LIVEHTTP_SESSION *this)
/*!<
  \Description: Handles fatal error reported by MW:
                - send message to client.

  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpHandleFatalError")

    XSTATUS stat =X_OK;
    LIVEHTTP_HANDLE liveHttp_handle;

    stat = LiveHttpGetPlayHandle(this,(LIVEHTTP_HANDLE*)&liveHttp_handle);

    if(stat == X_OK)
    {
        stat = PLAYER_Notify(liveHttp_handle,this->player_unique_id,
                                                        PLAYER_EVENT_STATE_CHANGED,
                                                        PLAYER_SESSION_STATE_FATAL,
                                                        this->player_reason);
     }

     XDEBUG_HIGH_REPORT_2(0u,"xcon:%d, stat:%d", this -> xcon, stat);
 }
/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
PRVFUNC STATUS LiveHttpConvertXstatusToPstatus(XSTATUS stat)
/*!<
  \Description: Converts XSTATUS to STATUS
  \Parameters:
         Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpConvertXstatusToPstatus")
    STATUS Playerstat = PLAYER_STATUS_ERROR;

    switch(stat)
    {
        case XSTATUS_OK:
                         Playerstat = PLAYER_STATUS_OK;
                         break;
        case XSTATUS_ASYNCHRONOUS:
                         Playerstat = PLAYER_STATUS_ASYNCHRONOUS;
                         break;
    }
    return Playerstat;
}


/*===========================================================================*/
PUBFUNC XSTATUS LiveHttp_FindByXcon(_in_  XCONNECTION xcon,
                         _in_  LIVEHTTP_HANDLE prev_liveHttp_handle,
                        _out_ LIVEHTTP_HANDLE * pliveHttp_handle)
{
    XDEBUG_DEFINE_FUNC("LiveHttp_FindByXcon")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    E_LIVEHTTP_INT_STATES    internal_liveHttp_state = E_LIVEHTTP_INT_ST_NULL; /* internal state of current program */
    int                    prev_index = -1;   /* pvr_index of the previous play handle in the array */

    int                    temp_found_index    = -1;  /* pvr_index of the last object found - used when
                                                      searching for the first program, since this
                                                      should be the program which is in body state
                                                      (if there is such a program) */

    int current_index = -1;  /* current pvr_index inspected while searching the array */
    int                    i = 0;

    if (pliveHttp_handle == XNULL) {
        return X_ERROR;
    }

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = LiveHttpLock ();
        stat = lock_stat;
    }



   /* There are two types of searches: a "first search", with no previous play handle,
    * and a "second search", where the previous search result is passed in as
    * prev_play_handle. A second search will match on a play session even if not
    * in running state.  A first search prefers a running play session, but if there
    * is no matching running play session, it will match on a non-running play session.
    */

   /* For a second search, retrieve the pvr_index of the previous handle */
   if ((stat == X_OK) && (prev_liveHttp_handle != LIVEHTTP_HANDLE_ILLEGAL)) {
       stat = LiveHttpGetIndexFromHandle (prev_liveHttp_handle, &prev_index);
   }

   if (stat == X_OK) {

       *pliveHttp_handle = LIVEHTTP_HANDLE_ILLEGAL;

       for (i=0; i < LIVEHTTP_MAX_HANDLES_NUM; i++) {

            /* start searching at the pvr_index past the previous program (zero if this is a "first search") */
            current_index = (i + prev_index + 1) % LIVEHTTP_MAX_HANDLES_NUM;

            /* If the xcon matches a valid entry (in a second search, it matches
               only if it's a different session than the previous one)... */

            if ((liveHttpSessions[current_index].xcon == xcon) &&
                (liveHttpSessions[current_index].session_id != LIVEHTTP_SESSION_ID_ILLEGAL) &&
                (current_index != prev_index)){

                stat = LiveHttpGetFSMState (&(liveHttpSessions[current_index]), &internal_liveHttp_state);

                /* if the match is a running play session... */
                if ((stat == X_OK) && (internal_liveHttp_state == E_LIVEHTTP_INT_ST_RUNNING)) {
                    /* NOTE: !!! if more than two programs run on the same connection and
                      code is called in a loop then it will run forever. */

                    /* if a first search or a first match: item found, stop search... */
                    /* NOTE: This condition could be removed, since it's always TRUE. */
                    if ((prev_liveHttp_handle == LIVEHTTP_HANDLE_ILLEGAL) || (temp_found_index == -1)) {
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
                    if (prev_liveHttp_handle != LIVEHTTP_HANDLE_ILLEGAL) {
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
    stat = LiveHttpGetPlayHandle (&(liveHttpSessions[temp_found_index]), pliveHttp_handle);
    } else { /* No match: indicate error */
        stat = LIVEHTTP_ERR_NOT_FOUND;
    }
   }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = LiveHttpUnlock ();
    }

    XDEBUG_HIGH_REPORT_4(0u,"result: xcon: %d, play handle:0x%x, previous play handle:0x%x, stat:%d \n",
                    xcon, *pliveHttp_handle, prev_liveHttp_handle, stat);
    return stat;




}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHttpGetIndexFromHandle(_in_ LIVEHTTP_HANDLE liveHttp_handle,
                                       _out_ int *pIndex)
/*!<
  \Description: Returns the pvr_index in the play sessions array matching the given handle.
  \Parameters:
         play_handle - the handle querying for.
        pIndex - the pvr_index which was found.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHttpGetIndexFromHandle")

    XSTATUS            stat = X_OK;

    LIVEHTTP_SESSION *liveHttp_session;

    stat = LiveHttpGetFromPlayHandle(liveHttp_handle, &liveHttp_session);
    if (stat == X_OK) {
        *pIndex = liveHttp_session - &(liveHttpSessions[0]);
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC PLAYER_ERROR_REASON LiveHttpToPlayerReason(XRECORD_REASON rReason)

/*!<
  \Description: Converts record reason to player reason
  \Parameters:
          rReason - Record reason.
  \Returns: PLAYER_ERROR_REASON.
\*----------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("LiveHttpToPlayerReason")
    PLAYER_ERROR_REASON pReason = PLAYER_ERROR_REASON_UNKNOWN;

    switch(rReason)
    {
        case E_XREC_ERR_REASON_REQUESTED:
                                    pReason = PLAYER_ERROR_REASON_USER_REQUESTED;
                                    break;
        /*case E_XREC_ERR_REASON_NO_DISK:
                                   pReason = PLAYER_ERROR_REASON_NO_DISK_SPACE;
                                   break;
              case E_XREC_ERR_REASON_FILE_ERROR:
                                   pReason = PLAYER_ERROR_REASON_FILE_FAILED;
                                   break;
        case E_XREC_ERR_REALIZE_FAIL:
                                pReason = PLAYER_ERROR_REASON_DEVICES_UNAVAILABLE;
                                   break;*/
        case E_XREC_ERR_REASON_UNKNOWN:
                                    pReason = PLAYER_ERROR_REASON_UNKNOWN;
                                    break;
        case E_XREC_ERR_REASON_OK:
                                    pReason = PLAYER_ERROR_REASON_OK;
                                    break;
        default:
                                    pReason = PLAYER_ERROR_REASON_UNKNOWN;
    }
    return pReason;

}

