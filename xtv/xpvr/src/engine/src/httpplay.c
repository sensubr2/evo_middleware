/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name       :             httpPlay.c
  Originated by      : Sabitha           On  : 2013-10-24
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
#include "httpplay.h"
#include "pvp_httpplay.h"
#include "hnsm_api.h"
#include "apitype.h"

/*PLAY will be replace by  new module name*/

/******************************************************************************\
  \Definitions
\******************************************************************************/
/* Possible state machine inputs */
typedef enum E_HTTPPLAY_INP_ {
    E_HTTPPLAY_INP_NULL,                  /*Unused */
    E_HTTPPLAY_INP_SESSION_CREATING,       /*occurs once HNSP session creation is triggered*/
    E_HTTPPLAY_INP_SESSION_CREATED,       /*occurs after HNSP session is created*/
    E_HTTPPLAY_INP_SESSION_STARTED,       /*occurs when HNSP session is started*/
    E_HTTPPLAY_INP_RUN,                   /*Occurs when a request is issued to PANEL to start program HTTPPLAY */
    E_HTTPPLAY_INP_ABORT,                 /*Occurs when a request is issued to PANEL to stop HTTPPLAY */
    E_HTTPPLAY_INP_ERROR,                 /*Occurs when an error is received from PANEL or MW */
    E_HTTPPLAY_INP_RUNNING,               /*Occurs when PANEL or MW reports HTTPPLAY is running */
    E_HTTPPLAY_INP_START_RB,                /*Occurs when user perform trick operation before start of RB*/
    E_HTTPPLAY_INP_STOPPED,               /*Occurs when PANEL or MW reports that HTTPPLAY stopped normally */
    E_HTTPPLAY_INP_WAIT_HNSP_SESSION_STOP,
    E_HTTPPLAY_INP_RELEASED,              /*Occurs when HTTPPLAY PANEL & MW resources have been released */
    E_HTTPPLAY_INP_SESSION_STOPPED,       /*occurs when HNSP session is stopped*/
    E_HTTPPLAY_INP_SESSION_DESTROYED,     /*occurs when HNSP session is destroyed*/
    E_HTTPPLAY_INP_SESSION_RB_SARTED,     /*occurs when HNSP session is destroyed*/
    E_HTTPPLAY_INP_SESSION_ERROR
} E_HTTPPLAY_INPUT;


/* State machine states */

/* HTTPPLAY states reflect the state and interaction of the HTTPPLAY module
 * with the underlying (software) machinery used to manage and HTTPPLAY the program. */

typedef enum E_HTTPPLAY_INT_ST_ {
    E_HTTPPLAY_INT_ST_NULL,                /* Idle. (Resources released) */
    E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATING, /*HNSM creation has been triggered*/
    E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATED,/*HNSP session created*/
    E_HTTPPLAY_INT_ST_HNSP_SESSION_STARTED,/*HNSP session started*/
    E_HTTPPLAY_INT_ST_WAIT_RUN,            /*Play requested. (Waiting/Check for "Running" response) */
    E_HTTPPLAY_INT_ST_LIVE_RUNNING,          /*Play is active and Running. */
    E_HTTPPLAY_INT_ST_STARTING_RB,               /*Send the commonds to start RB from gateway. */
    E_HTTPPLAY_INT_ST_LIVE_RB_RUNNING,           /*RB is active and Running.along with live */
    E_HTTPPLAY_INT_ST_WAIT_STOP,           /*Stop of Play requested. (Waiting/Check for "Stopped" response) */
    E_HTTPPLAY_INT_ST_WAIT_RELEASE,        /*Release of Xconnection requested. (Waiting/Check for Release) */
    E_HTTPPLAY_INT_ST_HNSP_SESSION_STOP,   /*stop of HNSP session*/
    E_HTTPPLAY_INT_ST_HNSP_SESSION_WAIT_FOR_STOP,
    E_HTTPPLAY_INT_ST_HNSP_SESSION_DESTROY, /*Destroy HNSP session*/
    E_HTTPPLAY_INT_ST_FATAL /*Destroy HNSP session*/
} E_HTTPPLAY_INT_STATES;

/* maximum length of the string describing a state */
#define MAX_STATE_STRING_LEN 30

typedef XULONG HTTPPLAY_SESSION_ID;

/* structure stored per playback */
typedef struct HTTPPLAY_SESSION_ {
    HTTPPLAY_SESSION_ID  session_id;                          /* id of the current playback session */
    XLOCATOR             src;                                 /* Source  Locator*/
    XLOCATOR             dest;                                /* playback destination */
    XCONNECTION          xcon;                                /* Xconnection on which the program is playing */
    XRECORD_REASON       last_xcon_reason;                    /* Status: reason for (last) stop/error/warning. */
    PLAYER_STOP_MODE     stop_mode;                           /* Selection: stop mode (freeze/black/default) */
    XBOOL                has_been_stopped;                    /* Flag: whether the playback is requested to stop. */
    XLONG                player_unique_id;
    XUCHAR               content_id[MAX_CONENTID_STRING_SIZE];
    XBOOL                is_rb;                             /* Flag: content is review buffer or not. */
    XHANDLE              fsm;                                 /* Handle of the state machine that manages playback */
    XUSHORT              conEntry;
    XULONG               hnsm_sessionHandle;
    XLONG                hnspconnectionID;
    XLONG                speed;
    XULONG               stop_reason;
    XLONG                position;
    XULONG               duration;
    void                *sync_position_sem;                   /* To get position from MGW for creating sync behaviour */
} HTTPPLAY_SESSION;

/* Illegal session identifier */
#define HTTPPLAY_SESSION_ID_ILLEGAL 0

#define NUMBER_OF_MILLISECONDS_PER_SEC   (1000)

/* Message TYPEs sent to transfer Sessions (as of writing, there is only one: FSM Input) */

static PLAYER_PLUGIN_PARAMS function_table = { XNULL };


/* Message TYPEs sent to Playback Sessions (as of writing, there is only one: FSM Input) */
typedef enum E_HTTPPLAY_MSG_TYPE_ {
    E_HTTPPLAY_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_HTTPPLAY_MODULE_RANGE_START,   /* message containing FSM input */
    E_HTTPPLAY_MSG_TYPE_HNSP
} E_HTTPPLAY_MSG_TYPE;


typedef enum E_HTTPPLAY_HNSP_MSG_TYPE_ {
    E_HTTPPLAY_MSG_SESSION_CREATED,
    E_HTTPPLAY_MSG_SESSION_STARTED,
    E_HTTPPLAY_MSG_SESSION_STOPPED,
    E_HTTPPLAY_MSG_SESSION_DESTROYED,
    E_HTTPPLAY_MSG_SESSION_RB_STARTED,
    E_HTTPPLAY_MSG_SESSION_RB_STOPPED,
    E_HTTPPLAY_MSG_SESSION_SPEED_CHANGED,
    E_HTTPPLAY_MSG_SESSION_ERROR
}E_HTTPPLAY_HNSP_MSG_TYPE;


/* Parts of a message sent to the HTTPPLAY Module */
#define HTTPPLAY_MSG_TYPE XTYPE           /* The TYPE of message being sent to the HTTPPLAY session */
#define HTTPPLAY_MSG_SESSION_ID info.l[1] /* The ID of the HTTPPLAY session to receive the message */
#define HTTPPLAY_MSG_FSM_INPUT info.s[1]  /* The input to be sent to the the HTTPPLAY session's FSM */
#define HTTPPLAY_MSG_HNSP info.s[1]  /* The input to be sent to the the HTTPPLAY session's FSM */

/***********************************************************/
/* Definitions for Debug printouts */
/* File name */
XDEBUG_DEFINE_FILE("HTTPPLAY", PVR)

/* Exception Processing Macros */

/* Error return */
#define EXIT_ON_ERROR {XDEBUG_ASSERT (stat == X_OK); if (stat != X_OK) {return;}}

/* To remove warnings for functions used only in */
/* DEBUG builds. See "pvr_utils.h"                 */
DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;

#define isGetDurationAllowed(fsmstate) ((fsmstate == E_HTTPPLAY_INT_ST_LIVE_RB_RUNNING) /*  For live streaming session */  \
                                        || (this->is_rb && (fsmstate == E_HTTPPLAY_INT_ST_LIVE_RUNNING)) /*  For RB Playback session */  \
                                        || ((this->speed == PLUGIN_CATCHUP_TO_LIVE_SPEED) && (fsmstate == E_HTTPPLAY_INT_ST_LIVE_RUNNING)) /*  For catchup to live session */)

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
PRVFUNC void HttpPlayWaitRunState                   (_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayRunningState                   (_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayWaitStopState                 (_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayWaitReleaseState            (_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayHandleFatalError                   (_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayHNSMSessionCreated      (_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayHNSMSessionStarted       (_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayHNSMSessionDestroy      (_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayHNSMSessionStop          (_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayHandleEnded(_in_out_ HTTPPLAY_SESSION *this);
PRVFUNC void HttpPlayTriggerRbOnGateway (_in_out_ HTTPPLAY_SESSION *this);

PRVFUNC void HttpPlayRbStartedOnGateway (_in_ HTTPPLAY_SESSION *this);

/*----------------------------------------------------*/
/*             Session management functions           */
/*----------------------------------------------------*/

PRVFUNC XSTATUS HttpPlayAllocateNew                   (_in_ XUCHAR *pContentID,
                                                      _in_ XULONG contextID,
                                                      _out_ HTTPPLAY_SESSION **ppNew_httpPlay_session,
                                                      _out_ XBOOL *pIs_new);
PRVFUNC XSTATUS HttpPlayFree                          (_in_ HTTPPLAY_SESSION * this);
PRVFUNC XSTATUS HttpPlayInitializeEntry            ( _in_ HTTPPLAY_SESSION *this);
//PRVFUNC XSTATUS HttpPlayPlayPrepareToStop             (_in_ HTTPPLAY_SESSION *this);
PRVFUNC XSTATUS HttpPlayStartPlaying                  (_in_ HTTPPLAY_SESSION *this);
PRVFUNC XSTATUS HttpPlayStopInternal                      (_in_  HTTPPLAY_HANDLE httpPlay_handle);

PRVFUNC XSTATUS HttpPlay_HNSMC_CreateSession           (_in_ HTTPPLAY_SESSION *this);
PRVFUNC XSTATUS HttpPlayHandleHnsmSessionChanges(_in_ HTTPPLAY_SESSION *this,_in_ E_HTTPPLAY_HNSP_MSG_TYPE msgType);

/*----------------------------------------------------*/
/*    Handles, session, and pvr_index lookup functions    */
/*----------------------------------------------------*/


PRVFUNC XSTATUS HttpPlayGetPlayHandle            ( _in_ HTTPPLAY_SESSION * this,
                                                 _out_ HTTPPLAY_HANDLE *phttpPlay_handle);
PRVFUNC XSTATUS HttpPlayGetFromPlayHandle        ( _in_ HTTPPLAY_HANDLE httpPlay_handle,
                                                 _out_ HTTPPLAY_SESSION **phttpPlay_session);

PRVFUNC XSTATUS HttpPlayFindThisBySessionId      (_in_  HTTPPLAY_SESSION_ID session_id,
                                                 _out_ HTTPPLAY_SESSION **pphttpPlay_session);

PRVFUNC XSTATUS HttpPlayGetFSMState              (_in_ HTTPPLAY_SESSION * this,
                                                 _out_ E_HTTPPLAY_INT_STATES *pInternal_httpPlay_state);

PRVFUNC XSTATUS HttpPlayGetIndexFromHandle       (_in_ HTTPPLAY_HANDLE httpPlay_handle,
                                                  _out_ int *pIndex);

/*----------------------------------------------------*/
/*              Module locking functions              */
/*----------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayUnlock(void);
PRVFUNC XSTATUS HttpPlayLock(void);

/*----------------------------------------------------*/
/*          Session data retrieval functions          */
/*----------------------------------------------------*/

PRVFUNC XSTATUS HttpPlayGetPlayState (HTTPPLAY_SESSION *this, _out_ HTTPPLAY_STATE *pPlay_state);
PRVFUNC XSTATUS HttpPlayGetStateStr  (_in_ HTTPPLAY_STATE  httpPlay_state, _out_ char *state_str);

/*----------------------------------------*/
/* Message Parsing/Construction functions */
/*----------------------------------------*/

PRVFUNC void                 setMsgFsmInput  (XMSG *pMsg, E_HTTPPLAY_INPUT fsm_input) ;
PRVFUNC void                 setMsgSessionId (XMSG *pMsg, HTTPPLAY_SESSION_ID session_id) ;
PRVFUNC void                 setMsgType      (XMSG *pMsg, E_HTTPPLAY_MSG_TYPE type) ;
PRVFUNC HTTPPLAY_SESSION_ID  getMsgSessionId (XMSG *pMsg);
PRVFUNC E_HTTPPLAY_INPUT     getMsgFsmInput  (XMSG *pMsg);
PRVFUNC E_HTTPPLAY_MSG_TYPE  getMsgType      (XMSG *pMsg);
PRVFUNC E_HTTPPLAY_HNSP_MSG_TYPE getHNSPMsgType(XMSG *pMsg) ;
PRVFUNC void setMsgHNSPSession(XMSG *pMsg, E_HTTPPLAY_HNSP_MSG_TYPE hnspmessage) ;

/*----------------------------------------------------*/
/*             Message sending functions              */
/*----------------------------------------------------*/
PRVFUNC XSTATUS HttpPlaySendMessage      (_in_  XMSG *pMsg);
PRVFUNC XSTATUS HttpPlayHandleFSMInput   (_in_ HTTPPLAY_SESSION * this,
                                         _in_ E_HTTPPLAY_INPUT fsm_input,
                                         _in_ XBOOL is_async);

/*----------------------------------------------------*/
/*             Message handling functions             */
/*----------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayHandleXconnChanged(_in_ E_PSC_EVENT event,
                                          _in_ PSC_EVENT_DATA *pEventData);

/*----------------------------------------------------*/
/*             conversion to   PLAYER types          */
/*----------------------------------------------------*/

PRVFUNC PLAYER_ERROR_REASON RecordToPlayerReason(XRECORD_REASON rReason);
PRVFUNC STATUS              HttpPlayConvertXstatusToPstatus(XSTATUS Xstat);

void  HttpPlayHSM_EventListener(HNSMC_SESSION_HANDLE session_handle,
                                HNSMC_EVENT_PAYLOAD *payload);

PRVFUNC XRECORD_REASON HNSMSessionErrorToRecordReason(HNSMC_SESSION_ERROR hError);

PRVFUNC STATUS HttpPlay_GetSpeed ( PLAYER_SESSION_HANDLE pHandle, LONG *speed );

PUBFUNC STATUS HttpPlay_GetDuration ( PLAYER_SESSION_HANDLE pHandle, LONG *duration );

PRVFUNC STATUS HttpPlay_GetPosition ( PLAYER_SESSION_HANDLE pHandle, LONG *position );

PRVFUNC STATUS HttpPlay_ExecuteCommand( PLAYER_SESSION_HANDLE pHandle, PLAYER_COMMAND cmd, void *cmd_data);

PRVFUNC XSTATUS HttpPlay_SetPosition(
                        _in_  PLAYER_SESSION_HANDLE play_handle,
                        _in_  PLAYER_OFFSET pos_origin,
                        _in_  LONG pos_in_ms);

/*----------------------------------------------------*/
/*                   Timer callback                   */
/*----------------------------------------------------*/

/******************************************************************************\
  \Variables
\******************************************************************************/
static FSM_ENTRY httpPlayEntries[] = {

    /* Abnormal termination (1 entry)*/
    E(  FSM_ALL_STATES,                              /* state */
        E_HTTPPLAY_INP_SESSION_ERROR,                /* input */
        E_HTTPPLAY_INT_ST_FATAL,                      /* new state */
        (FSM_ACTION)HttpPlayHandleFatalError),            /* action */

    /* Normal termination (1 entry) */
    E(  FSM_ALL_STATES,                             /* state */
        E_HTTPPLAY_INP_ABORT,                       /* input */
        E_HTTPPLAY_INT_ST_WAIT_STOP,                /* new state */
        (FSM_ACTION)HttpPlayWaitStopState ),         /* action */

    /* Abnormal termination (1 entry) */
    E(  FSM_ALL_STATES,                              /* state */
        E_HTTPPLAY_INP_ERROR,                        /* input */
        E_HTTPPLAY_INT_ST_WAIT_RELEASE,              /* new state */
        (FSM_ACTION)HttpPlayWaitReleaseState),      /* action */

    E(  E_HTTPPLAY_INT_ST_FATAL,                    /* state */
        E_HTTPPLAY_INP_ABORT,                       /* input */
        E_HTTPPLAY_INT_ST_WAIT_STOP,                /* new state */
        (FSM_ACTION)HttpPlayWaitStopState ),         /* action */

    /* Standard flow (5 entries) */

    E(  E_HTTPPLAY_INT_ST_NULL,                       /* state */
        E_HTTPPLAY_INP_SESSION_CREATING,              /* input */
        E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATING,      /* new state */
        (FSM_ACTION)NULL ),                           /* action */

    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATING,      /* state */
        E_HTTPPLAY_INP_SESSION_CREATED,               /* input */
        E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATED,       /* new state */
        (FSM_ACTION)HttpPlayHNSMSessionCreated ),     /* action */

    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATING,       /* state */
        E_HTTPPLAY_INP_SESSION_STARTED,               /* input */
        E_HTTPPLAY_INT_ST_HNSP_SESSION_STARTED,       /* new state */
        (FSM_ACTION)HttpPlayHNSMSessionStarted ),     /* action */


    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATED,       /* state */
        E_HTTPPLAY_INP_SESSION_STARTED,               /* input */
        E_HTTPPLAY_INT_ST_HNSP_SESSION_STARTED,       /* new state */
        (FSM_ACTION)HttpPlayHNSMSessionStarted ),     /* action */

    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_WAIT_FOR_STOP,  /* state */
        E_HTTPPLAY_INP_SESSION_STARTED,                /* input */
        E_HTTPPLAY_INT_ST_HNSP_SESSION_WAIT_FOR_STOP,  /* new state */
        (FSM_ACTION)XNULL),                            /* action */


    E(  E_HTTPPLAY_INT_ST_WAIT_STOP,                /* state */
        E_HTTPPLAY_INP_SESSION_STARTED,             /* input */
        E_HTTPPLAY_INT_ST_WAIT_STOP,                /* new state */
        (FSM_ACTION)XNULL),                         /* action */

    /* Standard flow (5 entries) */
    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_STARTED,      /* state */
        E_HTTPPLAY_INP_RUN,                          /* input */
        E_HTTPPLAY_INT_ST_WAIT_RUN,                  /* new state */
        (FSM_ACTION)HttpPlayWaitRunState ),          /* action */

    E( E_HTTPPLAY_INT_ST_WAIT_RUN,                  /* state */
       E_HTTPPLAY_INP_RUNNING,                      /* input */
       E_HTTPPLAY_INT_ST_LIVE_RUNNING,              /* new state */
       (FSM_ACTION)HttpPlayRunningState ),          /* action */


    E( E_HTTPPLAY_INT_ST_LIVE_RUNNING,           /* state */
       E_HTTPPLAY_INP_START_RB,                            /* input */
       E_HTTPPLAY_INT_ST_STARTING_RB,                    /* new state */
       (FSM_ACTION)HttpPlayTriggerRbOnGateway ),   /* action */


    E( E_HTTPPLAY_INT_ST_STARTING_RB,                  /* state */
       E_HTTPPLAY_INP_SESSION_RB_SARTED,               /* input */
       E_HTTPPLAY_INT_ST_LIVE_RB_RUNNING,              /* new state */
       (FSM_ACTION)HttpPlayRbStartedOnGateway ),        /* action */

/*Kunal*/
    E(  E_HTTPPLAY_INT_ST_WAIT_RUN,                 /* state */
        E_HTTPPLAY_INP_STOPPED,                     /* input */
        E_HTTPPLAY_INT_ST_HNSP_SESSION_STOP,        /* new state */
        (FSM_ACTION)HttpPlayHNSMSessionStop),       /* action */

    E(  E_HTTPPLAY_INT_ST_WAIT_STOP,                /* state */
        E_HTTPPLAY_INP_STOPPED,                     /* input */
        E_HTTPPLAY_INT_ST_HNSP_SESSION_WAIT_FOR_STOP,       /* new state */
        (FSM_ACTION)HttpPlayHNSMSessionStop),     /* action */

    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_WAIT_FOR_STOP,                /* state */
        E_HTTPPLAY_INP_SESSION_STOPPED,            /* input */
        E_HTTPPLAY_INT_ST_WAIT_RELEASE,            /* new state */
        (FSM_ACTION)HttpPlayWaitReleaseState),     /* action */

    E(  E_HTTPPLAY_INT_ST_WAIT_RELEASE,            /* state */
        E_HTTPPLAY_INP_RELEASED,                   /* input */
        E_HTTPPLAY_INT_ST_HNSP_SESSION_DESTROY,    /* new state */
        (FSM_ACTION)HttpPlayHNSMSessionDestroy),   /* action */

    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_DESTROY,    /* state */
        E_HTTPPLAY_INP_SESSION_DESTROYED,          /* input */
        E_HTTPPLAY_INT_ST_NULL,                    /* new state */
        (FSM_ACTION)HttpPlayHandleEnded),          /* action */

    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_DESTROY,    /* state */
        E_HTTPPLAY_INP_SESSION_ERROR,              /* input */
        E_HTTPPLAY_INT_ST_NULL,                    /* new state */
        (FSM_ACTION)HttpPlayHandleEnded),          /* action */

  E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_WAIT_FOR_STOP,                /* state */
        E_HTTPPLAY_INP_SESSION_ERROR,              /* input */
        E_HTTPPLAY_INT_ST_WAIT_RELEASE,            /* new state */
        (FSM_ACTION)HttpPlayWaitReleaseState),     /* action */

    E(  E_HTTPPLAY_INT_ST_WAIT_STOP,                /* state */
          E_HTTPPLAY_INP_SESSION_ERROR,             /* input */
          E_HTTPPLAY_INT_ST_WAIT_STOP,              /* new state */
          (FSM_ACTION)XNULL),                       /* action */

    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_STOP,        /* state */
          E_HTTPPLAY_INP_SESSION_ERROR,             /* input */
          E_HTTPPLAY_INT_ST_WAIT_RELEASE,           /* new state */
          (FSM_ACTION)HttpPlayWaitReleaseState),    /* action */

    /* Null effects (4 entries) */
    E(  E_HTTPPLAY_INT_ST_NULL,                    /* state */
        E_HTTPPLAY_INP_ABORT,                      /* input */
        E_HTTPPLAY_INT_ST_NULL,                    /* new state */
        (FSM_ACTION)XNULL ),                       /* action */

    E(  E_HTTPPLAY_INT_ST_WAIT_STOP,                /* state */
        E_HTTPPLAY_INP_ABORT,                       /* input */
        E_HTTPPLAY_INT_ST_WAIT_STOP,                /* new state */
        (FSM_ACTION) XNULL),                        /* action */

    E(  E_HTTPPLAY_INT_ST_WAIT_RELEASE,            /* state */
        E_HTTPPLAY_INP_ABORT,                      /* input */
        E_HTTPPLAY_INT_ST_WAIT_RELEASE,            /* new state */
        (FSM_ACTION)XNULL),                        /* action */

    E(  E_HTTPPLAY_INT_ST_WAIT_RELEASE,            /* state */
        E_HTTPPLAY_INP_SESSION_ERROR,              /* input */
        E_HTTPPLAY_INT_ST_WAIT_RELEASE,            /* new state */
        (FSM_ACTION)XNULL),                        /* action */

    E(  E_HTTPPLAY_INT_ST_FATAL,                   /* state */
        E_HTTPPLAY_INP_SESSION_ERROR,              /* input */
        E_HTTPPLAY_INT_ST_FATAL,                   /* new state */
        (FSM_ACTION)XNULL),                        /* action */

    E(  E_HTTPPLAY_INT_ST_WAIT_RELEASE,            /* state */
        E_HTTPPLAY_INP_ERROR,                       /* input */
        E_HTTPPLAY_INT_ST_WAIT_RELEASE,            /* new state */
        (FSM_ACTION) XNULL),                         /* action */

    E(  E_HTTPPLAY_INT_ST_NULL,                   /* state */
        E_HTTPPLAY_INP_SESSION_ERROR,              /* input */
        E_HTTPPLAY_INT_ST_NULL,                   /* new state */
        (FSM_ACTION)XNULL),                        /* action */

    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATING,    /* state */
        E_HTTPPLAY_INP_ABORT,              /* input */
        E_HTTPPLAY_INT_ST_WAIT_STOP,                /* new state */
        (FSM_ACTION)HttpPlayWaitStopState ),         /* action */

    E(  E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATING,    /* state */
        E_HTTPPLAY_INP_SESSION_ERROR,              /* input */
        E_HTTPPLAY_INT_ST_WAIT_STOP,                /* new state */
        (FSM_ACTION)HttpPlayWaitStopState )         /* action */

};

/* Play sessions */
static HTTPPLAY_SESSION httpPlaySessions[HTTPPLAY_MAX_HANDLES_NUM];

/* Number of "living" Play sessions */
static XUSHORT httpPlay_num_sessions_in_use=0;

/* Running counter for allocating session ids */
static XULONG httpPlay_next_session_id = 0;

/* Message status counters. */
static  XULONG        httpPlay_sent_int_msg =0;       /* Count of internal messages sent */
static  XULONG        httpPlay_received_int_msg=0;    /* Count of internal messages received */
static  XULONG        httpPlay_delivered_int_msg=0;   /* Count of internal messages delivered */

static  XBOOL         is_httpPlay_initialised = XFALSE; /*introduced during MRDVR transfer. */

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_Init(void)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_Init")

        XSTATUS    stat = X_OK;
    int        i = 0;

    FSM_INIT    init; /* FSM initialization structure */


    /*For MRDVR , Dvrlite boxes , Play module will be initialised in LIVE mode .Now , if the dvrlite box enters
      FULL PVR mode we should not be re-initialising stuffs which are already initialsed.Hence the check*/

    if(is_httpPlay_initialised == XFALSE){

        XDEBUG_LOW_REPORT_0(0u,"FIRST HTTPPLAY_INIT IN LIVE MODE ");

        /* Initialize the entire PlaySessions list to null values. */
        memset(httpPlaySessions, 0, sizeof(HTTPPLAY_SESSION) * HTTPPLAY_MAX_HANDLES_NUM);

        /* Set the common parts of the FSM Initialization for all Play Sessions. */
        memset( &init, 0, sizeof(FSM_INIT));

        init.num_entries  = XELEMENTS(httpPlayEntries);
        init.entries      = httpPlayEntries;
        init.data          = (void *)(&(httpPlaySessions[i]));
        strcpy((char *)init.name, "");

        /* For each potential Play Session create   */
        /* an associated finite state machine.     */

        for (i = 0; i < HTTPPLAY_MAX_HANDLES_NUM; i++) {
            init.data                        = (void *)(&httpPlaySessions[i]);
            httpPlaySessions[i].fsm = FSM_Init(&init);
            httpPlaySessions[i].session_id     = HTTPPLAY_SESSION_ID_ILLEGAL;   /* Initially unused */
            if(X_NDS_OS_STATUS_OK != X_NDS_OS_CreateSemaphore(&httpPlaySessions[i].sync_position_sem, 0))
            {
                XDEBUG_ERROR_1(0u,"Failed to create semaphore for httpplay session [%d]!!! \n", i);
                stat = NOT_OK;
                break;
            }
        }

        httpPlay_num_sessions_in_use = 0;

        /*Interface to Unified player*/
        function_table.fp_player_start = HttpPlay_Start;
        function_table.fp_player_stop = HttpPlay_Stop;
        function_table.fp_player_setspeed = HttpPlay_SetSpeed;
        function_table.fp_player_setposition = HttpPlay_SetPosition;
        function_table.fp_player_setconfig    = HttpPlay_SetConfig;
        function_table.fp_player_getspeed    = HttpPlay_GetSpeed;
        function_table.fp_player_getposition = HttpPlay_GetPosition;
        function_table.fp_player_execute_cmd = HttpPlay_ExecuteCommand;
        function_table.fp_player_getconfig   = HttpPlay_GetConfig;
        function_table.fp_player_getduration = HttpPlay_GetDuration;
        stat = PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_PLAY_FROM_HTTP,&function_table);

        if(stat == X_OK)
            is_httpPlay_initialised = XTRUE;
    }
    else
    {
        XDEBUG_ERROR_0(0u,"httpPlay module is already initialized");
        stat = X_OK;
    }

    return stat;
 }


/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_Term(_in_ XBOOL term_fsm) {
    /* This Function must not be called by PSC itself */
    XDEBUG_DEFINE_FUNC("HttpPlay_Term")

    HTTPPLAY_HANDLE   httpPlayHandles[HTTPPLAY_MAX_HANDLES_NUM];
    unsigned long    ticksPerTenthSec;
    XBOOL           PendingStop = XTRUE;
    XSTATUS            stat         = X_OK;
    XULONG          num = 0;
    XUSHORT         i = 0;

    if(is_httpPlay_initialised == XTRUE){

        ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

        /* Issue stop orders for all Plays, and wait until all have stopped. */
        while (PendingStop == XTRUE) {
            PendingStop = XFALSE;
            stat = HttpPlay_GetHandles(HTTPPLAY_MAX_HANDLES_NUM, httpPlayHandles, &num);
            if (stat == X_OK) {
                PendingStop = (num > 0) ? XTRUE : XFALSE;

                for (i = 0 ; i < num ; i++) {
                    stat = HttpPlayStopInternal(httpPlayHandles[i]);
                    /* Ignore Play_Stop status */
                    stat = X_OK;
                }
            }

            X_NDS_OS_Time_Delay(ticksPerTenthSec);
        }
        if (term_fsm == XTRUE)
        {
             /* Clear finite state machines for all Play sessions. */
             for( i = 0; i < HTTPPLAY_MAX_HANDLES_NUM; i++ )
             {
                  if( 0 != httpPlaySessions[ i ].fsm ) {
                  FSM_Term( httpPlaySessions[ i ].fsm );
                  httpPlaySessions[ i ].fsm = 0;
                  }
              }
         }

        if(stat == X_OK)
            stat = PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_PLAY_FROM_HTTP);

        if(stat == X_OK)
            is_httpPlay_initialised = XFALSE;

    }
    else
    {
        XDEBUG_ERROR_0(0u,"httpPlay module is already terminated");
        stat = X_OK;
    }
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_DebugDisplay(void)
{
    XDEBUG_DEFINE_FUNC("")

    XSTATUS    stat = X_OK;

#ifdef PSC_DEBUG_ON

    XSTATUS    lock_stat = X_ERROR;
    HTTPPLAY_HANDLE httpPlay_handle = HTTPPLAY_HANDLE_ILLEGAL;                /* current entry's handle */
    HTTPPLAY_STATE  httpPlay_state    = E_HTTPPLAY_STATE_UNDEF;

    int            i             = 0;
    int            count        = 0;                              /* count of active sessions */

    char state_str [MAX_STATE_STRING_LEN] = "";         /* string representing entry state*/
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
    XUCHAR            file_name[PSC_MAX_FILE_NAME] = "";            /* rec file name */

    /* Lock the httpPlay module data. */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    XDEBUG_LOW_REPORT_0(0u,"========== playing sessions =========\n");

    /* Print internal message counters. */
    XDEBUG_LOW_REPORT_3(0u, "--- Internal messages sent/received/delivered = %lu/%lu/%lu ---",
            httpPlay_sent_int_msg, httpPlay_received_int_msg, httpPlay_delivered_int_msg );
    if( (httpPlay_sent_int_msg >= 0x7FFFFFFF)     ||
            (httpPlay_received_int_msg >= 0x7FFFFFFF) ||
            (httpPlay_delivered_int_msg >= 0x7FFFFFFF) )    {
        XDEBUG_LOW_REPORT_0(0u, "------ Resetting Internal message counters -------" );
        httpPlay_sent_int_msg       = 0;
        httpPlay_received_int_msg  = 0;
        httpPlay_delivered_int_msg = 0;
    }

    /* Print session count. */
    XDEBUG_LOW_REPORT_2(0u, "Sessions in use (used): %d (%d)\n",
            httpPlay_num_sessions_in_use, httpPlay_next_session_id);

    /* Print information on each valid session. */
    for (i=0; i<HTTPPLAY_MAX_HANDLES_NUM; i++) {
        if (httpPlaySessions[i].session_id != HTTPPLAY_SESSION_ID_ILLEGAL) {
            count++;
            stat = HttpPlayGetPlayHandle (&(httpPlaySessions[i]), &httpPlay_handle);

            /* Obtain the external state and convert it to string. */
            if (stat == X_OK) {
                stat = HttpPlayGetPlayState (&(httpPlaySessions[i]), &httpPlay_state);
            }

            if (stat == X_OK) {
                stat = HttpPlayGetStateStr (httpPlay_state, state_str);
            }

            /* Convert the item's destination to a string. */
            if (stat == X_OK) {
                stat = TYPE2STR_Xlocator (&(httpPlaySessions[i].dest), dest_str);
            }

            if (stat == X_OK) {
              //  stat = HttpPlay_GetFileName (httpPlay_handle, file_name);
            }

            /* Print the session information. */
            XDEBUG_LOW_REPORT_7
                (0u, "%d] httpPlay_handle:0x%x, session: %lu,"
                 "xcon: %d, state: %s, dest: %s, file name: %s\n",
                 i, httpPlay_handle,    httpPlaySessions[i].session_id,httpPlaySessions[i].xcon,
                 state_str, dest_str, file_name);
        }
    }

    if (count != httpPlay_num_sessions_in_use) {
        XDEBUG_LOW_REPORT_2(0u,"Critical error: should be %d sessions in use, but found %d.\n",
                httpPlay_num_sessions_in_use, count);
    }

    XDEBUG_LOW_REPORT_0(0u,"======================================\n");

    /* Unlock the httpPlay module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

#endif /* PSC_DEBUG_ON */

    return stat;
 }



/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_Notify")

    XSTATUS    stat = X_OK;
    XSTATUS    lock_stat = X_ERROR;

    /* Lock the Play module data. */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    if (stat == X_OK) {
        /* Pass notification to the appropriate function according to type of change */
        switch (event) {

            case  E_PSC_EVENT_XCON_HTTPPLAY_CREATED:
            case  E_PSC_EVENT_XCON_HTTPPLAY_DESTROYED:
            case  E_PSC_EVENT_XCON_HTTPPLAY_START:
            case  E_PSC_EVENT_XCON_HTTPPLAY_STOPPED:
            case  E_PSC_EVENT_XCON_HTTPPLAY_WARNING:
            case  E_PSC_EVENT_XCON_HTTPPLAY_ERROR:
            case  E_PSC_EVENT_XCON_HTTPPLAY_EOF:
            case  E_PSC_EVENT_XCON_HTTPPLAY_BOF:
            case  E_PSC_EVENT_XCON_HTTPPLAY_SPEED_CHANGED:
                stat = HttpPlayHandleXconnChanged (event, pEventData);
                break;
            default:
                break;
        } /* switch */
    }

    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    return stat;
 }


PUBFUNC XSTATUS HttpPlay_ReceiveMsg (_in_  XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_ReceiveMsg")

      XSTATUS    stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
      HTTPPLAY_SESSION *this = XNULL; /* Play session to receive the message */

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    if (stat == X_OK) {
        httpPlay_received_int_msg++;  /* Count the internal message as received. */
    }

    /* Locate the message target. */
    if (stat == X_OK) {
        stat = HttpPlayFindThisBySessionId (getMsgSessionId(msg), &this);
    }

    /* Dispatch the message to the appropriate handler. */
    if (stat == X_OK) {
          switch (getMsgType(msg)) {
            case E_HTTPPLAY_MSG_TYPE_FSM:
                stat = HttpPlayHandleFSMInput (this, getMsgFsmInput(msg), XFALSE);
                if (stat == X_OK) {
                    httpPlay_delivered_int_msg++;  /* Count the internal message as delivered */
                }

                break;
            case E_HTTPPLAY_MSG_TYPE_HNSP:
                HttpPlayHandleHnsmSessionChanges(this,getHNSPMsgType(msg));
                break;
            default:
                XDEBUG_ASSERT_ZERO ("Unknown message type");
                break;
          }
    }

    /* unlock the play module data */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

      return stat;
}

/*--------------------------------------------------------------------------*/

/* Functions exposed to Unified player*/


/*===========================================================================*/
PUBFUNC STATUS HttpPlay_Start(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *phandlePlugin )
{
    XDEBUG_DEFINE_FUNC("HttpPlay_Start")

    XSTATUS                stat = X_OK;
    XSTATUS                lock_stat = X_ERROR;
    HTTPPLAY_SESSION *     phttpPlaySession = XNULL;    /* the play session object */
    XBOOL                  is_new = XFALSE; /* whether this is a new playback or not */
    CU_CONTENT_TYPE c_type;
    /* Milestone information */

    *phandlePlugin = (PLAYER_SESSION_HANDLE)HTTPPLAY_HANDLE_ILLEGAL;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    /* Allocate a new playback (or return existing playback session). */
    if (stat == X_OK) {
        stat = HttpPlayAllocateNew (st_param->content_id,
                                     st_param->context_id,
                                     &phttpPlaySession, &is_new);
    }

    /* If this is a new playback configure and start it. */
    if ((stat == X_OK) && (is_new == XTRUE)) {

        if (stat == X_OK) {

            phttpPlaySession->player_unique_id = st_param->unique_id;
            phttpPlaySession->speed = st_param->start_param.httpPlay.speed;
            phttpPlaySession->position = st_param->start_param.httpPlay.position;

            phttpPlaySession->is_rb = XFALSE;
            stat = CU_GetContentType(phttpPlaySession->content_id, &c_type);

            if (stat == X_OK) {
                if ((c_type == CU_CONTENT_TYPE_SERVICE)
                       && (phttpPlaySession->speed != 1000)
                       && (phttpPlaySession->speed != PLUGIN_CATCHUP_TO_LIVE_SPEED))
                {
                    XDEBUG_LOW_REPORT_0(0u,"Content type is RB playback\n");
                    phttpPlaySession->is_rb = XTRUE;
                }
            }
            /* Set properties, setup/start xconnection & state machine function. */
            stat = HttpPlayStartPlaying (phttpPlaySession);

            if (stat == X_OK) {
                /*  Return the play handle .*/
                stat = HttpPlayGetPlayHandle (phttpPlaySession, (HTTPPLAY_HANDLE*)phandlePlugin);
            }
        }

        /* If the play start failed... */
        if (stat != X_OK) {
            /* Release the play session. */
            HttpPlayFree (phttpPlaySession);
        }

    } else {
        /* If playback already exists return an error. */
        if (stat == X_OK) {
            stat = HTTPPLAY_ERR_ALREADY_PLAYING;
        }
    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
    }

    /*HttpPlay_Start should always return ASYNCHRONOUS for engine handling;otherwise unifiied player will
     send a started notiifcation to engine*/

    if (XSTATUS_OK == stat)
        stat = XSTATUS_ASYNCHRONOUS;

    XDEBUG_LOW_REPORT_2(0u,"started playing  play handle:0x%x, stat:%d \n", *phandlePlugin, stat);


    return HttpPlayConvertXstatusToPstatus(stat);
 }

PUBFUNC STATUS HttpPlay_GetSpeed ( PLAYER_SESSION_HANDLE pHandle, LONG *speed )
{
    XDEBUG_DEFINE_FUNC("HttpPlay_GetSpeed ")

    HTTPPLAY_SESSION *this = XNULL;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    E_HTTPPLAY_INT_STATES fsmstate = E_HTTPPLAY_INT_ST_NULL;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    /*  Fetch the associated Play session object. */
    if (stat == X_OK)
    {
        stat = HttpPlayGetFromPlayHandle ((HTTPPLAY_HANDLE)pHandle, &this);
    }

    if (stat == X_OK)
    {
        stat = HttpPlayGetFSMState(this, &fsmstate);

        if (stat == X_OK)
        {
            *speed = this->speed;
        }

    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
    }
    return stat;
}

PUBFUNC STATUS HttpPlay_GetDuration( PLAYER_SESSION_HANDLE pHandle, LONG *duration )
{
    XDEBUG_DEFINE_FUNC("HttpPlay_GetDuration")
    HTTPPLAY_SESSION *this = XNULL;

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    E_HTTPPLAY_INT_STATES fsmstate = E_HTTPPLAY_INT_ST_NULL;
    HNSMC_PARAMETER hnsmc_param ;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
    }

    /*  Fetch the associated Playhttp session object. */
    stat = HttpPlayGetFromPlayHandle ((HTTPPLAY_HANDLE)pHandle, &this);

    if (stat == X_OK)
    {
        stat = HttpPlayGetFSMState(this, &fsmstate);

        if ((stat == X_OK) && isGetDurationAllowed(fsmstate))
        {
            hnsmc_param.hnsmc_param_type = HNSMC_PARAMETER_TYPE_GET_PLAYBACKINFO;
            /* send command to MGW */
            XMW_HNSMC_SetSessionParams(this->hnsm_sessionHandle, (XULONG)1, &hnsmc_param);

            if (X_NDS_OS_RequestSemaphore(this->sync_position_sem) != X_NDS_OS_STATUS_OK)
            {
                stat = X_ERROR;
                XDEBUG_ERROR_0(0u,"X_NDS_OS_RequestSemaphore failed !!!");
            }
            else
            {
                *duration = this->duration;
                stat = OK;
            }
        }
    }

     /* Unlock the playhttp module data. */
     if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
    }
    XDEBUG_HIGH_REPORT_2(0u,"duration:%lu, stat:%d \n",*duration, stat);
    return HttpPlayConvertXstatusToPstatus(stat);
}

PUBFUNC STATUS HttpPlay_GetPosition ( PLAYER_SESSION_HANDLE pHandle, LONG *position )
{
    XDEBUG_DEFINE_FUNC("HttpPlay_GetPosition")
    HTTPPLAY_SESSION *this = XNULL;

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    E_HTTPPLAY_INT_STATES fsmstate = E_HTTPPLAY_INT_ST_NULL;
    HNSMC_PARAMETER hnsmc_param ;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
    }

    /*  Fetch the associated Playhttp session object. */
    stat = HttpPlayGetFromPlayHandle ((HTTPPLAY_HANDLE)pHandle, &this);

    if (stat == X_OK)
    {
        stat = HttpPlayGetFSMState(this, &fsmstate);
        if ((stat == X_OK) && (fsmstate == E_HTTPPLAY_INT_ST_LIVE_RUNNING))
        {
            hnsmc_param.hnsmc_param_type = HNSMC_PARAMETER_TYPE_GET_PLAYBACKINFO;
            XMW_HNSMC_SetSessionParams(this->hnsm_sessionHandle, (XULONG)1, &hnsmc_param);

            if (X_NDS_OS_RequestSemaphore(this->sync_position_sem) != X_NDS_OS_STATUS_OK)
            {
                stat = X_ERROR;
                XDEBUG_ERROR_0(0u,"X_NDS_OS_RequestSemaphore failed !!!");
            }
            else
            {
                *position = this->position;
                stat = OK;
            }
        }
    }

     /* Unlock the playhttp module data. */
     if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
    }

    XDEBUG_HIGH_REPORT_2(0u,"position:%lu, stat:%d \n",*position, stat);
    return HttpPlayConvertXstatusToPstatus(stat);
}

PUBFUNC STATUS HttpPlay_SetPosition(
                        _in_  PLAYER_SESSION_HANDLE play_handle,
                        _in_  PLAYER_OFFSET pos_origin,
                        _in_  LONG  pos_in_ms)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_SetPosition")

    HTTPPLAY_SESSION *this = XNULL;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    HNSMC_PARAMETER hnsmc_params;
    E_HTTPPLAY_INT_STATES internal_httpPlay_state = E_HTTPPLAY_INT_ST_NULL; /* internal state */

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    /* Fetch the associated play session object. */
    if (stat == X_OK) {
        stat =  HttpPlayGetFromPlayHandle((HTTPPLAY_HANDLE)play_handle, &this);
    }

    if (stat == X_OK) {
        stat = HttpPlayGetFSMState(this, &internal_httpPlay_state);
    }

    /* Check the state - offset may be set only if the connection is running. */
    if (stat == X_OK) {
        /* If currently running, call panel to set the offset. */
        if (internal_httpPlay_state == E_HTTPPLAY_INT_ST_LIVE_RUNNING) {

                hnsmc_params.hnsmc_param_type = HNSMC_PARAMETER_TYPE_SET_POSITION;
                hnsmc_params.hnsmc_param_value.position_value.offset = pos_origin;
                hnsmc_params.hnsmc_param_value.position_value.position = pos_in_ms;

                /*Set the session handle and position with offset to the HSMC*/
                (void)XMW_HNSMC_SetSessionParams(this->hnsm_sessionHandle,(XULONG)1,&hnsmc_params);
                this->position = pos_in_ms;

        } else {
            stat = HTTPPLAY_ERR_NOT_RUNNING;
        }
    }

    /* unlock the play module data */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    XDEBUG_HIGH_REPORT_4(0u,"finished origin:%d, position:%d, play handle:0x%x, stat:%d \n", pos_origin, pos_in_ms, play_handle, stat);

    return HttpPlayConvertXstatusToPstatus(stat);
}


/*Interacts with Unified player , unified player sets the speed */
PUBFUNC STATUS HttpPlay_SetSpeed ( PLAYER_SESSION_HANDLE pHandle, LONG speed )
{
    XDEBUG_DEFINE_FUNC("HttpPlay_SetSpeed ")
/*  Fetch the associated Play session object. */
    HTTPPLAY_SESSION *this = XNULL;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    HNSMC_PARAMETER hnsmc_params;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    stat = HttpPlayGetFromPlayHandle((HTTPPLAY_HANDLE)pHandle, &this);

    if (stat == X_OK) {
        if (this->speed != speed) {
            this->speed = speed;
            hnsmc_params.hnsmc_param_type = HNSMC_PARAMETER_TYPE_SET_SPEED;
            hnsmc_params.hnsmc_param_value.speed_value = this->speed;

            /*Set the session handle and xcon to the HSMC*/
            (void)XMW_HNSMC_SetSessionParams(this->hnsm_sessionHandle,(XULONG)1,&hnsmc_params);
            PANEL_HttpPlaySetSpeed(this->xcon, speed);
        }
    }


    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }
    return HttpPlayConvertXstatusToPstatus(stat);
}

PUBFUNC XSTATUS HttpPlay_GetConfig( PLAYER_SESSION_HANDLE pHandle, PLAYER_CONFIG_PARAM *pconfig_param)
{

    XDEBUG_DEFINE_FUNC("HttpPlay_GetConfig ")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    HTTPPLAY_SESSION        *this = XNULL;   /* transfer session object */
    E_HTTPPLAY_INT_STATES internal_httpPlay_state = E_HTTPPLAY_INT_ST_NULL; /* internal state of current program */

    /* Lock the transfer module data. */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock();
        stat = lock_stat;
    }

    /* Fetch the associated transfer session object. */
    if (stat == X_OK) {
        stat = HttpPlayGetFromPlayHandle ((HTTPPLAY_HANDLE)pHandle, &this);
    }

    /* Get the internal state of the machiene. */
    if (stat == X_OK) {
        stat = HttpPlayGetFSMState (this, &internal_httpPlay_state);
    }

    if(stat == X_OK){
        /*Assign xconnection to the pconfig_param. */
        if ( pconfig_param->config_type == PLAYER_CONFIG_TYPE_XCONN_INFO)
        {
            ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->con_type = CON_TYPE_LIVE;
            ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->conn=this->xcon;

            switch(internal_httpPlay_state)
            {
                case E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATED:
                case E_HTTPPLAY_INT_ST_HNSP_SESSION_STARTED:
                case E_HTTPPLAY_INT_ST_WAIT_RUN:
                    ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->stream_status = CON_STATUS_CONFIG_ONLY;
                    break;
                case E_HTTPPLAY_INT_ST_LIVE_RUNNING:
                case E_HTTPPLAY_INT_ST_LIVE_RB_RUNNING:
                    ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->stream_status = CON_STATUS_ACTIVE;
                    break;
                case E_HTTPPLAY_INT_ST_WAIT_STOP:
                case E_HTTPPLAY_INT_ST_WAIT_RELEASE:
                case E_HTTPPLAY_INT_ST_HNSP_SESSION_STOP:
                case E_HTTPPLAY_INT_ST_HNSP_SESSION_WAIT_FOR_STOP:
                case E_HTTPPLAY_INT_ST_HNSP_SESSION_DESTROY:
                    ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->stream_status = CON_STATUS_STOPPED;
                    break;
                default:
                    ((PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param))->stream_status = CON_STATUS_UNDEFINED;
                    break;
            }
        }
    }

    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }
    return HttpPlayConvertXstatusToPstatus(stat);

}


PUBFUNC STATUS HttpPlay_SetConfig(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _in_ PLAYER_CONFIG_PARAM  *pConfigpConfig)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_SetConfig")
    HTTPPLAY_SESSION *this = XNULL;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    PLUGIN_LIVE_CONFIG_PARAM *live_param;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    stat = HttpPlayGetFromPlayHandle((HTTPPLAY_HANDLE)pHandle, &this);

    if (stat == X_OK) {
        switch (pConfigpConfig->config_type)
        {
            case PLAYER_CONFIG_TYPE_LIVE_CONFIG:
                live_param = (PLUGIN_LIVE_CONFIG_PARAM *)pConfigpConfig->plugin_config_param;
                this->stop_mode = live_param->stop_mode;
                break;

            default:
            	break;
        }
    }


    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }
    return stat;
}

PUBFUNC STATUS HttpPlay_Stop( PLAYER_SESSION_HANDLE pHandle,PLAYER_STOP_MODE stop_mode, ULONG stop_reason )
{
    XDEBUG_DEFINE_FUNC("HttpPlaystop")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    HTTPPLAY_SESSION *this = XNULL;   /* transfer session object */

    /* Lock the transfer module data. */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock();
        stat = lock_stat;
    }

    /* Fetch the associated transfer session object. */
    if (stat == X_OK) {
        stat = HttpPlayGetFromPlayHandle ((HTTPPLAY_HANDLE)pHandle, &this);
    }
        if(stat == X_OK){
        this->stop_reason = stop_reason;
        this->stop_mode = stop_mode;
    }

    /* Set the reason as "requested". */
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
            stat = HttpPlayHandleFSMInput(this, E_HTTPPLAY_INP_ABORT, XTRUE);
    }

    /* Unlock the transfer module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    if (stat == X_OK) {
        XDEBUG_MILESTONE_3( 0u,
            "stopped transfering xcon:%d,  handle:0x%x, stat:%d \n",
             this->xcon, (HTTPPLAY_HANDLE)pHandle, stat);
    }

    XDEBUG_HIGH_REPORT_2(0u,"stopped ,  handle:0x%x, stat:%d \n",(HTTPPLAY_HANDLE)pHandle, stat);

    return  HttpPlayConvertXstatusToPstatus(stat);
}

/*********************Functions exposed to unified player**********/
/*--------------------------------------------------------------------------*/

PRVFUNC XSTATUS HttpPlayAllocateNew(_in_ XUCHAR *pContentID ,
                                        _in_ XULONG     contextID,
                                        _out_ HTTPPLAY_SESSION **ppNew_httpPlay_session,
                                        _out_ XBOOL *pIs_new)
{
    XDEBUG_DEFINE_FUNC(" HttpPlayAllocateNew")

    XSTATUS stat = X_OK;
    int i = 0;
    int new_index = -1;  /* pvr_index of the new object */
    int old_index = -1;  /* pvr_index of the old object (if found) */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
    /* Search for an open slot in the Play session list and for an */
    /* existing play session (if any) which matches the new one.   */

    for (i=0; i < HTTPPLAY_MAX_HANDLES_NUM; i++)
    {
        if (httpPlaySessions[i].session_id == HTTPPLAY_SESSION_ID_ILLEGAL) {

            if (new_index == -1)
            {
                new_index = i;  /* Save the open slot; continue search for a match. */
            }
        }
        /*TODO check for multiple allocation for existing play*/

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
                httpPlay_next_session_id++;
                httpPlaySessions[new_index].session_id = httpPlay_next_session_id;
                httpPlay_num_sessions_in_use++;

                *pIs_new = XTRUE;

                if(stat == X_OK)
                {

                    memcpy(httpPlaySessions[new_index].content_id,pContentID,MAX_CONENTID_STRING_SIZE);

                    /*interaction with content util to get service reference from content id*/
                    #if 0
                    stat = CU_GetContentReference(pContentID,
                            CU_GET_REF_TYPE_SERVICE_REF,
                            &(httpPlaySessions[new_index].src),sizeof(XLOCATOR));
                    #endif
                    /*pass the URI down to core*/
                    memcpy(&(httpPlaySessions[new_index].src),pContentID,sizeof(XLOCATOR));

                    if (stat == X_OK) {
                        stat = XMW_LOCATOR_MakeContext(contextID,&(httpPlaySessions[new_index].dest));
                    }

                    TYPE2STR_EAPI_XLOCATOR(&(httpPlaySessions[new_index].dest), dest_str);
                    XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeContext. status:%d, dest:%s", stat, dest_str);

                    if (stat == X_OK) {
                        stat = HttpPlayInitializeEntry ( &httpPlaySessions[new_index] );
                    }

                    if (stat != X_OK) {
                        HttpPlayFree( &httpPlaySessions[new_index] );
                    }
                }
            }
        }
        /* Return the session object address. */
        if (stat == X_OK) {
            *ppNew_httpPlay_session = &(httpPlaySessions[new_index]);
        }
    }

    return stat;

}

PRVFUNC XSTATUS HttpPlayStartPlaying(_in_ HTTPPLAY_SESSION *this)
{

    XSTATUS stat= X_OK;

    /*configuration*/

    /*For HTTP play plugin ,there are HNSP configuring and HNSP Start session calls to be made*/
    /*PANEL_HttpPlayPreConfigure will assign an  entry in cons array.Panel will remain in idle state only*/

    //    stat = PANEL_HttpPlayPreConfigure(E_XCONNID_HTTPPLAY,&(this->conEntry));

    /*Need to free the play session with the same destination locator, before starting the new one */
    stat = HttpPlayFreeFSMs ( &this->dest );

    if (stat == X_OK)
          stat = HttpPlay_HNSMC_CreateSession(this);

    return stat;
}

PRVFUNC XSTATUS HttpPlay_HNSMC_CreateSession(_in_ HTTPPLAY_SESSION *this)
{
    XSTATUS stat = X_OK;
    HNSMC_SSN_CREATE_PARAMS createParams;
    HNSMC_SESSION_HANDLE HNSMC_clnt_ssn_handle;
    HNSM_STATUS hnsm_stat;

    createParams.job_type = HNSMC_JOB_STREAM_FROM_HTTP;
    createParams.ssn_create_params.stream_from_http_ssn_create_params.user_tag = this->session_id;
    createParams.ssn_create_params.stream_from_http_ssn_create_params.content_id = this->content_id;
    createParams.ssn_create_params.stream_from_http_ssn_create_params.listener_cb_func =HttpPlayHSM_EventListener ;
    createParams.ssn_create_params.stream_from_http_ssn_create_params.speed =this->speed;
    createParams.ssn_create_params.stream_from_http_ssn_create_params.position = this->position;
    hnsm_stat = XMW_HNSMC_SessionCreate(&createParams,&HNSMC_clnt_ssn_handle );
    FSM_SetState(this ->fsm, E_HTTPPLAY_INT_ST_HNSP_SESSION_CREATING);

    if (hnsm_stat == HNSM_STATUS_SUCCESS){
        this->hnsm_sessionHandle = HNSMC_clnt_ssn_handle;
        stat = X_OK;
     }
     else
     {
         stat = X_ERROR;
     }
    return stat;


}

PRVFUNC void HttpPlay_HNSMC_StartSession(_in_out_ HTTPPLAY_SESSION *this)
{

    XDEBUG_DEFINE_FUNC("HttpPlay_HNSMC_StartSession")

    HNSMC_SSN_START_PARAMS ssn_start_params;
    XSTATUS stat;
    HNSM_STATUS hsmc_session_stat;

    ssn_start_params.job_type = HNSMC_JOB_STREAM_FROM_HTTP;
    ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.speed = this->speed;
    ssn_start_params.ssn_start_params.stream_from_http_ssn_start_params.position = this->position;

    hsmc_session_stat =  XMW_HNSMC_SessionStart(this->hnsm_sessionHandle,&ssn_start_params);

    if (hsmc_session_stat == HNSM_STATUS_ERROR  )
    {
        /*HNSP session failure,abort the session*/

        /* Issue the error message . */
        stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_ERROR, XTRUE);

        XDEBUG_LOW_REPORT_2(0,"HNSMC_SessionStart hnsm status %d  stat",hsmc_session_stat, stat);

    }

}


PRVFUNC XSTATUS HttpPlayInitializeEntry( _in_ HTTPPLAY_SESSION *this)
/*!<
  \Description: Initializes data for a new playback object.
  \Parameters:
        this - the object to initialize data for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayInitializeEntry")

    XCHAR name_str[20] = "";

    /* set default connection */
    this -> xcon = XCONNECTION_INVALID;
    this -> has_been_stopped                = XFALSE;
    this -> last_xcon_reason = E_REC_ERR_REASON_OKAY;
    this -> stop_mode = PLAYER_STOP_MODE_DEFAULT;;

    sprintf ((char *)name_str, "httpPlay [%d]",this->session_id);

    FSM_SetName (this -> fsm, name_str);

    return X_OK;
}
/*-------------------------

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayFree(_in_ HTTPPLAY_SESSION * this)
/*!<
  \Description: Releases an  entry of playback session.
  \Parameters:
        this - the entry to free.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayFree")

    /* Protect against duplicate counting. */
    if (this->session_id != HTTPPLAY_SESSION_ID_ILLEGAL) {
        httpPlay_num_sessions_in_use--;
    }

    this -> session_id = HTTPPLAY_SESSION_ID_ILLEGAL;

    return X_OK;
}


/*----------------------------------------------------*/
/*              Module locking functions              */
/*----------------------------------------------------*/


PRVFUNC XSTATUS HttpPlayLock(void)
/*!<
  \Description: Locks the play module internal data, using the catalog lock.
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayLock")

    XSTATUS    stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;


    /* Lock the play module. */
    if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
    }

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"HttpPlayLock");
    }
    XDEBUG_ASSERT (stat == X_OK);
    return stat;
}



/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayUnlock(void)
/*!<
  \Description: Unlocks the play module internal data, using the catalog lock, to avoid dead-locks
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlaylock")

    XSTATUS    stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;


    /* Unlock the module data. */
    if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
    }

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"HttpPlayUnlock");
    }
    XDEBUG_ASSERT (stat == X_OK);
    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS HttpPlayStopInternal(_in_  HTTPPLAY_HANDLE httpPlay_handle)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_Stop")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    HTTPPLAY_SESSION        *this = XNULL;   /* playback session object */


    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    /* Fetch the associated Play session object. */
    if (stat == X_OK) {
        stat = HttpPlayGetFromPlayHandle (httpPlay_handle, &this);
    }

    /* Set the reason as "requested". */
    if ((stat==X_OK) && (PVR_IsReasonOK (this->last_xcon_reason) == XTRUE)) {
        this->last_xcon_reason = E_REC_ERR_REASON_REQUESTED;
    }

    /* Send an internal message to initiate the stop process. */
    if (stat == X_OK) {

        /* Issue the ABORT message synchronously. */
        stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_ABORT, XTRUE);

    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    if (stat == X_OK) {
        XDEBUG_MILESTONE_3( 0u,
            "stopped playing  xcon:%d, play handle:0x%x, stat:%d \n",
             this->xcon, httpPlay_handle, stat);
    }
    else {
        XDEBUG_MILESTONE_2( 0u,
            "stopped Play  play handle:0x%x, stat:%d \n",
             httpPlay_handle, stat);
    }

    XDEBUG_HIGH_REPORT_2(0u,"stopped playing , play handle:0x%x, stat:%d \n",    httpPlay_handle, stat);

    return HttpPlayConvertXstatusToPstatus(stat);
}




/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayGetFromPlayHandle( _in_ HTTPPLAY_HANDLE httpPlay_handle,
                                       _out_ HTTPPLAY_SESSION **phttpPlay_session)
/*!<
  \Description: Retrieves a playback sessiop object from external handle.
  \Parameters:
        play_handle     - the external play handle
        ppPlay_session     - the playback session
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayGetFromPlayHandle")

      XSTATUS    stat = X_OK;

    /* Verify input. */
    if ((httpPlay_handle == HTTPPLAY_HANDLE_ILLEGAL) || (phttpPlay_session == XNULL)) {
        stat = X_ERROR;
            }

    if (stat == X_OK) {
        /* Obtain a pointer to the session. */
        *phttpPlay_session = (HTTPPLAY_SESSION *) httpPlay_handle;

        /* Verify and indicate whether the Play handle & session are valid. */

        /* Do this in two steps:
            1. Check that the input handle was legal.
            2. Check that the resulting session ID is legal.
        */

        if ((*phttpPlay_session) -> session_id == HTTPPLAY_SESSION_ID_ILLEGAL) {
            stat = X_ERROR;
        }
    }

    return stat;
}

#if 0
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayFindThisByHNSMCSessionHdl(_in_  HNSMC_SESSION_HANDLE session_handle,
                                        _out_ HTTPPLAY_SESSION **pphttpPlay_session)

{
    XDEBUG_DEFINE_FUNC("HttpPlayFindThisByHNSMCSessionHdl")

    XSTATUS            stat = X_OK;
    XBOOL is_found = XFALSE;  /* whether object was found */
    int                i = 0;

    /* Search for the play object. */
    if (stat == X_OK) {
          for (i = 0; i < HTTPPLAY_MAX_HANDLES_NUM; i++) {
            if (httpPlaySessions[i].hnsm_sessionHandle == session_handle) {
                *pphttpPlay_session = &(httpPlaySessions[i]);
                is_found = XTRUE;
                break;
            }
        }
    }

    /* If not found - set return object to null and return error. */
    if ((stat == X_OK) && (is_found == XFALSE)) {
        *pphttpPlay_session = XNULL;
        stat = HTTPPLAY_ERR_NOT_FOUND;
    }


}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_FindByXcon(_in_  XCONNECTION xcon,
                         _in_  HTTPPLAY_HANDLE prev_httpPlay_handle,
                        _out_ HTTPPLAY_HANDLE * phttpPlay_handle)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_FindByXcon")

        XSTATUS stat = X_OK;
    XSTATUS    lock_stat = X_ERROR;
    E_HTTPPLAY_INT_STATES                   internal_httpPlay_state = E_HTTPPLAY_INT_ST_NULL; /* internal state of current program */
    int                    prev_index = -1;   /* pvr_index of the previous play handle in the array */

    int                    temp_found_index    = -1;  /* pvr_index of the last object found - used when
                                          searching for the first program, since this
                                          should be the program which is in body state
                                          (if there is such a program) */

    int current_index = -1;  /* current pvr_index inspected while searching the array */
    int                    i = 0;

    if (phttpPlay_handle == XNULL) {
        return X_ERROR;
    }

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }



    /* There are two types of searches: a "first search", with no previous play handle,
     * and a "second search", where the previous search result is passed in as
     * prev_play_handle. A second search will match on a play session even if not
     * in running state.  A first search prefers a running play session, but if there
     * is no matching running play session, it will match on a non-running play session.
     */

    /* For a second search, retrieve the pvr_index of the previous handle */
    if ((stat == X_OK) && (prev_httpPlay_handle != HTTPPLAY_HANDLE_ILLEGAL)) {
        stat = HttpPlayGetIndexFromHandle (prev_httpPlay_handle, &prev_index);
    }

    if (stat == X_OK) {

        *phttpPlay_handle = HTTPPLAY_HANDLE_ILLEGAL;

        for (i=0; i < HTTPPLAY_MAX_HANDLES_NUM; i++) {

            /* start searching at the pvr_index past the previous program (zero if this is a "first search") */
            current_index = (i + prev_index + 1) % HTTPPLAY_MAX_HANDLES_NUM;

            /* If the xcon matches a valid entry (in a second search, it matches
               only if it's a different session than the previous one)... */

            if ((httpPlaySessions[current_index].xcon == xcon) &&
                    (httpPlaySessions[current_index].session_id != HTTPPLAY_SESSION_ID_ILLEGAL) &&
                    (current_index != prev_index)){

                stat = HttpPlayGetFSMState (&(httpPlaySessions[current_index]), &internal_httpPlay_state);

                /* if the match is a running play session... */
                if ((stat == X_OK) && (internal_httpPlay_state == E_HTTPPLAY_INT_ST_LIVE_RUNNING)) {
                    /* NOTE: !!! if more than two programs run on the same connection and
                       code is called in a loop then it will run forever. */

                    /* if a first search or a first match: item found, stop search... */
                    /* NOTE: This condition could be removed, since it's always TRUE. */
                    if ((prev_httpPlay_handle == HTTPPLAY_HANDLE_ILLEGAL) || (temp_found_index == -1)) {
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
                    if (prev_httpPlay_handle != HTTPPLAY_HANDLE_ILLEGAL) {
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
            stat = HttpPlayGetPlayHandle (&(httpPlaySessions[temp_found_index]), phttpPlay_handle);
        } else { /* No match: indicate error */
            stat = HTTPPLAY_ERR_NOT_FOUND;
        }
    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
    }

    XDEBUG_HIGH_REPORT_4(0u,"result: xcon: %d, play handle:0x%x, previous play handle:0x%x, stat:%d \n",
            xcon, *phttpPlay_handle, prev_httpPlay_handle, stat);
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayGetIndexFromHandle(_in_ HTTPPLAY_HANDLE httpPlay_handle,
                                       _out_ int *pIndex)
/*!<
  \Description: Returns the pvr_index in the play sessions array matching the given handle.
  \Parameters:
         play_handle - the handle querying for.
        pIndex - the pvr_index which was found.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayGetIndexFromHandle")

    XSTATUS            stat = X_OK;

    HTTPPLAY_SESSION *httpPlay_session;

    stat = HttpPlayGetFromPlayHandle(httpPlay_handle, &httpPlay_session);
    if (stat == X_OK) {
        *pIndex = httpPlay_session - &(httpPlaySessions[0]);
    }

    return stat;
}



/*----------------------------------------------------------------------------*\
  FSM Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayHandleFSMInput(_in_ HTTPPLAY_SESSION * this,
                                     _in_ E_HTTPPLAY_INPUT fsm_input, _in_ XBOOL is_async)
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
    XDEBUG_DEFINE_FUNC("HttpPlayHandleFSMInput")

    XSTATUS stat = X_OK;
    XMSG msg;     /* message to be sent in case of asynchronous handling */

    if (is_async == XTRUE) {
        /* send message to handle state transitions */
          setMsgType(&msg, E_HTTPPLAY_MSG_TYPE_FSM);
        setMsgSessionId(&msg, this -> session_id);
        setMsgFsmInput(&msg, fsm_input);
        stat = HttpPlaySendMessage (&msg);
    } else {
        /* Process the input by the FSM immediately. */
        stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayGetFSMState(_in_ HTTPPLAY_SESSION * this,
                                     _out_ E_HTTPPLAY_INT_STATES *pInternal_httpPlay_state)
/*!<
  \Description: Returns internal state of playback session.
  \Parameters:
        this - the session to query its state.
        pInternal_play_state - the current internal state of the session.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayGetFSMState")

    XSTATUS stat = X_OK;
    XUSHORT short_state = 0; /* the internal state of the session as stored by the FSM module */

    /* get state from the FSM */
    if (stat == X_OK) {
        stat = FSM_GetState (this -> fsm, &short_state);
    }
    /* convert to enum variable size */
    if (stat == X_OK) {
        *pInternal_httpPlay_state = (E_HTTPPLAY_INT_STATES) short_state;
    }

    return stat;
}

/*----------------------------------------*/
/* Message Parsing/Construction functions */
/*----------------------------------------*/


/*----------------------------------------------------------------------------*/
PRVFUNC E_HTTPPLAY_MSG_TYPE getMsgType(XMSG *pMsg) {
/*!<
  \Description: Extracts the message type from a play message.
  \Parameters:
        pMsg - the message.
  \Returns:
        the Play message type from the message.
\*----------------------------------------------------------------------------*/
    return (E_HTTPPLAY_MSG_TYPE) pMsg->HTTPPLAY_MSG_TYPE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgType(XMSG *pMsg, E_HTTPPLAY_MSG_TYPE type) {
/*!<
  \Description: Sets the message type of a message.
  \Parameters:
        pMsg - the message to be sent.
        type - the message type
  \Returns:
        none.
\*----------------------------------------------------------------------------*/
    pMsg->HTTPPLAY_MSG_TYPE = type;
}

/*----------------------------------------------------------------------------*/
PRVFUNC HTTPPLAY_SESSION_ID getMsgSessionId(XMSG *pMsg) {
/*!<
  \Description: Extracts the session Id from a message.
  \Parameters:
        pMsg - the message.
  \Returns:
        the session id.
\*----------------------------------------------------------------------------*/
    return (HTTPPLAY_SESSION_ID) pMsg->HTTPPLAY_MSG_SESSION_ID;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgSessionId(XMSG *pMsg, HTTPPLAY_SESSION_ID session_id) {
/*!<
  \Description: Sets the session Id of a message.
  \Parameters:
        pMsg - the message to be sent.
        session_id - the session id.
  \Returns:
        none.
\*----------------------------------------------------------------------------*/
    pMsg->HTTPPLAY_MSG_SESSION_ID = session_id;
}

/*----------------------------------------------------------------------------*/
PRVFUNC E_HTTPPLAY_INPUT getMsgFsmInput(XMSG *pMsg) {
/*!<
  \Description: Extracts the fsm input from a play message.
  \Parameters:
        pMsg - the message.
  \Returns:
        the fsm input from the message.
\*----------------------------------------------------------------------------*/
    return (E_HTTPPLAY_INPUT) pMsg->HTTPPLAY_MSG_FSM_INPUT;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgFsmInput(XMSG *pMsg, E_HTTPPLAY_INPUT fsm_input) {
/*!<
  \Description: Sets the fsm input of a message.
  \Parameters:
        pMsg - the message to be sent
        fsm_input - the play fsm input
  \Returns:
\*----------------------------------------------------------------------------*/
    pMsg->HTTPPLAY_MSG_FSM_INPUT = fsm_input;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgHNSPSession(XMSG *pMsg, E_HTTPPLAY_HNSP_MSG_TYPE hnspmessage) {
/*!<
  \Description: Sets the fsm input of a message.
  \Parameters:
        pMsg - the message to be sent
        fsm_input - the play fsm input
  \Returns:
\*----------------------------------------------------------------------------*/
    pMsg->HTTPPLAY_MSG_HNSP = hnspmessage;
}

/*----------------------------------------------------------------------------*/
PRVFUNC E_HTTPPLAY_HNSP_MSG_TYPE getHNSPMsgType(XMSG *pMsg) {
/*!<
  \Description: Extracts the hnsp message type received
  \Parameters:
        pMsg - the message.
  \Returns:
        the fsm input from the message.
\*----------------------------------------------------------------------------*/
    return (E_HTTPPLAY_HNSP_MSG_TYPE) pMsg->HTTPPLAY_MSG_HNSP ;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlaySendMessage(_in_  XMSG *pMsg)
/*!<
  \Description: Sends an internal message to the play module.
  \Parameters:
        pMsg - the message to be sent.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlaySendMessage")

    XSTATUS    stat = X_OK;

    /* Add general fields used for all the messages of the play module. */
    pMsg -> XCLASS = PSC_MSG_CLASS;

    /* send the message */
    if (stat == X_OK) {
        stat = XTV_SendMessage (pMsg);
        if (stat == X_OK) {
            httpPlay_sent_int_msg++;  /* Count the internal message as sent. */
        }
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayFindThisBySessionId(_in_  HTTPPLAY_SESSION_ID session_id,
                                        _out_ HTTPPLAY_SESSION **pphttpPlay_session)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayFindThisBySessionId")

        XSTATUS            stat = X_OK;
    XBOOL is_found = XFALSE;  /* whether object was found */
    int                i = 0;

    /* Search for the playback object. */
    if (stat == X_OK) {
          for (i = 0; i < HTTPPLAY_MAX_HANDLES_NUM; i++) {
            if (httpPlaySessions[i].session_id == session_id) {
                *pphttpPlay_session = &(httpPlaySessions[i]);
                is_found = XTRUE;
                break;
            }
        }
    }

    /* If not found - set return object to null and return error. */
    if ((stat == X_OK) && (is_found == XFALSE)) {
        *pphttpPlay_session = XNULL;
        stat = HTTPPLAY_ERR_NOT_FOUND;
    }

        return stat;
}

/*----------------------------------------------------------------------------*\
  Notification handling functions
\*----------------------------------------------------------------------------*/


PRVFUNC XSTATUS HttpPlayHandleHnsmSessionChanges(_in_ HTTPPLAY_SESSION *this,_in_ E_HTTPPLAY_HNSP_MSG_TYPE msgType)

{
    XDEBUG_DEFINE_FUNC("HttpPlayHandleHnsmSessionChanges")
    XSTATUS stat =X_OK;
    PLAYER_SESSION_HANDLE phttpPlay_handle;

    switch (msgType)
    {
        case E_HTTPPLAY_MSG_SESSION_CREATED :
            stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_SESSION_CREATED, XFALSE);
            break;

        case E_HTTPPLAY_MSG_SESSION_STARTED:
            stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_SESSION_STARTED, XFALSE);
            break;

        case E_HTTPPLAY_MSG_SESSION_STOPPED:
            stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_SESSION_STOPPED, XFALSE);
            break;

        case E_HTTPPLAY_MSG_SESSION_DESTROYED:
            stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_SESSION_DESTROYED, XFALSE);
            break;

        case E_HTTPPLAY_MSG_SESSION_RB_STARTED:
            stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_SESSION_RB_SARTED, XFALSE);
            break;

        case E_HTTPPLAY_MSG_SESSION_ERROR:
            stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_SESSION_ERROR, XFALSE);
            break;

        case E_HTTPPLAY_MSG_SESSION_SPEED_CHANGED:
            stat = HttpPlayGetPlayHandle( this, (HTTPPLAY_HANDLE *) &phttpPlay_handle);
            if(stat == X_OK){
                stat = PLAYER_Notify(phttpPlay_handle, this->player_unique_id, PLAYER_EVENT_NOTIFY_PROGRESS, PLAYER_SPEED, this->speed);
            }
            break;
        default:
            break;
    }
    return stat;

}
/*----------------------------------------------------*/
/*             Message handling functions             */
/*----------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayHandleXconnChanged(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData)
/*!<
  \Description: Handles changes to xconnection status:
  \Parameters:
        event - the type of the change.
        pEventData - data of the change
  \Returns:
\*----------------------------------------------------------------------------*/
{
    /*TODO*/
    XSTATUS    stat = X_OK;
    E_HTTPPLAY_INT_STATES internal_httpPlay_state = E_HTTPPLAY_INT_ST_NULL;
    int                    i = 0;
    HTTPPLAY_SESSION        *xcon_httpPlay_session    = XNULL;
    PLAYER_SESSION_HANDLE phttpPlay_handle;

    XDEBUG_DEFINE_FUNC("HttpPlayHandleXconnChanged");

    XDEBUG_HIGH_REPORT_2(0u,"HttpPlayHandleXconnChanged xconn %u event %u",pEventData->xcon_data.xcon, event);

    /* Find all the Play sessions on the Xconnection. */
    for (i=0; i < HTTPPLAY_MAX_HANDLES_NUM; i++)
    {

        /*Event E_PSC_EVENT_HTTPPLAY_HNSP_SESSION_CREATED is based on the hnsp
          session handle and we ahve to search in session for matching hsnp session handle*/


        /* If the Xconnection matches ... */
        if ((httpPlaySessions[i].session_id != HTTPPLAY_SESSION_ID_ILLEGAL) &&
                (httpPlaySessions[i].xcon == pEventData -> xcon_data.xcon))
        {

            if (stat == X_OK)
            {
                stat = HttpPlayGetFSMState (&(httpPlaySessions[i]), &internal_httpPlay_state);
                if (stat == X_OK){
                    XDEBUG_HIGH_REPORT_4(0u,"HttpPlayHandleXconnChanged session %u httpPlay_state %u xconn %u event %u",httpPlaySessions[i].session_id, internal_httpPlay_state, pEventData->xcon_data.xcon, event);
                }
                else{
                    XDEBUG_HIGH_REPORT_3(0u,"HttpPlayHandleXconnChanged session %u state Failed xconn %u event %u",httpPlaySessions[i].session_id, pEventData->xcon_data.xcon, event);
                }

            }

            xcon_httpPlay_session = &(httpPlaySessions[i]);
            stat = HttpPlayGetPlayHandle(&(httpPlaySessions[i]),
                    (HTTPPLAY_HANDLE*)&phttpPlay_handle);

            XDEBUG_ASSERT (stat == X_OK);
            switch (event) {

                case E_PSC_EVENT_XCON_HTTPPLAY_START:
                    /* Asynchronous start */
                    stat =  HttpPlayHandleFSMInput (xcon_httpPlay_session,
                            E_HTTPPLAY_INP_RUNNING,
                            XTRUE);
                    break;

                case  E_PSC_EVENT_XCON_HTTPPLAY_STOPPED:
                    {

                        /* If stop was not requested set reason to "error" */
                        if ((PVR_IsReasonOK (httpPlaySessions[i].last_xcon_reason) == XTRUE) &&
                                (httpPlaySessions[i].last_xcon_reason != E_REC_ERR_REASON_REQUESTED))
                        {
                            httpPlaySessions[i].last_xcon_reason = E_XREC_ERR_REASON_UNKNOWN;
                        }
                        /* Assert a precondition: the current state is WAIT_STOP. */
                        stat = HttpPlayGetFSMState (&(httpPlaySessions[i]), &internal_httpPlay_state);
                        XDEBUG_ASSERT ((stat == X_OK) && (internal_httpPlay_state == E_HTTPPLAY_INT_ST_WAIT_STOP));
                        /* Asynchronous final stop */
                        stat = PLAYER_Notify(phttpPlay_handle,
                                httpPlaySessions[i].player_unique_id,
                                PLAYER_EVENT_STATE_CHANGED,
                                PLAYER_SESSION_STATE_STOPPING,
                                RecordToPlayerReason(httpPlaySessions[i].last_xcon_reason));

                        /* Asynchronous final stop */
                        stat = HttpPlayHandleFSMInput (xcon_httpPlay_session, E_HTTPPLAY_INP_STOPPED, XTRUE);
                    }
                    break;

                case  E_PSC_EVENT_XCON_HTTPPLAY_CREATED:
                    stat = PLAYER_Notify(phttpPlay_handle,
                            httpPlaySessions[i].player_unique_id,
                            PLAYER_EVENT_STATE_CHANGED,
                            PLAYER_SESSION_STATE_STARTING,0);

                    break;
                case  E_PSC_EVENT_XCON_HTTPPLAY_DESTROYED:

                    /* Asynchronous release */
                    stat = HttpPlayHandleFSMInput (xcon_httpPlay_session,
                            E_HTTPPLAY_INP_RELEASED, XTRUE);

                    break;
                case  E_PSC_EVENT_XCON_HTTPPLAY_WARNING:
                    /* Set warning reason. */
                    stat = PLAYER_Notify(phttpPlay_handle,
                            httpPlaySessions[i].player_unique_id,
                            PLAYER_EVENT_NOTIFY_WARNING,
                            (PLAYER_ERROR_REASON)pEventData ->xcon_data.extra,
                            0);
                    break;
                case  E_PSC_EVENT_XCON_HTTPPLAY_EOF:
                    stat = PLAYER_Notify(phttpPlay_handle,
                            httpPlaySessions[i].player_unique_id,
                            PLAYER_EVENT_NOTIFY_PROGRESS,
                            PLAYER_OFFSET_END,
                            0);
                    break;

                case  E_PSC_EVENT_XCON_HTTPPLAY_BOF:
                    stat = PLAYER_Notify(phttpPlay_handle,
                            httpPlaySessions[i].player_unique_id,
                            PLAYER_EVENT_NOTIFY_PROGRESS,
                            PLAYER_OFFSET_BEGINNING,
                            0);
                    break;

                case E_PSC_EVENT_XCON_HTTPPLAY_SPEED_CHANGED:
                    /* <TO DO> PVR LED handling for IPC & also speed change notification to application*/
                    break;

                case  E_PSC_EVENT_XCON_HTTPPLAY_ERROR:
                    if(stat == X_OK){

                        /* Asynchronous error handling */
                        httpPlaySessions[i].last_xcon_reason = (XRECORD_REASON) pEventData ->xcon_data.extra;
                        stat = PLAYER_Notify(phttpPlay_handle,
                                httpPlaySessions[i].player_unique_id,
                                PLAYER_EVENT_NOTIFY_WARNING,
                                PLAYER_SESSION_STATE_FATAL,
                                (PLAYER_ERROR_REASON)(pEventData ->xcon_data.extra));

                    }
                    stat = HttpPlayHandleFSMInput (xcon_httpPlay_session, E_HTTPPLAY_INP_ERROR, XTRUE);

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
PRVFUNC XSTATUS HttpPlayNotifyWarning(_in_out_ HTTPPLAY_SESSION *this,
                                        PLAYER_ERROR_REASON reason)
/*!<
  \Description: Handles warning on xconnection.
  \Parameters:
              this - the transcode session.
              reason - warning reason
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayHandleWarning")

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
PRVFUNC XSTATUS HttpPlayGetPlayHandle( _in_ HTTPPLAY_SESSION * this,
                                        _out_ HTTPPLAY_HANDLE *phttpPlay_handle)
/*!<
  \Description: Returns the external handle of a playback session.
  \Parameters:
        this - the session to get handle for.
        pPlay_handle - the external playback handle.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayGetPlayHandle")

    XSTATUS    stat = X_OK;

    if (this != XNULL) {
        *phttpPlay_handle = (HTTPPLAY_HANDLE) this;
    } else {
        *phttpPlay_handle = HTTPPLAY_HANDLE_ILLEGAL;
        stat = X_ERROR;
    }

    return stat;
}

#if 0
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlaySendNotify(    _in_ HTTPPLAY_SESSION *this,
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
    XDEBUG_DEFINE_FUNC("HttpPlaySendNotify")

    XSTATUS stat = X_OK;
    PSC_EVENT_DATA event_data; /* data related to the notification */


    event_data.play_record_data.xcon = this -> xcon;
    event_data.play_record_data.prog_id = this -> prog_id;
    event_data.play_record_data.is_another_on_xcon = is_another_on_xcon;
    stat = XTV_Notify (psc_event, &event_data);

    return stat;
}
#endif
PRVFUNC XSTATUS HttpPlayGetPlayState(HTTPPLAY_SESSION *this, _out_ HTTPPLAY_STATE *pPlay_state)
{
    XDEBUG_DEFINE_FUNC("HttpPlayGetPlayState")

    XSTATUS    stat = X_OK;
    E_HTTPPLAY_INT_STATES internal_play_state;

    *pPlay_state = E_HTTPPLAY_STATE_UNDEF;

    /* Get external state according to internal state. */
    HttpPlayGetFSMState (this, &internal_play_state);

    /*TODO*/

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_GetHandles(_in_  XULONG max_num,
                                     _out_ HTTPPLAY_HANDLE * phttpPlay_handles,
                                     _out_ XULONG *pNum_handles)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_GetHandles")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    int i = 0;
    *pNum_handles = 0;

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    /* Iterate through sessions data structure to find all valid entries. */
    for (i = 0; (stat == X_OK) && (i < HTTPPLAY_MAX_HANDLES_NUM); i++) {
        if (httpPlaySessions[i].session_id != HTTPPLAY_SESSION_ID_ILLEGAL) {
            /* If past the size limit - stop and return error. */
            if (*pNum_handles >=  max_num) {
                stat = XSTATUS_ERROR;
                break;
            }

            /* Place the valid playback handle in the return array */
            stat = HttpPlayGetPlayHandle (&(httpPlaySessions[i]), &(phttpPlay_handles[*pNum_handles]));
            if (stat == X_OK) {
                (*pNum_handles)++;
            }
        }
    }

    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
    }

    return stat;
}

#if 0
PRVFUNC XSTATUS HttpPlayIsExistAnotherXcon(_in_ HTTPPLAY_SESSION *this,
                                        _in_ XBOOL is_check_stopped,
                                        _out_ XBOOL *pIs_another_xcon )
/*!<
  \Description: Returns whether there is another recording program with the same xconnection.
  \Parameters:
         this - the program querying for.
        is_check_stopped - whether to include in the search entries which have already been stopped
        pIs_another_xcon - whether there is another program with the same xconnection.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    /* NOTE: lock has not been done here - it will be done by the calling function */
    XDEBUG_DEFINE_FUNC("HttpPlayIsExistAnotherXcon")

    XSTATUS stat = X_OK;
    int i = 0;

    *pIs_another_xcon = XFALSE;

    for (i=0; i < HTTPPLAY_MAX_HANDLES_NUM; i++) {
        if ((httpPlaySessions[i].session_id != HTTPPLAY_SESSION_ID_ILLEGAL) &&
            (httpPlaySessions[i].session_id != this -> session_id) &&
            (httpPlaySessions[i].xcon == this -> xcon) &&
            ((is_check_stopped == XFALSE) || (httpPlaySessions[i].has_been_stopped == XFALSE))) {
            *pIs_another_xcon = XTRUE;
            break;
        }
    }

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS HttpPlay_GetXcon(_in_  HTTPPLAY_HANDLE httpPlay_handle,
                               _out_ XCONNECTION *pXcon)
{
    XDEBUG_DEFINE_FUNC("HttpPlayGetXcon")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    HTTPPLAY_SESSION *this = XNULL;   /* playback session object */

    *pXcon = XCONNECTION_INVALID;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    /* Fetch the associated play session object. */
    if (stat == X_OK) {
        stat = HttpPlayGetFromPlayHandle (httpPlay_handle, &this);
    }

    /* Retrieve the XConnection. */
    if (stat == X_OK) {
        *pXcon = this ->xcon;
    }

    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    return stat;
}
#endif

/*========================================================================*/
PUBFUNC XSTATUS HttpPlay_GetHNSPSessionHdl(HTTPPLAY_HANDLE httpPlay_handle,
                               _out_ XULONG *pSessionHdl)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_GetHNSPSessionHdl")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    HTTPPLAY_SESSION *this = XNULL;   /* playback session object */


    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    /* Fetch the associated play session object. */
    if (stat == X_OK) {
        stat = HttpPlayGetFromPlayHandle (httpPlay_handle, &this);
    }

    /* Retrieve the XConnection. */
    if (stat == X_OK) {
        *pSessionHdl = this ->hnsm_sessionHandle;
    }

    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    return stat;

}
/*========================================================================*/
PUBFUNC XSTATUS HttpPlay_GetHNSPConnnectionID(HTTPPLAY_HANDLE httpPlay_handle,
                               _out_ XLONG *pConnectionID)
{


    XDEBUG_DEFINE_FUNC("HttpPlay_GetHNSPSessionHdl")

    XSTATUS stat = X_OK;
      XSTATUS    lock_stat = X_ERROR;
    HTTPPLAY_SESSION *this = XNULL;   /* playback session object */


    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    /* Fetch the associated play session object. */
    if (stat == X_OK) {
        stat = HttpPlayGetFromPlayHandle (httpPlay_handle, &this);
    }

    /* Retrieve the XConnection. */
    if (stat == X_OK) {
        *pConnectionID = this ->hnspconnectionID;
    }

    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    return stat;

}

PUBFUNC XSTATUS HttpPlay_GetHNSPContentType(HTTPPLAY_HANDLE httpPlay_handle,
                               _out_ XCON_CONTENT_TYPE *pContentType)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_GetHNSPContentType")
    XSTATUS stat = X_OK;
    XSTATUS    lock_stat = X_ERROR;
    HTTPPLAY_SESSION *this = XNULL;   /* playback session object */
    CU_CONTENT_TYPE c_type;

    *pContentType = CONTENT_TYPE_LAST;

    /* lock the play module data */
    if (stat == X_OK) {
        lock_stat = HttpPlayLock ();
        stat = lock_stat;
    }

    /* Fetch the associated play session object. */
    if (stat == X_OK) {
        stat = HttpPlayGetFromPlayHandle (httpPlay_handle, &this);
    }

    if (stat == X_OK) {
        stat = CU_GetContentType(this->content_id, &c_type);
        XDEBUG_LOW_REPORT_3 (0u, "content_id:%s stat:%d c_type:%d", this->content_id, stat, c_type );
    }

    if (stat == X_OK) {
        if(c_type == CU_CONTENT_TYPE_PVR)
        {
            *pContentType = CONTENT_TYPE_EBR; /* Recorded content streaming */
        }
        else if(c_type == CU_CONTENT_TYPE_SERVICE)
        {
            if (this->is_rb == XTRUE)
            {
                *pContentType = CONTENT_TYPE_RB; /* Rb streaming */
            }
            else
            {
                *pContentType = CONTENT_TYPE_LIVE; /* Live streaming */
            }
            /* Need to add new check for rb streaming*/
        }
    }
    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = HttpPlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayGetStateStr(_in_ HTTPPLAY_STATE  httpPlay_state, _out_ char *state_str)
/*!<
  \Description: Converts a playback state to a string (for debug purposes).
  \Parameters:
         play_state - playback state.
        state_str - string describing that state
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayGetStateStr")

    XSTATUS stat = X_OK;

    switch (httpPlay_state) {

        case E_HTTPPLAY_STATE_UNDEF:
            strncpy (state_str, "E_HTTPPLAY_STATE_UNDEF", MAX_STATE_STRING_LEN);
            break;

        case E_HTTPPLAY_STATE_STARTING:
            strncpy (state_str, "E_HTTPPLAY_STATE_STARTING", MAX_STATE_STRING_LEN);
            break;

        case E_HTTPPLAY_STATE_RUNNING:
            strncpy (state_str, "E_HTTPPLAY_STATE_RUNNING", MAX_STATE_STRING_LEN);
            break;

        case E_HTTPPLAY_STATE_STOPPING:
            strncpy (state_str, "E_HTTPPLAY_STATE_STOPPING", MAX_STATE_STRING_LEN);
            break;

        case E_HTTPPLAY_STATE_STOPPED:
            strncpy (state_str, "E_HTTPPLAY_STATE_STOPPED", MAX_STATE_STRING_LEN);
            break;

        case E_HTTPPLAY_STATE_LAST:
            strncpy (state_str, "E_HTTPPLAY_STATE_LAST", MAX_STATE_STRING_LEN);
            break;

        default:
            strncpy (state_str, "", MAX_STATE_STRING_LEN);
            break;
    }

    REMOVE_UNUSED_FUNCTION_WARNING(HttpPlayGetStateStr);

    return stat;
}

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  State transition functions
\*----------------------------------------------------------------------------*/

PRVFUNC void HttpPlayHNSMSessionCreated(_in_out_ HTTPPLAY_SESSION *this)
{

    /*Here wait for Session Created callback,con is not yet running*/

    /*Got a session created callback*/
    /*Initiate Session start for HNSP*/

     HttpPlay_HNSMC_StartSession(this);
}

PRVFUNC void HttpPlayHNSMSessionStarted(_in_out_ HTTPPLAY_SESSION *this)
    /*!<
      \Description: Handles entering the session started state:
                    - Needs to configure and xcon, On sucess, allows run, and moves to RUN state
      \Parameters:
            this - the http play session which was waiting for its associated Xconnection to run.
      \Returns:
    \*----------------------------------------------------------------------------*/
{

      XSTATUS stat= X_OK;
      HNSMC_PARAMETER hnsmc_params;

      stat= PANEL_HttpPlayConfigure(E_XCONNID_HTTPPLAY,
                                       &(this->src),
                                       &(this->dest),
                                       this->hnsm_sessionHandle,
                                       this->speed,
                                       &(this->xcon));

     if (stat == X_OK) {
         hnsmc_params.hnsmc_param_type = HNSMC_PARAMETER_TYPE_XCONN_ID;
         hnsmc_params.hnsmc_param_value.int_value = this->xcon;

         /*Set the session handle and xcon to the HSMC*/
         (void)XMW_HNSMC_SetSessionParams(this->hnsm_sessionHandle,(XULONG)1,&hnsmc_params);

        stat = PANEL_AllowRun (this->xcon);

      }


     if (stat == X_OK) {
        /* Generate a synchronous FSM event to begin the transfer . */
        stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_RUN, XFALSE);

     }

}

/*----------------------------------------------------------------------------*/
PRVFUNC void HttpPlayWaitRunState(_in_out_ HTTPPLAY_SESSION *this)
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
    XDEBUG_DEFINE_FUNC("HttpPlayWaitRunState")

    XSTATUS stat = X_OK;
    PANEL_XCON_STATUS con_status = PANEL_XCON_STATUS_UNDEFINED; /* status of the current playing connection */

    /* if the connection is already running - go to the next state synchronously*/
    if (stat == X_OK) {
        stat = PANEL_GetXConStatus(this -> xcon, &con_status);
    }

    XDEBUG_HIGH_REPORT_2(0u,"current conn status con_status:%d, stat:%d \n",
         con_status, stat);
    EXIT_ON_ERROR;

    switch (con_status) {
        case PANEL_XCON_STATUS_CONFIGURING:
        case PANEL_XCON_STATUS_CONFIGURED:
        case PANEL_XCON_STATUS_ACTIVATING:
            /* Do nothing but wait for connection to start. */
            break;
        case PANEL_XCON_STATUS_ACTIVE:
            /* If connection is already running then move to running state synchronously. */
            stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_RUNNING, XFALSE);
            break;
        case PANEL_XCON_STATUS_STOPPING:
            /* If connection is already stopping then move to wait stopping state synchronously. */
            stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_ABORT, XFALSE);
            break;
        case PANEL_XCON_STATUS_STOPPED:
        case PANEL_XCON_STATUS_RELEASING:
            /* If connection is already stopped then move to stopped state synchronously. */
            stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_STOPPED, XFALSE);
            break;
        default:
            XDEBUG_ASSERT_ZERO ("Unknown conn state");
            break;
    }

    return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void HttpPlayRunningState(_in_out_ HTTPPLAY_SESSION *this)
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
    XDEBUG_DEFINE_FUNC("HttpPlayRunningState")

    XSTATUS stat = X_OK;
    HTTPPLAY_HANDLE httpPlay_handle;

    if (stat==X_OK) {
        stat = HttpPlayGetPlayHandle(this,(HTTPPLAY_HANDLE*)&httpPlay_handle);

        if(stat == X_OK)
        (void)PLAYER_Notify(httpPlay_handle,this->player_unique_id,
                             PLAYER_EVENT_STATE_CHANGED,
                             PLAYER_SESSION_STATE_RUNNING,0);
        XDEBUG_MILESTONE_2( 0u,
             "E_XPVR_NOTIFY_START_PLAY , xcon:%d, reason:%d\n",
              this ->xcon, this ->last_xcon_reason);

    }
    return;
}
/*----------------------------------------------------------------------------*/
PRVFUNC void HttpPlayWaitStopState(_in_out_ HTTPPLAY_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the wait stop state:
                - stop the xconnection or move to the stop state immediately.
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayWaitStopState")

    XSTATUS stat = X_OK;

    /* perform the actions that need to be done before a program is stopped ,if any */
    //stat = HttpPlayPrepareToStop(this);

    EXIT_ON_ERROR;

    /* Mark that we are stopping, not starting. */
    this ->has_been_stopped = XTRUE;

    /* Last playback on the xconnection - call the PANEL for stop. */
    stat = PANEL_Stop (this->xcon, this ->stop_mode);

    if(XSTATUS_ERROR==stat)
    {
        /*NOTE: Error encountered before configuring xconnection itself */
        /* So move the next state immediately */
        stat = HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_STOPPED, XTRUE);
    }


    XDEBUG_HIGH_REPORT_2(0u,"after calling panel stop xcon:%d, stat:%d \n", this -> xcon, stat);


    EXIT_ON_ERROR;

    return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void HttpPlayWaitReleaseState(_in_out_ HTTPPLAY_SESSION *this)
/*!<
  \Description: Handles entering the wait released state:
                - if this is the last playback on the xconnection - request release.
  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayWaitReleaseState")

    XSTATUS stat = X_OK;


    /* If this is the last event on the xconnection then permit the xconnection's release. */

    stat = PANEL_AllowRelease (this -> xcon);
    if (stat != X_OK){
            HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_RELEASED, XTRUE);
     }
}
/*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC void HttpPlayHNSMSessionStop(_in_out_ HTTPPLAY_SESSION *this)
/*!<
  \Description: Handles a playback which has ended:
                - send message to client.
                 - update catalog

  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    /*Call HNSM API to stop the HNSM session*/

    XDEBUG_DEFINE_FUNC("HttpPlayHNSMSessionStop")

    HNSM_STATUS hsmc_session_stat;

    hsmc_session_stat = XMW_HNSMC_SessionStop(this->hnsm_sessionHandle);


    if (hsmc_session_stat == HNSM_STATUS_ERROR  )
    {
        /*HNSP session failure,abort the session*/

        /* Issue the error message . */
        /*TODO*/

        /* Generate a synchronous FSM event to begin the transfer . */
        (void) HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_SESSION_ERROR, XFALSE);

        /*lets free the play session and finish*/

        XDEBUG_LOW_REPORT_1(0,"HttpPlayHNSMSessionStop failed %d ",hsmc_session_stat);
    }

}




/*----------------------------------------------------------------------------*/
PRVFUNC void HttpPlayHNSMSessionDestroy(_in_out_ HTTPPLAY_SESSION *this)
/*!<
  \Description: Handles a playback which has ended:
                - send message to client.
                 - update catalog

  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    /*Call HNSM API to stop the HNSM session*/

    XDEBUG_DEFINE_FUNC("HttpPlayHNSMSessionDestroy")

    HNSM_STATUS hsmc_session_stat;

    hsmc_session_stat = XMW_HNSMC_SessionDestroy(this->hnsm_sessionHandle);

    if (hsmc_session_stat == HNSM_STATUS_ERROR  )
    {
        /*HNSP session failure,abort the session*/

        /* Issue the error message . */
        /*TODO*/
        /* Generate a synchronous FSM event to begin the transfer . */
        (void)HttpPlayHandleFSMInput (this, E_HTTPPLAY_INP_SESSION_ERROR, XFALSE);

        XDEBUG_LOW_REPORT_1(0,"HttpPlayHNSMSessionStop failed %d ",hsmc_session_stat);
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC void HttpPlayHandleEnded(_in_out_ HTTPPLAY_SESSION *this)
/*!<
  \Description: Handles a playback which has ended:
                - send message to client.
                 - update catalog

  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{

    XSTATUS stat =X_OK;
    HTTPPLAY_HANDLE httpPlay_handle;

    stat = HttpPlayGetPlayHandle(this,(HTTPPLAY_HANDLE*)&httpPlay_handle);

    if(stat == X_OK)
        stat = PLAYER_Notify(httpPlay_handle,this->player_unique_id,
                                PLAYER_EVENT_STATE_CHANGED,
                                PLAYER_SESSION_STATE_NONE,
                                RecordToPlayerReason(this->last_xcon_reason));

    /* release the entry - to be reused */
        HttpPlayFree (this);
}


/*----------------------------------------------------------------------------*/
PRVFUNC void HttpPlayHandleFatalError(_in_out_ HTTPPLAY_SESSION *this)
/*!<
  \Description: Handles fatal error:


  \Parameters:
        this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{

    XSTATUS stat =X_OK;
    HTTPPLAY_HANDLE httpPlay_handle;

    stat = HttpPlayGetPlayHandle(this,(HTTPPLAY_HANDLE*)&httpPlay_handle);

    if(stat == X_OK)

        stat = PLAYER_Notify(httpPlay_handle,this->player_unique_id,
                                PLAYER_EVENT_STATE_CHANGED,
                                PLAYER_SESSION_STATE_FATAL,
                                RecordToPlayerReason(this->last_xcon_reason));
}

PRVFUNC STATUS HttpPlayConvertXstatusToPstatus(XSTATUS stat)
/*!<
  \Description: Converts XSTATUS to STATUS
  \Parameters:
         Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayConvertXstatusToPstatus")
    STATUS Playerstat = PLAYER_STATUS_OK;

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


/*----------------------------------------------------------------------------*/
PRVFUNC PLAYER_ERROR_REASON RecordToPlayerReason(XRECORD_REASON rReason)
/*!<
  \Description: Converts record reason to player reason
  \Parameters:
          rReason - Record reason.
  \Returns: PLAYER_ERROR_REASON.
\*----------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("RecordToPlayerReason")
    PLAYER_ERROR_REASON pReason = PLAYER_ERROR_REASON_UNKNOWN;

    switch(rReason)
    {
        case E_XREC_ERR_REASON_REQUESTED:
            pReason = PLAYER_ERROR_REASON_USER_REQUESTED;
            break;
       /* case E_XREC_ERR_REASON_NO_DISK:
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

        case E_XREC_ERR_REASON_MGW_NOT_RESPONDING:
            pReason = PLAYER_ERROR_REASON_MGW_NOT_RESPONDING;
            break;

        case E_XREC_ERR_REASON_MGW_MAX_CONNECTIONS_REACHED:
            pReason = PLAYER_ERROR_REASON_MGW_MAX_CONNECTIONS_REACHED;
            break;

        case E_XREC_ERR_REASON_MGW_COMMUNICATION_ERROR:
            pReason = PLAYER_ERROR_REASON_MGW_COMMUNICATION_ERROR;
            break;

        case E_XREC_ERR_REASON_MGW_READ_ERROR:
            pReason = PLAYER_ERROR_REASON_MGW_READ_DELAY_ERROR;
            break;

        default:
            pReason = PLAYER_ERROR_REASON_UNKNOWN;
    }
    return pReason;

}


/*HNSM event listeners can be here only*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS HttpPlayFreeFSMs(_in_ XLOCATOR *pDest)
/*!<
  \Description: This function is free a Live FSMs per this destination
  \Parameters:
      \- pDest : pointer to destination. If XNULL -- all existing are true.
      \- free_case : case of states for free
      \- pExclude_this : pointer to LIVE_STORE. exclude this store.
      \- pExclude_parent : pointer to parent LIVE_STORE. exclude this store.
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("HttpPlayFreeFSMs")
    XSTATUS     stat=X_OK;
    XUSHORT     i;
    XBOOL       is_same;

    XDEBUG_HIGH_REPORT_0(0u,": HttpPlayFreeFSMs");

    for( i = 0 ; i < HTTPPLAY_MAX_HANDLES_NUM; i++ )
    {

        if (httpPlaySessions[i].session_id != HTTPPLAY_SESSION_ID_ILLEGAL) {
            /* check pDest */
            /* If( XNULL == pDest ) -- all existing are true!!! */
            if( XNULL != pDest )
            {

                stat = XMW_LOCATOR_IsSame( pDest, &httpPlaySessions[ i ].dest, &is_same );
                if( XTRUE != is_same )
                    continue;
            }
        }
        else
            continue;


        if(( X_OK == stat ) && (httpPlaySessions[i].has_been_stopped == XFALSE))
        {
            /* send message */
            stat = HttpPlayHandleFSMInput(&(httpPlaySessions[i]), E_HTTPPLAY_INP_ABORT, XFALSE);
        }
    }
    if( 0 == i )
    {
        XDEBUG_HIGH_REPORT_0(0u, "No other play is required to be stopped" );
    }

    return stat;
}

void  HttpPlayHSM_EventListener(HNSMC_SESSION_HANDLE session_handle,
                                HNSMC_EVENT_PAYLOAD *payload)

{
    XDEBUG_DEFINE_FUNC("XHSM_EventListner")

    XSTATUS stat = X_ERROR;
    XMSG msg;     /* message to be sent in case of asynchronous handling */
    E_HTTPPLAY_HNSP_MSG_TYPE hnsp_msg_type;
    MW_IP_PROGRAM_REF ip_prog_ref;
    HTTPPLAY_SESSION *this = XNULL; /* Play session to receive the message */
    E_HTTPPLAY_INT_STATES Internal_httpPlay_state;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
     XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
    XDEBUG_HIGH_REPORT_1(0u,"XHSM_EventListner called. session_handle:%u",session_handle);
    stat = HttpPlayFindThisBySessionId (payload->user_tag, &this);
    if (stat == X_OK)
    {
        stat = HttpPlayGetFSMState(this, &Internal_httpPlay_state);
        if (stat == X_OK){
            XDEBUG_HIGH_REPORT_4(0u,"XHSM_EventListner session %u httpPlay_state %u event %u hnsm_status %u",this->session_id,Internal_httpPlay_state, payload->event, payload->hnsm_status);
        }
        else{
            XDEBUG_HIGH_REPORT_3(0u,"XHSM_EventListner session %u httpPlay_state failed event %u hnsm_status %u",this->session_id,payload->event, payload->hnsm_status);
        }
    }


    switch (payload->event)
    {
        case HNSMC_EVENT_SESSION_CREATED:

        if (payload->hnsm_status ==  HNSM_STATUS_SUCCESS)
        {
            /*Here we get the*/
            hnsp_msg_type = E_HTTPPLAY_MSG_SESSION_CREATED;

            memcpy(ip_prog_ref.data.uri,payload->event_payload.hnsmc_ssn_created_pl.gateway_content_URI,
                    strlen((char *)payload->event_payload.hnsmc_ssn_created_pl.gateway_content_URI) + 1);
            ip_prog_ref.tag = XLOCATOR_TYPE_IP_PROGRAM_URI;
            stat = HttpPlayFindThisBySessionId (payload->user_tag, &this);
            /*Find the session by session id */
            /*Create the ip locator from the gateway content_URI*/

            if (stat == X_OK)
            {
                this->hnspconnectionID = payload->event_payload.hnsmc_ssn_created_pl.connectionID;

                stat = XMW_LOCATOR_MakeIpProgram(ip_prog_ref,&(this->src));
                TYPE2STR_EAPI_XLOCATOR(&(this->src),src_str);
                XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeIpProgram. status:%d, src:%s", stat, src_str);
            }

            else stat = X_ERROR;
        }
        break;
        case  HNSMC_EVENT_SESSION_STARTED:

            if (payload->hnsm_status == HNSM_STATUS_SUCCESS)
            {
                hnsp_msg_type = E_HTTPPLAY_MSG_SESSION_STARTED;
                stat = X_OK;
            }
            break;
        case  HNSMC_EVENT_SESSION_STOPPED:
            if (payload->hnsm_status == HNSM_STATUS_SUCCESS)
            {
                hnsp_msg_type = E_HTTPPLAY_MSG_SESSION_STOPPED;
                stat = X_OK;
            }
            break;
        case    HNSMC_EVENT_SESSION_DESTROYED:
            if (payload->hnsm_status == HNSM_STATUS_SUCCESS)
            {
                hnsp_msg_type = E_HTTPPLAY_MSG_SESSION_DESTROYED;
                stat = X_OK;
            }
            break;

        case HNSMC_EVENT_SESSION_ERROR:
            stat = HttpPlayFindThisBySessionId (payload->user_tag, &this);
            if(stat==X_OK)
            {
                this->last_xcon_reason = HNSMSessionErrorToRecordReason(payload->event_payload.hnsmc_ssn_error_pl.ssn_error_reason_code);
            }
            /* Release the semaphore acquired in HttpPlay_GetPosition API, to unblock upper layer */
            if (X_NDS_OS_STATUS_OK != X_NDS_OS_ReleaseSemaphore(this->sync_position_sem))
            {
                XDEBUG_HIGH_REPORT_0(0u, "X_NDS_OS_ReleaseSemaphore Failed !!!" );
            }

            hnsp_msg_type = E_HTTPPLAY_MSG_SESSION_ERROR;
            break;

            case HNSMC_EVENT_SESSION_RB_STARTED:
            if (payload->hnsm_status == HNSM_STATUS_SUCCESS)
            {
                hnsp_msg_type = E_HTTPPLAY_MSG_SESSION_RB_STARTED;
                stat = X_OK;
            }
            break;
        case HNSMC_EVENT_SESSION_PLAY_SPEED:
            if ( payload->hnsm_status == HNSM_STATUS_SUCCESS )
            {
                hnsp_msg_type = E_HTTPPLAY_MSG_SESSION_SPEED_CHANGED;
                stat = X_OK;
            }
            break;

         case HNSMC_EVENT_SESSION_PLAY_POSITION_RETRIEVED:
            if (payload->hnsm_status == HNSM_STATUS_SUCCESS)
            {
                if(stat == X_OK)
                {
                    this->position = payload->event_payload.hnsmc_ssn_avt_pl.position;
                    this->duration = payload->event_payload.hnsmc_ssn_avt_pl.duration;
                }
            }
            else if (payload->hnsm_status == HNSM_STATUS_ERROR)
            {
                if (payload->event_payload.hnsmc_ssn_avt_pl.error == HNSMC_GET_PLAYBACKINFO_ACTION_ERROR_TIMEOUT)
                {
                    XDEBUG_HIGH_REPORT_0(0u, "Time out occurs for getposition action request" );
                }
                else if(payload->event_payload.hnsmc_ssn_avt_pl.error == HNSMC_GET_PLAYBACKINFO_ACTION_ERROR_UPNP)
                {
                    XDEBUG_HIGH_REPORT_0(0u, "UPNP error for getposition action request" );
                }
            }
            /* Release the semaphore acquired in HttpPlay_GetPosition API, to unblock upper layer for success/fail both */
            if (X_NDS_OS_STATUS_OK != X_NDS_OS_ReleaseSemaphore(this->sync_position_sem))
            {
                XDEBUG_HIGH_REPORT_0(0u, "X_NDS_OS_ReleaseSemaphore Failed !!!" );
            }
            /* No need to propagate message */
            stat = X_ERROR;
            break;
        default:
            stat = X_ERROR;
            /*TODO*/
    }

    if (stat == X_OK)
    {
        setMsgType(&msg, E_HTTPPLAY_MSG_TYPE_HNSP);
        setMsgSessionId(&msg, payload->user_tag);
        setMsgHNSPSession(&msg,hnsp_msg_type);
        stat = HttpPlaySendMessage (&msg);

    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC XRECORD_REASON HNSMSessionErrorToRecordReason(HNSMC_SESSION_ERROR hError)
/*!<
  \Description: Converts HNSM Session Error to Record Reason.
  \Parameters:
         hError -HNSMC_SESSION_ERROR .
  \Returns: XRECORD_REASON.
\*----------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("HNSMSessionErrorToRecordReason")
    XRECORD_REASON rReason = E_XREC_ERR_REASON_UNKNOWN;

    switch(hError)
    {
        case HNSMC_SESSION_ERROR_MGW_NOT_RESPONDING:
            rReason = E_XREC_ERR_REASON_MGW_NOT_RESPONDING;
            break;

        case HNSMC_SESSION_ERROR_INTERNAL_ERROR:
            rReason = E_XREC_ERR_REASON_UNKNOWN;
            break;

        case HNSMC_SESSION_ERROR_MGW_MAX_CONNECTIONS_REACHED:
            rReason = E_XREC_ERR_REASON_MGW_MAX_CONNECTIONS_REACHED;
            break;

        case HNSMC_SESSION_ERROR_MGW_COMMUNICATION_PROBLEM:
            rReason = E_XREC_ERR_REASON_MGW_COMMUNICATION_ERROR;
            break;

        case HNSMC_SESSION_ERROR_MGW_READ_DELAY_PROBLEM:
            rReason = E_XREC_ERR_REASON_MGW_READ_ERROR;
            break;

        default:
            rReason = E_XREC_ERR_REASON_UNKNOWN;
    }
    return rReason;
}

PRVFUNC void HttpPlayTriggerRbOnGateway (_in_ HTTPPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("HttpPlayTriggerRbOnGateway")

    /*Call HNSM to Start RBC*/
    (void)XMW_HNSMC_SessionExecuteCommand(this->hnsm_sessionHandle, HNSMC_COMMAND_RB_START);

    XDEBUG_LOW_REPORT_0(0u, " RB to be start  notified To HNSM ");
    /* Call HNSM to Start RB*/
}

PRVFUNC void HttpPlayRbStartedOnGateway (_in_ HTTPPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("HttpPlayRbStartedOnGateway")

    /*Notify Application That RB will is started on Gateway
     currently it will consumed in plugin Itself  */
    XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD,this->xcon,E_REC_ERR_REASON_OKAY,XCLIENT_ILLEGAL_ID,&this->dest);
    XDEBUG_LOW_REPORT_0(0u, " RB Started ");
}
/*----------------------------------------------------------------------------*/

STATUS HttpPlay_ExecuteCommand( PLAYER_SESSION_HANDLE pHandle, PLAYER_COMMAND cmd, void *cmd_data)
{
    XDEBUG_DEFINE_FUNC("HttpPlay_ExecuteCommand")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    HTTPPLAY_SESSION *this = XNULL;/* HTTPPLAY session object */
    E_HTTPPLAY_INT_STATES internal_httpPlay_state = E_HTTPPLAY_INT_ST_NULL;

    /* Lock the HTTPPLAY module data. */
    if (stat == X_OK){
        lock_stat = HttpPlayLock();
        stat = lock_stat;
    }

    /* Fetch the associated HTTPPLAY session object. */
    if (stat == X_OK){
        stat = HttpPlayGetFromPlayHandle ((HTTPPLAY_HANDLE)pHandle, &this);
    }

    switch(cmd)
    {
        case PLAYER_COMMAND_START_RB:

            XDEBUG_LOW_REPORT_0(0u, " RB Start Requested " );

            if (stat == X_OK) {
                stat = HttpPlayGetFSMState (this, &internal_httpPlay_state);
                XDEBUG_LOW_REPORT_1(0u, " Current fsm State %u", internal_httpPlay_state);

            }

            stat = HttpPlayHandleFSMInput(this, E_HTTPPLAY_INP_START_RB, XTRUE);
            break;


        default:
            break;
    }

    /* Unlock the LIVEHTTP module data. */
    if (lock_stat == X_OK){
        lock_stat = HttpPlayUnlock();

        if (stat == X_OK){
            stat = lock_stat;
        }
    }

    return  HttpPlayConvertXstatusToPstatus(stat);
}

