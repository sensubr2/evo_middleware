/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
    This module is responsible for management of the PSC actions done for
    a live viewing.
    Revision for DualTV and HomeNetwork.

  ===========================================================================
  \File       : live.c
  \Created    : November 23, 2004 16:31:27
  \Author     : L.Rosin
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "pvr_common.h"

/* project include files */
#include "tv_core.h"
#include "fsm.h"
#include "xinfo.h"
#include "ctlg.h"
#include "pvr.h"
#include "xclient.h"
#include "live.h"
#include "liveinfo_pbag.h"
#include "rcm.h"
#include "psc_rcm.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "xutils.h"
#include "xinit_int.h"
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
#include "uplayer.h"
#include "uplugin.h"
#include "type.h"
#include "apitype.h"
#include "content_util.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("LIVE", PVR)

#define IS_BIT(value,mask) ( ( ( value & mask ) != 0 ) ? XTRUE : XFALSE )
#define INPUT_PREFIX_LEN (sizeof("E_LIVE_INPUT_")-1)

/* Possible Live FSM inputs */
typedef enum LIVE_INPUT_ {
    E_LIVE_INPUT_NONE = 0,

    /* Regular Stop this FSM
    or Error was received from lower layers */
    /* Don`t send this input synchronously!
    LiveSendMessage(...) pls.*/
    E_LIVE_INPUT_STOP,
    /* Stop this FSM without free XConn
    ( if F_XPVR_LIVE_TUNER_NO_RETUNE new request it has gone right ) */
    E_LIVE_INPUT_CANCEL,
    /**/
    E_LIVE_INPUT_STOP_NO_RETUNE,
    /**/
    E_LIVE_INPUT_PAUSE,
    /* Initial input to start running the FSM */
    E_LIVE_INPUT_NEW_REQUEST,
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    /* Initial Input to FSM for start live using the xcon
        used by another live after stopping that live */
    E_LIVE_INPUT_NEW_REQUEST_FOR_WAIT_STOP,
    /* Notification to tell that the stop for live which
        was using the same xcon and RCM job has happened  */
    E_LIVE_INPUT_OTHER_STOPPED,
#endif
    E_LIVE_INPUT_RCM_ACQUIRE_RESOURCES,
    E_LIVE_INPUT_WAIT_RCM_RETRY,
    E_LIVE_INPUT_RCM_RETRY,
    E_LIVE_INPUT_RCM_RESOURCES_ACQUIRED,
    E_LIVE_INPUT_RESOURCES_QUERIED,

    E_LIVE_INPUT_PANEL_CONFIGURE,
    E_LIVE_INPUT_WAIT_OTHER_RELEASE,
    E_LIVE_INPUT_OTHER_RELEASED,

    E_LIVE_INPUT_WAIT_PANEL_CONFIG,
    E_LIVE_INPUT_XCONN_CREATED,

    /* request to start live */
    E_LIVE_INPUT_WAIT_RUN_REQUEST,
    E_LIVE_INPUT_RUNNING,
    E_LIVE_INPUT_EXT_RUNNING, /* EPG, Interactive App, ... */

    E_LIVE_INPUT_STOP_REQUEST,
    E_LIVE_INPUT_STOPPED,

    /* connection has been released */
    E_LIVE_INPUT_XCONN_RELEASED,
    /* destroy job */
    E_LIVE_INPUT_RCM_DESTROY_JOB,

    /* free this FSM */
    E_LIVE_INPUT_DESTROY_FSM,

    E_LIVE_INPUT_LAST
/*  E_LIVE_INPUT_MAX = 0xff ONLY !!! */
} LIVE_INPUT;

/* Possible Live FSM states (internal) */
#define LIVE_INTERNAL_STATE_PREFIX_LEN (sizeof("E_LIVE_INT_STATE_")-1)
typedef enum LIVE_INTERNAL_STATE_
{
    /* PSt -- Pseudo a states for the best understanding. */
    E_LIVE_INT_STATE_NONE = 0,
    /* PSt. Create FSM, job and go ... */
    E_LIVE_INT_STATE_STARTING,
    /* PSt. Acquire Resources and go ... */
    E_LIVE_INT_STATE_ALLOCATING_RESOURCES,
    /* wait RCM retry, tuner defer */
    E_LIVE_INT_STATE_WAIT_RCM_RETRY,
    /* the basic state if action F_XPVR_LIVE_TUNER_QUERY_ONLY */
    E_LIVE_INT_STATE_RESOURCES_QUERIED,
    /* tuner allocated for further use */
    E_LIVE_INT_STATE_RESOURCES_ALLOCATED,
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    /* Wait for the stop notification for the currently running live */
    E_LIVE_INT_STATE_WAIT_FOR_STOP,
#endif
    /* PSt. F_XPVR_LIVE_TUNER_NO_RETUNE special actions and
        Panel_LiveConfigure and go ... */
    E_LIVE_INT_STATE_CONFIGURING,
    /* wait for Panel release other XConn ( my queue )*/
    E_LIVE_INT_STATE_WAIT_OTHER_PANEL_RELEASE,
    /* Wait Panel config (include pending) */
    E_LIVE_INT_STATE_WAIT_PANEL_CONFIG,
    /* the basic state if action F_XPVR_LIVE_TUNER_CONFIGURE */
    E_LIVE_INT_STATE_CONFIGURED,
    /* wait for live start PSC event */
    E_LIVE_INT_STATE_WAIT_RUN,
    /* You wanted it? We look cinema? Currently live */
    E_LIVE_INT_STATE_LIVE_RUNNING,
    /* wait for live stopped PSC event */
    E_LIVE_INT_STATE_WAIT_LIVE_STOP,
    /* live is currently stopped, release XConn */
    E_LIVE_INT_STATE_LIVE_STOPPED,
    /* request to release resources and destroy Job */
    E_LIVE_INT_STATE_RELEASED_XCONN,
    /* pause after ocp err/warn */
    E_LIVE_INT_STATE_PAUSE,

    E_LIVE_INT_STATE_LAST
} LIVE_INTERNAL_STATE;

#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
typedef struct LIVE_CONFIG_
{
    XULONG              action;
    XULONG              strategy;
    E_JOB_PRIORITY      priority;
    int                 specific_physical_tuner;
    PLAYER_STOP_MODE            stop_mode;
    XLONG               speed;
    PLAYER_OFFSET   origin;
    XLONG               position_in_ms;
    XLONG           player_unique_id;
    XULONG              live_type;
    XDECODER_TYPE        decoder_type;
} LIVE_CONFIG;
#else
typedef struct LIVE_CONFIG_
{
    XULONG              action;
    XULONG              strategy;
    E_JOB_PRIORITY      priority;
    int                 specific_physical_tuner;
    XSTOP_MODE          stop_mode;
    XLONG               speed;
    XPOSITION_OFFSET    origin;
    XLONG               position_in_ms;
    XULONG              live_type ;     /* type of live connection:normal live, RB live */
    XDECODER_TYPE        decoder_type;
    } LIVE_CONFIG;

#endif
/* structure stored per live program */
typedef struct LIVE_STORE_
{
    XULONG              request_id; /* id of the current live request */

    /* request data */
    XLOCATOR            src;
    XLOCATOR            dest;

    LIVE_CONFIG         configuration;
    E_JOB_PRIORITY      running_priority;
    XBOOL               is_running_priority_valid;

    /* internal data */
    LIVE_HANDLE         live_handle;

    XCONNID             xconn_id;
    XCONNECTION         xconn;      /* connection on which the live store */

    PSC_RCM_JOB_HANDLE  job_handle;

    /* XSTATUS_OK if ok, other if request error or abort, internal */
    XSTATUS             last_status;
    /* return this status from LIVE_Start ... */
    XSTATUS             return_status;

    /* make the tuning specifically on TunerNumber */
    XBOOL               order_make_tuning_on_tuner;
    /* is query only is on */
    XBOOL               order_query_only;
    /* allow run after config */
    XBOOL               order_allow_run_after_config;
    /*In case of conflict, the live store will be queued and executed
    when resources are freed. */
    XBOOL               order_deffered_tune;
    /* The PSC should allocate the tuner resources internally */
    XBOOL               order_tuner_allocate;
    /* The PSC should handle the configuration stage of the connection.*/
    XBOOL               order_tuner_configure;
    /* If the current live is for the same service and tuner,
    the PSC should not retune. "Soft" request */
    XBOOL               order_tuner_no_retune;
    /* If the current live is for the same service and tuner,
    the PSC should not retune. "Hard" request */
    XBOOL               order_tuner_no_retune_only;
    /* In case of a suspension of the live viewing connection, XTV Services will not
    stop the live connection. Instead, it will send a #E_XPVR_NOTIFY_WARN_LIVE notification and
    wait for retries to succeed. If this strategy is not set, XTV Services will stop the live viewing
    connection on any connection failure and will send #E_XPVR_NOTIFY_STOP_LIVE notification.  */
    XBOOL               order_retry_on_suspension;
    /* background live -- without destination, for internal EPG use. */
    XBOOL               order_background;

    /* ========= Auxiliary variables ========= */
    XBOOL               is_got_unexpected_active;
    /* result if present action F_XPVR_LIVE_TUNER_NO_RETUNE */
    XBOOL               is_tuner_no_retune;
    /* snatch from RCM */
    XBOOL               is_snatch;
    /* for client notification */
    XULONG              reason;
    /* EPG or interactive applications have made run. */
    XBOOL               is_external_run;
    /* Deferred Stop */
    XBOOL               is_deferred_stop;
    /* Pause after PANEL_AllowRelease() */
    XBOOL               is_pause;
    /* It is necessary to make the notice RCM about a live should be is stopped. */
    XBOOL               order_notify_rcm_if_stoping;
    /* Is it an IP live or normal live */
    XBOOL               is_ip_live;
    /* Is it a catch-up/restart live */
    XBOOL               is_repg_live;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
        /* The xcon on which live is going to start , which is currently used by another live*/
        XCONNECTION wait_for_xconn;
        /* The job for which the live is waiting for , which is currently used by another job */
        PSC_RCM_JOB_HANDLE  wait_for_job_handle;
#endif

    /* ======================================= */

    /* state machine data */
    XHANDLE             fsm;    /* handle of finite state machine */

} LIVE_STORE;

/* illegal live request identifier */
#define LIVE_REQUEST_ID_ILLEGAL         0 /* (0xffffffff) */
#define GET_UID_FROM_REQUEST_ID(ID)     ((unsigned char)(ID))
#define MAKE_LIVE_HANDLE(ID,INDEX)      (((GET_UID_FROM_REQUEST_ID(ID))<<8)|((unsigned char)INDEX))
#define GET_UID_FROM_LIVE_HANDLE(h)     ((unsigned char)(h>>8))
#define GET_INDEX_FROM_LIVE_HANDLE(h)   ((unsigned char)(h))

/*---------------------------------------------------------
live internal XMSG structure
------------+----------------------------------------------
            | c[0] c[1] c[2] c[3]   c[4] c[5]   c[6] c[7]
            | s[0]      s[1]        s[2]        s[3]
            | l[0]                  l[1]
------------+----------------------------------------------
occupied    | ****      **** ****   **** ****   **** ****
            | input     liveHandle  [ ==== reason ===== ]
------------+----------------------------------------------
free        |      ****
------------+--------------------------------------------*/
#define LIVE_MSG_TYPE(pMsg)     ((pMsg)->type)
#define LIVE_MSG_INPUT(pMsg)    ((pMsg)->info.c[0])
#define LIVE_MSG_HANDLE(pMsg)   ((pMsg)->info.s[1])
#define LIVE_MSG_REASON(pMsg)   ((pMsg)->info.l[1])
#define COMPOSE_LIVE_MSG_5(pMsg,type,hlive,input,reason) \
    LIVE_MSG_TYPE((pMsg))=(XUSHORT)(type);LIVE_MSG_INPUT((pMsg))=(XCHAR)(input);\
    LIVE_MSG_HANDLE((pMsg))=(XUSHORT)(hlive);LIVE_MSG_REASON((pMsg))=(XLONG)(reason)
#define COMPOSE_LIVE_MSG_4(pMsg,hlive,input,reason) \
    LIVE_MSG_TYPE((pMsg))=(XUSHORT)(E_LIVE_INTERNAL_MSG_TYPE_INPUT);\
    LIVE_MSG_INPUT((pMsg))=(XCHAR)(input);LIVE_MSG_HANDLE((pMsg))=(XUSHORT)(hlive);\
    LIVE_MSG_REASON((pMsg))=(XLONG)(reason)
#define COMPOSE_LIVE_MSG_3(pMsg,hlive,input) \
    LIVE_MSG_TYPE((pMsg))=(XUSHORT)(E_LIVE_INTERNAL_MSG_TYPE_INPUT);\
    LIVE_MSG_INPUT((pMsg))=(XCHAR)(input);LIVE_MSG_HANDLE((pMsg))=(XUSHORT)(hlive);\
    LIVE_MSG_REASON((pMsg))=(XLONG)(0)

/* Live internal messages types */
typedef enum LIVE_INTERNAL_MSG_TYPE_
{
    E_LIVE_INTERNAL_MSG_TYPE_INPUT = E_PSC_NOTIFY_INTERNAL_LIVE_MODULE_RANGE_START,
    /* Payload: hLive, reason */

    /* max 10 !!! see E_PSC_NOTIFY_INTERNAL_LIVE_MODULE_RANGE_END */
    E_LIVE_INTERNAL_MSG_TYPE_LAST
} LIVE_INTERNAL_MSG_TYPE;

/* =============================================== */
/* free cases for LiveFreeFSMs(...) */
typedef enum FREE_CASE_
{
    E_FREE_CASE_NONE                    = 0x0,
    E_FREE_CASE_WAIT_RCM_RETRY_         = 0x1,
    E_FREE_CASE_WAIT_OTHER_RELEASE_     = 0x2,
    E_FREE_CASE_PAUSE_                  = 0x4,
    E_FREE_CASE_WAITED                  = E_FREE_CASE_WAIT_RCM_RETRY_ |
                                          E_FREE_CASE_WAIT_OTHER_RELEASE_ |
                                          E_FREE_CASE_PAUSE_,
    E_FREE_CASE_QUERIED                 = 0x8,

    E_FREE_CASE_RESOURCES_ALLOCATED_    = 0x10,
    E_FREE_CASE_CONFIGURING_            = 0x20,
    E_FREE_CASE_WAIT_PANEL_CONFIG_      = 0x40, /* include pending */
    E_FREE_CASE_CONFIGURED_             = 0x80,
    E_FREE_CASE_WAIT_LIVE_START_        = 0x100,
    E_FREE_CASE_LIVE_STARTED_           = 0x200,

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    E_FREE_CASE_LIVE_WAIT_FOR_STOP_     = 0x400,
#endif

    E_FREE_CASE_RUNNING                 = E_FREE_CASE_RESOURCES_ALLOCATED_ |
                                          E_FREE_CASE_CONFIGURING_ |
                                          E_FREE_CASE_WAIT_PANEL_CONFIG_ |
                                          E_FREE_CASE_CONFIGURED_ |
                                          E_FREE_CASE_WAIT_LIVE_START_ |
                                          E_FREE_CASE_LIVE_STARTED_,

    E_FREE_CASE_ALL                     = E_FREE_CASE_WAITED |
                                          E_FREE_CASE_QUERIED |
                                          E_FREE_CASE_RUNNING
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
                                          | E_FREE_CASE_LIVE_WAIT_FOR_STOP_
#endif
                                          ,

    E_FREE_CASE_LAST
} FREE_CASE;
#define IS_CASE_WAITED( STATE ) ( ( \
            ( STATE == E_LIVE_INT_STATE_WAIT_RCM_RETRY ) || \
            ( STATE == E_LIVE_INT_STATE_WAIT_OTHER_PANEL_RELEASE ) || \
            ( STATE == E_LIVE_INT_STATE_PAUSE ) \
                                ) ? XTRUE : XFALSE )
#define IS_CASE_QUERIED( STATE ) ( ( \
            ( STATE == E_LIVE_INT_STATE_RESOURCES_QUERIED ) \
                                ) ? XTRUE : XFALSE )
#define IS_CASE_RUNNING( STATE ) ( ( \
            ( STATE == E_LIVE_INT_STATE_RESOURCES_ALLOCATED ) || \
            ( STATE == E_LIVE_INT_STATE_CONFIGURING ) || \
            ( STATE == E_LIVE_INT_STATE_WAIT_PANEL_CONFIG ) || \
            ( STATE == E_LIVE_INT_STATE_CONFIGURED ) || \
            ( STATE == E_LIVE_INT_STATE_WAIT_RUN ) || \
            ( STATE == E_LIVE_INT_STATE_LIVE_RUNNING ) \
                                ) ? XTRUE : XFALSE )
#define IS_CASE_FIT_FOR_NO_RETUNE( STATE ) ( ( \
            ( STATE == E_LIVE_INT_STATE_CONFIGURED ) || \
            ( STATE == E_LIVE_INT_STATE_WAIT_RUN ) || \
            ( STATE == E_LIVE_INT_STATE_LIVE_RUNNING ) \
            ) ? XTRUE : XFALSE )

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP

#define IS_CASE_WAIT_FOR_STOP( STATE ) ( ( \
            ( STATE == E_LIVE_INT_STATE_WAIT_FOR_STOP ) \
            ) ? XTRUE : XFALSE )



#define IS_CASE_FIT_FOR_XCON_REUSE( STATE ) ( ( \
            ( STATE == E_LIVE_INT_STATE_WAIT_PANEL_CONFIG ) || \
            ( STATE == E_LIVE_INT_STATE_CONFIGURED ) || \
            ( STATE == E_LIVE_INT_STATE_WAIT_RUN ) || \
            ( STATE == E_LIVE_INT_STATE_LIVE_RUNNING ) || \
            ( STATE == E_LIVE_INT_STATE_WAIT_LIVE_STOP)\
            ) ? XTRUE : XFALSE )

#endif

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
#define IS_CASE_ALL( STATE ) ( ( \
            IS_CASE_WAITED( STATE ) || \
            IS_CASE_QUERIED( STATE ) || \
            IS_CASE_RUNNING( STATE ) || \
            IS_CASE_WAIT_FOR_STOP( STATE ) \
            ) ? XTRUE : XFALSE )
#else
#define IS_CASE_ALL( STATE ) ( ( \
            IS_CASE_WAITED( STATE ) || \
            IS_CASE_QUERIED( STATE ) || \
            IS_CASE_RUNNING( STATE ) \
            ) ? XTRUE : XFALSE )

#endif



#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* local ( static ) */

/*****************************************************************************\
    \State transition functions  prototypes
        for LiveEntries
\*****************************************************************************/
PRVFUNC void Action_LiveStartingState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveAllocatingResourcesState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveWaitRcmRetryState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveResourcesQueriedState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveResourcesAllocatedState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveConfiguringState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveMarkDeferredStop(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveWaitPanelConfigState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveWaitOtherPanelReleaseState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveConfiguredState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveWaitRunState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveRunningState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveExtRunningState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveWaitStopState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveWait2WaitStopState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveStopedState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveReleasedXConnState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveGeneralReleasedXConnState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LivePauseState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveNoneState(_in_out_ LIVE_STORE *pThis);

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
PRVFUNC void Action_LiveWaitForStopState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveSelectAVServiceState(_in_out_ LIVE_STORE *pThis);
PRVFUNC void Action_LiveReleasedWaitForStop(_in_out_ LIVE_STORE *pThis);
#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* local ( static ) */

#ifndef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
/* Stores the currently playing live requestes */
static LIVE_STORE LiveStore[LIVE_MAX_NUM_OF_HANDLES];
#else/* Stores the currently playing live requestes */
static LIVE_STORE *LiveStore=NULL;
#endif
static  XLOCATOR    NullLocator;

static  XULONG      sended_int_msg, received_int_msg, delivered_int_msg;
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
static PLAYER_PLUGIN_PARAMS function_table = { XNULL };
#endif
static FSM_ENTRY LiveEntries[] =
{
    /* stop old FSM if F_XPVR_LIVE_TUNER_NO_RETUNE */
    E(  FSM_ALL_STATES,                             /* state */
        E_LIVE_INPUT_CANCEL,                        /* input */
        E_LIVE_INT_STATE_RELEASED_XCONN,            /* new state */
        (FSM_ACTION)Action_LiveReleasedXConnState ),/* action */
    /* E_LIVE_INPUT_STOP section start */
    /* Don`t send this input synchronously! LiveSendMessage(...) pls.*/
    E(  FSM_ALL_STATES,                                     /* state */
        E_LIVE_INPUT_STOP,                                  /* input */
        E_LIVE_INT_STATE_RELEASED_XCONN,                    /* new state */
        (FSM_ACTION)Action_LiveGeneralReleasedXConnState ), /* action */

    E(  E_LIVE_INT_STATE_PAUSE,                     /* state */
        E_LIVE_INPUT_STOP,                          /* input */
        E_LIVE_INT_STATE_RELEASED_XCONN,            /* new state */
        (FSM_ACTION)Action_LiveReleasedXConnState ),/* action */

    E(  E_LIVE_INT_STATE_RESOURCES_QUERIED,         /* state */
        E_LIVE_INPUT_STOP,                          /* input */
        E_LIVE_INT_STATE_RELEASED_XCONN,            /* new state */
        (FSM_ACTION)Action_LiveReleasedXConnState ),/* action */

    E(  E_LIVE_INT_STATE_CONFIGURING,               /* state */
        E_LIVE_INPUT_STOP,                          /* input */
        E_LIVE_INT_STATE_CONFIGURING,               /* new state */
        (FSM_ACTION)Action_LiveMarkDeferredStop ),  /* action */

    E(  E_LIVE_INT_STATE_CONFIGURED,            /* state */
        E_LIVE_INPUT_STOP,                      /* input */
        E_LIVE_INT_STATE_LIVE_STOPPED,          /* new state */
        (FSM_ACTION)Action_LiveStopedState ),   /* action */

    E(  E_LIVE_INT_STATE_WAIT_PANEL_CONFIG,     /* state */
        E_LIVE_INPUT_STOP,                      /* input */
        E_LIVE_INT_STATE_LIVE_STOPPED,          /* new state */
        (FSM_ACTION)Action_LiveStopedState ),   /* action */ /* Here also we should move to Action_LiveMarkDeferredStop ????*/

    E(  E_LIVE_INT_STATE_WAIT_RUN,              /* state */
        E_LIVE_INPUT_STOP,                      /* input */
        E_LIVE_INT_STATE_WAIT_LIVE_STOP,        /* new state */
        (FSM_ACTION)Action_LiveWaitStopState ), /* action */

    E(  E_LIVE_INT_STATE_LIVE_RUNNING,          /* state */
        E_LIVE_INPUT_STOP,                      /* input */
        E_LIVE_INT_STATE_WAIT_LIVE_STOP,        /* new state */
        (FSM_ACTION)Action_LiveWaitStopState ), /* action */

    E(  E_LIVE_INT_STATE_WAIT_LIVE_STOP,            /* state */
        E_LIVE_INPUT_STOP,                          /* input */
        E_LIVE_INT_STATE_WAIT_LIVE_STOP,            /* new state */
        (FSM_ACTION)Action_LiveWait2WaitStopState ),/* action */

    E(  E_LIVE_INT_STATE_RELEASED_XCONN,    /* state */
        E_LIVE_INPUT_STOP,                  /* input */
        E_LIVE_INT_STATE_NONE,              /* new state */
        (FSM_ACTION)Action_LiveNoneState ), /* action */
    /* E_LIVE_INPUT_STOP section end */

    E(  E_LIVE_INT_STATE_CONFIGURING,               /* state */
        E_LIVE_INPUT_STOP_NO_RETUNE,                /* input */
        E_LIVE_INT_STATE_RELEASED_XCONN,            /* new state */
        (FSM_ACTION)Action_LiveReleasedXConnState ),/* action */

    E(  E_LIVE_INT_STATE_RELEASED_XCONN,    /* state */
        E_LIVE_INPUT_PAUSE,                 /* input */
        E_LIVE_INT_STATE_PAUSE,             /* new state */
        (FSM_ACTION)Action_LivePauseState ),/* action */

    E(  E_LIVE_INT_STATE_NONE,                  /* state */
        E_LIVE_INPUT_NEW_REQUEST,               /* input */
        E_LIVE_INT_STATE_STARTING,              /* new state */
        (FSM_ACTION)Action_LiveStartingState ), /* action */

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    E(  E_LIVE_INT_STATE_NONE,                      /* state */
        E_LIVE_INPUT_NEW_REQUEST_FOR_WAIT_STOP,     /* input */
        E_LIVE_INT_STATE_WAIT_FOR_STOP,             /* new state */
        (FSM_ACTION)Action_LiveWaitForStopState ),      /* action */

    E(  E_LIVE_INT_STATE_WAIT_FOR_STOP,             /* state */
        E_LIVE_INPUT_OTHER_STOPPED,                     /* input */
        E_LIVE_INT_STATE_CONFIGURING,                   /* new state */
        (FSM_ACTION)Action_LiveSelectAVServiceState),   /* action */

    E(  E_LIVE_INT_STATE_WAIT_FOR_STOP,             /* state */
        E_LIVE_INPUT_STOP,                          /* input */
        E_LIVE_INT_STATE_WAIT_FOR_STOP,             /* new state */
        (FSM_ACTION)Action_LiveMarkDeferredStop),   /* action */

    E(  E_LIVE_INT_STATE_WAIT_FOR_STOP,             /* state */
        E_LIVE_INPUT_RCM_DESTROY_JOB,               /* input */
        E_LIVE_INT_STATE_RELEASED_XCONN,                /* new state */
        (FSM_ACTION)Action_LiveReleasedWaitForStop),    /* action */

    E(  E_LIVE_INT_STATE_LIVE_STOPPED,              /* state */
        E_LIVE_INPUT_DESTROY_FSM,               /* input */
        E_LIVE_INT_STATE_NONE,              /* new state */
        (FSM_ACTION)Action_LiveNoneState),  /* action */
#endif

    E(  E_LIVE_INT_STATE_STARTING,                          /* state */
        E_LIVE_INPUT_RCM_ACQUIRE_RESOURCES,                 /* input */
        E_LIVE_INT_STATE_ALLOCATING_RESOURCES,              /* new state */
        (FSM_ACTION)Action_LiveAllocatingResourcesState ),  /* action */


    E(  E_LIVE_INT_STATE_STARTING,                  /* state */
        E_LIVE_INPUT_RCM_RESOURCES_ACQUIRED,        /* input */
        E_LIVE_INT_STATE_RESOURCES_ALLOCATED,       /* new state */
        (FSM_ACTION)Action_LiveResourcesAllocatedState ),   /* action */

    E(  E_LIVE_INT_STATE_ALLOCATING_RESOURCES,      /* state */
        E_LIVE_INPUT_WAIT_RCM_RETRY,                /* input */
        E_LIVE_INT_STATE_WAIT_RCM_RETRY,            /* new state */
        (FSM_ACTION)Action_LiveWaitRcmRetryState ), /* action */

    E(  E_LIVE_INT_STATE_WAIT_RCM_RETRY,                    /* state */
        E_LIVE_INPUT_RCM_RETRY,                             /* input */
        E_LIVE_INT_STATE_ALLOCATING_RESOURCES,              /* new state */
        (FSM_ACTION)Action_LiveAllocatingResourcesState ),  /* action */

    E(  E_LIVE_INT_STATE_ALLOCATING_RESOURCES,          /* state */
        E_LIVE_INPUT_RESOURCES_QUERIED,                 /* input */
        E_LIVE_INT_STATE_RESOURCES_QUERIED,             /* new state */
        (FSM_ACTION)Action_LiveResourcesQueriedState ), /* action */

    E(  E_LIVE_INT_STATE_ALLOCATING_RESOURCES,              /* state */
        E_LIVE_INPUT_RCM_RESOURCES_ACQUIRED,                /* input */
        E_LIVE_INT_STATE_RESOURCES_ALLOCATED,               /* new state */
        (FSM_ACTION)Action_LiveResourcesAllocatedState ),   /* action */

    E(  E_LIVE_INT_STATE_RESOURCES_ALLOCATED,       /* state */
        E_LIVE_INPUT_PANEL_CONFIGURE,               /* input */
        E_LIVE_INT_STATE_CONFIGURING,               /* new state */
        (FSM_ACTION)Action_LiveConfiguringState ),  /* action */

    E(  E_LIVE_INT_STATE_CONFIGURING,                       /* state */
        E_LIVE_INPUT_WAIT_OTHER_RELEASE,                    /* input */
        E_LIVE_INT_STATE_WAIT_OTHER_PANEL_RELEASE,          /* new state */
        (FSM_ACTION)Action_LiveWaitOtherPanelReleaseState ),/* action */

    E(  E_LIVE_INT_STATE_WAIT_OTHER_PANEL_RELEASE,  /* state */
        E_LIVE_INPUT_OTHER_RELEASED,                /* input */
        E_LIVE_INT_STATE_CONFIGURING,               /* new state */
        (FSM_ACTION)Action_LiveConfiguringState ),  /* action */

    E(  E_LIVE_INT_STATE_CONFIGURING,                   /* state */
        E_LIVE_INPUT_WAIT_PANEL_CONFIG,                 /* input */
        E_LIVE_INT_STATE_WAIT_PANEL_CONFIG,             /* new state */
        (FSM_ACTION)Action_LiveWaitPanelConfigState ),  /* action */

    E(  E_LIVE_INT_STATE_WAIT_PANEL_CONFIG,         /* state */
        E_LIVE_INPUT_XCONN_CREATED,                 /* input */
        E_LIVE_INT_STATE_CONFIGURED,                /* new state */
        (FSM_ACTION)Action_LiveConfiguredState ),   /* action */

    E(  E_LIVE_INT_STATE_CONFIGURED,            /* state */
        E_LIVE_INPUT_WAIT_RUN_REQUEST,          /* input */
        E_LIVE_INT_STATE_WAIT_RUN,              /* new state */
        (FSM_ACTION)Action_LiveWaitRunState ),  /* action */

    E(  E_LIVE_INT_STATE_WAIT_RUN,              /* state */
        E_LIVE_INPUT_RUNNING,                   /* input */
        E_LIVE_INT_STATE_LIVE_RUNNING,          /* new state */
        (FSM_ACTION)Action_LiveRunningState ),  /* action */

    E(  E_LIVE_INT_STATE_CONFIGURED,                /* state */
        E_LIVE_INPUT_EXT_RUNNING,                   /* input */
        E_LIVE_INT_STATE_LIVE_RUNNING,              /* new state */
        (FSM_ACTION)Action_LiveExtRunningState ),   /* action */

    E(  E_LIVE_INT_STATE_LIVE_RUNNING,          /* state */
        E_LIVE_INPUT_STOP_REQUEST,              /* input */
        E_LIVE_INT_STATE_WAIT_LIVE_STOP,        /* new state */
        (FSM_ACTION)Action_LiveWaitStopState ), /* action */

    E(  E_LIVE_INT_STATE_WAIT_LIVE_STOP,        /* state */
        E_LIVE_INPUT_STOPPED,                   /* input */
        E_LIVE_INT_STATE_LIVE_STOPPED,          /* new state */
        (FSM_ACTION)Action_LiveStopedState ),   /* action */

    E(  E_LIVE_INT_STATE_LIVE_STOPPED,              /* state */
        E_LIVE_INPUT_RCM_DESTROY_JOB,               /* input */
        E_LIVE_INT_STATE_RELEASED_XCONN,            /* new state */
        (FSM_ACTION)Action_LiveReleasedXConnState ),/* action */

    E(  E_LIVE_INT_STATE_PAUSE,                     /* state */
        E_LIVE_INPUT_RCM_DESTROY_JOB,               /* input */
        E_LIVE_INT_STATE_RELEASED_XCONN,            /* new state */
        (FSM_ACTION)Action_LiveReleasedXConnState ),/* action */

    E(  E_LIVE_INT_STATE_RELEASED_XCONN,    /* state */
        E_LIVE_INPUT_DESTROY_FSM,           /* input */
        E_LIVE_INT_STATE_NONE,              /* new state */
        (FSM_ACTION)Action_LiveNoneState ), /* action */

};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* local ( static ) */
/* FSM Callback */
PRVFUNC void Action_LiveFsmCallback(void *data, FSM_ENTRY *entry);
/* Useful functions. */
#if (XDEBUG_CONFIG_COMPILE_LEVEL == XDEBUG_LEVEL_NONE) /* non debug */
/*  #ifdef LIVE_LOCK_DEBUG
        #undef XDEBUG_DEFINE_FUNC_INFO
        #ifdef _MSC_VER
            #define XDEBUG_DEFINE_FUNC_INFO(funcName) \
                XDEBUG_FUNC_INFO    _XDEBUG_FuncInfo = { __LINE__, funcName }
        #else
            #define XDEBUG_DEFINE_FUNC_INFO(funcName) \
                static XDEBUG_FUNC_INFO _XDEBUG_FuncInfo = { __LINE__, funcName }
        #endif
    #endif
*/
#endif

PRVFUNC XSTATUS LiveLock(void);
PRVFUNC XSTATUS LiveUnlock(void);

PRVFUNC XSTATUS LiveFreeFSMs(_in_ XLOCATOR *pDest,
                             _in_ FREE_CASE free_case,
                             _in_ LIVE_STORE *pExclude_this,
                             _in_ LIVE_STORE *pExclude_parent);
PRVFUNC XSTATUS LiveSendMessage( _in_ XMSG *pMsg );
PRVFUNC XSTATUS LiveAllocStore( _out_ LIVE_STORE **ppLive_store );
PRVFUNC XSTATUS LiveCleanStore( _in_ LIVE_STORE *pLive_store );
PRVFUNC XSTATUS LiveFreeStore( _in_ LIVE_STORE *pLive_store );
PRVFUNC XSTATUS LiveVerifyRequest(  _in_ XLOCATOR       *pSrc,
                                    _in_ XLOCATOR       *pDest,
                                    _in_ LIVE_CONFIG    *pLiveConfiguration,
                                    _in_ XBOOL          is_action_set,
                                    _in_ XBOOL          is_strategy_set,
                                    _in_ XBOOL          is_priority_set,
                                    _in_ XBOOL          is_running_priority_set,
                                    _in_ XBOOL          is_specific_physical_tuner_set);
PRVFUNC XSTATUS LiveHandle( _in_ LIVE_STORE *pLive_store,
                            _out_ LIVE_HANDLE *pLive_handle );
PRVFUNC XSTATUS LiveFindStore(  _in_ LIVE_HANDLE live_handle,
                            _out_ LIVE_STORE **ppLive_store );
PRVFUNC XSTATUS LiveJob2Store(  _in_ PSC_RCM_JOB_HANDLE job_handle,
                                _out_ LIVE_STORE **ppLive_store );
PRVFUNC XSTATUS LiveSendBroadcastInputMessage(  _in_ LIVE_INTERNAL_STATE live_state,
                                                _in_ LIVE_INPUT live_input );
PRVFUNC XSTATUS LiveGetStoreForNoRetune( _in_ LIVE_STORE *pCurrent,
                                         _out_ LIVE_STORE **ppOther );
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u> XDEBUG_LEVEL_NONE+1u)  /* if some debug code needs to be generated */
PRVFUNC char *LIVE_INTERNAL_STATE_2_STR(_in_ LIVE_INTERNAL_STATE state);
PRVFUNC char *LIVE_INPUT_2_STR(_in_ LIVE_INPUT input);
static char *LiveActionAndStrategy2Str(_in_ XULONG action, _in_ XULONG strategy);
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
PRVFUNC XSTATUS LiveNotify(_in_ E_PSC_EVENT event, _in_ LIVE_STORE *pLive_store );
PRVFUNC XSTATUS LiveNotifyClient(_in_ XUSHORT msg_event, _in_ LIVE_STORE *pLive_store);
PRVFUNC XSTATUS LiveGetUniqueID( _out_ XULONG *pID );
PRVFUNC XSTATUS LiveNumAllocatedStores( _out_ XULONG *pNum );
PRVFUNC XSTATUS LiveSortHandles( _in_ XLONG num, _in_out_ LIVE_HANDLE *pBuf );
PRVFUNC XSTATUS LiveLOCATOR_IsSame( _in_ const XLOCATOR *pFirst_locator,
                                    _in_ const XLOCATOR *pSecond_locator,
                                    _out_ XBOOL         *pIs_same );
PRVFUNC XSTATUS LiveGetFatalError(void);
PRVFUNC XSTATUS LiveGetStatus( _in_ LIVE_HANDLE live_handle, _out_ XPVR_LIVE_STATUS *pLive_status );

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
PRVFUNC XSTATUS LIVE_FindLiveFitForXconReUse(_in_ LIVE_STORE    *pLive_store,_out_ LIVE_STORE   **pSuitable_Live_store );
PRVFUNC XBOOL Live_IsFastChannelZapAllowed(void);
#endif
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
PRVFUNC STATUS LIVE_UStart(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *phandlePlugin );
PRVFUNC STATUS LIVE_UStop( PLAYER_SESSION_HANDLE pHandle,PLAYER_STOP_MODE stop_mode, ULONG stop_reason );
PRVFUNC STATUS Live_USetSpeed(_in_  PLAYER_SESSION_HANDLE pHandle,
                _in_  XLONG  speed);
PRVFUNC STATUS Live_USetPosition(_in_  PLAYER_SESSION_HANDLE pHandle,
                        _in_  PLAYER_OFFSET pos_origin,
                        _in_  XLONG  pos_in_ms);
PRVFUNC STATUS Live_UGetSpeed(_in_  _in_  PLAYER_SESSION_HANDLE pHandle,
                              _out_ XLONG  *pSpeed);
PRVFUNC STATUS Live_UGetPosition(_in_  _in_  PLAYER_SESSION_HANDLE pHandle,
                 _out_ XLONG  *pPosition_in_ms);
PRVFUNC STATUS LiveConvertXstatusToPstatus(XSTATUS stat);
PRVFUNC STATUS ULive_GetConfig(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _out_ PLAYER_CONFIG_PARAM  *pConfigpConfig);
PRVFUNC STATUS ULive_SetConfig(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _in_ PLAYER_CONFIG_PARAM  *pConfigpConfig);
#endif

PRVFUNC XSTATUS LIVE_GetLiveHandleForLocator(XLOCATOR_CONTEXT* p_locatorContext, LIVE_HANDLE * p_liveHandle);
PRVFUNC XSTATUS Live_SetType(_in_  LIVE_HANDLE live_handle, _in_  int live_type);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Init( void )
{
    XDEBUG_DEFINE_FUNC("LIVE_Init")
    XSTATUS     stat = X_OK;
    FSM_INIT    init; /* FSM initialization structure */
    XUSHORT     num = 0;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
    if( LiveStore  == NULL)
    {
        LiveStore = (LIVE_STORE *) xcalloc(sizeof(LIVE_STORE),LIVE_MAX_NUM_OF_HANDLES);
    }
#endif


    XDEBUG_HIGH_REPORT_0(0u,": Start");

    /* don`t lock the Live module data in this function! */

    /* initialize fields to null values */
    XDEBUG_EXTBEFORE_0(0u, "XMW_LOCATOR_MakeNull");

    XMW_LOCATOR_MakeNull( &NullLocator );

    TYPE2STR_EAPI_XLOCATOR(&NullLocator , src_str);
    XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeNull. xlocator:%s", src_str);

    sended_int_msg = received_int_msg = delivered_int_msg = 0;

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
    // adding this code
    /*Before intialising live store,clear the existing fsms*/
    for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        XDEBUG_LOW_REPORT_0(0u, "Inside live init, Freeing LiveFsm");
        if( 0 == LiveStore[ num ].fsm )
            continue;
        FSM_Term( LiveStore[ num ].fsm );
        LiveStore[ num ].fsm = 0;
    }

#endif

    memset( LiveStore, 0, sizeof(LIVE_STORE) * LIVE_MAX_NUM_OF_HANDLES );

    for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        /* create an associated finite state machine per item */
        memset( &init, 0, sizeof(FSM_INIT) );

        init.num_entries  = XELEMENTS(LiveEntries);
        init.entries      = LiveEntries;
        init.data         = (void *)(&(LiveStore[ num ]));

        /* name for TRACE. max 19 chars! see init.name declaration */
        sprintf( (char *)init.name, "Live(%3d)0x%08lX", num, (XULONG)init.data );

        /* FSM callback. TRACE (if it is necessary) and check errors */
        init.callback = Action_LiveFsmCallback;

        LiveStore[ num ].fsm = FSM_Init( &init );
        /* set all indicates that entry is not in use and free store */
        LiveFreeStore( &LiveStore[ num ] );
        LiveStore[ num ].last_status = X_OK;
        LiveStore[ num ].return_status = X_OK;
    }

#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
    function_table.fp_player_start = LIVE_UStart;
    function_table.fp_player_stop = LIVE_UStop;
    function_table.fp_player_setspeed = Live_USetSpeed;
    function_table.fp_player_setposition = Live_USetPosition;
    function_table.fp_player_setconfig  = ULive_SetConfig;
    function_table.fp_player_getspeed   = Live_UGetSpeed;
    function_table.fp_player_getposition = Live_UGetPosition;
    function_table.fp_player_getconfig   =  ULive_GetConfig;
    stat = PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE,&function_table);
#endif
    LIVE_DebugDisplay();

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Term( void )
{
    XDEBUG_DEFINE_FUNC("LIVE_Term")
    XSTATUS stat;
    XULONG  num_stores;
    XULONG  os_ticks_per_sec;
    XUSHORT num = 0;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* don`t lock the Live module data in this function! */

    os_ticks_per_sec = X_NDS_OS_Time_Tick_Per_Sec();
    LiveNumAllocatedStores( &num_stores );
    while( num_stores )
    {
        /* stop all live !!! include pending!!! */
        LiveFreeFSMs( XNULL, E_FREE_CASE_ALL, XNULL, XNULL );

        /* Pause for clearing all resources. */
        X_NDS_OS_Time_Delay( os_ticks_per_sec >> 3 ); /* ticksPerSec divide on 8 */
        LiveNumAllocatedStores( &num_stores );
    }

    for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        if( 0 == LiveStore[ num ].fsm )
            continue;
        FSM_Term( LiveStore[ num ].fsm );
        LiveStore[ num ].fsm = 0;
    }
    /* don`t lock the Live module data in this function! */

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
    if( LiveStore != NULL)
    {
        xfree(LiveStore);
        LiveStore= NULL;
    }
#endif

#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
    if(stat == X_OK)
        stat = PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_LIVE);
#endif
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_DebugDisplay(void)
{
#ifdef PSC_DEBUG_ON
    /* For simplification of search... */
    XDEBUG_DEFINE_FUNC("@@@")
    XUSHORT num, num_occupied_entries = 0;
    XUSHORT fsm_state;
    static XUCHAR   xloc_str[2*PSCTYPE_MAX_LOCATOR_STRING_LEN+4];

    XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG , "---------- LIVE Debug Display ---------");
    for( num = 0; ( num < LIVE_MAX_NUM_OF_HANDLES ); num++ )
    {
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;
        FSM_GetState( LiveStore[ num ].fsm, &fsm_state );
        xloc_str[0] = '\0';
        TYPE2STR_Xlocator( &LiveStore[ num ].src, xloc_str );
        strcat( (char*)xloc_str, "->" );
        TYPE2STR_Xlocator( &LiveStore[ num ].dest, &xloc_str[ strlen( (const char*)xloc_str ) ] );
        if( LiveStore[ num ].order_query_only == XFALSE )
        {
            XDEBUG_LOW_REPORT_7(XDEBUG_LABU_MSG_FLAG , "%d). %-s %-s %-s[0x%X] ID=0x%X h=0x%04X",
                num,
                LIVE_INTERNAL_STATE_2_STR( (LIVE_INTERNAL_STATE)fsm_state ) + LIVE_INTERNAL_STATE_PREFIX_LEN,
                xloc_str,
                TYPE2STR_XConnID( (int)LiveStore[ num ].xconn_id ) + 2, /* del "E_" ;) */
                LiveStore[ num ].xconn,
                LiveStore[ num ].request_id,
                LiveStore[ num ].live_handle
                );

        }
        else
        {
            XDEBUG_LOW_REPORT_5(XDEBUG_LABU_MSG_FLAG , "%d). %-s[QUERY_ONLY] %-s ID=0x%X h=0x%04X",
                num,
                LIVE_INTERNAL_STATE_2_STR( (LIVE_INTERNAL_STATE)fsm_state ) + LIVE_INTERNAL_STATE_PREFIX_LEN,
                xloc_str,
                LiveStore[ num ].request_id,
                LiveStore[ num ].live_handle
                );
        }
        num_occupied_entries++;
    }

    XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG , "--- MSG counters sended/received/delivered = %d/%d/%d ---",
                    sended_int_msg, received_int_msg, delivered_int_msg );
    if( ( sended_int_msg >= 0x7FFFFFFF ) ||
        ( received_int_msg >= 0x7FFFFFFF ) ||
        ( delivered_int_msg >= 0x7FFFFFFF ) )
    {
        XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG , "------ reset MSG counters now ! -------");
        sended_int_msg = received_int_msg = delivered_int_msg = 0;
    }
    switch( num_occupied_entries )
    {
    case 0:
        XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG , "------ All %d entries are free. -------",
                            LIVE_MAX_NUM_OF_HANDLES );
        break;
    case ( LIVE_MAX_NUM_OF_HANDLES - 1 ):
    case LIVE_MAX_NUM_OF_HANDLES: /* ? */
        XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG , "----------------- end -----------------");
        break;
    default:
        XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG , "------ Other %d entries are free. -----",
                            LIVE_MAX_NUM_OF_HANDLES - num_occupied_entries );
        break;
    }
#endif /* PSC_DEBUG_ON */

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Notify( _in_ E_PSC_EVENT event,
                             _in_ PSC_EVENT_DATA * pEventData )
{
    XDEBUG_DEFINE_FUNC("LIVE_Notify")
    XSTATUS         stat;
    XCONNECTION     x_conn = XCONNECTION_INVALID;/* xconnection from the message */
    XULONG          reason = 0;                     /* reason of the message */
    XMSG            msg;
    LIVE_HANDLE     live_handle = LIVE_HANDLE_ILLEGAL;
    XSTATUS         find_stat = X_ERROR;
    LIVE_STORE      *pLive_store = XNULL;
    XBOOL           isError = XFALSE;
    XUSHORT         internal_state = E_LIVE_INT_STATE_NONE;
#ifdef  XTVSER_FEATURE_FAST_CHANNEL_ZAP
    LIVE_HANDLE     live_handles[LIVE_MAX_NUM_OF_HANDLES];
    XSTATUS         wait_for_xcon_find_status = X_ERROR;
    XUSHORT         no_of_live_waiting_for_xcon =0;
    XSHORT          i;
#endif
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
    PLAYER_SESSION_HANDLE pplay_handle;
#endif
    /* Commented for MSCQ:796320 */
#if 0
    XDEBUG_HIGH_REPORT_0(0u,": Start");
#endif
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    /*
    Do this processing synchronously in the notification because
    the notification values can not be used as message numbers, and
    notification payload is full, and we do not want to define new
    messages for each notification to pass it to ReceiveMessage
    */
    x_conn = pEventData->xcon_data.xcon;
    reason = pEventData->xcon_data.extra;
    find_stat = LIVE_FindByXcon( x_conn, &live_handle );
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
    pplay_handle = (PLAYER_SESSION_HANDLE)live_handle;
#endif
    switch( event )
    {
    case E_PSC_EVENT_XCON_LIVE_ERROR:
        isError = XTRUE;
    case E_PSC_EVENT_XCON_LIVE_WARNING:
        XDEBUG_HIGH_REPORT_3(0u, "got E_PSC_EVENT_XCON_LIVE_%s "
                        "XConn = 0x%08X, Reason = 0x%08X",
                        ( isError ) ? "ERROR" : "WARNING",
                        x_conn,
                        reason );
        LIVE_DebugDisplay();
        stat = find_stat;
        /* bug NDSqc00059070 correction start */
        if( X_OK == stat )
        {
            stat = LiveFindStore( live_handle, &pLive_store );
        }
        if( X_OK == stat )
        {
            if( XTRUE == pLive_store->order_retry_on_suspension )
            {
                pLive_store->reason = reason;
#ifdef FEATURE_USB_CAM
                XDEBUG_HIGH_REPORT_2(0u, "LIVE_Notify.. reason: %d (0x%x)",reason,reason);

                if ((reason == E_XREC_WARN_REASON_THIRD_PARTY_SCRAMBLED_SERVICE)||\
                    (reason == E_XREC_WARN_REASON_THIRD_PARTY_SCRAMBLED_SERVICE_PMT_CHANGE))
                    {
                    LiveNotifyClient( E_XPVR_NOTIFY_STOP_LIVE, pLive_store );
                } else {
                    LiveNotifyClient( E_XPVR_NOTIFY_WARN_LIVE, pLive_store );
                }
#else
                LiveNotifyClient( E_XPVR_NOTIFY_WARN_LIVE, pLive_store );
#endif
            }
            else
            {
                if( !isError )
                {
                    /* The EPG (Rotem Cohen) would like to get the following
                    message. Bug NDSqc00059069  correction */
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
                    if(pLive_store->configuration.player_unique_id!= PLAYER_HANDLE_ILLEGAL){
                            switch( reason )
                            {
                            case PLAYER_ERROR_REASON_TUNE_FAILED:
                            case PLAYER_ERROR_REASON_SERVICE_NON_AVAILABLE:
                                pLive_store->reason = reason;
                            break;
                            }

                    }
                    else
                                        {
#endif
                    switch( reason )
                    {
                    case E_XREC_WARN_REASON_TUNE_FAILED:
                    case E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE:
                        pLive_store->reason = reason;
                        LiveNotifyClient( E_XPVR_NOTIFY_STOP_LIVE, pLive_store );
                        break;
                    }
                }
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
                }
#endif
                pLive_store->is_pause = XTRUE;
                XDEBUG_HIGH_REPORT_1(0u, "Stop and pause it! hLive = 0x%08X", live_handle );
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
                if(pLive_store->configuration.player_unique_id!= PLAYER_HANDLE_ILLEGAL){
                    stat = PLAYER_Notify(pplay_handle,
                                    pLive_store->configuration.player_unique_id,
                                    PLAYER_EVENT_STATE_CHANGED,
                                    PLAYER_SESSION_STATE_FATAL,pLive_store->reason);
                }
                else{
#endif
                COMPOSE_LIVE_MSG_4( &msg, live_handle, E_LIVE_INPUT_STOP, reason );
                LiveSendMessage( &msg );
            }
        }
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
        }
#endif
/* bug NDSqc00059070 correction end */
        break;

    case E_PSC_EVENT_XCON_LIVE_CREATED:
        stat = find_stat;
        if( X_OK == stat )
        {
            stat = LiveFindStore( live_handle, &pLive_store );
        }
        if( X_OK == stat )
        {
            stat = FSM_GetState( pLive_store->fsm, &internal_state );
        }

        if( ( X_OK == stat ) && ( internal_state < E_LIVE_INT_STATE_LIVE_RUNNING ) )
        {
            COMPOSE_LIVE_MSG_4( &msg, live_handle, E_LIVE_INPUT_XCONN_CREATED, reason );
            LiveSendMessage( &msg );
        }
        break;

    case E_PSC_EVENT_XCON_LIVE_START:
        stat = find_stat;
        if( X_OK == stat )
        {
            LIVE_MSG_TYPE(&msg) = E_LIVE_INTERNAL_MSG_TYPE_INPUT;
            LIVE_MSG_HANDLE(&msg) = live_handle;
            stat = LiveFindStore( live_handle, &pLive_store );
        }
        if( X_OK == stat )
        {
            if( XFALSE == pLive_store->order_allow_run_after_config )
            {
                /* EPG, Interactive App, ... */
                LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_EXT_RUNNING;
            }
            else
            {
                LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_RUNNING;
            }
            LIVE_MSG_REASON(&msg) = reason;
            LiveSendMessage( &msg );
        }
        break;
    case E_PSC_EVENT_XCON_LIVE_UNEXPECTED_ACTIVE:
        stat = find_stat;
        if( X_OK == stat )
        {
            stat = LiveFindStore( live_handle, &pLive_store );
        }
        if( X_OK == stat )
        {
            if( ( XFALSE == pLive_store->order_allow_run_after_config ) &&
                ( XFALSE == pLive_store->is_got_unexpected_active ) )
            {
                if( XTRUE == pLive_store->is_running_priority_valid )
                {
                    XDEBUG_HIGH_REPORT_1(0u, "Got E_PSC_EVENT_XCON_LIVE_UNEXPECTED_ACTIVE for hLive = 0x%08X", live_handle );
                    stat = PSC_RCM_LiveRunningSignal( pLive_store->job_handle );
                }
                pLive_store->is_got_unexpected_active = XTRUE;
            }
        }
        break;

#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
    case E_PSC_EVENT_XCON_LIVE_CONFIGURED:
        stat = find_stat;
        if (X_OK == stat)
        {
            stat = LiveFindStore(live_handle, &pLive_store);
        }

        if( X_OK == stat )
        {
            if(pLive_store->configuration.player_unique_id != PLAYER_HANDLE_ILLEGAL)
            {
                stat = PLAYER_Notify(pplay_handle, pLive_store->configuration.player_unique_id,
                                        PLAYER_EVENT_NOTIFY_PROGRESS, PLAYER_CONFIGURED, reason);
            }
        }
        break;
#endif

    case E_PSC_EVENT_XCON_LIVE_STOPPED:
        stat = find_stat;
        if( X_OK == stat )
        {
            COMPOSE_LIVE_MSG_4( &msg, live_handle, E_LIVE_INPUT_STOPPED, reason );
            LiveSendMessage( &msg );
        }
        break;

    case E_PSC_EVENT_XCON_LIVE_DESTROYED:
        stat = find_stat;
        if( X_OK == stat )
        {
            COMPOSE_LIVE_MSG_4( &msg, live_handle, E_LIVE_INPUT_RCM_DESTROY_JOB, reason );
            LiveSendMessage( &msg );
        }
#ifdef  XTVSER_FEATURE_FAST_CHANNEL_ZAP
        wait_for_xcon_find_status = LIVE_FindByWaitForXcon( x_conn,
                                    LIVE_MAX_NUM_OF_HANDLES,live_handles,
                                            &no_of_live_waiting_for_xcon );

        /* When we reach here the E_LIVE_INPUT_RCM_DESTROY_JOB has been send to the
        live which owns this xconnection and it must have detroyed the RCM job
        Send this message to the live so that it does its clean up */
        if(wait_for_xcon_find_status == X_OK)
        {
            for(i = no_of_live_waiting_for_xcon - 1; i >= 0 ; i--)
            {
                COMPOSE_LIVE_MSG_4( &msg, live_handles[i], E_LIVE_INPUT_RCM_DESTROY_JOB, reason );
                LiveSendMessage( &msg );
            }
        }
#endif

        /* no break ! */
    case E_PSC_EVENT_XCON_RECORD_DESTROYED:
        stat = LiveSendBroadcastInputMessage(
                                E_LIVE_INT_STATE_WAIT_OTHER_PANEL_RELEASE,
                                E_LIVE_INPUT_OTHER_RELEASED );
        break;
     case E_PSC_EVENT_XCON_LIVE_SPEED_CHANGED:
        stat = find_stat;
        if( X_OK == stat )
        {
            stat = LiveFindStore( live_handle, &pLive_store );
        }
        if(X_OK == stat)
        {
            MIL_LOG_2(stat, LIVE_SPEED_HAS_BEEN_SET__XCON_d_SPEED_d, x_conn, reason);
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT


            if(pLive_store->configuration.player_unique_id!= PLAYER_HANDLE_ILLEGAL){
                stat = PLAYER_Notify(pplay_handle,pLive_store->configuration.player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_SPEED,reason);
            }
            else{
#endif
            XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_SPEED, x_conn,
                reason,XCLIENT_ILLEGAL_ID,&pLive_store->dest);
        }
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
        }
#endif
        break;

     case E_PSC_EVENT_XCON_LIVE_OFFSET_CHANGED:
        stat = find_stat;
        if( X_OK == stat )
        {
            stat = LiveFindStore( live_handle, &pLive_store );
        }
        if(X_OK == stat)
        {
            MIL_LOG_2(stat, LIVE_POSITION_HAS_BEEN_SET__XCON_d_OFFSET_IN_MS_d, x_conn, reason);
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
            //XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_OFFSET, x_conn,
             // reason,XCLIENT_ILLEGAL_ID,&pLive_store->dest);
            if(pLive_store->configuration.player_unique_id!= PLAYER_HANDLE_ILLEGAL){
                stat = PLAYER_Notify(pplay_handle,pLive_store->configuration.player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_OFFSET_CURRENT,reason);
            }
            else
#endif
            {

            XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_OFFSET, x_conn,
                reason,XCLIENT_ILLEGAL_ID,&pLive_store->dest);
            }
        }
        break;

    case E_PSC_EVENT_XCON_LIVE_SERVER_BUFFER_DEPTH_EXPIRED:
        stat = find_stat;
        if( X_OK == stat )
        {
            stat = LiveFindStore( live_handle, &pLive_store );
        }
        if(X_OK == stat)
        {
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
            if(pLive_store->configuration.player_unique_id!= PLAYER_HANDLE_ILLEGAL)
            {
                stat = PLAYER_Notify(pplay_handle,pLive_store->configuration.player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_DEPTH_REACHED,0);
            }
            else
#endif
            {

             XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_SERVER_BUFFER_DEPTH_EXPIRED, x_conn, 0, XCLIENT_ILLEGAL_ID,&pLive_store->dest);
            }
        }
        break;
    case E_PSC_EVENT_XCON_LIVE_BOF_REACHED:
        stat = find_stat;
        if( X_OK == stat )
        {
            stat = LiveFindStore( live_handle, &pLive_store );
        }
        if(X_OK == stat)
        {
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
            if(pLive_store->configuration.player_unique_id!= PLAYER_HANDLE_ILLEGAL)
            {
                stat = PLAYER_Notify(pplay_handle,pLive_store->configuration.player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_OFFSET_BEGINNING,0);
            }
            else
#endif
            {
                XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_REACHED_BEGIN, x_conn, 0, XCLIENT_ILLEGAL_ID,&pLive_store->dest);
            }
        }
        break;
    case E_PSC_EVENT_XCON_LIVE_EOF_REACHED:
        stat = find_stat;
        if( X_OK == stat )
        {
            stat = LiveFindStore( live_handle, &pLive_store );
        }
        if(X_OK == stat)
        {
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
            if(pLive_store->configuration.player_unique_id!= PLAYER_HANDLE_ILLEGAL){
                stat = PLAYER_Notify(pplay_handle,pLive_store->configuration.player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_OFFSET_END,0);
            }
            else
#endif
            {
            XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_REACHED_END, x_conn, 0, XCLIENT_ILLEGAL_ID,&pLive_store->dest);
            }
        }
        break;
    default:
        /* it`s OK !!! Messages for Play, etc. */
        break;
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_RcmInstruction( _in_ PSC_RCM_JOB_HANDLE job_handle,
                                     _in_ LIVE_RCM_INSTRUCTION instruction )
{

    XDEBUG_DEFINE_FUNC("LIVE_RcmInstruction")
    XSTATUS     stat;
    LIVE_STORE  *pThis = XNULL;
    LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;
    XMSG        msg;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    LIVE_HANDLE live_handles[LIVE_MAX_NUM_OF_HANDLES];
    XUSHORT no_of_live_waiting_for_xcon =0;
    XSHORT          i;
#endif

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( PSC_RCM_JOB_HANDLE_ILLEGAL != job_handle );

    if( X_OK == stat )
    {
        stat = LiveJob2Store( job_handle, &pThis );
    }

    if( X_OK == stat )
    {
        stat = LiveHandle( pThis, &live_handle );
    }

    if( X_OK == stat )
    {
        LIVE_MSG_TYPE(&msg) = E_LIVE_INTERNAL_MSG_TYPE_INPUT;
        LIVE_MSG_HANDLE(&msg) = live_handle;
        LIVE_MSG_REASON(&msg) = 0;
        switch( instruction )
        {
        case E_LIVE_RCM_RETRY:
            LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_RCM_RETRY;
            XDEBUG_LOW_REPORT_1(0u, "IN: RCM instruction E_LIVE_INPUT_RCM_RETRY for hLive = 0x%08X", live_handle );
            break;
        case E_LIVE_RCM_SNATCH:
            pThis->is_snatch = XTRUE;
            LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_STOP;
            XDEBUG_LOW_REPORT_1(0u, "IN: RCM instruction E_LIVE_RCM_SNATCH for hLive = 0x%08X", live_handle );
            break;
        default:
            XDEBUG_ASSERT_ZERO( "IN: Illegal Rcm Instruction" );
            break;
        }
        LiveSendMessage( &msg );
    }
    else
    {
        /* Don`t inform RCM !!! */
        XDEBUG_LOW_REPORT_1(0u, "IN: RCM instruction for hJob = 0x%08X -> hLive unknown : without reaction!",
                                    job_handle );
        stat = X_OK;
    }

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    stat = LIVE_FindByWaitForJobHandle( job_handle,LIVE_MAX_NUM_OF_HANDLES, live_handles
                                        ,&no_of_live_waiting_for_xcon );

    if(stat == X_OK)
    {
        for(i = no_of_live_waiting_for_xcon -1; i >=0  ; i--)
        {
            LIVE_MSG_TYPE(&msg) = E_LIVE_INTERNAL_MSG_TYPE_INPUT;
            LIVE_MSG_HANDLE(&msg) = live_handle;
            LIVE_MSG_REASON(&msg) = 0;
            switch( instruction )
            {
                case E_LIVE_RCM_RETRY:
                    /* Do Nothing */
                    break;

                case E_LIVE_RCM_SNATCH:
                    pThis->is_snatch = XTRUE;
                    LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_STOP;
                    XDEBUG_LOW_REPORT_1(0u, "IN: RCM instruction E_LIVE_RCM_SNATCH for hLive = 0x%08X", live_handle );
                    break;

                default:
                    XDEBUG_ASSERT_ZERO( "IN: Illegal Rcm Instruction" );
                    break;
            }
            LiveSendMessage( &msg );
        }
    }
#endif

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS LIVE_ReceiveMessage( _in_ XMSG * pMsg )
{
    XDEBUG_DEFINE_FUNC("LIVE_ReceiveMessage")
    XSTATUS     stat;
    LIVE_STORE *pLive_store = XNULL;
    LIVE_HANDLE live_handle;
    XUSHORT     input;
    int         live_internal_msg_type;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( XNULL != pMsg );

#ifndef XDEBUG_CONFIG_DIRECT_PRINTF
    XDEBUG_HIGH_REPORT_0(0u, TYPE2STR_Xmsg( pMsg ) );
#endif /* XDEBUG_CONFIG_DIRECT_PRINTF */

    live_internal_msg_type = LIVE_MSG_TYPE(pMsg);
    switch( live_internal_msg_type )
    {
    case E_LIVE_INTERNAL_MSG_TYPE_INPUT:
        live_handle = LIVE_MSG_HANDLE(pMsg);
        received_int_msg++;
        stat = LiveFindStore( live_handle, &pLive_store );
        if( X_OK == stat )
        {
            pLive_store->reason = LIVE_MSG_REASON(pMsg);
            input = LIVE_MSG_INPUT(pMsg);
            XDEBUG_LOW_REPORT_3(0u, "IN: message %s reason %s for hLive = 0x%08X",
                            LIVE_INPUT_2_STR( (LIVE_INPUT)input ),
                            TYPE2STR_XrecordReason( (XRECORD_REASON)pLive_store->reason ),
                            live_handle );
            delivered_int_msg++;
            FSM_Input( pLive_store->fsm, input );
        }
        break;
    default:
        XDEBUG_ASSERT_ZERO("Unknown live internal message");
        break;
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Start( _in_ XLOCATOR           *pSrc,
                            _in_ XLOCATOR           *pDest,
                            _in_ PBAG_HANDLE        hLivePbag,
                            _out_ LIVE_HANDLE       *pLive_handle )
{
    XDEBUG_DEFINE_FUNC("LIVE_Start")
    XSTATUS             stat;
    XSTATUS             convert_stat;
    LIVE_STORE          *pThis = XNULL;
    /* locator string */
    XUCHAR              src_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    XUCHAR              dest_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    XBOOL               isPVREnabled = XTRUE; /* PVR_ENABLED_CODE */
    XPVR_ENABLED_INFO   enabledInfo;        /* which PVR activity is enabled/disabled */
    LIVE_HANDLE         Live_handle_buf[LIVE_MAX_NUM_OF_HANDLES_PER_DEST];
    XULONG              Num_live_handles;
    LIVE_CONFIG         configuration;
    XBOOL               is_action_set;
    XBOOL               is_strategy_set;
    XBOOL               is_priority_set;
    XBOOL               is_running_priority_set = XFALSE;
    XBOOL               is_specific_physical_tuner_set;
    XBOOL               is_stop_mode_set;
    XBOOL               is_speed_set = XFALSE;
    XBOOL               is_origin_set = XFALSE;
    XBOOL               is_position_set = XFALSE;
    E_JOB_PRIORITY      running_priority;
    XBOOL               is_Live_type_set = XFALSE;
    XBOOL        is_live_decoder_set = XFALSE;

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    LIVE_STORE*         live_storp_with_reusable_xconn = NULL;
#endif

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();
    if( stat == X_OK )
        stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);
    if (stat == X_OK && isPVREnabled == XFALSE && enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL)
        stat = XSTATUS_PVR_NOT_ENABLED;

    /* Live has to set these value even if the engine is not setting these value since the pannel decides
    to call SetSpeed and SetPosition function based on whether the values set to these variable is illegal or not */

    configuration.speed = XPVR_IP_LIVE_SPEED_ILLEGAL;
    configuration.origin = XPVR_IP_LIVE_ORIGIN_ILLEGAL;
    configuration.position_in_ms = XPVR_IP_LIVE_OFFSET_ILLEGAL;
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
    configuration.player_unique_id = PLAYER_HANDLE_ILLEGAL;
#endif
    configuration.live_type = XPVR_LIVE_TYPE_MAIN;
    configuration.decoder_type = DECODER_TYPE_DEFAULT;

    convert_stat = Live_Pbag_GetAllSetItems( hLivePbag,
                            &configuration.action,                  &is_action_set,
                            &configuration.strategy,                &is_strategy_set,
                            &configuration.priority,                &is_priority_set,
                            &running_priority,                      &is_running_priority_set,
                            &configuration.specific_physical_tuner, &is_specific_physical_tuner_set,
                            &configuration.stop_mode,               &is_stop_mode_set ,
                            &configuration.speed,                   &is_speed_set,
                            &configuration.origin,                  &is_origin_set,
                            &configuration.position_in_ms,          &is_position_set,
                            &configuration.live_type,               &is_Live_type_set,
                            &configuration.decoder_type,            &is_live_decoder_set
                            );

    if( X_OK == convert_stat )
    {
        /* printing the request */
        XDEBUG_LOW_REPORT_0(0u,"------------- New request -------------");
        TYPE2STR_Xlocator( pSrc, src_xloc_str );
        XDEBUG_LOW_REPORT_1(0u, "xloc_Src= %s", src_xloc_str );
        TYPE2STR_Xlocator( pDest, dest_xloc_str );
        XDEBUG_LOW_REPORT_1(0u, "xloc_Dest= %s", dest_xloc_str );
        XDEBUG_LOW_REPORT_1(0u, "%s",
                        LiveActionAndStrategy2Str( configuration.action, configuration.strategy ) );
        XDEBUG_LOW_REPORT_3(0u, "priority = %d, tuner = %d, stop_mode = %d",
                        configuration.priority,
                        ( XTRUE == is_specific_physical_tuner_set ) ? configuration.specific_physical_tuner : 0,
                        configuration.stop_mode );
        if( XTRUE == is_running_priority_set )
        {
            XDEBUG_LOW_REPORT_1(0u, "running_priority = %d", running_priority );
        }
        if(is_Live_type_set == XTRUE)
        {
          XDEBUG_LOW_REPORT_1(0u, "Live Type = %d", configuration.live_type );
        }

        XDEBUG_LOW_REPORT_0(0u,"----------------- end -----------------");
    }

    if( XSTATUS_PVR_NOT_ENABLED == stat )
    {
        XDEBUG_LOW_REPORT_0(0u, "--- The request is deflected! PVR not enabled! ---" );
        XDEBUG_MILESTONE_7( 0u, "started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
            src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
            configuration.priority, configuration.specific_physical_tuner,
            stat);

        MIL_LOG_8(
            stat,
            START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
            src_xloc_str,           XCONNECTION_INVALID,
            dest_xloc_str,          configuration.action,
            configuration.strategy, configuration.priority,
            configuration.specific_physical_tuner, stat);

        return stat;
    }
    if( X_OK != convert_stat )
    {
        XDEBUG_ERROR_0(0u, "--- The request is deflected! Error convert PBAG! ---" );
        return convert_stat;
    }

    LIVE_DebugDisplay();

    /* Check of live request about a correctness. */
    if( X_OK == stat )
    {
        stat = LiveVerifyRequest( pSrc, pDest, &configuration,
                                is_action_set, is_strategy_set,
                                is_priority_set, is_running_priority_set,
                                is_specific_physical_tuner_set);
        if( X_OK != stat )
        {
            XDEBUG_MILESTONE_7( 0u,
                "started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
                src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
                configuration.priority, configuration.specific_physical_tuner,
                stat);

            MIL_LOG_8(
                stat,
                START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
                src_xloc_str,           XCONNECTION_INVALID,
                dest_xloc_str,          configuration.action,
                configuration.strategy, configuration.priority,
                configuration.specific_physical_tuner, stat);

            return stat;
        }
    }

    /*
     * Lock the Live module data.
     * This is done now, because we want to make sure that another live handle is not created
     * between the time when we check the Num_live_handles (see below), and the time we create
     * our new handle.
     */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        XDEBUG_MILESTONE_7( 0u,"started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
            src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
            configuration.priority, configuration.specific_physical_tuner,
            stat);

        MIL_LOG_8(
            stat,
            START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
            src_xloc_str,           XCONNECTION_INVALID,
            dest_xloc_str,          configuration.action,
            configuration.strategy, configuration.priority,
            configuration.specific_physical_tuner, stat);

        return X_ERROR;
    }

    /* Make sure we don't have too many live handles open */
    if ( X_OK == stat )
    {
        stat = LIVE_FindByDest( pDest, &Num_live_handles, Live_handle_buf );
        if( X_OK == stat )
        {
            if( !XDEBUG_CHECK_ABORT( LIVE_MAX_NUM_OF_HANDLES_PER_DEST > Num_live_handles ) )
            {
                stat = X_ERROR;
            }
        }
        if( X_OK != stat )
        {
            /* We're about to exit, release the lock! */
            if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
            {
                stat = X_ERROR;
            }

            XDEBUG_MILESTONE_7( 0u,
                "started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
                src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
                configuration.priority, configuration.specific_physical_tuner,
                stat);

            MIL_LOG_8(
                    stat,
                    START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
                    src_xloc_str,           XCONNECTION_INVALID,
                    dest_xloc_str,          configuration.action,
                    configuration.strategy, configuration.priority,
                    configuration.specific_physical_tuner, stat);

            return stat;
        }
    }

    /* Allocate store for this request */
    if( X_OK == stat )
    {
        stat = LiveAllocStore( &pThis );
    }

    if( X_OK == stat )
    {
        XDEBUG_ASSERT( XNULL != pThis );
        /* Save request data */
        pThis->src = *pSrc;
        pThis->dest = *pDest;
        pThis->configuration = configuration;

        /* make the tuning specifically on TunerNumber */
        pThis->order_make_tuning_on_tuner =
            ( ( pThis->configuration.strategy & F_XPVR_LIVE_STRATEGY_USE_TUNER ) != 0 )
                                        ? XTRUE : XFALSE;

        /*In case of conflict, the live request will be queued and executed
        when resources are freed. */
        pThis->order_deffered_tune =
            IS_BIT( pThis->configuration.strategy, F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE );

        pThis->order_retry_on_suspension =
            IS_BIT( pThis->configuration.strategy, F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION );

        if( XTRUE == is_running_priority_set )
        {
            pThis->is_running_priority_valid = XTRUE;
            pThis->running_priority = running_priority;
        }
        else if( IS_BIT( pThis->configuration.strategy, F_XPVR_LIVE_STRATEGY_FORCE_TUNE ) )
        {
            /* simulation F_XPVR_LIVE_STRATEGY_FORCE_TUNE via "priority -- running_priority solution" */
            XDEBUG_WARNING_0(0u, "simulation F_XPVR_LIVE_STRATEGY_FORCE_TUNE via [priority -- running_priority] solution" );
            pThis->is_running_priority_valid = XTRUE;
            pThis->running_priority = pThis->configuration.priority;
            pThis->configuration.priority = E_JOB_PRIORITY_LIVE_HIGH;
            pThis->configuration.strategy = pThis->configuration.strategy & (~((XULONG)F_XPVR_LIVE_STRATEGY_FORCE_TUNE));
        }

        /* is query only is on */
        pThis->order_query_only =
            IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_QUERY_ONLY );

        XDEBUG_LOW_REPORT_1(0u,"pThis->order_query_only = %d ",pThis->order_query_only);

        if( XFALSE == pThis->order_query_only )
        {
            /* For QUERY_ONLY to transfer the data in RCM and to not carry out them! */
            pThis->order_tuner_allocate =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_ALLOCATE );
            pThis->order_tuner_configure =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_CONFIGURE );
            pThis->order_background =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_BACKGROUND );
            pThis->order_allow_run_after_config =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_RUN );
            pThis->order_tuner_no_retune_only =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_NO_RETUNE_ONLY );
            pThis->order_tuner_no_retune = ( pThis->order_tuner_no_retune_only ) ? XTRUE :
                                        ( IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_NO_RETUNE ) );
        }

        {/* currently ABR and HTTP uses XHTTP_FRONTEND .This way of setting  is_ip_live has to be changed
              if we have an IP connection on other front end like XIP_FRONTEND */
            XFRONTEND_TYPE frontend_type = XINVALID_FRONTEND;

#ifdef XTVSER_FEATURE_IP_ABR_STREAMING
            stat = XMW_LOCATOR_GetFrontEndType (&(pThis->src),&frontend_type);
#endif

            if((stat == X_OK) && ( frontend_type == XHTTP_FRONTEND))
                pThis->is_ip_live = XTRUE;


            if ((stat == X_OK) && (frontend_type == XHTTP_FRONTEND) &&
                (is_position_set == XTRUE) &&
                (configuration.position_in_ms != XPVR_IP_LIVE_OFFSET_ILLEGAL))
            {
                pThis->is_repg_live = XTRUE;
            }


            pThis->configuration.speed = configuration.speed;
            pThis->configuration.origin = configuration.origin;
            pThis->configuration.position_in_ms = configuration.position_in_ms;
        }

        /* Run FSM synchronously because in "query only" request we need
        a synchronous result */
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
        if((!pThis->order_query_only) && (pThis->order_allow_run_after_config) &&
            (Live_IsFastChannelZapAllowed()) &&
            (LIVE_FindLiveFitForXconReUse(pThis,&live_storp_with_reusable_xconn)== X_OK) &&
            (live_storp_with_reusable_xconn != XNULL))
        {
            XDEBUG_LOW_REPORT_3(0u, "Reuse the Xcon %d used by live :%0x for the new live :%0x",
                                        live_storp_with_reusable_xconn->xconn,
                                        live_storp_with_reusable_xconn->live_handle,
                                        pThis->live_handle);
            FSM_Input( pThis->fsm, E_LIVE_INPUT_NEW_REQUEST_FOR_WAIT_STOP);
        }
        else
#endif
        {
            /* Run FSM synchronously because in "query only" request we need
            a synchronous result */
            FSM_Input( pThis->fsm, E_LIVE_INPUT_NEW_REQUEST );
        }

        if( X_OK == pThis->last_status )
        {
            *pLive_handle = pThis->live_handle;
            if( ( X_OK == pThis->return_status ) &&
                ( pThis->order_tuner_no_retune ) )
            {
                stat = ( pThis->is_tuner_no_retune ) ?
                                        XSTATUS_OK_NO_RETUNE : XSTATUS_OK_TUNER_CHANGED;
            }
            else
            {
                stat = pThis->return_status;
            }
        }
        else
        {
            stat = pThis->last_status;
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    LIVE_DebugDisplay();
    XDEBUG_LOW_REPORT_1(0u, "--- end of new request. %s ---", TYPE2STR_XStatus( stat ) );
    if (stat == X_OK || stat == XSTATUS_OK_TUNER_CHANGED || stat == XSTATUS_OK_NO_RETUNE) {
        XDEBUG_MILESTONE_9( 0u,
            "started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, live_handle=0x%04X, xcon=%d, stat=%d \n",
            src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
            configuration.priority, configuration.specific_physical_tuner,
            pThis->live_handle,pThis->xconn,stat);

        MIL_LOG_8(
            0,
            START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
            src_xloc_str,           pThis->xconn,
            dest_xloc_str,          configuration.action,
            configuration.strategy, configuration.priority,
            configuration.specific_physical_tuner, stat);

    }
    else {
        XDEBUG_MILESTONE_7( 0u,"started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
            src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
            configuration.priority, configuration.specific_physical_tuner,
            stat);

        MIL_LOG_8(
            stat,
            START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
            src_xloc_str,           XCONNECTION_INVALID,
            dest_xloc_str,          configuration.action,
            configuration.strategy, configuration.priority,
            configuration.specific_physical_tuner, stat);
    }
    return stat;
}
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
PRVFUNC STATUS LIVE_UStart(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *phandlePlugin )
{
    XDEBUG_DEFINE_FUNC("LIVE_UStart")
    XSTATUS             stat = X_OK;
    XSTATUS             convert_stat = X_OK;
    LIVE_STORE          *pThis = XNULL;
    /* locator string */
    XUCHAR              src_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    XUCHAR              dest_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    XBOOL               isPVREnabled = XTRUE; /* PVR_ENABLED_CODE */
    XPVR_ENABLED_INFO   enabledInfo;        /* which PVR activity is enabled/disabled */
    LIVE_HANDLE         Live_handle_buf[LIVE_MAX_NUM_OF_HANDLES_PER_DEST];
    XULONG              Num_live_handles;
    LIVE_CONFIG         configuration;
    XBOOL               is_action_set;
    XBOOL               is_strategy_set;
    XLOCATOR            pSrc;
    XLOCATOR            pDest;
    XBOOL               is_priority_set;
    XBOOL               is_running_priority_set = XFALSE;
    XBOOL               is_specific_physical_tuner_set;
    XBOOL               is_stop_mode_set;
    XBOOL               is_speed_set = XFALSE;
    XBOOL               is_origin_set = XFALSE;
    XBOOL               is_position_set = XFALSE;
    E_JOB_PRIORITY      running_priority;
    SERVICE_REF         ser_ref;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    ULIVE_STORE*        live_storp_with_reusable_xconn = NULL;
#endif

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    *phandlePlugin = (PLAYER_SESSION_HANDLE)LIVE_HANDLE_ILLEGAL;

    stat = LiveGetFatalError();
    if( stat == X_OK )
        stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);
    if (stat == X_OK && isPVREnabled == XFALSE && enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL)
        stat = XSTATUS_PVR_NOT_ENABLED;

    /* Live has to set these value even if the engine is not setting these value since the pannel decides
    to call SetSpeed and SetPosition function based on whether the values set to these variable is illegal or not */

    configuration.speed = XPVR_IP_LIVE_SPEED_ILLEGAL;
    configuration.origin = XPVR_IP_LIVE_ORIGIN_ILLEGAL;
    configuration.position_in_ms = XPVR_IP_LIVE_OFFSET_ILLEGAL;


    configuration.action = st_param->start_param.live.action;
    if(configuration.action != F_XPVR_LIVE_TUNER_NONE)
        is_action_set = XTRUE;

    configuration.strategy = st_param->start_param.live.strategy;
    if(configuration.strategy != F_XPVR_LIVE_STRATEGY_NONE)
        is_strategy_set = XTRUE;

    configuration.priority = st_param->start_param.live.priority;
    if(configuration.priority != E_JOB_PRIORITY_INVALID)
        is_priority_set = XTRUE;


    configuration.specific_physical_tuner  = st_param->start_param.live.specific_physical_tuner;

    if(!(( configuration.specific_physical_tuner <= PANEL_TUNER_UNDEFINED ) ||
            ( configuration.specific_physical_tuner > MW_MAX_TUNERS )) )
        is_specific_physical_tuner_set = XTRUE;

    configuration.stop_mode = st_param->start_param.live.stop_mode;

    configuration.speed = st_param->start_param.live.speed;
    if(configuration.speed != XPVR_IP_LIVE_SPEED_ILLEGAL)
        is_speed_set = XTRUE;

    configuration.origin = st_param->start_param.live.origin;
    if(configuration.origin != XPVR_IP_LIVE_ORIGIN_ILLEGAL)
        is_origin_set = XTRUE;

    configuration.position_in_ms = st_param->start_param.live.position_in_ms;
    if(configuration.origin != XPVR_IP_LIVE_OFFSET_ILLEGAL)
        is_position_set = XTRUE;

    running_priority = st_param->start_param.live.running_priority;

    if(running_priority!= E_JOB_PRIORITY_INVALID)
        is_running_priority_set = XTRUE;

    configuration.player_unique_id = st_param->unique_id;


    if(stat == X_OK)
        stat = XMW_LOCATOR_MakeContext(st_param->context_id,&pDest);

    if(stat == X_OK){
        /*interaction with content util to get the Prog ram id form the the Sorce locator and for the destination using cntext locator*/
        stat = CU_GetContentReference(st_param->content_id,CU_GET_REF_TYPE_SERVICE_REF,&ser_ref,sizeof(SERVICE_REF));
        if(stat == X_OK)
        stat = APPBASE_GetSourceLocatorFromServiceRef(&ser_ref,&pSrc, XFALSE);

        if(stat!= X_OK)
            stat = LIVE_ERR_PARAM_ERROR;
    }

    if( X_OK == stat )
    {
        /* printing the request */
        XDEBUG_LOW_REPORT_0(0u,"------------- New request -------------");
        TYPE2STR_Xlocator( &pSrc, src_xloc_str );
        XDEBUG_LOW_REPORT_1(0u, "xloc_Src= %s", src_xloc_str );
        TYPE2STR_Xlocator( &pDest, dest_xloc_str );
        XDEBUG_LOW_REPORT_1(0u, "xloc_Dest= %s", dest_xloc_str );
        XDEBUG_LOW_REPORT_1(0u, "%s",
                        LiveActionAndStrategy2Str( configuration.action, configuration.strategy ) );
        XDEBUG_LOW_REPORT_3(0u, "priority = %d, tuner = %d, stop_mode = %d",
                        configuration.priority,
                        ( XTRUE == configuration.specific_physical_tuner ) ? configuration.specific_physical_tuner : 0,
                        configuration.stop_mode );
        if( XTRUE == is_running_priority_set )
        {
            XDEBUG_LOW_REPORT_1(0u, "running_priority = %d", running_priority );
        }

        XDEBUG_LOW_REPORT_0(0u,"----------------- end -----------------");
    }

    if( XSTATUS_PVR_NOT_ENABLED == stat )
    {
        XDEBUG_LOW_REPORT_0(0u, "--- The request is deflected! PVR not enabled! ---" );
        XDEBUG_MILESTONE_7( 0u, "started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
            src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
            configuration.priority, configuration.specific_physical_tuner,
            stat);

        MIL_LOG_8(
            stat,
            START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
            src_xloc_str,           XCONNECTION_INVALID,
            dest_xloc_str,          configuration.action,
            configuration.strategy, configuration.priority,
            configuration.specific_physical_tuner, stat);

        return stat;
    }
    if( X_OK != stat )
    {
        XDEBUG_ERROR_0(0u, "--- The request is deflected! in forming locator ---" );
        return stat;
    }
    LIVE_DebugDisplay();
    /* Check of live request about a correctness. */
    if( X_OK == stat )
    {
        stat = LiveVerifyRequest( &pSrc, &pDest, &configuration,
                                is_action_set, is_strategy_set,
                                is_priority_set, is_running_priority_set,
                                is_specific_physical_tuner_set);
        if( X_OK != stat )
        {
            XDEBUG_MILESTONE_7( 0u,
                "started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
                src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
                configuration.priority, configuration.specific_physical_tuner,
                stat);

            MIL_LOG_8(
                stat,
                START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
                src_xloc_str,           XCONNECTION_INVALID,
                dest_xloc_str,          configuration.action,
                configuration.strategy, configuration.priority,
                configuration.specific_physical_tuner, stat);

            return LiveConvertXstatusToPstatus(stat);
        }
    }

    /*
     * Lock the Live module data.
     * This is done now, because we want to make sure that another live handle is not created
     * between the time when we check the Num_live_handles (see below), and the time we create
     * our new handle.
     */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        XDEBUG_MILESTONE_7( 0u,"started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
            src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
            configuration.priority, configuration.specific_physical_tuner,
            stat);

        MIL_LOG_8(
            stat,
            START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
            src_xloc_str,           XCONNECTION_INVALID,
            dest_xloc_str,          configuration.action,
            configuration.strategy, configuration.priority,
            configuration.specific_physical_tuner, stat);

        return X_ERROR;
    }

    /* Make sure we don't have too many live handles open */
    if ( X_OK == stat )
    {
        stat = LIVE_FindByDest( &pDest, &Num_live_handles, Live_handle_buf );
        if( X_OK == stat )
        {
            if( !XDEBUG_CHECK_ABORT( LIVE_MAX_NUM_OF_HANDLES_PER_DEST > Num_live_handles ) )
            {
                stat = X_ERROR;
            }
        }
        if( X_OK != stat )
        {
            /* We're about to exit, release the lock! */
            if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
            {
                stat = X_ERROR;
            }

            XDEBUG_MILESTONE_7( 0u,
                "started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
                src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
                configuration.priority, configuration.specific_physical_tuner,
                stat);

            MIL_LOG_8(
                    stat,
                    START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
                    src_xloc_str,           XCONNECTION_INVALID,
                    dest_xloc_str,          configuration.action,
                    configuration.strategy, configuration.priority,
                    configuration.specific_physical_tuner, stat);

            return stat;
        }
    }

    /* Allocate store for this request */
    if( X_OK == stat )
    {
        stat = LiveAllocStore( &pThis );
    }

    if( X_OK == stat )
    {
        XDEBUG_ASSERT( XNULL != pThis );
        /* Save request data */
        pThis->src = pSrc;
        pThis->dest = pDest;
        pThis->configuration = configuration;
        /* make the tuning specifically on TunerNumber */
        pThis->order_make_tuning_on_tuner =
            ( ( pThis->configuration.strategy & F_XPVR_LIVE_STRATEGY_USE_TUNER ) != 0 )
                                        ? XTRUE : XFALSE;

        /*In case of conflict, the live request will be queued and executed
        when resources are freed. */
        pThis->order_deffered_tune =
            IS_BIT( pThis->configuration.strategy, F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE );

        pThis->order_retry_on_suspension =
            IS_BIT( pThis->configuration.strategy, F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION );

        if( XTRUE == is_running_priority_set )
        {
            pThis->is_running_priority_valid = XTRUE;
            pThis->running_priority = running_priority;
        }
        else if( IS_BIT( pThis->configuration.strategy, F_XPVR_LIVE_STRATEGY_FORCE_TUNE ) )
        {
            /* simulation F_XPVR_LIVE_STRATEGY_FORCE_TUNE via "priority -- running_priority solution" */
            XDEBUG_WARNING_0(0u, "simulation F_XPVR_LIVE_STRATEGY_FORCE_TUNE via [priority -- running_priority] solution" );
            pThis->is_running_priority_valid = XTRUE;
            pThis->running_priority = pThis->configuration.priority;
            pThis->configuration.priority = E_JOB_PRIORITY_LIVE_HIGH;
            pThis->configuration.strategy = pThis->configuration.strategy & (~((XULONG)F_XPVR_LIVE_STRATEGY_FORCE_TUNE));
        }

        /* is query only is on */
        pThis->order_query_only =
            IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_QUERY_ONLY );

        XDEBUG_LOW_REPORT_1(0u,"pThis->order_query_only = %d ",pThis->order_query_only);

        if( XFALSE == pThis->order_query_only )
        {
            /* For QUERY_ONLY to transfer the data in RCM and to not carry out them! */
            pThis->order_tuner_allocate =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_ALLOCATE );
            pThis->order_tuner_configure =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_CONFIGURE );
            pThis->order_background =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_BACKGROUND );
            pThis->order_allow_run_after_config =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_RUN );
            pThis->order_tuner_no_retune_only =
                IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_NO_RETUNE_ONLY );
            pThis->order_tuner_no_retune = ( pThis->order_tuner_no_retune_only ) ? XTRUE :
                                        ( IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_NO_RETUNE ) );
        }

        {/* currently ABR and HTTP uses XHTTP_FRONTEND .This way of setting  is_ip_live has to be changed
              if we have an IP connection on other front end like XIP_FRONTEND */
            XFRONTEND_TYPE frontend_type = XINVALID_FRONTEND;

#ifdef XTVSER_FEATURE_IP_ABR_STREAMING
            stat = XMW_LOCATOR_GetFrontEndType (&(pThis->src),&frontend_type);
#endif

            if((stat == X_OK) && ( frontend_type == XHTTP_FRONTEND))
                pThis->is_ip_live = XTRUE;

            pThis->configuration.speed = configuration.speed;
            pThis->configuration.origin = configuration.origin;
            pThis->configuration.position_in_ms = configuration.position_in_ms;
        }

        /* Run FSM synchronously because in "query only" request we need
        a synchronous result */
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
        if((!pThis->order_query_only) && (pThis->order_allow_run_after_config) &&
            (Live_IsFastChannelZapAllowed()) &&
            (LIVE_FindLiveFitForXconReUse(pThis,&live_storp_with_reusable_xconn)== X_OK) &&
            (live_storp_with_reusable_xconn != XNULL))
        {
            XDEBUG_LOW_REPORT_3(0u, "Reuse the Xcon %d used by live :%0x for the new live :%0x",
                                        live_storp_with_reusable_xconn->xconn,
                                        live_storp_with_reusable_xconn->live_handle,
                                        pThis->live_handle);
            FSM_Input( pThis->fsm, E_LIVE_INPUT_NEW_REQUEST_FOR_WAIT_STOP);
        }
        else
#endif
        {
            /* Run FSM synchronously because in "query only" request we need
            a synchronous result */
            FSM_Input( pThis->fsm, E_LIVE_INPUT_NEW_REQUEST );
        }

        if( X_OK == pThis->last_status )
        {
            *phandlePlugin = (PLAYER_SESSION_HANDLE)pThis->live_handle;
            if( ( X_OK == pThis->return_status ) &&
                ( pThis->order_tuner_no_retune ) )
            {
                stat = ( pThis->is_tuner_no_retune ) ?
                                        XSTATUS_OK_NO_RETUNE : XSTATUS_OK_TUNER_CHANGED;
            }
            else
            {
                stat = pThis->return_status;
            }
        }
        else
        {
            stat = pThis->last_status;
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    LIVE_DebugDisplay();
    XDEBUG_LOW_REPORT_1(0u, "--- end of new request. %s ---", TYPE2STR_XStatus( stat ) );
    if (stat == X_OK || stat == XSTATUS_OK_TUNER_CHANGED || stat == XSTATUS_OK_NO_RETUNE) {
        XDEBUG_MILESTONE_9( 0u,
            "started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, live_handle=0x%04X, xcon=%d, stat=%d \n",
            src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
            configuration.priority, configuration.specific_physical_tuner,
            pThis->live_handle,pThis->xconn,stat);

        MIL_LOG_8(
            0,
            START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
            src_xloc_str,           pThis->xconn,
            dest_xloc_str,          configuration.action,
            configuration.strategy, configuration.priority,
            configuration.specific_physical_tuner, stat);

    }
    else {
        XDEBUG_MILESTONE_7( 0u,"started live src=%s, dest=%s, action=0x%08X, strategy=0x%08X, priority=%d, tuner=%d, stat=%d \n",
            src_xloc_str, dest_xloc_str, configuration.action, configuration.strategy,
            configuration.priority, configuration.specific_physical_tuner,
            stat);

        MIL_LOG_8(
            stat,
            START_LIVE_REQUEST__SRC_s_XCON_d_DEST_s_LIVE_ACTION_d_LIVE_STRATEGY_x_LIVE_PRIORITY_d_PTUNER_d_STAT_d,
            src_xloc_str,           XCONNECTION_INVALID,
            dest_xloc_str,          configuration.action,
            configuration.strategy, configuration.priority,
            configuration.specific_physical_tuner, stat);
    }
    return LiveConvertXstatusToPstatus(stat);
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS LIVE_Stop( _in_ LIVE_HANDLE live_handle )
{
    XDEBUG_DEFINE_FUNC("LIVE_Stop")
    XSTATUS     stat;
    XMSG        msg;
    LIVE_STORE  *pLive_store = XNULL;

    XDEBUG_LOW_REPORT_1(0u, ": Start hLive 0x%08X", live_handle );
    stat = LiveGetFatalError();

    if( LIVE_HANDLE_ILLEGAL == live_handle )
    {
        return X_ERROR;
    }

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    stat = LiveFindStore( live_handle, &pLive_store );

    if( X_OK == stat )
    {
        COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_STOP );
        LiveSendMessage( &msg );
    }
    else
    {
        stat = X_ERROR;
    }

    MIL_LOG_1(stat, STOP_LIVE_REQUEST__XCON_d, pLive_store->xconn);

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    if (stat == X_OK) {
        XDEBUG_MILESTONE_2( 0u,"stopped live xcon=%d, stat=%d \n", pLive_store->xconn, stat);
    }
    else {
        XDEBUG_MILESTONE_1( 0u,"stopped live request stat=%d \n", stat);
    }

    return stat;
}
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
PRVFUNC STATUS LIVE_UStop( PLAYER_SESSION_HANDLE pHandle,PLAYER_STOP_MODE stop_mode, ULONG stop_reason )
{
    XDEBUG_DEFINE_FUNC("LIVE_UStop")
    XSTATUS     stat;
    XMSG        msg;
    LIVE_STORE  *pLive_store = XNULL;
    LIVE_HANDLE live_handle;
    live_handle = (LIVE_HANDLE)pHandle;
    XDEBUG_LOW_REPORT_1(0u, ": Start hLive 0x%08X", live_handle );
    stat = LiveGetFatalError();
    if( LIVE_HANDLE_ILLEGAL == live_handle )
    {
        return X_ERROR;
    }
    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }
    stat = LiveFindStore( live_handle, &pLive_store );
    if( X_OK == stat )
    {
        COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_STOP );
        LiveSendMessage( &msg );
    }
    else
    {
        stat = X_ERROR;
    }
    MIL_LOG_1(stat, STOP_LIVE_REQUEST__XCON_d, pLive_store->xconn);
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }
    if (stat == X_OK) {
        XDEBUG_MILESTONE_2( 0u,"stopped live xcon=%d, stat=%d \n", pLive_store->xconn, stat);
    }
    else {
        XDEBUG_MILESTONE_1( 0u,"stopped live request stat=%d \n", stat);
    }
    return LiveConvertXstatusToPstatus(stat);
}
#endif
/*===========================================================================*/

PUBFUNC XSTATUS Live_SetSpeed(_in_  LIVE_HANDLE live_handle,_in_  XLONG  speed)
{
    XDEBUG_DEFINE_FUNC("Live_SetSpeed")

    XSTATUS stat = X_OK;
    LIVE_STORE  *pLive_store = NULL;
    XUSHORT     internal_live_state = E_LIVE_INT_STATE_NONE;

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }

    /* Fetch the associated live session object */
    if (stat == X_OK) {
        stat = LiveFindStore(live_handle,&pLive_store);
    }

    /* Check the state - if it is an ip live */
    if ((stat == X_OK) && (pLive_store->is_ip_live == XTRUE)) {
        stat = FSM_GetState( pLive_store->fsm, &internal_live_state );
    }
    else{
        XDEBUG_WARNING_1(0u,"live handle:0x%x is not of ABR :So cant set speed \n",live_handle);
        stat = LIVE_ERR_PARAM_ERROR;
    }


    if (stat == X_OK) {
        /* If currently running, call the PANEL to set the speed. */
        if (internal_live_state == E_LIVE_INT_STATE_LIVE_RUNNING) {
            stat = PANEL_LiveSetSpeed (pLive_store->xconn, speed);
        } else {
            stat = LIVE_ERR_NOT_RUNNING;
        }
    }

    if (stat == X_OK) {
        XDEBUG_MILESTONE_3( 0u, "set speed:%d, live handle:0x%x, stat:%d \n",speed, live_handle, stat);
        XDEBUG_HIGH_REPORT_3(0u,"finished speed:%d, live handle:0x%x, stat:%d \n",speed, live_handle, stat);
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }

    if (pLive_store != XNULL) {
        MIL_LOG_2(stat, SET_LIVE_SPEED_REQUEST__XCON_d_SPEED_d, pLive_store->xcon, speed);
    }

    return stat;
}
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
PRVFUNC STATUS Live_USetSpeed(_in_  PLAYER_SESSION_HANDLE pHandle,
                _in_  XLONG  speed)
{
    XDEBUG_DEFINE_FUNC("Live_SetSpeed")
    XSTATUS stat = X_OK;
    LIVE_STORE  *pLive_store = NULL;
    XUSHORT     internal_live_state = E_LIVE_INT_STATE_NONE;
    LIVE_HANDLE live_handle;
    live_handle = (LIVE_HANDLE)pHandle;
    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }
    /* Fetch the associated live session object */
    if (stat == X_OK) {
        stat = LiveFindStore(live_handle,&pLive_store);
    }
    /* Check the state - if it is an ip live */
    if ((stat == X_OK) && (pLive_store->is_ip_live == XTRUE)) {
        stat = FSM_GetState( pLive_store->fsm, &internal_live_state );
    }
    else{
        XDEBUG_WARNING_1(0u,"live handle:0x%x is not of ABR :So cant set speed \n",live_handle);
        stat = LIVE_ERR_PARAM_ERROR;
    }
    if (stat == X_OK) {
        /* If currently running, call the PANEL to set the speed. */
        if (internal_live_state == E_LIVE_INT_STATE_LIVE_RUNNING) {
            stat = PANEL_LiveSetSpeed (pLive_store->xconn, speed);
        } else {
            stat = LIVE_ERR_NOT_RUNNING;
        }
    }
    if (stat == X_OK) {
        XDEBUG_MILESTONE_3( 0u, "set speed:%d, live handle:0x%x, stat:%d \n",speed, live_handle, stat);
        XDEBUG_HIGH_REPORT_3(0u,"finished speed:%d, live handle:0x%x, stat:%d \n",speed, live_handle, stat);
    }
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }
    if (pLive_store != XNULL) {
        MIL_LOG_2(stat, SET_LIVE_SPEED_REQUEST__XCON_d_SPEED_d, pLive_store->xcon, speed);
    }
    return LiveConvertXstatusToPstatus(stat);
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS Live_SetPosition(_in_  LIVE_HANDLE live_handle,
                        _in_  XPOSITION_OFFSET pos_origin,_in_  XDURATION  pos_in_ms)
{
    XDEBUG_DEFINE_FUNC("Live_SetPosition")

    XSTATUS stat = X_OK;
    LIVE_STORE  *pLive_store = NULL;
    XUSHORT     internal_live_state = E_LIVE_INT_STATE_NONE;

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }

    stat = LiveFindStore( live_handle, &pLive_store );

    /* Check the state - if it is an ip live */
    if ((stat == X_OK) && (pLive_store->is_ip_live == XTRUE)) {
        stat = FSM_GetState( pLive_store->fsm, &internal_live_state );
    }
    else{
        XDEBUG_WARNING_1(0u,"live handle:0x%x is not of ABR :So cant set Position \n",live_handle);
        stat = LIVE_ERR_PARAM_ERROR;
    }

    if (stat == X_OK) {
        /* If currently running, call the PANEL to set the speed. */
        if (internal_live_state == E_LIVE_INT_STATE_LIVE_RUNNING) {
            stat = PANEL_LiveSetOffset (pLive_store->xconn, pos_origin, pos_in_ms);

        } else {
            stat = LIVE_ERR_NOT_RUNNING;
        }
    }

    if (stat == X_OK) {
        XDEBUG_MILESTONE_4( 0u,"set position origin:%d, position:%d, live handle:0x%x, stat:%d \n",
                            pos_origin, pos_in_ms, live_handle, stat);


        XDEBUG_HIGH_REPORT_4(0u,"finished origin:%d, position:%d, live handle:0x%x, stat:%d \n",
                            pos_origin, pos_in_ms, live_handle, stat);

    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }
    if (pLive_store != XNULL) {
        MIL_LOG_3(stat, SET_LIVE_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d, pLive_store->xconn, pos_origin, pos_in_ms);
    }

    return stat;
}
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
PRVFUNC STATUS Live_USetPosition(_in_  PLAYER_SESSION_HANDLE pHandle,
                        _in_  PLAYER_OFFSET pos_origin,
                        _in_  XLONG  pos_in_ms)
{
    XDEBUG_DEFINE_FUNC("Live_SetPosition")
    XSTATUS stat = X_OK;
    LIVE_STORE  *pLive_store = NULL;
    XUSHORT     internal_live_state = E_LIVE_INT_STATE_NONE;
    LIVE_HANDLE live_handle;
    live_handle = (LIVE_HANDLE)pHandle;
    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }
    stat = LiveFindStore( live_handle, &pLive_store );
    /* Check the state - if it is an ip live */
    if ((stat == X_OK) && (pLive_store->is_ip_live == XTRUE)) {
        stat = FSM_GetState( pLive_store->fsm, &internal_live_state );
    }
    else{
        XDEBUG_WARNING_1(0u,"live handle:0x%x is not of ABR :So cant set Position \n",live_handle);
        stat = LIVE_ERR_PARAM_ERROR;
    }
    if (stat == X_OK) {
        /* If currently running, call the PANEL to set the speed. */
        if (internal_live_state == E_LIVE_INT_STATE_LIVE_RUNNING) {
            stat = PANEL_LiveSetOffset (pLive_store->xconn, pos_origin, pos_in_ms);
        } else {
            stat = LIVE_ERR_NOT_RUNNING;
        }
    }
    if (stat == X_OK) {
        XDEBUG_MILESTONE_4( 0u,"set position origin:%d, position:%d, live handle:0x%x, stat:%d \n",
                            pos_origin, pos_in_ms, live_handle, stat);
        XDEBUG_HIGH_REPORT_4(0u,"finished origin:%d, position:%d, live handle:0x%x, stat:%d \n",
                            pos_origin, pos_in_ms, live_handle, stat);
    }
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }
    if (pLive_store != XNULL) {
        MIL_LOG_3(stat, SET_LIVE_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d, pLive_store->xconn, pos_origin, pos_in_ms);
    }
    return LiveConvertXstatusToPstatus(stat);
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS Live_GetSpeed(_in_  LIVE_HANDLE live_handle,
                              _out_ XLONG  *pSpeed)
{
    XDEBUG_DEFINE_FUNC("Live_GetSpeed")

    XSTATUS stat = X_OK;
    PANEL_XCON_STATUS   panel_state         = PANEL_XCON_STATUS_UNDEFINED;
    LIVE_STORE *ppLive_store = XNULL;   /* live session object */
    XUSHORT internal_live_state = E_LIVE_INT_STATE_NONE; /* internal state -
                                                                      (whether live running) */

    *pSpeed = 0;

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }


    /* Fetch the associated live session object */
    if (stat == X_OK) {
        stat = LiveFindStore(live_handle,&ppLive_store);
    }

    /* Check the state - if it is an ip live */
    if ((stat == X_OK) && (ppLive_store->is_ip_live == XTRUE)) {
        stat = FSM_GetState( ppLive_store->fsm, &internal_live_state );
    }
    else
    {
        XDEBUG_WARNING_1(0u,"live handle:0x%x is not of ABR :So cant get speed \n",live_handle);
        stat = LIVE_ERR_PARAM_ERROR;
    }

    if (stat == X_OK) {
            /* Call the PANEL to get the speed. Only permitted if running or waiting to stop. */
        switch (internal_live_state) {
            case E_LIVE_INT_STATE_LIVE_RUNNING:
                stat = PANEL_LiveGetSpeed (ppLive_store ->xconn, pSpeed);
                break;

            case E_LIVE_INT_STATE_WAIT_LIVE_STOP:
                stat = PANEL_GetXConStatus (ppLive_store ->xconn, &panel_state);
                if ((stat == X_OK) && (panel_state == PANEL_XCON_STATUS_STOPPING)) {
                    stat = PANEL_LiveGetSpeed (ppLive_store ->xconn, pSpeed);
                }
                break;

            default:
            stat = LIVE_ERR_NOT_RUNNING;
                break;
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_HIGH_REPORT_3(0u,"finished getting speed:%d, live handle:0x%x, stat:%d \n",
        *pSpeed, live_handle, stat);

    return stat;
}

PUBFUNC XSTATUS LIVE_GetDecoderType(
                                    _in_ LIVE_HANDLE        hLive,
                                    _out_ XDECODER_TYPE *pDecoderType)
{
    XDEBUG_DEFINE_FUNC("LIVE_GetDecoderType")
    XSTATUS     stat = X_OK;
    LIVE_STORE  *pLive_store = XNULL;

    XDEBUG_LOW_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();
    if( X_OK != stat )
    {
        return X_ERROR;
    }

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    stat = LiveFindStore( hLive, &pLive_store );

    if( X_OK == stat )
    {
        *pDecoderType = pLive_store->configuration.decoder_type;
    }
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}


#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
PRVFUNC STATUS Live_UGetSpeed(_in_  _in_  PLAYER_SESSION_HANDLE pHandle,
                              _out_ XLONG  *pSpeed)
{
    XDEBUG_DEFINE_FUNC("Live_GetSpeed")

    XSTATUS stat = X_OK;
    PANEL_XCON_STATUS   panel_state         = PANEL_XCON_STATUS_UNDEFINED;
    LIVE_STORE *ppLive_store = XNULL;   /* live session object */
    XUSHORT internal_live_state = E_LIVE_INT_STATE_NONE; /* internal state -
                                                                      (whether live running) */
    LIVE_HANDLE live_handle;
    live_handle = (LIVE_HANDLE)pHandle;

    *pSpeed = 0;

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }
    /* Fetch the associated live session object */
    if (stat == X_OK) {
        stat = LiveFindStore(live_handle,&ppLive_store);
    }
    /* Check the state - if it is an ip live */
    if ((stat == X_OK) && (ppLive_store->is_ip_live == XTRUE)) {
        stat = FSM_GetState( ppLive_store->fsm, &internal_live_state );
    }
    else
    {
        XDEBUG_WARNING_1(0u,"live handle:0x%x is not of ABR :So cant get speed \n",live_handle);
        stat = LIVE_ERR_PARAM_ERROR;
    }
    if (stat == X_OK) {
            /* Call the PANEL to get the speed. Only permitted if running or waiting to stop. */
        switch (internal_live_state) {
            case E_LIVE_INT_STATE_LIVE_RUNNING:
                stat = PANEL_LiveGetSpeed (ppLive_store ->xconn, pSpeed);
                break;
            case E_LIVE_INT_STATE_WAIT_LIVE_STOP:
                stat = PANEL_GetXConStatus (ppLive_store ->xconn, &panel_state);
                if ((stat == X_OK) && (panel_state == PANEL_XCON_STATUS_STOPPING)) {
                    stat = PANEL_LiveGetSpeed (ppLive_store ->xconn, pSpeed);
                }
                break;
            default:
            stat = LIVE_ERR_NOT_RUNNING;
                break;
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_HIGH_REPORT_3(0u,"finished getting speed:%d, live handle:0x%x, stat:%d \n",
        *pSpeed, live_handle, stat);

    return LiveConvertXstatusToPstatus(stat);
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS Live_GetPosition(_in_  LIVE_HANDLE live_handle,
                 _out_ XDURATION  *pPosition_in_ms)
{
    XDEBUG_DEFINE_FUNC("Live_GetPosition")

    XSTATUS stat = X_OK;
    LIVE_STORE *ppLive_store = XNULL;   /* live session object */
    XUSHORT internal_live_state = E_LIVE_INT_STATE_NONE; /* internal state -
                                                                      (whether live running) */

    *pPosition_in_ms = 0;

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }

    /* Fetch the associated live session object */
    if (stat == X_OK) {
        stat = LiveFindStore(live_handle,&ppLive_store);
    }
    /* Check the state - if it is an ip live */
    if ((stat == X_OK) && (ppLive_store->is_ip_live == XTRUE)) {
        stat = FSM_GetState( ppLive_store->fsm, &internal_live_state );
    }
    else
    {
        XDEBUG_WARNING_1(0u,"live handle:0x%x is not of ABR :So cant get position \n",live_handle);
        stat = LIVE_ERR_PARAM_ERROR;
    }


    if (stat == X_OK) {
        /* If currently running, call the PANEL to get offset. */
        if (internal_live_state == E_LIVE_INT_STATE_LIVE_RUNNING) {
            stat = PANEL_LiveGetOffset (ppLive_store ->xconn,  pPosition_in_ms);
        } else {
            stat = LIVE_ERR_NOT_RUNNING;
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_HIGH_REPORT_3(0u,"finished getting position:%d, live handle:0x%x, stat:%d \n",
        *pPosition_in_ms, live_handle, stat);

    return stat;
}

#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
PRVFUNC STATUS Live_UGetPosition(_in_  _in_  PLAYER_SESSION_HANDLE pHandle,
                 _out_ XLONG  *pPosition_in_ms)
{
    XDEBUG_DEFINE_FUNC("Live_UGetPosition")

    XSTATUS stat = X_OK;
    LIVE_STORE *ppLive_store = XNULL;   /* live session object */
    XUSHORT internal_live_state = E_LIVE_INT_STATE_NONE; /* internal state -
                                                                      (whether live running) */
    LIVE_HANDLE live_handle;
    live_handle = (LIVE_HANDLE)pHandle;

    *pPosition_in_ms = 0;

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }

    /* Fetch the associated live session object */
    if (stat == X_OK) {
        stat = LiveFindStore(live_handle,&ppLive_store);
    }
    /* Check the state - if it is an ip live */
    if ((stat == X_OK) && (ppLive_store->is_ip_live == XTRUE)) {
        stat = FSM_GetState( ppLive_store->fsm, &internal_live_state );
    }
    else
    {
        XDEBUG_WARNING_1(0u,"live handle:0x%x is not of ABR :So cant get position \n",live_handle);
        stat = LIVE_ERR_PARAM_ERROR;
    }


    if (stat == X_OK) {
        /* If currently running, call the PANEL to get offset. */
        if (internal_live_state == E_LIVE_INT_STATE_LIVE_RUNNING) {
            stat = PANEL_LiveGetOffset (ppLive_store ->xconn,  pPosition_in_ms);
        } else {
            stat = LIVE_ERR_NOT_RUNNING;
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_HIGH_REPORT_3(0u,"finished getting position:%d, live handle:0x%x, stat:%d \n",
        *pPosition_in_ms, live_handle, stat);

    return LiveConvertXstatusToPstatus(stat);
}

PRVFUNC STATUS ULive_GetConfig(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _out_ PLAYER_CONFIG_PARAM  *pConfigpConfig)
{
    XDEBUG_DEFINE_FUNC("PPlay_GetPosition")

        XSTATUS stat = X_OK;
        LIVE_STORE *ppLive_store = XNULL;   /* live session object */
    LIVE_HANDLE live_handle;
    XCONNID pCon_id;
    XDURATION pDuration;
    PANEL_XCON_STATUS con_status;
    PLAYER_XCON_INFO conn_info;

    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }


    live_handle = (LIVE_HANDLE)pHandle;

    /* Fetch the Play session object to which the handle refers. */
    if((stat == X_OK)&& (pConfigpConfig->config_type == PLAYER_CONFIG_TYPE_XCONN_INFO))
    {
        if (stat == X_OK) {
                stat = LiveFindStore(live_handle,&ppLive_store);
        }
            if(stat == X_OK){
                conn_info.con_type = CON_TYPE_LIVE;
                conn_info.conn = ppLive_store->xconn;
                conn_info.prog_id = XPROGRAM_ID_ILLEGAL;
                if (stat == X_OK) {
                stat = PANEL_GetConIdByXcon (ppLive_store->xconn, &pCon_id);
                }
                if(stat == X_OK){
                    conn_info.conn_id = pCon_id;
                }
                if(stat == X_OK){
                stat = PANEL_GetXConStatus(ppLive_store->xconn, &con_status);
                }
                if (stat == X_OK) {
                switch (con_status) {
                    case PANEL_XCON_STATUS_UNDEFINED :
                    conn_info.stream_status = CON_STATUS_UNDEFINED;
                    break;
                    case PANEL_XCON_STATUS_CONFIGURING :
                    case PANEL_XCON_STATUS_CONFIGURED :
                    case PANEL_XCON_STATUS_ACTIVATING :
                    conn_info.stream_status = CON_STATUS_CONFIG_ONLY;
                    break;
                    case PANEL_XCON_STATUS_ACTIVE :
                    case PANEL_XCON_STATUS_STOPPING :
                    conn_info.stream_status = CON_STATUS_ACTIVE;
                    break;
                    case PANEL_XCON_STATUS_STOPPED :
                    case PANEL_XCON_STATUS_RELEASING :
                    conn_info.stream_status = CON_STATUS_STOPPED; /* TODO: should talk with danny about this new stat */
                    break;
                    default:
                    XDEBUG_HIGH_REPORT_2(0u,"Error xcon=%d,con_status=%d",ppLive_store->xconn, con_status);
                    conn_info.stream_status = CON_STATUS_UNDEFINED;
                    break;
                } /* switch (con_status) */
            }

            conn_info.file_duration = XDURATION_MAX;
            conn_info.file_cut_position = XDURATION_MAX;
            memcpy(pConfigpConfig->plugin_config_param,&conn_info,sizeof(PLAYER_XCON_INFO));

        }
    }
    else
        stat = LIVE_ERR_PARAM_ERROR;



    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }
    return LiveConvertXstatusToPstatus(stat);
}

PRVFUNC STATUS ULive_SetConfig(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _in_ PLAYER_CONFIG_PARAM  *pConfigpConfig)
{

    XDEBUG_DEFINE_FUNC("ULive_SetConfig")
    XSTATUS stat = X_OK;
    LIVE_STORE *ppLive_store = XNULL;   /* live session object */
    LIVE_HANDLE live_handle;
    PLUGIN_LIVE_CONFIG_PARAM config_param;


    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }

    live_handle = (LIVE_HANDLE)pHandle;

    if((pConfigpConfig->config_type == PLAYER_CONFIG_TYPE_LIVE_CONFIG))
    {
        stat = LiveFindStore(live_handle,&ppLive_store);
        if(stat == X_OK){
            memcpy(&config_param, pConfigpConfig->plugin_config_param, sizeof(PLUGIN_LIVE_CONFIG_PARAM));
            ppLive_store->configuration.stop_mode = config_param.stop_mode;
        }
    }
    else if(pConfigpConfig->config_type == PLAYER_CONFIG_TYPE_RB_RETAINER_CONFIG)
    {
        stat = LiveFindStore(live_handle,&ppLive_store);
        if(stat == X_OK)
        {
            stat = XPVR_InitiateFollowMe(ppLive_store->xconn);
        }
    }
    else
    {
        stat = LIVE_ERR_PARAM_ERROR;
    }


    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }
    return LiveConvertXstatusToPstatus(stat);
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS Live_GetOffsetBasedPosition(_in_  LIVE_HANDLE live_handle,
                 _in_ XPOSITION_OFFSET from_where,_out_ XDURATION  *pPosition_in_ms)
{
    XDEBUG_DEFINE_FUNC("Live_GetOffsetBasedPosition")

    XSTATUS stat = X_OK;
    LIVE_STORE *ppLive_store = XNULL;   /* live session object */
    XUSHORT internal_live_state = E_LIVE_INT_STATE_NONE; /* internal state -
                                                                      (whether live running) */

    *pPosition_in_ms = 0;

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }

    /* Fetch the associated live session object */
    if (stat == X_OK) {
        stat = LiveFindStore(live_handle,&ppLive_store);
    }
    /* Check the state - if it is an ip live */
    if ((stat == X_OK) && (ppLive_store->is_ip_live == XTRUE)) {
        stat = FSM_GetState( ppLive_store->fsm, &internal_live_state );
    }
    else
    {
        XDEBUG_WARNING_1(0u,"live handle:0x%x is not of ABR :So cant get position \n",live_handle);
        stat = LIVE_ERR_PARAM_ERROR;
    }


    if (stat == X_OK) {
        /* If currently running, call the PANEL to get offset. */
        if (internal_live_state == E_LIVE_INT_STATE_LIVE_RUNNING) {
            stat = PANEL_LiveGetOffsetBasedPosition (ppLive_store ->xconn, from_where,  pPosition_in_ms);
        } else {
            stat = LIVE_ERR_NOT_RUNNING;
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_HIGH_REPORT_3(0u,"finished getting position:%d, live handle:0x%x, stat:%d \n",
        *pPosition_in_ms, live_handle, stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_ConfigUpdate(XCONNECTION xconn, LIVE_HANDLE live_handle, PBAG_HANDLE pbag_handle)
{
    XDEBUG_DEFINE_FUNC("LIVE_ConfigUpdate")
    XSTATUS     stat = X_OK;
    LIVE_STORE  *pLive_store = XNULL;
    LIVE_HANDLE hLive;
    XSTOP_MODE  stop_mode;
    E_JOB_PRIORITY   priority;
    E_JOB_PRIORITY   running_priority;
    XLONG               speed;
    XPOSITION_OFFSET    origin;
    XLONG               position_in_ms;
    XULONG      live_type;
    XDECODER_TYPE decoder_type;
    XBOOL       is_priority_set;
    XBOOL       is_running_priority_set = XFALSE;
    XBOOL       is_stop_mode_set;
    XBOOL       is_specific_physical_tuner_set;
    XBOOL       is_action_set;
    XBOOL       is_strategy_set;
    XBOOL       is_speed_set = XFALSE;
    XBOOL       is_origin_set = XFALSE;
    XBOOL       is_position_set = XFALSE;
    XBOOL       is_livetype_set ;
    XBOOL       is_decoder_type_set;

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    if( XCONNECTION_INVALID != xconn )
    {
        stat = LIVE_FindByXcon( xconn, &hLive );
    }
    else
    {
        hLive = live_handle;
    }

    if( !XDEBUG_CHECK_ABORT( LIVE_HANDLE_ILLEGAL != hLive ) )
    {
        return X_ERROR;
    }

    if( X_OK == stat )
    {
        stat = LiveFindStore( hLive, &pLive_store );
    }

    if( X_OK == stat )
    {
        stat = Live_Pbag_GetAllSetItems( pbag_handle,
                                        XNULL, &is_action_set,
                                        XNULL, &is_strategy_set,
                                        &priority, &is_priority_set,
                                        &running_priority, &is_running_priority_set,
                                        XNULL, &is_specific_physical_tuner_set,
                                        &stop_mode, &is_stop_mode_set,
                                        &speed,&is_speed_set,
                                        &origin,&is_origin_set,
                                        &position_in_ms,&is_position_set,
                                        &live_type,&is_livetype_set,
                                        &decoder_type,&is_decoder_type_set);
    }

    if( X_OK == stat )
    {
        if( XTRUE == is_action_set )
        {
            XDEBUG_ASSERT_ZERO("Action update not supported.");
        }

        if( XTRUE == is_strategy_set )
        {
            XDEBUG_ASSERT_ZERO("Strategy update not supported.");
        }

        if( XTRUE == is_specific_physical_tuner_set )
        {
            XDEBUG_ASSERT_ZERO("Physical tuner update not supported.");
        }
    }

    if( ( X_OK == stat ) && ( XTRUE == is_stop_mode_set ) )
    {
        pLive_store->configuration.stop_mode = stop_mode;
    }

    if( ( X_OK == stat ) && ( XTRUE == is_priority_set ) )
    {
        XDEBUG_ASSERT_ZERO("Priority update not supported.");
        /* Hmm... */
    }

    if( ( X_OK == stat ) && ( XTRUE == is_running_priority_set ) )
    {
        XDEBUG_ASSERT_ZERO("Running priority update not supported.");
    }

    if( ( X_OK == stat ) && ( XTRUE == is_speed_set ) )
    {
        XDEBUG_ASSERT_ZERO("Speed update not supported.");
    }

    if( ( X_OK == stat ) && ( XTRUE == is_origin_set ) )
    {
        XDEBUG_ASSERT_ZERO("Origin update not supported.");
    }

    if( ( X_OK == stat ) && ( XTRUE == is_position_set ) )
    {
        XDEBUG_ASSERT_ZERO("Position update not supported.");
    }

    return stat;
}

/*===========================================================================*\
    Get live request data
\*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetInfo(
                            _in_ LIVE_HANDLE        live_handle,
                            _out_ XLOCATOR          *pSrc,
                            _out_ XLOCATOR          *pDest,
                            _out_ XPVR_LIVE_CONFIG  *pLiveConfiguration,
                            _out_ XBOOL             *pIsRunningPriorityValid,
                            _out_ E_JOB_PRIORITY    *pRunningPriority,
                            _out_ XULONG            *plive_type
                            )
{
    XDEBUG_DEFINE_FUNC("LIVE_GetInfo")
    XSTATUS     stat;
    LIVE_STORE  *pLive_store;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( XNULL != pSrc );
    XDEBUG_ASSERT( XNULL != pDest );
    XDEBUG_ASSERT( XNULL != pLiveConfiguration );

    stat = LiveFindStore( live_handle, &pLive_store );
    if( X_OK == stat )
    {
        *pSrc = pLive_store->src;
        *pDest = pLive_store->dest;
        pLiveConfiguration->version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1;
        pLiveConfiguration->action = pLive_store->configuration.action;
        pLiveConfiguration->strategy = pLive_store->configuration.strategy;
        pLiveConfiguration->priority = pLive_store->configuration.priority;
        pLiveConfiguration->specific_physical_tuner = pLive_store->configuration.specific_physical_tuner;
        *pIsRunningPriorityValid = pLive_store->is_running_priority_valid;
        *plive_type = pLive_store->configuration.live_type ;
        if( XTRUE == pLive_store->is_running_priority_valid )
        {
            *pRunningPriority = pLive_store->running_priority;
        }
    }
    else
    {
        stat = XSTATUS_PARAM_ERROR;
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetXcon(   _in_ LIVE_HANDLE    live_handle,
                                _out_ XCONNECTION   *pXconn )
{
    XDEBUG_DEFINE_FUNC("LIVE_GetXcon")
    XSTATUS     stat;
    LIVE_STORE  *pLive_store;
#ifdef  XTVSER_FEATURE_FAST_CHANNEL_ZAP
    XUSHORT fsm_state = E_LIVE_INT_STATE_NONE;
#endif

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( XNULL != pXconn );

    stat = LiveFindStore( live_handle, &pLive_store );
    if( X_OK == stat )
    {
        *pXconn = pLive_store->xconn;
#ifdef  XTVSER_FEATURE_FAST_CHANNEL_ZAP
        if((X_OK == FSM_GetState(pLive_store->fsm,&fsm_state)) && (fsm_state == E_LIVE_INT_STATE_WAIT_FOR_STOP))
            *pXconn = pLive_store->wait_for_xconn ;
#endif
    }
    else
    {
        *pXconn = XCONNECTION_INVALID;
        stat = XSTATUS_PARAM_ERROR;
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetJobHandle(  _in_    LIVE_HANDLE         live_handle,
                                    _out_   PSC_RCM_JOB_HANDLE  *pJob_handle )
{
    XDEBUG_DEFINE_FUNC("LIVE_GetJobHandle")
    XSTATUS     stat;
    LIVE_STORE  *pLive_store;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( XNULL != pJob_handle );

    stat = LiveFindStore( live_handle, &pLive_store );
    if( X_OK == stat )
    {
        *pJob_handle = pLive_store->job_handle;
    }
    else
    {
        *pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
        stat = XSTATUS_PARAM_ERROR;
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetWaitForJobHandle(   _in_    LIVE_HANDLE         live_handle,
                                    _out_   PSC_RCM_JOB_HANDLE  *pJob_handle )
{
    XDEBUG_DEFINE_FUNC("LIVE_GetWaitForJobHandle")
    XSTATUS     stat;
    LIVE_STORE  *pLive_store;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( XNULL != pJob_handle );

    stat = LiveFindStore( live_handle, &pLive_store );
    if( X_OK == stat )
    {
        *pJob_handle = pLive_store->wait_for_job_handle;
    }
    else
    {
        *pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
        stat = XSTATUS_PARAM_ERROR;
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

#endif

/*===========================================================================*\
    Search for a specific live viewing request
\*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindByDest( _in_ XLOCATOR      *pDest,
                                 _out_ XULONG       *pNum_live_handles,
                                 _out_ LIVE_HANDLE  *pLive_handle_buf )
{
    XDEBUG_DEFINE_FUNC("LIVE_FindByDest")
    XSTATUS     stat;
    LIVE_HANDLE *p = pLive_handle_buf;
    XUSHORT     num;
    XBOOL       is_same;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    if( ! XDEBUG_CHECK_ABORT(   ( XNULL != pDest ) &&
                                ( XNULL != pNum_live_handles ) &&
                                ( XNULL != pLive_handle_buf ) ) )
    {
        return XSTATUS_PARAM_ERROR;
    }

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    for( num = 0, *pNum_live_handles = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        stat = X_OK;
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;
        if( X_OK == stat )
        {
            stat = LiveLOCATOR_IsSame( pDest, &LiveStore[ num ].dest, &is_same );
        }
        if( X_OK != stat )
            continue;
        if( XTRUE != is_same )
            continue;

        *p = LiveStore[ num ].live_handle;
        p++;
        (*pNum_live_handles)++;
        if( !( LIVE_MAX_NUM_OF_HANDLES_PER_DEST >= (*pNum_live_handles) ) )
        {
            LIVE_DebugDisplay();
#ifdef SEM_DEBUG
            X_NDS_OS_DisplaySemStat(); /* live "float" assert */
#endif /* SEM_DEBUG */
            XDEBUG_ASSERT( LIVE_MAX_NUM_OF_HANDLES_PER_DEST >= (*pNum_live_handles) );
            break;
        }
    }

    if( ( X_OK == stat ) && ( *pNum_live_handles > 0 ) )
    {
        stat = LiveSortHandles( *pNum_live_handles, pLive_handle_buf );
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindBySrc( _in_ XLOCATOR       *pSrc,
                                _out_ XLONG         *pNum_live_handles,
                                _out_ LIVE_HANDLE   *pLive_handle_buf )
{
    XDEBUG_DEFINE_FUNC("LIVE_FindBySrc")
    XSTATUS         stat;
    LIVE_HANDLE     *p = pLive_handle_buf;
    XUSHORT         num;
    XBOOL           is_same;
    XLOCATOR_EVENT  event_1, event_2;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( XNULL != pSrc );
    XDEBUG_ASSERT( XNULL != pNum_live_handles );
    XDEBUG_ASSERT( XNULL != pLive_handle_buf );

    for( num = 0, *pNum_live_handles = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        stat = X_OK;
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;

        if( X_OK == stat )
        {
            TYPE2STR_EAPI_XLOCATOR(pSrc, src_str);
            XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_EVENT_MakeFromLocator. src:%s", src_str);

            stat = XMW_LOCATOR_EVENT_MakeFromLocator( pSrc, &event_1 );

            TYPE2STR_EAPI_XLOCATOR_EVENT(&event_1, dest_str);
            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_MakeFromLocator. status:%d, xloc:%s", stat, dest_str);
        }
        if( X_OK == stat )
        {
            TYPE2STR_EAPI_XLOCATOR(&(LiveStore[ num ].src), src_str);
            XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_EVENT_MakeFromLocator. src:%s", src_str);

            stat = XMW_LOCATOR_EVENT_MakeFromLocator( &(LiveStore[ num ].src), &event_2 );

            TYPE2STR_EAPI_XLOCATOR_EVENT(&event_2, dest_str);
            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_MakeFromLocator. status:%d, xloc:%s", stat, dest_str);
        }

        if( X_OK == stat )
        {
            TYPE2STR_EAPI_XLOCATOR_EVENT(&event_1, src_str);
            TYPE2STR_EAPI_XLOCATOR_EVENT(&event_2, dest_str);
            XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

            stat = XMW_LOCATOR_IsSameService( &event_1, &event_2, &is_same );

            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same));
        }

        if( X_OK != stat )
            continue;

        if( XTRUE != is_same )
            continue;

        *p = LiveStore[ num ].live_handle;
        p++;
        (*pNum_live_handles)++;
        if( !XDEBUG_CHECK_ABORT( LIVE_MAX_NUM_OF_HANDLES > (*pNum_live_handles) ) )
            break;
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP

/*===========================================================================*\
    LIVE_FindLiveFitForXconReUse
    Search for a specific live which have an xconnection which is in the configured state
\*===========================================================================*/
PRVFUNC XSTATUS LIVE_FindLiveFitForXconReUse( _in_ LIVE_STORE   *pLive_store,_out_ LIVE_STORE   **pSuitable_Live_store )
{
    XDEBUG_DEFINE_FUNC("LIVE_FindLiveFitForXconReUse")
    XSTATUS     stat = X_OK;
    XUSHORT     internal_state = E_LIVE_INT_STATE_NONE;
    XBOOL is_same = XFALSE;
    int i;

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    /* lock the Live module data */
    if( (!XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK )) ||
        (pLive_store == XNULL) || (pSuitable_Live_store == XNULL) )
    {
        stat = X_ERROR;
    }

    if(stat == X_OK)
    {
        *pSuitable_Live_store = XNULL;

        for( i = 0; i < LIVE_MAX_NUM_OF_HANDLES; i++ )
        {
            stat = X_OK;
            if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ i ].request_id )
                continue;

            LiveLOCATOR_IsSame( &LiveStore[ i ].dest, &NullLocator, &is_same );
            /* if the dest is not a null locator */
            if( is_same == XFALSE )
            {
                stat = LiveLOCATOR_IsSame(&(pLive_store->dest), &LiveStore[ i ].dest, &is_same );
                if((stat == X_OK) && (is_same == XFALSE))
                    continue;
            }

            /* If both are not using the same front end then continue */
            if(pLive_store->is_ip_live != LiveStore[ i ].is_ip_live)
                continue;

            if( X_OK == stat )
            {
                stat = FSM_GetState(LiveStore[ i ].fsm, &internal_state );
            }

            if(X_OK == stat)
            {
                if(IS_CASE_FIT_FOR_XCON_REUSE( internal_state))
                {
                    if(XTRUE == PANEL_IsLiveXconReUsable(LiveStore[ i ].xconn))
                    {
                        *pSuitable_Live_store = &LiveStore[ i ];
                        break;
                    }
                }
            }
        }

        if(*pSuitable_Live_store == XNULL)
            stat = X_ERROR;

    }
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    XDEBUG_HIGH_REPORT_2(0u,": Finished stat %d pLive_store_int %0X",stat,*pSuitable_Live_store);

    return stat;
}

/*===========================================================================*\
    Live_IsFastChannelZapAllowed
    Check whether we can reuse the live xcon and rcm job based on the xinit state of the STB
    Currently this function returns true only if the STB is in LIVE mode.
    We have to modify this function so that this feature is enabled even when the RB is there
    without no user recordings
\*===========================================================================*/
PRVFUNC XBOOL Live_IsFastChannelZapAllowed(void)
{
    XSTATUS             status;
    XBOOL               live_xcon_reuse_possible = XFALSE;
    XINIT_STATE         XinitState = E_XINIT_STATE_NONE;

    XDEBUG_DEFINE_FUNC("Live_IsFastChannelZapAllowed")

    status = XINIT_GetState(&XinitState);

    if(status == X_OK)
    {
        if(XinitState == E_XINIT_STATE_LIVE_MODE)
        {
            live_xcon_reuse_possible = XTRUE;
        }
    }

    XDEBUG_LOW_REPORT_1(0u,"finished Fast Channel Zap allowed : %s",
                            live_xcon_reuse_possible ? "TRUE" : "FALSE");

    return live_xcon_reuse_possible;
}

/*===========================================================================*\
    Live_CanCallBeginReleasingTuner
    Check whether this live can call PscRcmHandleLiveStopping if the live which is going to use is
    getting stopped
\*===========================================================================*/

PUBFUNC XBOOL LIVE_CanCallBeginReleasingTuner(_in_ LIVE_HANDLE Live_handle)
{
    XDEBUG_DEFINE_FUNC("Live_CanCallBeginReleasingTuner")
    XSTATUS stat = X_OK;
    LIVE_STORE* pLive_store = XNULL;
    XUSHORT live_fsm_state = E_LIVE_INT_STATE_NONE;
    XBOOL rtn = XFALSE;

    stat = LiveFindStore(Live_handle,&pLive_store);

    if((stat == X_OK) && (pLive_store))
    {
        if((FSM_GetState(pLive_store->fsm,&live_fsm_state) == X_OK) &&
            (live_fsm_state != E_LIVE_INT_STATE_WAIT_LIVE_STOP) &&
            (live_fsm_state != E_LIVE_INT_STATE_LIVE_STOPPED) &&
            (live_fsm_state != E_LIVE_INT_STATE_RELEASED_XCONN))
        {
            rtn = XTRUE;
        }
    }

    return rtn;

}

#endif

/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindByJobHandle(   _in_ PSC_RCM_JOB_HANDLE job_handle,
                                        _out_ LIVE_HANDLE   *pLive_handle )
{
    XDEBUG_DEFINE_FUNC("LIVE_FindByJobHandle")
    XSTATUS     stat;
    LIVE_STORE  *pLive_store = XNULL;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( XNULL != pLive_handle );

    if( PSC_RCM_JOB_HANDLE_ILLEGAL == job_handle )
    {
        stat = XSTATUS_ERROR;
        *pLive_handle = LIVE_HANDLE_ILLEGAL;
    }

    if( X_OK == stat )
    {
        stat = XSTATUS_ERROR;
        *pLive_handle = LIVE_HANDLE_ILLEGAL;
        stat = LiveJob2Store( job_handle, &pLive_store );
        if( X_OK == stat )
        {
            *pLive_handle = pLive_store->live_handle;
        }
        else
        {
            stat = X_OK;
            *pLive_handle = LIVE_HANDLE_ILLEGAL;
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindByConId( _in_ XCONNID   xconn_id,
                                    _out_ LIVE_HANDLE   *pLive_handle )
{
    XDEBUG_DEFINE_FUNC("LIVE_FindByXcon")
    XSTATUS     stat;
    XUSHORT     num;
    XPVR_LIVE_STATUS    Live_status = XPVR_LIVE_STATUS_UNDEF;

    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( XNULL != pLive_handle );

    if( E_XCONNID_UNDEF == xconn_id )
    {
        stat = XSTATUS_ERROR;
        *pLive_handle = LIVE_HANDLE_ILLEGAL;
    }

    if( X_OK == stat )
    {
        stat = X_ERROR;
        *pLive_handle = LIVE_HANDLE_ILLEGAL;
        for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
        {
            if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
                continue;
            if( E_XCONNID_UNDEF== LiveStore[ num ].xconn_id )
                continue;

            if( LiveStore[ num ].xconn_id == xconn_id )
            {
                if( X_OK == LiveGetStatus( LiveStore[ num ].live_handle, &Live_status ) )
                {
                    if ( Live_status != XPVR_LIVE_STATUS_WAIT_STOP &&
                         Live_status != XPVR_LIVE_STATUS_STOPPED )
                    {
                        *pLive_handle = LiveStore[ num ].live_handle;
                        stat = X_OK;
                        break;
                    }
                }
            }
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS LIVE_FindByXcon(    _in_ XCONNECTION    xconn,
                                    _out_ LIVE_HANDLE   *pLive_handle )
{
    XDEBUG_DEFINE_FUNC("LIVE_FindByXcon")
    XSTATUS     stat;
    XUSHORT     num;

    /* Commented for MSCQ:796320 */
#if 0
    XDEBUG_HIGH_REPORT_0(0u,": Start");
#endif
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_ASSERT( XNULL != pLive_handle );

    if( XCONNECTION_INVALID == xconn )
    {
        stat = XSTATUS_ERROR;
        *pLive_handle = LIVE_HANDLE_ILLEGAL;
    }

    if( X_OK == stat )
    {
        stat = X_ERROR;
        *pLive_handle = LIVE_HANDLE_ILLEGAL;
        for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
        {
            if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
                continue;
            if( XCONNECTION_INVALID == LiveStore[ num ].xconn )
                continue;
            if( LiveStore[ num ].xconn == xconn )
            {
                *pLive_handle = LiveStore[ num ].live_handle;
                stat = X_OK;
                break;
            }
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP

/*===========================================================================*/
    /*  LIVE_FindByWaitForXcon
        Find the Live whose 'wait_for_xconn' field matches with xconn
    */
/*===========================================================================*/

PUBFUNC XSTATUS LIVE_FindByWaitForXcon( _in_ XCONNECTION    xconn,_in_ int max,
                                    _out_ LIVE_HANDLE   *pLive_handle, _out_ XUSHORT *pCount )
{
    XDEBUG_DEFINE_FUNC("LIVE_FindByWaitForXcon")
    XSTATUS     stat = X_OK;
    XUSHORT     num,i;

    XDEBUG_LOW_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( (!XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK )) ||
        ( XNULL == pLive_handle ) || ( XCONNECTION_INVALID == xconn ))
    {
        stat = X_ERROR;
    }

    if(stat == X_OK)
    {
        for(i = 0; i < max; i++)
        {
            pLive_handle[i] = LIVE_HANDLE_ILLEGAL;
        }

        if( X_OK == stat )
        {
            stat = X_ERROR;

            for( num = 0, i = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
            {
                if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
                    continue;
                if( XCONNECTION_INVALID == LiveStore[ num ].wait_for_xconn )
                    continue;
                if( LiveStore[ num ].wait_for_xconn == xconn )
                {
                    pLive_handle[i] = LiveStore[ num ].live_handle;
                    stat = X_OK;
                    i++;

                    if(i == max)
                        break;
                }
            }
        }

        stat = LiveSortHandles(i, pLive_handle);
        *pCount= i;
    }
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
    /*  LIVE_FindByWaitForJobHandle
        Find the Live whose 'wait_for_job_handle' field matches with job_handle
    */
/*===========================================================================*/

PUBFUNC XSTATUS LIVE_FindByWaitForJobHandle(PSC_RCM_JOB_HANDLE job_handle,_in_ int max,
                                    _out_ LIVE_HANDLE   *pLive_handle, _out_ XUSHORT *pCount )
{
    XDEBUG_DEFINE_FUNC("LIVE_FindByWaitForXcon")
    XSTATUS     stat = X_OK;
    XUSHORT     num,i;

    XDEBUG_LOW_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( (!XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK )) ||
        (XNULL == pLive_handle) || (PSC_RCM_JOB_HANDLE_ILLEGAL == job_handle))
    {
        stat = X_ERROR;
    }

    if(stat == X_OK)
    {
        for(i = 0; i < max; i++)
        {
            pLive_handle[i] = LIVE_HANDLE_ILLEGAL;
        }

        if( X_OK == stat )
        {
            stat = X_ERROR;

            for( num = 0, i = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
            {
                if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
                    continue;
                if( PSC_RCM_JOB_HANDLE_ILLEGAL == LiveStore[ num ].wait_for_job_handle )
                    continue;
                if( LiveStore[ num ].wait_for_job_handle == job_handle )
                {
                    pLive_handle[i] = LiveStore[ num ].live_handle;
                    stat = X_OK;
                    i++;

                    if(i == max)
                        break;
                }
            }
        }

        stat = LiveSortHandles(i, pLive_handle);
        *pCount= i;
    }
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

#endif

/*===========================================================================*\
    API for EPG to retrieve data from LIVE via PBAGS
\*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetHandles(
                                _in_ int max,
                                _in_out_ LIVE_HANDLE *pBuf,
                                _out_ int *pCount )
{
    XDEBUG_DEFINE_FUNC("LIVE_GetHandles")
    XSTATUS     stat;
    XUSHORT     num;
    LIVE_HANDLE *p = pBuf;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    if( ! XDEBUG_CHECK_ABORT(   ( XNULL != pBuf ) &&
                                ( XNULL != pCount ) &&
                                ( max > 0 ) ) )
    {
        return XSTATUS_PARAM_ERROR;
    }

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    for( num = 0, *pCount = 0; ( num < LIVE_MAX_NUM_OF_HANDLES ) && ( num < max ); num++ )
    {
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;

        *p = LiveStore[ num ].live_handle;
        p++;
        (*pCount)++;
        if( !( LIVE_MAX_NUM_OF_HANDLES_PER_DEST >= (*pCount) ) )
        {
            LIVE_DebugDisplay();
#ifdef SEM_DEBUG
            X_NDS_OS_DisplaySemStat(); /* live "float" assert */
#endif /* SEM_DEBUG */
            XDEBUG_ASSERT( LIVE_MAX_NUM_OF_HANDLES_PER_DEST >= (*pCount) );
            stat = X_ERROR;
            break;
        }
    }

    for( num = *pCount; num < max; num++ )
    {
        *p = LIVE_HANDLE_ILLEGAL;
        p++;
    }

    if( ( X_OK == stat ) && ( *pCount > 0 ) )
    {
        stat = LiveSortHandles( *pCount, pBuf );
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}


PUBFUNC XSTATUS LIVE_GetContext ( _in_ XCONNECTION xcon, _out_ XUSHORT *p_context_id )
{
    XDEBUG_DEFINE_FUNC("LIVE_GetContext")
    XSTATUS     stat=XSTATUS_NOT_AVAILABLE;
    XUSHORT     num;
    XLOCATOR_CONTEXT locator_context;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    if( p_context_id==XNULL)
    {
        return XSTATUS_PARAM_ERROR;
    }

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    for( num = 0; (num < LIVE_MAX_NUM_OF_HANDLES); num++ )
    {
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;

        if(LiveStore[num].xconn==xcon)
        {
            stat = XMW_LOCATOR_CONTEXT_MakeFromLocator(
                                &LiveStore[ num ].dest,
                                &locator_context);
            if(stat==X_OK)
            {
                *p_context_id = (XUSHORT) locator_context.context_id;
            }
            break;
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_CreateInfoBag( _in_ LIVE_HANDLE live_handle,
                                    _out_ PBAG_HANDLE *pPbag_handle )
{
    XDEBUG_DEFINE_FUNC("LIVE_CreateInfoBag")
    XSTATUS             stat;
    XPVR_LIVE_STATUS    Live_status = XPVR_LIVE_STATUS_UNDEF;
    LIVE_STORE          *pLiveStore;
    XLONG               speed = XPVR_IP_LIVE_SPEED_ILLEGAL;
    XDURATION           position_in_ms = XPVR_IP_LIVE_OFFSET_ILLEGAL;
    XCONNECTION         xcon = XCONNECTION_INVALID ;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    XUSHORT live_state = E_LIVE_INT_STATE_NONE;
#endif

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    if( X_OK == stat )
    {
        stat = LiveGetStatus( live_handle, &Live_status );
    }

    if( X_OK == stat )
    {
        stat = LiveFindStore( live_handle, &pLiveStore );
    }

    xcon = pLiveStore->xconn;

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    if((X_OK == FSM_GetState(pLiveStore->fsm,&live_state)) &&
        (live_state == E_LIVE_INT_STATE_WAIT_FOR_STOP))
    {
        xcon = pLiveStore->wait_for_xconn;
    }
#endif

    Live_GetSpeed(live_handle,&speed);

    Live_GetPosition(live_handle,&position_in_ms);


    if( X_OK == stat )
    {
        stat = LiveInfo_Pbag_CreateFullPbag( pPbag_handle,
                                            &pLiveStore->src,
                                            &pLiveStore->dest,
                                            xcon,
                                            pLiveStore->configuration.action,
                                            pLiveStore->configuration.strategy,
                                            Live_status,
                                            speed,
                                            position_in_ms);
    }
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_SetPriority(   _in_ LIVE_HANDLE    hLive,
                                    _in_ E_JOB_PRIORITY priority )
{
    XDEBUG_DEFINE_FUNC("LIVE_SetPriority")
    XSTATUS     stat = X_OK;
    LIVE_STORE  *pLive_store = XNULL;

    XDEBUG_LOW_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();
    if( X_OK != stat )
    {
        return X_ERROR;
    }

    XDEBUG_LOW_REPORT_1(0u,"Priority: %d",priority);

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    stat = LiveFindStore( hLive, &pLive_store );
    if( X_OK == stat )
    {
        XDEBUG_LOW_REPORT_1(0u,"Set the Job Priority for the job handle:%x",pLive_store->job_handle);
        stat = PSC_RCM_SetPriority( pLive_store->job_handle, priority );
    }

    if( X_OK == stat )
    {
        XDEBUG_LOW_REPORT_0(0u,"Priority is set");
        pLive_store->running_priority = priority;
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_SetStrategy(   _in_ LIVE_HANDLE    hLive,
                                    _in_ XULONG strategy )
{
    XDEBUG_DEFINE_FUNC("LIVE_SetStrategy")
    XSTATUS     stat = X_OK;
    LIVE_STORE  *pLive_store = XNULL;

    XDEBUG_LOW_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();
    if( X_OK != stat )
    {
        return X_ERROR;
    }

    XDEBUG_LOW_REPORT_1(0u,"Strategy: %d",strategy);

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    stat = LiveFindStore( hLive, &pLive_store );

    if( X_OK == stat )
    {
        XDEBUG_LOW_REPORT_1(0u,"Set the Job Strategy for the job handle:%x",pLive_store->job_handle);
        stat = PSC_RCM_SetStrategy( pLive_store->job_handle, strategy );
    }

    if( X_OK == stat )
    {
        XDEBUG_LOW_REPORT_0(0u,"Strategy is set");
        pLive_store->configuration.strategy = strategy ;
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS LIVE_GetStartOffsetAndPosition(
                                    _in_ LIVE_HANDLE        hLive,
                                    _out_ XPOSITION_OFFSET  *pOffsetType,
                                    _out_ XDURATION         *pOffset)
{
    XDEBUG_DEFINE_FUNC("LIVE_GetStartOffsetAndPosition")
    XSTATUS     stat = X_OK;
    LIVE_STORE  *pLive_store = XNULL;

    XDEBUG_LOW_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();
    if( X_OK != stat )
    {
        return X_ERROR;
    }

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) )
    {
        return X_ERROR;
    }

    stat = LiveFindStore( hLive, &pLive_store );

    if( X_OK == stat )
    {
        *pOffsetType = pLive_store->configuration.origin;
        *pOffset = pLive_store->configuration.position_in_ms;
    }
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        stat = X_ERROR;
    }

    return stat;
}

/*===========================================================================*\
    Private functions
\*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveFsmCallback(void *data, FSM_ENTRY *entry)
/*!<
  \Description: Live FSM callback.
                Check actions return. Errors and warnings services ?
  \Parameters:
      \- data   : pointer to to LIVE_STORE structure
      \- entry  : pointer to FSM_ENTRY structure.
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveFsmCallback")
    LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;
    LIVE_STORE  *pThis = (LIVE_STORE *)data;
    XMSG        msg;

    /* check if parameters are legal */
    /* XDEBUG_ASSERT( XNULL != pThis ); */
    if( XNULL == pThis )
    {
        XDEBUG_ERROR_0(0u, "pThis == XNULL" );
        return;
    }

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveLock() == X_OK ) )
    {
        return;
    }

    LiveHandle( pThis, &live_handle );

    /*  After first action live_handle it
        should not be equal LIVE_HANDLE_ILLEGAL !!! */
    /* XDEBUG_ASSERT(   ( E_LIVE_INT_STATE_NONE == entry->new_state ) ==
                    ( LIVE_HANDLE_ILLEGAL == live_handle ) ); */
    if( ( E_LIVE_INT_STATE_NONE != entry->new_state ) &&
        ( LIVE_HANDLE_ILLEGAL == live_handle ) )
    {
        XDEBUG_ERROR_0(0u, "After first action live_handle it" );
        XDEBUG_ERROR_0(0u, "should not be equal LIVE_HANDLE_ILLEGAL !!! " );
        XDEBUG_ERROR_2(0u, "new state = %-20s, input = %-22s",
                        LIVE_INTERNAL_STATE_2_STR( (LIVE_INTERNAL_STATE)entry->new_state ) +
                                            LIVE_INTERNAL_STATE_PREFIX_LEN,
                        LIVE_INPUT_2_STR( (LIVE_INPUT)entry->input ) + INPUT_PREFIX_LEN );
    }

    if( entry->state == entry->new_state )
    {
        /* The state has not changed! */
        XDEBUG_LOW_REPORT_3(0u, "State not changed! hLive = 0x%08X state = %-20s, input = %-22s",
                            live_handle,
                            LIVE_INTERNAL_STATE_2_STR( (LIVE_INTERNAL_STATE)entry->state ) +
                                            LIVE_INTERNAL_STATE_PREFIX_LEN,
                            LIVE_INPUT_2_STR( (LIVE_INPUT)entry->input ) + INPUT_PREFIX_LEN );
    }

    switch( pThis->last_status )
    {
    case XSTATUS_IN_USE:
        pThis->last_status = X_OK;
        break;
    case X_OK:
        break;
    default:
        /* Error */
        XDEBUG_ERROR_2(0u,  "hLive = 0x%08X, previous state = %-20s,",
                        live_handle,
                        LIVE_INTERNAL_STATE_2_STR( (LIVE_INTERNAL_STATE)entry->state ) +
                                        LIVE_INTERNAL_STATE_PREFIX_LEN );
        XDEBUG_ERROR_3(0u,  "input = %-22s, state = %-20s, last_status = %d.",
                        LIVE_INPUT_2_STR( (LIVE_INPUT)entry->input ) + INPUT_PREFIX_LEN,
                        LIVE_INTERNAL_STATE_2_STR( (LIVE_INTERNAL_STATE)entry->new_state ) +
                                            LIVE_INTERNAL_STATE_PREFIX_LEN,
                        pThis->last_status );

        /*  Don`t stop FSM if query only - leave the RCM job
            for the EPG to check conflicts */
        if( ( XFALSE == pThis->order_query_only ) &&
            ( LIVE_HANDLE_ILLEGAL != live_handle ) )
        {
            pThis->return_status = X_OK;
            XDEBUG_ERROR_0(0u,"Stop it!!!");
            COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_STOP );
            LiveSendMessage( &msg );
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveStartingState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_STARTING state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveStartingState")

    FREE_CASE   free_case;

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    free_case = E_FREE_CASE_QUERIED;
    if( !pThis->order_query_only )
    {
        free_case |= E_FREE_CASE_WAITED;
    }

    if( X_OK == pThis->last_status )
    {
        pThis->last_status = LiveFreeFSMs( &pThis->dest, free_case, XNULL, pThis );
    }

    if( X_OK == pThis->last_status )
    {
        pThis->last_status = PSC_RCM_CreateLiveJob( pThis->live_handle,
                                                    &pThis->job_handle );
    }

    if( X_OK == pThis->last_status )
    {
        if (pThis->is_repg_live == XTRUE)
        {
            /* Skip Acquire-Resource state and jump to Resource-Acquired as this is
               a cacth-up/restart request */
            pThis->xconn_id = E_XCONNID_OTT_ABR1_LIVE1;
            FSM_Input(pThis->fsm, E_LIVE_INPUT_RCM_RESOURCES_ACQUIRED);
        }
        else
        {
            /* go to next state synchronously because in "query only"
            request we need a synchronous result */
            FSM_Input( pThis->fsm, E_LIVE_INPUT_RCM_ACQUIRE_RESOURCES );
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveAllocatingResourcesState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_ALLOCATING_RESOURCES state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveAllocatingResourcesState")
    XMSG        msg;
    XBOOL       order_wait;
    LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;
    XCONNECTION last_Live_xcon;
    XCONNID     last_connID = E_XCONNID_UNDEF;
    XSTATUS     stat;

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    if( X_OK == pThis->last_status )
    {
        pThis->return_status = PSC_RCM_AssignTuner( pThis->job_handle,
                                                    &pThis->xconn_id,
                                                    &order_wait );
#ifdef FEATURE_USB_CAM
                if(pThis->configuration.live_type == XPVR_LIVE_TYPE_USB_CAM){
                    pThis->xconn_id = E_XCONNID_USB_CAM;
                }
#endif
    }

    if( pThis->order_query_only )
    {
        /* "query only" request. Go to next state synchronously because
        we need a synchronous result. */
        FSM_Input( pThis->fsm, E_LIVE_INPUT_RESOURCES_QUERIED );
    }
    else
    {
        /* select next input */
        switch( pThis->return_status )
        {
        case X_OK:
            if( XTRUE == order_wait )
            {
                LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_WAIT_RCM_RETRY;
                if( pThis->order_tuner_no_retune )
                {
                    stat = XPVR_GetLiveXconnection( &pThis->dest, &last_Live_xcon );
                    if( X_OK == stat )
                    {
                        stat = PANEL_GetConIdByXcon( last_Live_xcon, &last_connID );
                    }
                    if( X_OK != stat )
                    {
                        last_connID = E_XCONNID_UNDEF;
                        XDEBUG_LOW_REPORT_0(0u, "Illigal tuner_no_retune request: no prev. live!" );
                    }
                    if( pThis->xconn_id == last_connID )
                    {
                        pThis->is_tuner_no_retune = XTRUE;
                    }
                }
/*
                pThis->return_status = ( pThis->order_deffered_tune ) ?
                                            XSTATUS_OK_TUNER_DEFERRED : X_OK;
*/
                pThis->return_status = X_OK; /* Netta -- agree */
            }
            else
            {
                LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_RCM_RESOURCES_ACQUIRED;
            }
            break;
        case XSTATUS_TUNER_CONFLICT:
            if( XTRUE == order_wait )
            {
                if( pThis->order_deffered_tune )
                {
                    pThis->return_status = XSTATUS_OK_TUNER_DEFERRED;
                    LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_WAIT_RCM_RETRY;
                }
                else
                {
                    LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_STOP;
                }
            }
            else
            {
                LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_STOP;
            }
            break;
        default:
            /* Error */
            pThis->last_status = X_ERROR;
            break;
        }

        if( X_OK == pThis->last_status )
        {
            pThis->last_status = LiveHandle( pThis, &live_handle );
        }

        if( X_OK == pThis->last_status )
        {
            if( E_LIVE_INPUT_RCM_RESOURCES_ACQUIRED == LIVE_MSG_INPUT(&msg) )
            {
                /*  Go to next state synchronously because
                    we need a synchronous result. */
                FSM_Input( pThis->fsm, E_LIVE_INPUT_RCM_RESOURCES_ACQUIRED );
            }
            else
            {
                LIVE_MSG_TYPE(&msg) = E_LIVE_INTERNAL_MSG_TYPE_INPUT;
                LIVE_MSG_HANDLE(&msg) = live_handle;
                LIVE_MSG_REASON(&msg) = 0;
                LiveSendMessage( &msg );
            }
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveWaitRcmRetryState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_WAIT_RCM_RETRY state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveWaitRcmRetryState")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    UNUSED_ARG(*pThis)

    XDEBUG_HIGH_REPORT_2(0u, ": Empty function. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }
    */

    /* unlock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
    */
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveResourcesQueriedState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_RESOURCES_QUERIED state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveResourcesQueriedState")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    UNUSED_ARG(*pThis)

    XDEBUG_HIGH_REPORT_2(0u, ": Empty function. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }
    */

    /* unlock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
    */
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveResourcesAllocatedState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_RESOURCES_ALLOCATED state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveResourcesAllocatedState")
    LIVE_STORE  *pDont_stop_this_live = XNULL;
    /*XMSG      msg;*/
    LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    if( pThis->order_tuner_configure && pThis->order_tuner_no_retune )
    {
        pThis->last_status = LiveGetStoreForNoRetune( pThis, &pDont_stop_this_live );
        if( X_OK != pThis->last_status )
        {
            pDont_stop_this_live = XNULL;
            pThis->last_status = X_OK;
        }
    }
    else
    {
        pDont_stop_this_live = XNULL;
    }
    pThis->last_status = LiveFreeFSMs( &pThis->dest, E_FREE_CASE_RUNNING, pDont_stop_this_live, pThis );

    if( pThis->order_tuner_configure )
    {
        if( X_OK == pThis->last_status )
        {
            pThis->last_status = LiveHandle( pThis, &live_handle );
        }

        if( X_OK == pThis->last_status )
        {
            /*  Go to next state synchronously because
                we need a synchronous result. */
            /*
            COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_PANEL_CONFIGURE );
            LiveSendMessage( &msg );
            */
            FSM_Input( pThis->fsm, E_LIVE_INPUT_PANEL_CONFIGURE );
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveWaitForStopState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
            action of E_LIVE_INT_STATE_WAIT_FOR_STOP state
            When a valid live xconnection is there which can be reused then
            live state machine comes via this flow
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC("Action_LiveWaitForStopState")

    LIVE_STORE *pLiveStore = XNULL;

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    XDEBUG_LOW_REPORT_2(0u,": Start. pThis = 0x%08X, hLive = 0x%08X ",  pThis, pThis->live_handle );

    /* Now copy the job and xcon_id to this new live
    Since in the normal live flow when u reach resource acquired state it will have a jobhandle
    and xcon id and this ste is some what equivalent to that state */

    if(X_OK == (pThis->last_status = LIVE_FindLiveFitForXconReUse(pThis,&pLiveStore)))
    {
        pThis->wait_for_xconn = pLiveStore->xconn;
        pThis->wait_for_job_handle= pLiveStore->job_handle;
        pThis->xconn_id = pLiveStore->xconn_id;
    }

    if( X_OK == pThis->last_status )
    {
        pThis->last_status = LiveFreeFSMs( &pThis->dest, E_FREE_CASE_ALL, NULL, pThis );
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveSelectAVServiceState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_CONFIGURING state
                when the previous state was E_LIVE_INT_STATE_WAIT_FOR_STOP
                This will be triggered live gets E_LIVE_INPUT_OTHER_STOPPED because
                stop notification arrived from panel for the current running live, which this
                live is waiting for.
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveSelectAVServiceState")

    XSTATUS stat;

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    XDEBUG_LOW_REPORT_2(0u,": Start. pThis = 0x%08X, hLive = 0x%08X ",  pThis, pThis->live_handle );

    if( XSTATUS_NOT_AVAILABLE != pThis->last_status )
    {
        /* Assigning the xcon and job to this live since the other live which was
        using it has been stoped and cleaned */

        pThis->xconn = pThis->wait_for_xconn;
        pThis->job_handle = pThis->wait_for_job_handle;
        pThis->wait_for_xconn = XCONNECTION_INVALID;
        pThis->wait_for_job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

        if(pThis->is_deferred_stop)
        {
            /* This means that the PVR already got a stop notification for this live. so dont call the
            PANEL_LiveSelectAVService(). Instead of this go to CONFIGURED state by sending the
            E_LIVE_INPUT_XCONN_CREATED to the fsm. Then Action_LiveConfiguredState() is called
            which will send the STOP message to the live FSM since is_deferred_stop flag is set*/


            if( X_OK == pThis->last_status )
            {
                FSM_Input( pThis->fsm, E_LIVE_INPUT_WAIT_PANEL_CONFIG);
                pThis->last_status = X_OK;

                FSM_Input( pThis->fsm,E_LIVE_INPUT_XCONN_CREATED);
                pThis->last_status = X_OK;
            }
        }
        else
        {
            stat = PANEL_LiveSelectAVService(pThis->xconn,
                                            &(pThis->src),
                                            pThis->configuration.speed,
                                            pThis->configuration.origin,
                                            pThis->configuration.position_in_ms);

            switch( stat )
            {
                case XSTATUS_OK:
                {
                    /* go to this state sync because we might have posted some messages to panel
                    in PANEL_LiveSelectAVService() */
                    FSM_Input( pThis->fsm, E_LIVE_INPUT_WAIT_PANEL_CONFIG );
                    pThis->last_status = X_OK;
                }break;

                case XSTATUS_PARAM_ERROR:
                    pThis->last_status = X_ERROR;
                    XDEBUG_ASSERT_ZERO( "stat == XSTATUS_PARAM_ERROR" );
                    break;

                default: /* error */
                    XDEBUG_ERROR_2(0u, "stat = %s (%d)", TYPE2STR_XStatus( pThis->last_status ), pThis->last_status );
                    XDEBUG_ASSERT( 0 );
                    break;
            }
        }
    }
    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }

}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveReleasedWaitForStop(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_RELEASED_XCONN state
                when the previous state was E_LIVE_INT_STATE_WAIT_FOR_STOP
                and input is E_LIVE_INPUT_RCM_DESTROY_JOB
                This happens when the xconnection which this live is waiting
                for has been destroyed from the core side and xpvr gets a destroyed
                from the panel.
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveReleasedWaitForStop")
    XMSG        msg;
    LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;
    PSC_RCM_JOB_HANDLE  temp_job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    LIVE_HANDLE Live_handles[LIVE_MAX_NUM_OF_HANDLES];
    XUSHORT no_of_live_waiting_job_handle = 0;
    XSTATUS stat = X_ERROR;

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    pThis->last_status = LiveHandle( pThis, &live_handle );

    temp_job_handle = pThis->wait_for_job_handle;
    pThis->wait_for_job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    pThis->wait_for_xconn = XCONNECTION_INVALID;

    /*Befeore coming here the PVR must have send
    E_LIVE_INPUT_RCM_DESTROY_JOB message to the live which owns it. So we are not
    checking for the live which owns it.
    */

    stat = LIVE_FindByWaitForJobHandle(temp_job_handle,LIVE_MAX_NUM_OF_HANDLES,Live_handles,
                        &no_of_live_waiting_job_handle);
    /*  no_of_live_waiting_job_handle == 0 means no one than this job is waiting for the job */
    /* Dont check the stat */
    if(!no_of_live_waiting_job_handle)
    {
        if(( X_OK == pThis->last_status) && (XFALSE == pThis->is_repg_live))
        {
            pThis->last_status = PSC_RCM_ReleaseTuner( temp_job_handle );
        }

        if( X_OK == pThis->last_status )
        {
            pThis->last_status = PSC_RCM_DestroyJob( temp_job_handle );
        }
    }
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
    if(pThis->configuration.player_unique_id == PLAYER_HANDLE_ILLEGAL)
#endif
    {
    LiveNotifyClient( E_XPVR_NOTIFY_STOP_LIVE, pThis );
    }
    LiveNotifyClient( E_XPVR_NOTIFY_DESTROYED_LIVE, pThis );
    LiveNotify (E_PSC_EVENT_LIVE_ENDED, pThis);

    if( X_OK == pThis->last_status )
    {
        COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_DESTROY_FSM );
        LiveSendMessage( &msg );
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveConfiguringState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_CONFIGURING state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveConfiguringState")
    XLOCATOR    *pDest;
    XMSG        msg;
    LIVE_STORE    *pOther_live = XNULL;
    XUSHORT        fsm_state;
    LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;
    XULONG pTuner_num;

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    if( X_OK == pThis->last_status )
    {
        pThis->last_status = LiveHandle( pThis, &live_handle );
    }

    if( pThis->order_tuner_no_retune )
    {
        pThis->last_status = LiveGetStoreForNoRetune( pThis, &pOther_live );
        if( ( X_OK == pThis->last_status ) &&
            ( XCONNECTION_INVALID != pOther_live->xconn ) )
        {
            /* Save XConnection */
            pThis->xconn = pOther_live->xconn;
            /* Save state */
            FSM_GetState( pOther_live->fsm, &fsm_state );
            FSM_SetState( pThis->fsm, fsm_state );

            if( XTRUE == pOther_live->order_notify_rcm_if_stoping )
            {
                pOther_live->order_notify_rcm_if_stoping = XFALSE;
                /* Stop ( cancel ) other live synchronously, don`t send message!
                LiveNotifyStoppingRCM( pOther_live ); */
            }
            FSM_Input( pOther_live->fsm, E_LIVE_INPUT_CANCEL );

            /* unlock the Live module data */
            if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
            {
                pThis->last_status = X_ERROR;
            }

            pThis->is_tuner_no_retune = XTRUE;
            XDEBUG_LOW_REPORT_0(0u,"is_tuner_no_retune = XTRUE, X_OK");
            return;
        }
        else
        {
            pThis->is_tuner_no_retune = XFALSE;
            if( pThis->order_tuner_no_retune_only )
            {
                pThis->last_status = XSTATUS_NOT_AVAILABLE;
                XDEBUG_WARNING_0(0u,"is_tuner_no_retune = FALSE, XSTATUS_NOT_AVAILABLE");
            }
            else
            {
                /* it`s OK if we can't use an existing FSM */
                pThis->last_status = X_OK;
                XDEBUG_WARNING_0(0u,"is_tuner_no_retune = FALSE, X_OK");
            }
        }
    }

    if( XSTATUS_NOT_AVAILABLE != pThis->last_status )
    {
        /* if is a background live request then must pass destination = null to Panel and MW */
        pDest = ( XTRUE == pThis->order_background ) ? &(NullLocator) : &(pThis->dest);
        PSC_RCM_GetTunerId(pThis->job_handle,&pTuner_num);

#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
        if((pThis->configuration.player_unique_id)!= PLAYER_HANDLE_ILLEGAL)
        {
            pThis->last_status = PANEL_LiveConfigure(    pThis->xconn_id,
                                                    &pThis->src,
                                                    pDest,
                                                    pThis->configuration.speed,
                                                    pThis->configuration.origin,
                                                    pThis->configuration.position_in_ms,
                                                    XTRUE,
                                                    pTuner_num,
                                                    &pThis->xconn );
        }
        else
#endif
        {
            pThis->last_status = PANEL_LiveConfigure(    pThis->xconn_id,
                                                    &pThis->src,
                                                    pDest,
                                                    pThis->configuration.speed,
                                                    pThis->configuration.origin,
                                                    pThis->configuration.position_in_ms,
                                                    XFALSE,
                                                    pTuner_num,
                                                    &pThis->xconn );
        }
    }

    switch( pThis->last_status )
    {
    case XSTATUS_NOT_AVAILABLE:
        XDEBUG_ASSERT( pThis->order_tuner_no_retune_only );
        pThis->return_status = XSTATUS_NOT_AVAILABLE;
        pThis->last_status = X_OK;
        LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_STOP_NO_RETUNE;
        break;
    case XSTATUS_IN_USE: /* pending */
    case X_OK: /* equ. XSTATUS_ASYNCHRONOUS */
        LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_WAIT_PANEL_CONFIG;
        if(pThis->last_status == X_OK )
            PANEL_LiveSetIpLive(pThis->xconn,pThis->is_ip_live);
        break;
    case X_ERROR: /* Pending it is now impossible. Already is 1 pending exists. */
        pThis->last_status = X_OK;
        LIVE_MSG_INPUT(&msg) = E_LIVE_INPUT_WAIT_OTHER_RELEASE;
        break;
    case XSTATUS_PARAM_ERROR:
        XDEBUG_ASSERT_ZERO( "stat == XSTATUS_PARAM_ERROR" );
        break;
    default: /* error */
        XDEBUG_ERROR_2(0u, "stat = %s (%d)", TYPE2STR_XStatus( pThis->last_status ), pThis->last_status );
        XDEBUG_ASSERT( 0 );
        break;
    }

    if( X_OK == pThis->last_status )
    {
        if( LIVE_HANDLE_ILLEGAL != live_handle )
        {
            LIVE_MSG_TYPE(&msg) = E_LIVE_INTERNAL_MSG_TYPE_INPUT;
            LIVE_MSG_HANDLE(&msg) = live_handle;
            LIVE_MSG_REASON(&msg) = 0;
            LiveSendMessage( &msg );
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveMarkDeferredStop(_in_out_ LIVE_STORE *pThis)
/*!<
\Description: Live FSM action.
action of input E_LIVE_INPUT_STOP in E_LIVE_INT_STATE_CONFIGURING state
\Parameters:
\- pThis  : pointer to LIVE_STORE structure
\Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveMarkDeferredStop")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                        pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    pThis->is_deferred_stop = XTRUE;

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveWaitOtherPanelReleaseState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_WAIT_OTHER_PANEL_RELEASE state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveWaitOtherPanelReleaseState")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    UNUSED_ARG(*pThis)

    XDEBUG_HIGH_REPORT_2(0u, ": Empty function. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }
    */

    /* unlock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
    */
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveWaitPanelConfigState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_WAIT_PANEL_CONFIG state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveWaitPanelConfigState")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    UNUSED_ARG(*pThis)

    XDEBUG_HIGH_REPORT_2(0u, ": Empty function. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }
    */

    /* unlock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
    */
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveConfiguredState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_CONFIGURED state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveConfiguredState")
    XMSG        msg;
    LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;
#ifdef XTVSER_FEATURE_XADS
    DSM_PlayList_Id playlist_id;
    XLOCATOR_EVENT  xlocator_event;
    MW_EVENT_REF    mw_event_ref;
    XBOOL           valid_event_id = XFALSE;
    DSM_Channel_Id  dsm_channel_id;
#endif

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    if( !pThis->is_deferred_stop )
    {
        if( pThis->order_allow_run_after_config )
        {
            if( X_OK == pThis->last_status )
            {
                pThis->last_status = LiveHandle( pThis, &live_handle );
            }

            if( X_OK == pThis->last_status )
            {
                COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_WAIT_RUN_REQUEST );
                LiveSendMessage( &msg );
            }
        }
#ifdef XTVSER_FEATURE_XADS
        if (IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_RUN )) {
            pThis->last_status = XMW_LOCATOR_EVENT_MakeFromLocator( &pThis->src, &xlocator_event );

            if( X_OK == pThis->last_status ) {
                pThis->last_status = XMW_LOCATOR_EVENT_Read( &xlocator_event, &valid_event_id , &mw_event_ref);
            }

            if ( X_OK == pThis->last_status ) {
                dsm_channel_id.channel_id = mw_event_ref.service_id;
                dsm_channel_id.transponder_id = mw_event_ref.transport_stream_id;
                dsm_channel_id.network_id = mw_event_ref.original_network_id;
            }

            if( X_OK == pThis->last_status ) {
                pThis->last_status = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
                                        DSM_EVENT_TYPE_LIVE_CONFIG,
                                        &dsm_channel_id,
                                        XNULL,
                                        (DSM_Connection_Id)pThis->xconn,
                                        &playlist_id);
            }
            XDEBUG_HIGH_REPORT_2(0u, "DSM_NotifyEvent called for LIVE DSM_EVENT_TYPE_LIVE_CONFIG xconn:%d, playlist_handle:%d ", pThis->xconn, playlist_id );
        }
#endif
        LiveNotifyClient( E_XPVR_NOTIFY_CREATED_LIVE, pThis );
    }
    else /* deferred stop */
    {
        pThis->last_status = LiveHandle( pThis, &live_handle );

        if( X_OK == pThis->last_status )
        {
            XDEBUG_HIGH_REPORT_0(0u, "deferred stop!" );
            COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_STOP );
            LiveSendMessage( &msg );
        }
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveWaitRunState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_WAIT_RUN state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveWaitRunState")
    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    XDEBUG_ASSERT( XTRUE == pThis->order_allow_run_after_config );

    pThis->last_status = PANEL_AllowRun( pThis->xconn );

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveRunningState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_RUNNING state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveRunningState")
#ifdef XTVSER_FEATURE_XADS
    DSM_PlayList_Id playlist_id;
    XLOCATOR_EVENT  xlocator_event;
    MW_EVENT_REF    mw_event_ref;
    XBOOL           valid_event_id = XFALSE;
    DSM_Channel_Id  dsm_channel_id;
#endif

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    if( XTRUE == pThis->is_running_priority_valid )
    {
        pThis->last_status = PSC_RCM_LiveRunningSignal( pThis->job_handle );
    }

    LiveNotifyClient( E_XPVR_NOTIFY_START_LIVE, pThis );

#ifdef XTVSER_FEATURE_XADS
    if (IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_RUN )) {
        pThis->last_status = XMW_LOCATOR_EVENT_MakeFromLocator( &pThis->src, &xlocator_event );

        if( X_OK == pThis->last_status ) {
            pThis->last_status = XMW_LOCATOR_EVENT_Read( &xlocator_event, &valid_event_id , &mw_event_ref);
        }

        if ( X_OK == pThis->last_status ) {
            dsm_channel_id.channel_id = mw_event_ref.service_id;
            dsm_channel_id.transponder_id = mw_event_ref.transport_stream_id;
            dsm_channel_id.network_id = mw_event_ref.original_network_id;
        }
        if( X_OK == pThis->last_status ) {
            pThis->last_status = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
                                    DSM_EVENT_TYPE_LIVE_RUN,
                                    &dsm_channel_id,
                                    XNULL,
                                    (DSM_Connection_Id)(pThis->xconn),
                                    &playlist_id);
        }

        XDEBUG_HIGH_REPORT_2(0u, "DSM_NotifyEvent called for LIVE DSM_EVENT_TYPE_LIVE_RUN xconn:%d, playlist_handle:%d ", pThis->xconn, playlist_id);
    }
#endif

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveExtRunningState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_RUNNING state if
                input is E_LIVE_INPUT_EXT_RUNNING
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveExtRunningState")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    pThis->is_external_run = XTRUE;

    Action_LiveRunningState( pThis );
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveWaitStopState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_WAIT_LIVE_STOP state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveWaitStopState")

    PANEL_XCON_STATUS Xcon_status;

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    PANEL_GetXConStatus(\
            pThis->xconn,
            &Xcon_status );

    if ( Xcon_status == PANEL_XCON_STATUS_STOPPED )
    {
        XDEBUG_HIGH_REPORT_0(0u, "Connstatus is stopped so moving live to stopped state" );
        FSM_Input (pThis ->fsm, E_LIVE_INPUT_STOPPED);
    }
    else
    {
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
        if(pThis->configuration.player_unique_id!= PLAYER_HANDLE_ILLEGAL)
        {
            PLAYER_Notify(
                        (PLAYER_SESSION_HANDLE)pThis->live_handle,
                        pThis->configuration.player_unique_id,
                        PLAYER_EVENT_STATE_CHANGED,
                        PLAYER_SESSION_STATE_STOPPING,
                        pThis->reason);
        }
#endif
        XDEBUG_HIGH_REPORT_1(0u, "Connstatus is %d so stopping PANEL\n", Xcon_status);
        pThis->last_status = PANEL_Stop( pThis->xconn, pThis->configuration.stop_mode );
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveWait2WaitStopState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_WAIT_LIVE_STOP state
                if repeated E_LIVE_INPUT_STOP input received.
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveWait2WaitStopState")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    UNUSED_ARG(*pThis)

    XDEBUG_HIGH_REPORT_2(0u, ": Empty function. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }
    */

    /* unlock the Live module data */
    /*
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
    */
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveStopedState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_LIVE_STOPPED state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveStopedState")
    PANEL_XCON_STATUS Xconn_status;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    LIVE_HANDLE Live_handles[LIVE_MAX_NUM_OF_HANDLES];
    XUSHORT no_of_live_waiting_for_stop = 0;
    XSTATUS stat;
    XMSG msg;
#endif

#ifdef XTVSER_FEATURE_XADS
    DSM_PlayList_Id playlist_id;
    XLOCATOR_EVENT  xlocator_event;
    MW_EVENT_REF    mw_event_ref;
    XBOOL           valid_event_id = XFALSE;
    DSM_Channel_Id  dsm_channel_id;
#endif

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    /* NDSqc00092951 & NDSqc00098253 */
    if( ( XTRUE == pThis->order_tuner_allocate)  &&
        ( XTRUE == pThis->order_tuner_configure ) &&
        ( XFALSE == pThis->order_allow_run_after_config ) &&
        ( XFALSE == pThis->is_external_run ) )
    {
        pThis->last_status = PANEL_GetXConStatus( pThis->xconn, &Xconn_status );
        if( X_OK == pThis->last_status )
        {
            switch( Xconn_status )
            {
            case PANEL_XCON_STATUS_ACTIVATING:
            case PANEL_XCON_STATUS_ACTIVE:
                pThis->last_status = PANEL_Stop( pThis->xconn, pThis->configuration.stop_mode );
                break;
            default:
                break;
            }
        }
        else
        {
            pThis->last_status = X_OK;
            XDEBUG_ASSERT_ZERO( "Error PANEL_GetXConStatus(...)" );
        }
    }
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
    if(pThis->configuration.player_unique_id == PLAYER_HANDLE_ILLEGAL)
#endif

        LiveNotifyClient( E_XPVR_NOTIFY_STOP_LIVE, pThis );

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
        /* We wont  come here for live which is in LIVE WAIT STOP STATE */
    stat = LIVE_FindByWaitForXcon(pThis->xconn,LIVE_MAX_NUM_OF_HANDLES,Live_handles,
                                &no_of_live_waiting_for_stop);

    if((stat == X_OK) && (no_of_live_waiting_for_stop))
    {
        pThis->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
        LiveNotifyClient( E_XPVR_NOTIFY_DESTROYED_LIVE, pThis );
        LiveNotify (E_PSC_EVENT_LIVE_ENDED, pThis);
        /* send the destroy to this live */
        COMPOSE_LIVE_MSG_3( &msg, pThis->live_handle, E_LIVE_INPUT_DESTROY_FSM );
        LiveSendMessage( &msg );

        /* Notify the live which was created first */
        COMPOSE_LIVE_MSG_3( &msg, Live_handles[no_of_live_waiting_for_stop -1]
                                    , E_LIVE_INPUT_OTHER_STOPPED);
        LiveSendMessage( &msg );
    }
    else
#endif
    {
        /* see new notification in the Action_LiveNoneState
        if( XTRUE == pThis->is_snatch )
        {
            LiveNotifyClient( E_XPVR_NOTIFY_LIVE_SNATCHED, pThis );
        }
        */
        pThis->last_status = PANEL_AllowRelease( pThis->xconn );
    }

#ifdef XTVSER_FEATURE_XADS
    if (IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_RUN )) {
        pThis->last_status = XMW_LOCATOR_EVENT_MakeFromLocator( &pThis->src, &xlocator_event );

        if( X_OK == pThis->last_status ) {
            pThis->last_status = XMW_LOCATOR_EVENT_Read( &xlocator_event, &valid_event_id , &mw_event_ref);
        }

        if ( X_OK == pThis->last_status ) {
            dsm_channel_id.channel_id = mw_event_ref.service_id;
            dsm_channel_id.transponder_id = mw_event_ref.transport_stream_id;
            dsm_channel_id.network_id = mw_event_ref.original_network_id;
        }

        if( X_OK == pThis->last_status ) {
            pThis->last_status = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
                                    DSM_EVENT_TYPE_LIVE_STOP,
                                    &dsm_channel_id,
                                    XNULL,
                                    (DSM_Connection_Id)(pThis->xconn),
                                    &playlist_id);
        }

        DEBUG_HIGH_REPORT_2(0u, "DSM_NotifyEvent called for LIVE DSM_EVENT_TYPE_LIVE_STOP xconn:%d, playlist_handle:%d ", pThis->xconn, playlist_id );
    }
#endif

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveReleasedXConnState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_RELEASED_XCONN state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveReleasedXConnState")
    XMSG        msg;
    LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    LIVE_HANDLE Live_handles[LIVE_MAX_NUM_OF_HANDLES];
    XUSHORT no_of_live_waiting_job_handle = 0;
    XSTATUS stat = X_ERROR;
#endif
#ifdef XTVSER_FEATURE_XADS
    DSM_PlayList_Id playlist_id;
    XLOCATOR_EVENT  xlocator_event;
    MW_EVENT_REF    mw_event_ref;
    XBOOL           valid_event_id = XFALSE;
    DSM_Channel_Id  dsm_channel_id;
#endif
    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    pThis->last_status = LiveHandle( pThis, &live_handle );

    if( pThis->job_handle == PSC_RCM_JOB_HANDLE_ILLEGAL )
    {
        /* XDEBUG_ASSERT_ZERO ??? */
        XDEBUG_LOW_REPORT_1(0u, "Duplicate E_LIVE_INPUT_STOP or E_LIVE_INPUT_CANCEL! hLive 0x%08X",
                        live_handle );
        return;
    }

    if( pThis->is_pause == XTRUE )
    {
        XDEBUG_LOW_REPORT_1(0u, "Pause! hLive 0x%08X", live_handle );
        COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_PAUSE );
        LiveSendMessage( &msg );
        return;
    }

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    /* We wont  come here for live which is in LIVE WAIT STOP STATE so this live is owner of this job*/
    stat = LIVE_FindByWaitForJobHandle(pThis->job_handle,LIVE_MAX_NUM_OF_HANDLES,Live_handles,
                                &no_of_live_waiting_job_handle);
    /* Dont check the stat */
    if(!no_of_live_waiting_job_handle)
#endif
    {
        if( X_OK == pThis->last_status && (XFALSE == pThis->is_repg_live))
        {
            pThis->last_status = PSC_RCM_ReleaseTuner( pThis->job_handle );
        }

        if( X_OK == pThis->last_status )
        {
            pThis->last_status = PSC_RCM_DestroyJob( pThis->job_handle );
        }
    }

    if( X_OK == pThis->last_status )
    {
        pThis->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    }



#ifdef XTVSER_FEATURE_XADS
    if (IS_BIT( pThis->configuration.action, F_XPVR_LIVE_TUNER_RUN )) {
        pThis->last_status = XMW_LOCATOR_EVENT_MakeFromLocator( &pThis->src, &xlocator_event );

        if( X_OK == pThis->last_status ) {
            pThis->last_status = XMW_LOCATOR_EVENT_Read( &xlocator_event, &valid_event_id , &mw_event_ref);
        }

        if ( X_OK == pThis->last_status ) {
            dsm_channel_id.channel_id = mw_event_ref.service_id;
            dsm_channel_id.transponder_id = mw_event_ref.transport_stream_id;
            dsm_channel_id.network_id = mw_event_ref.original_network_id;
        }

        if( X_OK == pThis->last_status ) {
            pThis->last_status = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
                                    DSM_EVENT_TYPE_LIVE_DESTROY,
                                    &dsm_channel_id,
                                    XNULL,
                                    (DSM_Connection_Id)(pThis->xconn),
                                    &playlist_id);
        }

        XDEBUG_HIGH_REPORT_2(0u, "DSM_NotifyEvent called for LIVE DSM_EVENT_TYPE_LIVE_DESTROY xconn:%d, playlist_handle:%d ", pThis->xconn, playlist_id);
    }
#endif

    if( X_OK == pThis->last_status )
    {
        COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_DESTROY_FSM );
        LiveSendMessage( &msg );
    }

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LivePauseState(_in_out_ LIVE_STORE *pThis)
/*!<
\Description: Live FSM action.
action of E_LIVE_INT_STATE_PAUSE state
\Parameters:
\- pThis  : pointer to LIVE_STORE structure
\Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LivePauseState")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
        pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    pThis->is_pause = XFALSE;

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}
/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveGeneralReleasedXConnState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                General E_LIVE_INPUT_STOP input in FSM_ALL_STATES!!!
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveGeneralReleasedXConnState")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    XDEBUG_HIGH_REPORT_0(0u, ": General (FSM_ALL_STATES) E_LIVE_INPUT_STOP" );

    Action_LiveReleasedXConnState( pThis );
}

/*---------------------------------------------------------------------------*/
PRVFUNC void Action_LiveNoneState(_in_out_ LIVE_STORE *pThis)
/*!<
  \Description: Live FSM action.
                action of E_LIVE_INT_STATE_NONE state
  \Parameters:
      \- pThis  : pointer to LIVE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("Action_LiveNoneState")

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pThis );

    XDEBUG_HIGH_REPORT_2(0u, ": Start. pThis = 0x%08X, hLive = 0x%08X",
                    pThis, pThis->live_handle );

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = LiveLock() ) == X_OK ) )
    {
        return;
    }

    if( XTRUE == pThis->is_snatch )
    {
        LiveNotifyClient( E_XPVR_NOTIFY_LIVE_SNATCHED, pThis );
    }

    if( PSC_RCM_JOB_HANDLE_ILLEGAL != pThis->job_handle )
    {
        /* "Test 3b" problem */
        XDEBUG_ERROR_1(0u, ": \"Test 3b\" resolve. pThis = 0x%08X", pThis );
        if( X_OK == pThis->last_status && (XFALSE == pThis->is_repg_live))
        {
            pThis->last_status = PSC_RCM_ReleaseTuner( pThis->job_handle );
        }

        if( X_OK == pThis->last_status )
        {
            pThis->last_status = PSC_RCM_DestroyJob( pThis->job_handle );
        }

        if( X_OK == pThis->last_status )
        {
            pThis->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
        }
        LiveNotifyClient( E_XPVR_NOTIFY_DESTROYED_LIVE, pThis );
        LiveNotify (E_PSC_EVENT_LIVE_ENDED, pThis);
    }
    else
    {

        LiveNotifyClient( E_XPVR_NOTIFY_DESTROYED_LIVE, pThis );
        LiveNotify (E_PSC_EVENT_LIVE_ENDED, pThis);
    }

    pThis->last_status = LiveFreeStore( pThis );

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        pThis->last_status = X_ERROR;
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveLock(void)
/*!<
  \Description: Locks the Live module internal data, using the PVR_Lock(),
                to avoid dead-locks
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*----------------------------------------------------------------------------*/
{
    return PVR_Lock();
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveUnlock(void)
/*!<
  \Description: Unlocks the Live module internal data, using the PVR_Unlock(),
                to avoid dead-locks
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
    return PVR_Unlock();
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveFreeFSMs(   _in_ XLOCATOR *pDest,
                                _in_ FREE_CASE free_case,
                                _in_ LIVE_STORE *pExclude_this,
                                _in_ LIVE_STORE *pExclude_parent )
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
    XDEBUG_DEFINE_FUNC("LiveFreeFSMs")
    XSTATUS     stat;
    XUSHORT     num, i;
    XBOOL       is_same, is_this;
    XUSHORT     internal_state = E_LIVE_INT_STATE_NONE;
    XMSG        msg;
    LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    for( num = 0, i = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        stat = LiveGetFatalError();

        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;

        if( pExclude_this == &LiveStore[ num ] )
            continue;

        if( pExclude_parent == &LiveStore[ num ] )
            continue;

        /* check pDest */
        if( X_OK == stat )
        {
            /* If( XNULL == pDest ) -- all existing are true!!! */
            if( XNULL != pDest )
            {
                /* If( null_locator == LiveStore[ num ].dest ) -- all existing are true!!! */
                LiveLOCATOR_IsSame( &LiveStore[ num ].dest, &NullLocator, &is_same );
                if( XTRUE != is_same )
                {
                    stat = LiveLOCATOR_IsSame( pDest, &LiveStore[ num ].dest, &is_same );
                    if( XTRUE != is_same )
                        continue;
                }
            }
        }
        else
            continue;

        /* Check FSM state */
        is_this = XFALSE;
        if( X_OK == stat )
        {
            stat = FSM_GetState( LiveStore[ num ].fsm, &internal_state );
        }

        if( X_OK == stat )
        {
            if( free_case == E_FREE_CASE_ALL )
            {
                is_this = IS_CASE_ALL( internal_state );
                XDEBUG_HIGH_REPORT_0(0u, "find FREE_CASE_ALL" );
            }
            else
            {
                if( IS_BIT( free_case, E_FREE_CASE_RUNNING ) )
                {
                    is_this |= IS_CASE_RUNNING( internal_state );
                    XDEBUG_HIGH_REPORT_0(0u, "find FREE_CASE_RUNNING" );
                }
                if( IS_BIT( free_case, E_FREE_CASE_QUERIED ) )
                {
                    is_this |= IS_CASE_QUERIED( internal_state );
                    XDEBUG_HIGH_REPORT_0(0u, "find FREE_CASE_QUERIED" );
                }
                if( IS_BIT( free_case, E_FREE_CASE_WAITED ) )
                {
                    is_this |= IS_CASE_WAITED( internal_state );
                    XDEBUG_HIGH_REPORT_0(0u, "find FREE_CASE_WAITED" );
                }
            }
        }

        if( ( XFALSE == is_this ) && ( XTRUE == LiveStore[ num ].is_pause ) )
        {
            LiveStore[ num ].is_pause = XFALSE;
            is_this = XTRUE;
            XDEBUG_HIGH_REPORT_1(0u, "Reset PAUSE for hLive 0x%08X", LiveStore[ num ].live_handle );
        }

        if( XFALSE == is_this )
        {
            continue;
        }

        if( X_OK == stat )
        {
            stat = LiveHandle( &LiveStore[ num ], &live_handle );
        }

        if( X_OK == stat )
        {
            /* send message */
            COMPOSE_LIVE_MSG_3( &msg, live_handle, E_LIVE_INPUT_STOP );
            LiveSendMessage( &msg );
            XDEBUG_HIGH_REPORT_2(0u, "%d). Send E_LIVE_INPUT_STOP to hLive 0x%08X" , i, live_handle );
            i++;
        }
    }
    if( 0 == i )
    {
        XDEBUG_HIGH_REPORT_0(0u, "It has not been found live for a stop" );
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveSendMessage( _in_  XMSG *pMsg )
/*!<
  \Description: Sends an internal message to the LIVE module.
  \Parameters:
        pMsg - the message to be sent.
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LIVE_SendMessage")
    XSTATUS stat;
    LIVE_STORE  *pLiveStore;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();
    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pMsg );

    if( E_LIVE_INPUT_STOP == LIVE_MSG_INPUT( pMsg ) )
    {
        LiveFindStore( LIVE_MSG_HANDLE( pMsg ), &pLiveStore );

        if( ( XNULL != pLiveStore ) &&
            ( XTRUE == pLiveStore->order_notify_rcm_if_stoping ) &&
            ( XFALSE == pLiveStore->is_pause ) )
        {
            pLiveStore->order_notify_rcm_if_stoping = XFALSE;
            LiveNotify( E_PSC_EVENT_LIVE_STOPPING, pLiveStore );
        }
    }

    pMsg->XCLASS = PSC_MSG_CLASS;
    /* send the message */
    if( X_OK == stat )
    {
        stat = XTV_SendMessage( pMsg );
        sended_int_msg++;
    }


    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveAllocStore( _out_ LIVE_STORE **ppLive_store )
/*!<
  \Description: Allocate free LiveStore
  \Parameters:
      \- ppLive_store : pointer to pointer to LiveStore
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveAllocStore")
    XSTATUS         stat = X_ERROR;
    XUSHORT         num;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    /* find free store */
    for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
        {
            *ppLive_store = &LiveStore[ num ];
            stat = X_OK;
            break;
        }
    }

    if( X_OK == stat )
    {
        /* clean store */
        LiveCleanStore( *ppLive_store );

        /* set unique ID */
        (*ppLive_store)->last_status = LiveGetUniqueID( &((*ppLive_store)->request_id) );
        /* Set live_handle. Change this string if LIVE_HANDLE changed !!! */
        (*ppLive_store)->live_handle = MAKE_LIVE_HANDLE( ((*ppLive_store)->request_id) ,num );
        /**/
    }
    else
    {
        LIVE_DebugDisplay();
#ifdef SEM_DEBUG
        X_NDS_OS_DisplaySemStat(); /* live "float" assert */
#endif /* SEM_DEBUG */
        XDEBUG_ASSERT_ZERO( "It is necessary to increase LIVE_MAX_NUM_OF_HANDLES !!!" );
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveCleanStore( _in_ LIVE_STORE *pLive_store )
/*!<
  \Description: set all indicates that entry is not in use
  \Parameters:
      \- pLive_store  : pointer to LiveStore
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveCleanStore")
    XSTATUS stat = X_OK;

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pLive_store );

    pLive_store->xconn = XCONNECTION_INVALID;
    pLive_store->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    pLive_store->live_handle = LIVE_HANDLE_ILLEGAL;

    pLive_store->dest = NullLocator;
    pLive_store->src = NullLocator;

    pLive_store->configuration.specific_physical_tuner = PANEL_TUNER_UNDEFINED;
    pLive_store->configuration.priority = E_JOB_PRIORITY_INVALID;
    pLive_store->configuration.strategy = F_XPVR_LIVE_STRATEGY_NONE;
    pLive_store->configuration.action = F_XPVR_LIVE_TUNER_NONE;
    pLive_store->configuration.stop_mode = XSTOP_MODE_DEFAULT;
    pLive_store->configuration.decoder_type = DECODER_TYPE_DEFAULT;

    pLive_store->running_priority = E_JOB_PRIORITY_INVALID;
    pLive_store->is_running_priority_valid = XFALSE;

    pLive_store->xconn_id = E_XCONNID_UNDEF;

    pLive_store->order_make_tuning_on_tuner = XFALSE;
    pLive_store->order_query_only = XFALSE;
    pLive_store->order_allow_run_after_config = XFALSE;
    pLive_store->order_tuner_allocate = XFALSE;
    pLive_store->order_tuner_configure = XFALSE;
    pLive_store->order_tuner_no_retune = XFALSE;
    pLive_store->order_tuner_no_retune_only = XFALSE;
    pLive_store->order_retry_on_suspension = XFALSE;
    pLive_store->order_background = XFALSE;
    pLive_store->order_deffered_tune = XFALSE;

    pLive_store->is_got_unexpected_active = XFALSE;
    pLive_store->is_tuner_no_retune = XFALSE;
    pLive_store->is_snatch = XFALSE;
    pLive_store->reason = 0;

    pLive_store->is_external_run = XFALSE;
    pLive_store->is_deferred_stop = XFALSE;
    pLive_store->is_pause = XFALSE;
    pLive_store->order_notify_rcm_if_stoping = XTRUE;
    pLive_store->is_ip_live = XFALSE;
    pLive_store->is_repg_live = XFALSE;

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    pLive_store->wait_for_xconn = XCONNECTION_INVALID;
    pLive_store->wait_for_job_handle=PSC_RCM_JOB_HANDLE_ILLEGAL;
#endif
    FSM_SetState( pLive_store->fsm, E_LIVE_INT_STATE_NONE );

    return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveFreeStore( _in_ LIVE_STORE *pLive_store )
/*!<
  \Description: set all indicates that entry is not in use and free store
  \Parameters:
      \- pLive_store  : pointer to LiveStore
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveFreeStore")
    XSTATUS stat = X_OK;

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pLive_store );

    /* set request id to illegal -  indicates that entry is not in use */
    pLive_store->request_id = LIVE_REQUEST_ID_ILLEGAL;

    stat = LiveCleanStore( pLive_store );

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveVerifyRequest(  _in_ XLOCATOR       *pSrc,
                                    _in_ XLOCATOR       *pDest,
                                    _in_ LIVE_CONFIG    *pLiveConfiguration,
                                    _in_ XBOOL          is_action_set,
                                    _in_ XBOOL          is_strategy_set,
                                    _in_ XBOOL          is_priority_set,
                                    _in_ XBOOL          is_running_priority_set,
                                    _in_ XBOOL          is_specific_physical_tuner_set)
/*!<
  \Description: Check of live request about a correctness.
  \Parameters:
    \- pSrc     : pointer to source locator
    \- pDest    : pointer to destination locator
    \- pLiveConfiguration   : Live viewing start configuration struct
    \- is_action_set        : is action set
    \- is_strategy_set      : is strategy set
    \- is_priority_set      : is priority set
    \- is_running_priority_set          : is running priority set
    \- is_specific_physical_tuner_set   : is specific physical tuner set
  \Returns: XSTATUS_OK if request is legal, other if no.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveVerifyRequest")
    XBOOL       is_same;
    XUCHAR      loc_type;
    XFRONTEND_TYPE       frontend;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    if( ( XFALSE == is_action_set ) || ( F_XPVR_LIVE_TUNER_NONE == pLiveConfiguration->action ) )
    {
        return X_ERROR;
    }

    if( XFALSE == is_strategy_set )
    {
        return X_ERROR;
    }

    if( XFALSE == is_priority_set )
    {
        return X_ERROR;
    }

    if( IS_BIT( pLiveConfiguration->strategy, F_XPVR_LIVE_STRATEGY_USE_TUNER ) )
    {
        if( ( XFALSE == is_specific_physical_tuner_set ) ||
            ( pLiveConfiguration->specific_physical_tuner <= PANEL_TUNER_UNDEFINED ) ||
            ( pLiveConfiguration->specific_physical_tuner > MW_MAX_TUNERS ) )
        {
            return X_ERROR;
        }
    }

    if( IS_BIT( pLiveConfiguration->strategy, F_XPVR_LIVE_STRATEGY_FORCE_TUNE ) )
    {
        XDEBUG_WARNING_0(0u, "Obsolete strategy F_XPVR_LIVE_STRATEGY_FORCE_TUNE, pls use \"running_priority\" " );

        if( XTRUE == is_running_priority_set )
        {
            return X_ERROR;
        }
    }

    if( IS_BIT( pLiveConfiguration->action, F_XPVR_LIVE_TUNER_RUN ) &&
        (
            !IS_BIT( pLiveConfiguration->action, F_XPVR_LIVE_TUNER_CONFIGURE ) ||
            !IS_BIT( pLiveConfiguration->action, F_XPVR_LIVE_TUNER_ALLOCATE )
        ) )
    {
        return X_ERROR;
    }

    if( IS_BIT( pLiveConfiguration->action, F_XPVR_LIVE_TUNER_CONFIGURE ) &&
        !IS_BIT( pLiveConfiguration->action, F_XPVR_LIVE_TUNER_ALLOCATE ) )
    {
        return X_ERROR;
    }

    if( IS_BIT( pLiveConfiguration->action, F_XPVR_LIVE_TUNER_RUN ) )
    {
        TYPE2STR_EAPI_XLOCATOR(pSrc, src_str);
        XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_GetType. src:%s", src_str);

        XMW_LOCATOR_GetType( pSrc, &loc_type );

        XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_GetType. loc_type:%u", loc_type);

        switch( loc_type )
        {
            /*G.M remove XLOCATOR_TYPE_EVENT_LOCK*/
        /*case XLOCATOR_TYPE_EVENT_LOCK:*/
        case XLOCATOR_TYPE_NULL:
            return X_ERROR;
        }
    }
    if( ( pLiveConfiguration->action != F_XPVR_LIVE_TUNER_ALLOCATE ) &&
        ( pLiveConfiguration->action !=
            ( F_XPVR_LIVE_TUNER_ALLOCATE | F_XPVR_LIVE_TUNER_QUERY_ONLY )
        ) )
    {
        LiveLOCATOR_IsSame( pDest, &NullLocator, &is_same );
        if( XTRUE == is_same )
        {
            return X_ERROR;
        }
    }

    if(XMW_LOCATOR_GetFrontEndType( (XLOCATOR *)pSrc, &frontend )!=X_OK)
       {
              XDEBUG_LOW_REPORT_0 (0u, "Invalid front end type" );
              return XPVR_ERR_UNKOWN_SERVICE;
       }

    return LiveGetFatalError(); /* X_OK */
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveHandle( _in_ LIVE_STORE *pLive_store,
                            _out_ LIVE_HANDLE *pLive_handle )
/*!<
  \Description: get handle of this store
  \Parameters:
      \- pLive_store : pointer to live store
      \- pLive_handle : pointer to live handle
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveHandle")
    XSTATUS stat;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    if( ( LIVE_REQUEST_ID_ILLEGAL != pLive_store->request_id ) &&
        ( GET_UID_FROM_LIVE_HANDLE(pLive_store->live_handle) ==
          GET_UID_FROM_REQUEST_ID(pLive_store->request_id) )
        )
    {
        *pLive_handle = pLive_store->live_handle;
        stat = X_OK;
    }
    else
    {
        *pLive_handle = LIVE_HANDLE_ILLEGAL;
        stat = X_ERROR;
    }

    return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveFindStore(  _in_ LIVE_HANDLE live_handle,
                                _out_ LIVE_STORE **ppLive_store )
/*!<
  \Description: get pointer to store from handle
  \Parameters:
      \- pLive_handle : pointer to live handle
      \- ppLive_store : pointer to pointer to live store
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveStore")
    XSTATUS stat;
    XUCHAR  num = GET_INDEX_FROM_LIVE_HANDLE(live_handle);

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    if( ( LIVE_HANDLE_ILLEGAL != live_handle ) &&
        ( LIVE_MAX_NUM_OF_HANDLES > num ) &&
        ( LIVE_REQUEST_ID_ILLEGAL != LiveStore[ num ].request_id ) &&
        ( GET_UID_FROM_LIVE_HANDLE(live_handle) ==
          GET_UID_FROM_REQUEST_ID(LiveStore[ num ].request_id) )
        )
    {
        *ppLive_store = &LiveStore[ num ];
        stat = X_OK;
    }
    else
    {
        *ppLive_store = XNULL;
        stat = X_ERROR;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveJob2Store(  _in_ PSC_RCM_JOB_HANDLE job_handle,
                                _out_ LIVE_STORE **ppLive_store )
/*!<
  \Description: find live store use of this job
  \Parameters:
      \- job_handle : job handle
      \- ppLive_store : pointer to pointer to live store
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveJob2Store")
    XSTATUS         stat = X_ERROR;
    XUSHORT         num;

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;
        if( LiveStore[ num ].job_handle == job_handle )
        {
            *ppLive_store = &LiveStore[ num ];
            stat = X_OK;
            break;
        }
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveSendBroadcastInputMessage(  _in_ LIVE_INTERNAL_STATE live_state,
                                                _in_ LIVE_INPUT live_input )
/*!<
  \Description: send message ( live_input ) to all FSM if state == live_state
  \Parameters:
      \- live_state : state of FSM for search
      \- live_input : message to be send
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveSendBroadcastMessage")
    XSTATUS         stat;
    XUSHORT         num;
    XUSHORT         fsm_state;
    XMSG            msg;
    LIVE_HANDLE     live_handle = LIVE_HANDLE_ILLEGAL;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();
    /* find all waited other release request */
    for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;
        stat = FSM_GetState( LiveStore[ num ].fsm, &fsm_state );
        if( X_OK != stat )
            continue;

        if( live_state != fsm_state )
            continue;

        if( X_OK == stat )
        {
            stat = LiveHandle( &LiveStore[ num ], &live_handle );
        }

        if( X_OK == stat )
        {
            COMPOSE_LIVE_MSG_3( &msg, live_handle, live_input );
            LiveSendMessage( &msg );
        }
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveGetStoreForNoRetune( _in_ LIVE_STORE *pCurrent,
                                         _out_ LIVE_STORE **ppOther )
/*!<
  \Description: Get Live store for NO_RETUNE actions
  \Parameters:
      \- pCurrent : pointer to current LIVE_STORE
      \- ppOther : pointer to pointer to finded LIVE_STORE
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveGetStoreForNoRetune")
    XSTATUS             stat = X_ERROR, stat_of_make;
    XUSHORT             num;
    XBOOL               is_same;
    XLOCATOR_EVENT      event_1, event_2;
    PANEL_SIGNAL_STATUS signal_status;
    PANEL_TUNER         tuner;
    XUSHORT             fsm_state;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pCurrent );

    *ppOther = XNULL;
    for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        stat_of_make = X_OK;
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;
        if( XCONNECTION_INVALID == LiveStore[ num ].xconn )
            continue;
        if( pCurrent->xconn_id != LiveStore[ num ].xconn_id )
            continue;
        if( XTRUE == LiveStore[ num ].order_query_only )
            continue;
        if( XTRUE == LiveStore[ num ].order_background )
            continue;
        if( XTRUE == LiveStore[ num ].is_pause )
            continue;

        stat_of_make = FSM_GetState( LiveStore[ num ].fsm, &fsm_state );
        if( X_OK != stat_of_make )
            continue;
        if( XTRUE != ( IS_CASE_FIT_FOR_NO_RETUNE( fsm_state ) ) )
            continue;

        stat_of_make = LiveLOCATOR_IsSame( &pCurrent->dest, &LiveStore[ num ].dest, &is_same );
        if( X_OK != stat_of_make )
            continue;
        if( XTRUE != is_same )
            continue;

        if( X_OK == stat_of_make )
        {
            TYPE2STR_EAPI_XLOCATOR(&pCurrent->src, src_str);
            XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_EVENT_MakeFromLocator. src:%s", src_str);

            stat_of_make = XMW_LOCATOR_EVENT_MakeFromLocator( &pCurrent->src, &event_1 );

            TYPE2STR_EAPI_XLOCATOR_EVENT(&event_1, dest_str);
            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_MakeFromLocator. status:%d, xloc:%s", stat_of_make, dest_str);
        }
        if( X_OK == stat_of_make )
        {
            TYPE2STR_EAPI_XLOCATOR(&(LiveStore[ num ].src), src_str);
            XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_EVENT_MakeFromLocator. src:%s", src_str);

            stat_of_make = XMW_LOCATOR_EVENT_MakeFromLocator( &(LiveStore[ num ].src), &event_2 );

            TYPE2STR_EAPI_XLOCATOR_EVENT(&event_2, dest_str);
            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_MakeFromLocator. status:%d, xloc:%s", stat_of_make, dest_str);
        }
        if( X_OK == stat_of_make )
        {
            TYPE2STR_EAPI_XLOCATOR_EVENT(&event_1, src_str);
            TYPE2STR_EAPI_XLOCATOR_EVENT(&event_2, dest_str);
            XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

            stat_of_make = XMW_LOCATOR_IsSameService( &event_1, &event_2, &is_same );

            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same));
        }
        if( X_OK != stat_of_make )
            continue;
        if( XTRUE != is_same )
            continue;

        stat_of_make = PANEL_GetTunerNumByConnId( LiveStore[ num ].xconn_id, &tuner );
        if( X_OK != stat_of_make )
            continue;
        stat_of_make = PANEL_GetSignalStatus( tuner, &signal_status );
        if( X_OK != stat_of_make )
            continue;
        switch( signal_status )
        {
        case PANEL_SIGNAL_STATUS_UNDEFINED:
        case PANEL_SIGNAL_STATUS_GAINED:
            /* OK -- Suitable for no_retune! */
            break;
        default:
        case PANEL_SIGNAL_STATUS_LOST:
            continue;
        }
            *ppOther = &LiveStore[ num ];
            stat = X_OK;
            break;
        }

    return stat;
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u) /* if some debug code needs to be generated */
/*---------------------------------------------------------------------------*/
PRVFUNC char *LIVE_INTERNAL_STATE_2_STR(_in_ LIVE_INTERNAL_STATE state)
/*!<
  \Description: convert live FSM state to string
  \Parameters:
      \- state : current state
  \Returns: pointer to string
\*---------------------------------------------------------------------------*/
{
    char    *ret = "E_LIVE_INT_STATE_NONE";
    int     i, num_entries = XELEMENTS(LiveEntries);

    if( FSM_ILLEGAL_STATE == state )
    {
        return "_________________FSM_ILLEGAL_STATE";
    }

    for( i = 0; i < num_entries; i++ )
    {
        if( LiveEntries[ i ].state == state )
        {
            ret = LiveEntries[ i ].state_str;
            break;
        }
    }
    return ret;
}

/*---------------------------------------------------------------------------*/
PRVFUNC char *LIVE_INPUT_2_STR(_in_ LIVE_INPUT input)
/*!<
  \Description: convert live FSM input to string
  \Parameters:
      \- input : current input
  \Returns: pointer to string
\*---------------------------------------------------------------------------*/
{
    char    *ret = "E_LIVE_INPUT_NONE";
    int     i, num_entries = XELEMENTS(LiveEntries);

    for( i = 0; i < num_entries; i++ )
    {
        if( LiveEntries[ i ].input == input )
        {
            ret = LiveEntries[ i ].input_str;
            break;
        }
    }
    return ret;
}

/*---------------------------------------------------------------------------*/
static char *LiveActionAndStrategy2Str(_in_ XULONG action, _in_ XULONG strategy)
/*!<
  \Description: convert live action and live strategy to string
  \Parameters:
      \- action : current action
      \- strategy : current strategy
  \Returns: pointer to string
\*---------------------------------------------------------------------------*/
{
    XULONG  strtg = strategy;
    XULONG  act = action;
    XBOOL   is_plus = XFALSE;
    char    *p;
    static  char StrActionAndStrat[256];

    StrActionAndStrat[ 0 ] = '\0';
    sprintf( StrActionAndStrat, "action [0x%02X=", (XUCHAR)action );
    if( F_XPVR_LIVE_TUNER_NONE == action )
    {
        strcat( StrActionAndStrat, "none" );
        is_plus = XTRUE;
    }
    else
    {
        if( IS_BIT( action, F_XPVR_LIVE_TUNER_QUERY_ONLY ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "query_only" );
            act = act & (~((XULONG)F_XPVR_LIVE_TUNER_QUERY_ONLY));
            is_plus = XTRUE;
        }

        if( IS_BIT( action, F_XPVR_LIVE_TUNER_ALLOCATE ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "allocate" );
            act = act & (~((XULONG)F_XPVR_LIVE_TUNER_ALLOCATE));
            is_plus = XTRUE;
        }

        if( IS_BIT( action, F_XPVR_LIVE_TUNER_CONFIGURE ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "configure" );
            act = act & (~((XULONG)F_XPVR_LIVE_TUNER_CONFIGURE));
            is_plus = XTRUE;
        }

        if( IS_BIT( action, F_XPVR_LIVE_TUNER_RUN ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "run" );
            act = act & (~((XULONG)F_XPVR_LIVE_TUNER_RUN));
            is_plus = XTRUE;
        }

        if( IS_BIT( action, F_XPVR_LIVE_TUNER_NO_RETUNE ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "no_retune" );
            act = act & (~((XULONG)F_XPVR_LIVE_TUNER_NO_RETUNE));
            is_plus = XTRUE;
        }

        if( IS_BIT( action, F_XPVR_LIVE_TUNER_BACKGROUND ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "background" );
            act = act & (~((XULONG)F_XPVR_LIVE_TUNER_BACKGROUND));
            is_plus = XTRUE;
        }

        if( IS_BIT( action, F_XPVR_LIVE_TUNER_NO_RETUNE_ONLY ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "no_retune_ONLY" );
            act = act & (~((XULONG)F_XPVR_LIVE_TUNER_NO_RETUNE_ONLY));
            is_plus = XTRUE;
        }
    }

    if( ( XTRUE != is_plus ) || ( ((XULONG)F_XPVR_LIVE_TUNER_NONE) != act ) )
    {
        if( is_plus )
        {
            strcat( StrActionAndStrat, "+" );
        }
        p = &StrActionAndStrat[ strlen( StrActionAndStrat ) ];
        sprintf( p, "UNKNOWN(0x%08lX)", act );
        is_plus = XTRUE;
    }

    is_plus = XFALSE;
    p = &StrActionAndStrat[ strlen( StrActionAndStrat ) ];
    sprintf( p, "], strategy [0x%02X=", (XUCHAR)strategy );

    if( F_XPVR_LIVE_STRATEGY_NONE == strategy )
    {
        strcat( StrActionAndStrat, "none" );
        is_plus = XTRUE;
    }
    else
    {
        if( IS_BIT( strategy, F_XPVR_LIVE_STRATEGY_FORCE_TUNE ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "force_tune" );
            strtg = strtg & (~((XULONG)F_XPVR_LIVE_STRATEGY_FORCE_TUNE));
            is_plus = XTRUE;
        }

        if( IS_BIT( strategy, F_XPVR_LIVE_STRATEGY_EXCLUSIVE ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "exclusive" );
            strtg = strtg & (~((XULONG)F_XPVR_LIVE_STRATEGY_EXCLUSIVE));
            is_plus = XTRUE;
        }

        if( IS_BIT( strategy, F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "deffered_tune" );
            strtg = strtg & (~((XULONG)F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE));
            is_plus = XTRUE;
        }

        if( IS_BIT( strategy, F_XPVR_LIVE_STRATEGY_USE_TUNER ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "use_tuner" );
            strtg = strtg & (~((XULONG)F_XPVR_LIVE_STRATEGY_USE_TUNER));
            is_plus = XTRUE;
        }

        if( IS_BIT( strategy, F_XPVR_LIVE_STRATEGY_MONITOR ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "monitor" );
            strtg = strtg & (~((XULONG)F_XPVR_LIVE_STRATEGY_MONITOR));
            is_plus = XTRUE;
        }

        if( IS_BIT( strategy, F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "allow_snatch" );
            strtg = strtg & (~((XULONG)F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH));
            is_plus = XTRUE;
        }

        if( IS_BIT( strategy, F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION ) )
        {
            if( is_plus )
            {
                strcat( StrActionAndStrat, "+" );
            }
            strcat( StrActionAndStrat, "retry_on_supension" );
            strtg = strtg & (~((XULONG)F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION));
            is_plus = XTRUE;
        }
    }

    if( ( XTRUE != is_plus ) || ( ((XULONG)F_XPVR_LIVE_STRATEGY_NONE) != strtg ) )
    {
        if( is_plus )
        {
            strcat( StrActionAndStrat, "+" );
        }
        p = &StrActionAndStrat[ strlen( StrActionAndStrat ) ];
        sprintf( p, "UNKNOWN(0x%02X)", (XUCHAR)strtg );
    }
    strcat( StrActionAndStrat, "]" );

    return StrActionAndStrat;
}
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveNotify(_in_ E_PSC_EVENT event, _in_ LIVE_STORE *pLive_store )
/*!<
  \Description: Immediately (synchronous) notify PSC of events
  \Parameters:
    \- pLive_store  : pointer to LIVE_STORE
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveNotify")

    PSC_EVENT_DATA  EventData;

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pLive_store );

    EventData.live_data.live_handle = pLive_store->live_handle;

    return XTV_Notify( event, &EventData );
}
#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveNotifyClient(_in_ XUSHORT msg_event,
                                 _in_ LIVE_STORE *pLive_store)
/*!<
  \Description: notify client
  \Parameters:
    \- msg_event
    \- pLive_store
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveNotifyClient")
    XCONNECTION xconn = XCONNECTION_INVALID;
    XSTATUS stat;
    PLAYER_SESSION_HANDLE pplay_handle = (PLAYER_SESSION_HANDLE)pLive_store->live_handle;
    PLAYER_SESSION_STATE_ENUM   player_event = PLAYER_SESSION_STATE_LAST;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    XUSHORT fsm_state = E_LIVE_INT_STATE_NONE;
#endif
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u) /* if some debug code needs to be generated */
    static char format[] = "send %s Xconn = 0x%08X reason = 0x%08X";
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    switch( msg_event )
    {
    case E_XPVR_NOTIFY_CREATED_LIVE:
        player_event = PLAYER_SESSION_STATE_STARTING;
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
        XDEBUG_HIGH_REPORT_2(0u, "E_XPVR_NOTIFY_CREATED_LIVE", pLive_store->xconn, pLive_store->reason );
#else
        XDEBUG_HIGH_REPORT_3(0u, format, "E_XPVR_NOTIFY_CREATED_LIVE", pLive_store->xconn, pLive_store->reason );
#endif
        break;
    case E_XPVR_NOTIFY_START_LIVE:
        player_event = PLAYER_SESSION_STATE_RUNNING;
        XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_START_LIVE xcon:%d, reason:%d\n", pLive_store->xconn, pLive_store->reason);
        MIL_LOG_2(0, STARTED_LIVE__XCON_d_REC_REASON_d, pLive_store->xconn, pLive_store->reason);
        break;
    case E_XPVR_NOTIFY_STOP_LIVE:
        //player_event = PLAYER_SESSION_STATE_STOPPING;
        XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_STOP_LIVE xcon:%d, reason:%d\n", pLive_store->xconn, pLive_store->reason);
        MIL_LOG_2(0, STOPPED_LIVE__XCON_d_REC_REASON_d, pLive_store->xconn, pLive_store->reason);
        break;
    case E_XPVR_NOTIFY_DESTROYED_LIVE:
        player_event = PLAYER_SESSION_STATE_NONE;
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
        XDEBUG_HIGH_REPORT_2(0u, "E_XPVR_NOTIFY_DESTROYED_LIVE", pLive_store->xconn, pLive_store->reason );
#else
        XDEBUG_HIGH_REPORT_3(0u, format, "E_XPVR_NOTIFY_DESTROYED_LIVE", pLive_store->xconn, pLive_store->reason );
#endif
        break;
    case E_XPVR_NOTIFY_LIVE_SNATCHED:
        player_event = PLAYER_SESSION_STATE_NONE;
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
        XDEBUG_HIGH_REPORT_2(0u, "E_XPVR_NOTIFY_LIVE_SNATCHED", pLive_store->xconn, pLive_store->reason );
#else
        XDEBUG_HIGH_REPORT_3(0u, format, "E_XPVR_NOTIFY_LIVE_SNATCHED", pLive_store->xconn, pLive_store->reason );
#endif
        break;
    case E_XPVR_NOTIFY_WARN_LIVE:
        /* player_event = PLAYER_EVENT_NOTIFY_WARNING; */
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
        XDEBUG_HIGH_REPORT_2(0u, "E_XPVR_NOTIFY_WARN_LIVE", pLive_store->xconn, pLive_store->reason );
#else
        XDEBUG_HIGH_REPORT_3(0u, format, "E_XPVR_NOTIFY_WARN_LIVE", pLive_store->xconn, pLive_store->reason );
#endif
        break;
    default:
        XDEBUG_ASSERT_ZERO( "Illegal Notification!" );
        break;
    }
    stat = LiveGetFatalError();
    if( stat == X_OK )
    {
        xconn = pLive_store->xconn;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
        if(xconn == XCONNECTION_INVALID)
        {
            if((X_OK == FSM_GetState(pLive_store->fsm,&fsm_state)) && (fsm_state == E_LIVE_INT_STATE_WAIT_FOR_STOP))
                xconn = pLive_store->wait_for_xconn;
        }
#endif
        if(pLive_store->configuration.player_unique_id!= PLAYER_HANDLE_ILLEGAL){
            if(player_event!=PLAYER_SESSION_STATE_LAST)
            {


            stat = PLAYER_Notify(pplay_handle,
                            pLive_store->configuration.player_unique_id,
                            PLAYER_EVENT_STATE_CHANGED,
                            player_event,pLive_store->reason);
        }
        }
        else{
        stat = XPVR_XCLIENT_NotifyEventByDestination( msg_event, xconn, pLive_store->reason,
                                                    XCLIENT_ILLEGAL_ID, &pLive_store->dest );
    }
    }
    return stat;
}
#else
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveNotifyClient(_in_ XUSHORT msg_event,
                                 _in_ LIVE_STORE *pLive_store)
/*!<
  \Description: notify client
  \Parameters:
    \- msg_event
    \- pLive_store
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveNotifyClient")

    XCONNECTION xconn = XCONNECTION_INVALID;
    XSTATUS stat;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    XUSHORT fsm_state = E_LIVE_INT_STATE_NONE;
#endif

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u) /* if some debug code needs to be generated */
    static char format[] = "send %s Xconn = 0x%08X reason = 0x%08X";
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    switch( msg_event )
    {
    case E_XPVR_NOTIFY_CREATED_LIVE:
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
        XDEBUG_HIGH_REPORT_3(0u, "send %s Xconn = 0x%08X reason = 0x%08X", "E_XPVR_NOTIFY_CREATED_LIVE", pLive_store->xconn, pLive_store->reason );
#else
        XDEBUG_HIGH_REPORT_3(0u, format, "E_XPVR_NOTIFY_CREATED_LIVE", pLive_store->xconn, pLive_store->reason );
#endif
        break;
    case E_XPVR_NOTIFY_START_LIVE:
        XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_START_LIVE xcon:%d, reason:%d\n", pLive_store->xconn, pLive_store->reason);
        MIL_LOG_2(0, STARTED_LIVE__XCON_d_REC_REASON_d, pLive_store->xconn, pLive_store->reason);
        break;
    case E_XPVR_NOTIFY_STOP_LIVE:
        XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_STOP_LIVE xcon:%d, reason:%d\n", pLive_store->xconn, pLive_store->reason);
        MIL_LOG_2(0, STOPPED_LIVE__XCON_d_REC_REASON_d, pLive_store->xconn, pLive_store->reason);
        break;
    case E_XPVR_NOTIFY_DESTROYED_LIVE:
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
        XDEBUG_HIGH_REPORT_3(0u, "send %s Xconn = 0x%08X reason = 0x%08X", "E_XPVR_NOTIFY_DESTROYED_LIVE", pLive_store->xconn, pLive_store->reason );
#else
        XDEBUG_HIGH_REPORT_3(0u, format, "E_XPVR_NOTIFY_DESTROYED_LIVE", pLive_store->xconn, pLive_store->reason );
#endif /* XDEBUG_CONFIG_DIRECT_PRINTF */
        break;
    case E_XPVR_NOTIFY_LIVE_SNATCHED:
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
        XDEBUG_HIGH_REPORT_3(0u, "send %s Xconn = 0x%08X reason = 0x%08X", "E_XPVR_NOTIFY_LIVE_SNATCHED", pLive_store->xconn, pLive_store->reason );
#else
        XDEBUG_HIGH_REPORT_3(0u, format, "E_XPVR_NOTIFY_LIVE_SNATCHED", pLive_store->xconn, pLive_store->reason );
#endif /* XDEBUG_CONFIG_DIRECT_PRINTF */
        break;
    case E_XPVR_NOTIFY_WARN_LIVE:
#ifdef XDEBUG_CONFIG_DIRECT_PRINTF
        XDEBUG_HIGH_REPORT_3(0u, "send %s Xconn = 0x%08X reason = 0x%08X", "E_XPVR_NOTIFY_WARN_LIVE", pLive_store->xconn, pLive_store->reason );
#else
        XDEBUG_HIGH_REPORT_3(0u, format, "E_XPVR_NOTIFY_WARN_LIVE", pLive_store->xconn, pLive_store->reason );
#endif /* XDEBUG_CONFIG_DIRECT_PRINTF */
        break;
    default:
        XDEBUG_ASSERT_ZERO( "Illegal Notification!" );
        break;
    }

    stat = LiveGetFatalError();
    if( stat == X_OK )
    {
        xconn = pLive_store->xconn;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
        if(xconn == XCONNECTION_INVALID)
        {
            if((X_OK == FSM_GetState(pLive_store->fsm,&fsm_state)) && (fsm_state == E_LIVE_INT_STATE_WAIT_FOR_STOP))
                xconn = pLive_store->wait_for_xconn;
        }
#endif
        stat = XPVR_XCLIENT_NotifyEventByDestination( msg_event, xconn, pLive_store->reason,
                                                    XCLIENT_ILLEGAL_ID, &pLive_store->dest );
    }

    return stat;
}
#endif
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveGetUniqueID( _out_ XULONG *pID )
/*!<
  \Description: generate unique ID.
  \Parameters:
      \- pID  : pointer to ID store
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveGetUniqueID")
    /* running counter for unique store ids */
    static XULONG last_request_id = LIVE_REQUEST_ID_ILLEGAL;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pID );

    last_request_id++;
    if( LIVE_REQUEST_ID_ILLEGAL == last_request_id )
    {
        XDEBUG_HIGH_REPORT_0(0u, "Next RequestID loop started!" );
        last_request_id++;
    }
    *pID = last_request_id;

    return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveNumAllocatedStores( _out_ XULONG *pNum )
/*!<
  \Description: Get number of really allocated live stores
  \Parameters:
      \- pNum : pointer to result
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveNumAllocatedStores")
    XUSHORT num;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pNum );

    *pNum = 0;
    for( num = 0; num < LIVE_MAX_NUM_OF_HANDLES; num++ )
    {
        if( LIVE_REQUEST_ID_ILLEGAL == LiveStore[ num ].request_id )
            continue;
        (*pNum)++;
    }

    return LiveGetFatalError(); /* X_OK */
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LiveSortHandles( _in_ XLONG num, _in_out_ LIVE_HANDLE *pBuf )
/*!<
  \Description: Shell sort of live_handle buffer by request_id-s !
  \Parameters:
      \- num  : number of handles in the buffer
      \- pBuf : pointer to handle buffer
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveSortHandles")
    XSTATUS stat = X_ERROR;
    XLONG   gap, i, j;
    LIVE_HANDLE hLive_tmp;
    XULONG      request_id_tmp;
    XULONG      request_id[ LIVE_MAX_NUM_OF_HANDLES ];
    LIVE_STORE *pLive_store;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    /* check if parameters are legal */
    XDEBUG_ASSERT( XNULL != pBuf );
    if( !XDEBUG_CHECK_ABORT( LIVE_MAX_NUM_OF_HANDLES >= num ) )
    {
        return X_ERROR;
    }

    memset( request_id, LIVE_REQUEST_ID_ILLEGAL, sizeof(XULONG) * LIVE_MAX_NUM_OF_HANDLES );
    for( i = 0; i < num; i++ )
    {
        pLive_store = XNULL;
        stat = LiveFindStore( pBuf[ i ], &pLive_store );
        if( X_OK != stat )
            break;
        XDEBUG_ASSERT( XNULL != pLive_store );
        request_id[ i ] = pLive_store->request_id;
    }

    if( X_OK == stat )
    {
        for( gap = num / 2; gap > 0; gap /= 2 )
        {
            for( i = gap; i < num; i++ )
            {
                for( j = i - gap; j >= 0; j -= gap )
                {
                    if( request_id[ j ] >= request_id[ j + gap ] )
                        break;
                    request_id_tmp = request_id[ j ];
                    request_id[ j ] = request_id[ j + gap ];
                    request_id[ j + gap ] = request_id_tmp;

                    hLive_tmp = pBuf[ j ];
                    pBuf[ j ] = pBuf[ j + gap ];
                    pBuf[ j + gap ] = hLive_tmp;
                }
            }
        }
    }

    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LiveLOCATOR_IsSame( _in_ const XLOCATOR *pFirst_locator,
                                    _in_ const XLOCATOR *pSecond_locator,
                                    _out_ XBOOL         *pIs_same )
/*!<
  \Description: Analogue of function XMW_LOCATOR_IsSame(...) -- check if both
    locators are the same. Corrects a mistake if the pFirst_locator is equal
    to XNULL.
  \Parameters:
      \- pFirst_locator : first locator
      \- pSecond_locator : second locator
      \- pIs_same : XTRUE if both locators are the same, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC("LiveLOCATOR_IsSame")

    XSTATUS stat = XSTATUS_OK;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    if( XNULL == pFirst_locator )
    {
        *pIs_same = ( XNULL == pSecond_locator ) ? XTRUE : XFALSE;
        return X_OK;
    }

    TYPE2STR_EAPI_XLOCATOR(pFirst_locator, src_str);
    TYPE2STR_EAPI_XLOCATOR(pSecond_locator, dest_str);
    XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

    stat = XMW_LOCATOR_IsSame( pFirst_locator, pSecond_locator, pIs_same );

    XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(*pIs_same));
    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LiveGetFatalError(void)
/*!<
\Description: Wrapper to PSC_GetFatalError(...).
\Parameters:
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occured
\*===========================================================================*/
{
    XSTATUS stat;
    XDEBUG_DEFINE_FUNC("LiveGetFatalError")

    stat = PSC_GetFatalError();
    /* for DIGIbox */
    if( X_OK != stat )
    {
        XDEBUG_WARNING_1(0u,"PSC Fatal Error = %d, return X_OK (DIGIbox mode)", stat );
        stat = X_OK;
    }
    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS LiveGetStatus( _in_ LIVE_HANDLE live_handle, _out_ XPVR_LIVE_STATUS *pLive_status )
/*!<
\Description: Get live status for external use
\Parameters:
\- live_handle : live handle
\- pLive_status : pointer to result
\Returns:
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC("LiveGetStatus")
    XSTATUS     stat;
    /* not LIVE_INTERNAL_STATE !!! state FSM -- XUSHORT */
    XUSHORT     internal_state = E_LIVE_INT_STATE_NONE;
    LIVE_STORE  *pLive_store;

    XDEBUG_HIGH_REPORT_0(0u,": Start");
    stat = LiveGetFatalError();

    XDEBUG_ASSERT( XNULL != pLive_status );
    stat = LiveFindStore( live_handle, &pLive_store );
    if( X_OK == stat )
    {
        stat = FSM_GetState( pLive_store->fsm, &internal_state );
    }
    else
    {
        stat = XSTATUS_PARAM_ERROR;
    }

    switch( internal_state )
    {
    case E_LIVE_INT_STATE_NONE:
        *pLive_status = XPVR_LIVE_STATUS_UNDEF;
        break;
    case E_LIVE_INT_STATE_STARTING:
    case E_LIVE_INT_STATE_WAIT_RCM_RETRY:
    case E_LIVE_INT_STATE_ALLOCATING_RESOURCES:
        *pLive_status = XPVR_LIVE_STATUS_STARTING;
        break;

    case E_LIVE_INT_STATE_RESOURCES_ALLOCATED:
        *pLive_status = XPVR_LIVE_STATUS_ALLOCATED;
        break;

    case E_LIVE_INT_STATE_RESOURCES_QUERIED:
        *pLive_status = XPVR_LIVE_STATUS_RESOURCES_QUERIED;
        break;

    case E_LIVE_INT_STATE_WAIT_PANEL_CONFIG:
    case E_LIVE_INT_STATE_CONFIGURING:
    case E_LIVE_INT_STATE_WAIT_OTHER_PANEL_RELEASE:
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
    case E_LIVE_INT_STATE_WAIT_FOR_STOP:
#endif
        *pLive_status = XPVR_LIVE_STATUS_WAIT_CONFIG;
        break;

    case E_LIVE_INT_STATE_CONFIGURED:
        *pLive_status = XPVR_LIVE_STATUS_CONFIGURED;
        break;

    case E_LIVE_INT_STATE_WAIT_RUN:
        *pLive_status = XPVR_LIVE_STATUS_WAIT_RUN;
        break;

    case E_LIVE_INT_STATE_LIVE_RUNNING:
        *pLive_status = XPVR_LIVE_STATUS_RUN;
        break;

    case E_LIVE_INT_STATE_WAIT_LIVE_STOP:
        *pLive_status = XPVR_LIVE_STATUS_WAIT_STOP;
        break;

    case E_LIVE_INT_STATE_LIVE_STOPPED:
    case E_LIVE_INT_STATE_RELEASED_XCONN:
    case E_LIVE_INT_STATE_PAUSE:
        *pLive_status = XPVR_LIVE_STATUS_STOPPED;
        break;

    case E_LIVE_INT_STATE_LAST:
    default:
        XDEBUG_ASSERT_ZERO( "Illegal LIVE_INTERNAL_STATE" );
        stat = XSTATUS_ERROR;
        break;
    }

    return stat;
}

#ifdef XTVSER_FEATURE_LIVEPLUGIN_SUPPORT
PRVFUNC STATUS LiveConvertXstatusToPstatus(XSTATUS stat)
/*!<
  \Description: Converts XSTATUS to STATUS
  \Parameters:
         Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("LiveConvertXstatusToPstatus")
    STATUS Playerstat = PLAYER_STATUS_OK;

    switch(stat)
    {
        case XSTATUS_OK:
                         Playerstat = PLAYER_STATUS_OK;
                         break;
        case XPVR_ERR_UNKOWN_SERVICE:
                         Playerstat = PLAYER_ERROR_UNKNOWN_SERVICE;
                         break;
        case XSTATUS_PVR_NOT_ENABLED:
                         Playerstat = PLAYER_ERROR_NOT_INITIALIZED;
                         break;
        case LIVE_ERR_PARAM_ERROR:
                         Playerstat = PLAYER_ERROR_BADPARAM;
                         break;
        case LIVE_ERR_NOT_RUNNING:
                Playerstat = PLAYER_ERROR_INCORRECT_STATE;
                         break;
        case TS_NOT_FOUND_IN_NETWORK:
                Playerstat = PLAYER_ERROR_TS_NOT_FOUND_IN_NETWORK;
                        break;
        default:
                         Playerstat = PLAYER_ERROR_UNKNOWN;
    }
    return Playerstat;
}
#endif
/* EOF */


PRVFUNC XSTATUS Live_SetType(_in_  LIVE_HANDLE live_handle, _in_  int live_type)
{
    XDEBUG_DEFINE_FUNC("Live_SetType")

    XSTATUS stat = X_OK;
    LIVE_STORE  *pLive_store = NULL;
    LIVE_TYPE_CHANGE_INFO live_change_info;
    PSC_RCM_JOB_HANDLE job_handle;

    /* lock the Live module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = LiveLock() ) == X_OK ) ){
        return X_ERROR;
    }

    stat = LiveFindStore( live_handle, &pLive_store );
    XERR_OK_AB(stat);

    pLive_store->configuration.live_type = live_type;

    stat = LIVE_GetJobHandle(live_handle, &job_handle);
    XERR_OK_AB(stat);

    live_change_info.job_handle = job_handle;
    live_change_info.live_type = live_type;

    stat = PscRcm_ChangeLiveTypes(1,&live_change_info);
    XERR_OK_AB(stat);

    /* unlock the Live module data */
    if( !XDEBUG_CHECK_ABORT( LiveUnlock() == X_OK ) )
    {
        return X_ERROR;
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS LIVE_GetLiveHandleForLocator(XLOCATOR_CONTEXT* p_locatorContext, LIVE_HANDLE * p_liveHandle)
{
    XDEBUG_DEFINE_FUNC("LIVE_GetLiveHandleForLocator");
    XSTATUS              stat = X_OK;
    static XLOCATOR sLiveLocator;
    LIVE_HANDLE live_handles[LIVE_MAX_NUM_OF_HANDLES_PER_DEST];
    XULONG  num_live_handles = 0;

    *p_liveHandle = LIVE_HANDLE_ILLEGAL;

    stat = XMW_LOCATOR_MakeFromLocatorContext(p_locatorContext, &sLiveLocator);
    XERR_OK_AB(stat);

    stat = LIVE_FindByDest( &sLiveLocator, &num_live_handles, &live_handles[0] );
    XERR_OK_AB(stat);

    if(num_live_handles > 0)
    {
        *p_liveHandle = live_handles[0];
    }

    XDEBUG_EXIT_POINT;
    return stat;
}

PUBFUNC XSTATUS LIVE_SwapLiveContext(_in_ XPVR_LIVE_SWAP_INFO* p_context_first, _in_ XPVR_LIVE_SWAP_INFO* p_context_second )
{
    XDEBUG_DEFINE_FUNC("LIVE_SwapLiveContext");
    XSTATUS              stat = X_OK;
    XUSHORT              status = 1;

    LIVE_HANDLE first_live_handle = LIVE_HANDLE_ILLEGAL;
    LIVE_HANDLE second_live_handle = LIVE_HANDLE_ILLEGAL;
    XULONG context_id1 = 0xFFFF;
    XULONG context_id2 = 0xFFFF;

    stat = LIVE_GetLiveHandleForLocator(&p_context_first->locator_context, &first_live_handle);
    XERR_OK_AB(stat);

    stat = LIVE_GetLiveHandleForLocator(&p_context_second->locator_context, &second_live_handle);
    XERR_OK_AB(stat);

    if(first_live_handle == LIVE_HANDLE_ILLEGAL && second_live_handle == LIVE_HANDLE_ILLEGAL)
    {
        stat = X_ERROR;
    }
    XERR_OK_AB(stat);

    if(first_live_handle != LIVE_HANDLE_ILLEGAL && second_live_handle == LIVE_HANDLE_ILLEGAL)
    {
        XDEBUG_LOW_REPORT_1(0u,"Setting FirstLive Type [%d]", p_context_second->live_type);
        stat = Live_SetType(first_live_handle, p_context_second->live_type);
        XERR_OK_AB(stat);
    }
    else if(first_live_handle == LIVE_HANDLE_ILLEGAL && second_live_handle != LIVE_HANDLE_ILLEGAL)
    {
        XDEBUG_LOW_REPORT_1(0u,"Setting SecondLive Type [%d]", p_context_second->live_type);
        stat = Live_SetType(second_live_handle, p_context_first->live_type);
        XERR_OK_AB(stat);
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u,"Setting FirstLive Type [%d]", p_context_second->live_type);
        stat = Live_SetType(first_live_handle, p_context_second->live_type);
        XERR_OK_AB(stat);

        XDEBUG_LOW_REPORT_1(0u,"Setting SecondLive Type [%d]", p_context_second->live_type);
        stat = Live_SetType(second_live_handle, p_context_first->live_type);
        XERR_OK_AB(stat);
    }

    XMW_LOCATOR_CONTEXT_Read(&p_context_first->locator_context, &context_id1);
    XMW_LOCATOR_CONTEXT_Read(&p_context_second->locator_context, &context_id2);

    XDEBUG_LOW_REPORT_2(0u,"Swapping Context Id's FirstId[%d], SecondId[%d]", context_id1, context_id2);

    status = APISwapContext(context_id1, context_id2);

    XDEBUG_EXIT_POINT;
    return stat;
}

