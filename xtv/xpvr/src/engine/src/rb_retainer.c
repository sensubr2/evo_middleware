/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its Review buffers must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name       :           Review buffer streaming XTV plug-in
  Originated by     :           On  : 15/06/2013
  $Version          :
  $$From            :
  $$By              :
  ==============================================================================
  \Implementation Details:
        This module is responsible for management of the PSC actions done for streaming
        the review buffer Review buffer to remove companion device.
        The number of sessions supported by RB streaming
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
#include "rb_streaming.h"
#include "pvp_cstreaming.h"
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
#include "rb_retainer.h"

/******************************************************************************\
  \Macros
\******************************************************************************/
#define UPPER_16(no)    ((no>>16)&0x0000ffff)
#define LOWER_16(no)    (no&0x0000ffff)
#define PLUGIN_LOCK()  {\
                if (stat == X_OK) \
                {\
                    lock_stat = PluginLock ();\
                    stat = lock_stat;\
                }\
                }

#define PLUGIN_UNLOCK() {\
                if (lock_stat == X_OK)\
                {\
                    lock_stat = PluginUnLock ();\
                    if (stat == X_OK) \
                    {\
                        stat = lock_stat;\
                    }\
                }\
            }


/* Parts of a message sent to the plugin */
#define PLUGIN_MSG_TYPE XTYPE
#define PLUGIN_INSTANCE_HANDLE info.l[1]
#define PLUGIN_MSG_FSM_INPUT info.s[1]


/******************************************************************************\
  \Definitions
\******************************************************************************/

/* Possible state machine inputs */
typedef enum E_PLUGIN_INP_ {
    E_PLUGIN_INP_START,
    E_PLUGIN_INP_RB_STARTED,
    E_PLUGIN_INP_STOP,
    E_PLUGIN_INP_RB_STOPPED,
    E_PLUGIN_INP_CLEANUP_RB,
    E_PLUGIN_INP_RB_CLEANED_UP,
    E_PLUGIN_INP_NONE,

} E_PLUGIN_INPUT;

/* Retain RB plugin FSM states */
typedef enum E_PLUGIN_INT_ST_ {

    E_PLUGIN_INT_ST_NONE,
    E_PLUGIN_INT_ST_STARTING_RB,
    E_PLUGIN_INT_ST_RUNNING,
    E_PLUGIN_INT_ST_STOPPING_RB,
    E_PLUGIN_INT_ST_CLEANING_RB

} E_PLUGIN_INT_STATES;

/* Plugin structure */
typedef struct RBRETAINER_PLUGIN_SESSION_ {
    XBOOL               IsInUse;                /* Whether the module is active or not */
    XLOCATOR            RBRecSrc;               /* Source locator of the event on which RB is started */
    XLOCATOR            RBRecDest;              /* Destination locator of the event on which RB is started */
    XLOCATOR_EVENT      event_locator;
    RB_HANDLE           rb_handle;
    ALARM_REL           timer;
    XDURATION           follow_me_pos_in_ms;    /* starting position of follow me in RB, it should be the absolute value from the time RB started */
    XDURATION           retain_duration;
    RBRETAINER_OPERATION_TYPE operation_type; /* to identify the type of retainer: FollowMe or audio/subtitle/resolution */
    XHANDLE             fsm;
} RBRETAINER_PLUGIN_SESSION;

typedef enum E_PLUGIN_MSG_TYPE_ {
    E_PLUGIN_MSG_TYPE_FSM = E_PSC_NOTIFIY_INTERNAL_RB_RETAINER_MODULE_RANGE_START   /* message containing FSM input */
} E_PLUGIN_MSG_TYPE;


/******************************************************************************\
  \Function prototypes
\******************************************************************************/
PRVFUNC XSTATUS RBRetainerStartRB (_in_ RBRETAINER_PLUGIN_SESSION *this );
PRVFUNC XSTATUS RBRetainerHandleRBStarted (_in_ RBRETAINER_PLUGIN_SESSION *this );
PRVFUNC XSTATUS RBRetainerStopRB (_in_ RBRETAINER_PLUGIN_SESSION *this );
PRVFUNC XSTATUS RBRetainerCleanupRB (_in_ RBRETAINER_PLUGIN_SESSION *this );
PRVFUNC XSTATUS RBRetainerHandleEnded (_in_ RBRETAINER_PLUGIN_SESSION *this );
PRVFUNC XSTATUS PluginLock(void);
PRVFUNC XSTATUS PluginUnLock(void);
PRVFUNC XSTATUS RBRetainSendNotify(_in_ RBRETAINER_PLUGIN_SESSION *this, _in_ E_PSC_EVENT psc_event);
PRVFUNC XSTATUS RBRetainerCleanupRB (_in_ RBRETAINER_PLUGIN_SESSION *this );
PRVFUNC XSTATUS RBRetainerSendMsg(_in_  XMSG *pMsg);
PRVFUNC XSTATUS RBRetainerFSMInput(
                                    _in_ RBRETAINER_PLUGIN_SESSION * this,
                                    _in_ E_PLUGIN_INPUT         fsm_input,
                                    _in_ XBOOL is_async);
PRVFUNC XSTATUS RBRetainerHandleRBEvent(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData );
PRVFUNC XSTATUS RBRetainerHandleRBConflictEvent(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData );

PRVFUNC XSTATUS RBRetainerFree(_in_ RBRETAINER_PLUGIN_SESSION *this);
PUBFUNC XSTATUS RBRetainerStop  (_in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);
PRVFUNC XSTATUS RBRetainerTimerCB(ALARM_REL *pTimer);
PRVFUNC XSTATUS RBRetainerUpdateUserPriorityForFollowMe (_in_ RBRETAINER_PLUGIN_SESSION *this);
PRVFUNC void RBRetainerNone (_in_ RBRETAINER_PLUGIN_SESSION *this);


/* File name */
XDEBUG_DEFINE_FILE("rbretainer", PVR)

/*----------------------------------------------------*/
/*  Unified player plug-in functions */
/*----------------------------------------------------*/



/******************************************************************************\
  \Static variables
\******************************************************************************/



/* Dummy RB client state machine */
static FSM_ENTRY RBRetainerFSMEntries[] = {

    E(  E_PLUGIN_INT_ST_NONE,
        E_PLUGIN_INP_START,
        E_PLUGIN_INT_ST_STARTING_RB,
        (FSM_ACTION) RBRetainerStartRB ),

    E(  E_PLUGIN_INT_ST_STARTING_RB,
        E_PLUGIN_INP_RB_STARTED,
        E_PLUGIN_INT_ST_RUNNING,
        (FSM_ACTION) RBRetainerHandleRBStarted ),

    E(  E_PLUGIN_INT_ST_RUNNING,
        E_PLUGIN_INP_STOP,
        E_PLUGIN_INT_ST_STOPPING_RB,
        (FSM_ACTION) RBRetainerStopRB ),

    E(  E_PLUGIN_INT_ST_STOPPING_RB,
        E_PLUGIN_INP_RB_STOPPED,
        E_PLUGIN_INT_ST_NONE,
        (FSM_ACTION) RBRetainerCleanupRB ),

    E(  E_PLUGIN_INT_ST_STARTING_RB,
        E_PLUGIN_INP_NONE,
        E_PLUGIN_INT_ST_NONE,
        (FSM_ACTION) RBRetainerNone ),
};

static  RBRETAINER_PLUGIN_SESSION   RBRetainerSession[RBRETAINER_MAX_SESSIONS];
static  XLONG                       NoOfSessionsInUse = 0;

/*  Module initialization variable */
static XBOOL IsModuleInitialized = XFALSE;

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS RBRetainerInit(void)
{
    XDEBUG_DEFINE_FUNC("RBRetainerInit")
    XSTATUS                 stat = X_OK;
    FSM_INIT                init; /* FSM initialization structure */
    int                     i;
    PLAYER_PLUGIN_PARAMS    player_parm = {NULL};

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    if(IsModuleInitialized==XFALSE)
    {
        /* Initialize the entire Dummy Review buffer client instances to null values. */
        memset(RBRetainerSession, 0, sizeof(RBRETAINER_PLUGIN_SESSION) * RBRETAINER_MAX_SESSIONS);

        /* Set the common parts of the FSM Initialization for all Review buffer streaming Sessions. */
        memset( &init, 0, sizeof(FSM_INIT));

        init.num_entries  = XELEMENTS(RBRetainerFSMEntries);
        init.entries      = RBRetainerFSMEntries;
        strcpy ((char*)init.name, "RBRETAINER_SESSION" );

        for (i = 0; i < RBRETAINER_MAX_SESSIONS; i++) {
            init.data = (void *)(&(RBRetainerSession[i]));
            RBRetainerSession[i].fsm = FSM_Init(&init);
            RBRetainerSession[i].rb_handle = XPVR_RB_HANDLE_ILLEGAL;
            RBRetainerSession[i].IsInUse = XFALSE;
            RBRetainerSession[i].follow_me_pos_in_ms = FOLLOWME_POSITION_MAX;
        }

        NoOfSessionsInUse = 0;


        if(stat==X_OK)
        {
            IsModuleInitialized = XTRUE;
        }

        XDEBUG_LOW_REPORT_2 (0u, "ModuleInitialized:%d stat:%d", IsModuleInitialized, stat );
    }
    else
    {
        XDEBUG_ERROR_0(0u,"Review buffer streaming module is already initialized");
        stat=XSTATUS_OK;
    }
    XDEBUG_HIGH_REPORT_1(0u,": End Stat:%d", stat);
    return stat;
}


PUBFUNC XSTATUS RBRetainerTerm( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason )
{
    XDEBUG_DEFINE_FUNC("RBRetainerTerm")

    XULONG    ticksPerTenthSec = 0;
    XBOOL     PendingStop = XTRUE;
    XSTATUS   stat       = X_OK;
    XUSHORT   i = 0;

    if(IsModuleInitialized == XTRUE)
    {
        ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

        /* Issue stop orders for all Review buffer streaming sessions, and wait until all have stopped. */
        while (PendingStop == XTRUE)
        {
            PendingStop = XFALSE;
            for (i = 0 ; i < RBRETAINER_MAX_SESSIONS; i++)
            {
                if(RBRetainerSession[i].IsInUse)
                {
                    PendingStop = XTRUE;
                    RBRetainerStop((PLAYER_SESSION_HANDLE)&RBRetainerSession[i], PLAYER_STOP_MODE_DEFAULT, 0);
                    XDEBUG_LOW_REPORT_1(0u,"Stopping Review buffer streaming session = %d ", &RBRetainerFSMEntries[i]);
                }
            }
            if(PendingStop == XTRUE)
                X_NDS_OS_Time_Delay(ticksPerTenthSec);
        }

        if(IsTerm==XTRUE)
        {
        /* Clear finite state machines for all Review buffer streaming sessions. */
        for( i = 0; i < RBRETAINER_MAX_SESSIONS; i++ )
        {
                if( 0 != RBRetainerSession[ i ].fsm ) {
                   FSM_Term( RBRetainerSession[ i ].fsm );
                   RBRetainerSession[ i ].fsm = 0;
            }
        }
        if(stat == X_OK)
        {

            NoOfSessionsInUse = 0;
            IsModuleInitialized = XFALSE;
        }

        XDEBUG_LOW_REPORT_1(0u,"Review buffer streaming module is terminated with status =   %d",stat);
    }
    }
    else
    {
        XDEBUG_ERROR_0(0u,"Module is already terminated");
        stat = X_OK;
    }

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS RBRetainerFindBySourceLocator (_in_ const XLOCATOR *p_locator,
                                                            _in_ RBRETAINER_OPERATION_TYPE type,
                                                            _out_ PLAYER_SESSION_HANDLE *pHandle)

/*!<
  \Description: check if locator is already exists or not
  \Parameters:
      \- pFirst_locator : first locator
      \- pIs_same : XTRUE if locator is exists,XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC("RBRetainerFindBySourceLocator")

    XSTATUS stat = X_ERROR;
    XULONG  index = 0;
    XBOOL Is_same_service = XFALSE;
    XSTATUS lock_stat = X_ERROR;

    PLUGIN_LOCK();

    for(index = 0; index < RBRETAINER_MAX_SESSIONS; index++)
    {
        if(RBRetainerSession[index].IsInUse==XTRUE)
        {
            stat = XMW_LOCATOR_IsSameService(
                            (XLOCATOR_EVENT*)p_locator,
                            (const XLOCATOR_EVENT *)&RBRetainerSession[index].RBRecSrc,
                            &Is_same_service);

            XDEBUG_LOW_REPORT_3(0u, "operation_type[%d] Is_same_service:%u, Caller type[%d]",
                            RBRetainerSession[index].operation_type, Is_same_service,type);
            if ((stat== XSTATUS_OK) && (Is_same_service == XTRUE) &&
                (type == RBRetainerSession[index].operation_type))
            {
                XDEBUG_EXTBEFORE_4(0u, "locator already exists! RBRetainerSession:%d is_same:%s operation_type:%d rb_handle:%x",
                    index,XBOOL_TO_STRING(Is_same_service),type,RBRetainerSession[index].rb_handle);

                *pHandle = (PLAYER_SESSION_HANDLE) &RBRetainerSession[index];
                stat = X_OK;
                break;
            }
        }
    }

   PLUGIN_UNLOCK();

    XDEBUG_EXTAFTER_1(0u, "status:%d", stat);
    return stat;
}

PUBFUNC XSTATUS RBRetainerStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle)
{
    XDEBUG_DEFINE_FUNC("RBRetainerStart")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XULONG  free_index;
    XUCHAR  locator_string[50]="";
    XBOOL is_async = XFALSE;
    RBRETAINER_OPERATION_TYPE operation_type = RBRETAINER_OPERATION_TYPE_NONE;
    RBRETAINER_PLUGIN_SESSION *existing_session = NULL;

    if(st_param->start_param.rb_streaming.retain_duration == RETAIN_DURATION_FOR_FOLLOW_ME)
    {
        operation_type = RBRETAINER_OPERATION_TYPE_FOLLOW_ME;
    }
    else if (st_param->start_param.rb_streaming.retain_duration == RETAIN_DURATION_DEFAULT)
    {
        operation_type = RBRETAINER_OPERATION_TYPE_AUDIO_SUBTITLE_RESOLUTION_CHANGE;
    }

    XDEBUG_LOW_REPORT_10(0u, "operation_type:%d src_loc tag:%x [%x,%x : %x,%x : %x,%x :%x,%x]",
            operation_type,
            st_param->start_param.rb_streaming.rb_src.type.event.tag,
            st_param->start_param.rb_streaming.rb_src.type.event.service_id[0],st_param->start_param.rb_streaming.rb_src.type.event.service_id[1],
            st_param->start_param.rb_streaming.rb_src.type.event.transport_stream_id[0],st_param->start_param.rb_streaming.rb_src.type.event.transport_stream_id[1],
            st_param->start_param.rb_streaming.rb_src.type.event.original_network_id[0],st_param->start_param.rb_streaming.rb_src.type.event.original_network_id[1],
            st_param->start_param.rb_streaming.rb_src.type.event.event_id[0],st_param->start_param.rb_streaming.rb_src.type.event.event_id[1]);

    stat = RBRetainerFindBySourceLocator (&st_param->start_param.rb_streaming.rb_src,
                                          operation_type, pHandle);

    PLUGIN_LOCK();

    /* check the type of retainer (audio/subtitle change OR follow me)
        if the type is already exists then re-suse session */
    if ((stat == X_OK) && (*pHandle !=PLAYER_INVALID_SESSION_HANDLE))
    {
        existing_session = (RBRETAINER_PLUGIN_SESSION *)*pHandle;

        /* follow_me_pos_in_ms for audio/subtitle change is FOLLOWME_POSITION_MAX */
        existing_session->follow_me_pos_in_ms = st_param->start_param.rb_streaming.follow_me_pos_in_ms;

        XDEBUG_LOW_REPORT_2(0u, "operation_type[%d] follow_me_pos_in_ms updated:%u",
                            operation_type, existing_session->follow_me_pos_in_ms);

        /* restart the time with updated follow me position */
        ALARM_ClearREL(&existing_session->timer);

        existing_session->timer.timer_proc = (ALARM_REL_PROC)RBRetainerTimerCB;
        existing_session->timer.userdata = existing_session;
        existing_session->timer.milli = existing_session->retain_duration;

        ALARM_SetREL(&existing_session->timer);

        if(existing_session->operation_type == RBRETAINER_OPERATION_TYPE_FOLLOW_ME)
        {
            RBRetainerUpdateUserPriorityForFollowMe (existing_session);
        }
    }
    else /* else find a free slot */
    {
        TYPE2STR_Xlocator(
                    &st_param->start_param.rb_streaming.rb_src,
                    locator_string);

        XDEBUG_LOW_REPORT_1(0u, "Entering for event:%s", locator_string );


        /*Step1: Find a free slot */
        XDEBUG_LOW_REPORT_0 (0u, "Finding a free/unused instance" );
        for(free_index=0;free_index<RBRETAINER_MAX_SESSIONS;free_index++)
        {
            if(RBRetainerSession[free_index].IsInUse==XFALSE)
            {
                break;
            }
        }

        if(free_index==RBRETAINER_MAX_SESSIONS)
        {
            XDEBUG_LOW_REPORT_0(0u,"No free dummy rb client sessions found");
            stat = XSTATUS_OVER_SIZE;
        }
        else
        {
            stat =X_OK;
        }

        /*Step2: Fill the params */
        if(stat==X_OK)
        {
            XDEBUG_LOW_REPORT_1(0u,"Free slot found at index %d", free_index );
            XMW_LOCATOR_Copy(
                &RBRetainerSession[free_index].RBRecSrc,
                &(st_param->start_param.rb_streaming.rb_src));

            XMW_LOCATOR_Copy(
                &RBRetainerSession[free_index].RBRecDest,
                &(st_param->start_param.rb_streaming.rb_dest));

            memset(locator_string, 0x00, sizeof(locator_string));

            TYPE2STR_Xlocator(
                    &RBRetainerSession[free_index].RBRecSrc,
                    locator_string);

            XDEBUG_LOW_REPORT_1(0u, "RBRecSrc:%s", locator_string );

            XDEBUG_LOW_REPORT_3(0u, "RBRecDest Type:%x tag:%x,context_id:%x",
                RBRetainerSession[free_index].RBRecDest.type,
                RBRetainerSession[free_index].RBRecDest.type.context.tag,
                RBRetainerSession[free_index].RBRecDest.type.context.context_id);

            RBRetainerSession[free_index].IsInUse = XTRUE;
            RBRetainerSession[free_index].rb_handle = RB_HANDLE_ILLEGAL;
            RBRetainerSession[free_index].retain_duration = st_param->start_param.rb_streaming.retain_duration;
            RBRetainerSession[free_index].follow_me_pos_in_ms = st_param->start_param.rb_streaming.follow_me_pos_in_ms;
            RBRetainerSession[free_index].operation_type= operation_type;

            XDEBUG_LOW_REPORT_9 (0u, "RETAINER START!! RBRecSrc tag:%x [%x,%x : %x,%x : %x,%x: %x,%x]",
                RBRetainerSession[free_index].RBRecSrc.type.event.tag,
                RBRetainerSession[free_index].RBRecSrc.type.event.service_id[0], RBRetainerSession[free_index].RBRecSrc.type.event.service_id[1],
                RBRetainerSession[free_index].RBRecSrc.type.event.transport_stream_id[0],RBRetainerSession[free_index].RBRecSrc.type.event.transport_stream_id[1],
                RBRetainerSession[free_index].RBRecSrc.type.event.original_network_id[0],RBRetainerSession[free_index].RBRecSrc.type.event.original_network_id[1],
                RBRetainerSession[free_index].RBRecSrc.type.event.event_id[0],RBRetainerSession[free_index].RBRecSrc.type.event.event_id[1]);

            XDEBUG_LOW_REPORT_3(0u, "RBRetainerSession[%d] retain_duration[%d]msec follow_me_pos_in_ms[%d]",
                free_index,RBRetainerSession[free_index].retain_duration,RBRetainerSession[free_index].follow_me_pos_in_ms );

            NoOfSessionsInUse=NoOfSessionsInUse+1;

            XDEBUG_LOW_REPORT_1(0u, "instance(0x%08x)", &RBRetainerSession[free_index]);

            /*Step3: Post a start message to FSM*/
            stat = RBRetainerFSMInput(&RBRetainerSession[free_index], E_PLUGIN_INP_START, is_async);

            XDEBUG_LOW_REPORT_2(0u, "stat:%d handle:%x", stat,RBRetainerSession[free_index].rb_handle);

            if(stat==X_OK
                &&(RBRetainerSession[free_index].rb_handle != RB_HANDLE_ILLEGAL)
                && (is_async == XFALSE))
            {
                *pHandle = (PLAYER_SESSION_HANDLE) &RBRetainerSession[free_index];

                if(RBRetainerSession[free_index].operation_type == RBRETAINER_OPERATION_TYPE_FOLLOW_ME)
                {
                    RBRetainerUpdateUserPriorityForFollowMe (&RBRetainerSession[free_index]);
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u, "RB Retainer is not started!! stat:%d",stat);
                stat = RBRetainerFSMInput(&RBRetainerSession[free_index], E_PLUGIN_INP_NONE, is_async);
                stat = XSTATUS_ERROR;
            }
        }
    }

    PLUGIN_UNLOCK();

    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}

PUBFUNC XSTATUS RBRetainerNotify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
    XDEBUG_DEFINE_FUNC("RBRetainerNotify")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    /* Lock the Review buffer streaming module data. */
    PLUGIN_LOCK();

    if (stat == X_OK)
    {
        switch (event)
        {
            case E_PSC_EVENT_RB_STARTED:
            case E_PSC_EVENT_RB_STOPPED:
                XDEBUG_LOW_REPORT_1( 0u, "event[%d] E_PSC_EVENT_RB_STARTED/E_PSC_EVENT_RB_STOPPED",event);
                stat = RBRetainerHandleRBEvent(event, pEventData);
                break;
            case E_PSC_EVENT_RB_CONFLICT_RAISED:
                XDEBUG_LOW_REPORT_0( 0u, "event E_PSC_EVENT_RB_CONFLICT_RAISED");
                stat = RBRetainerHandleRBConflictEvent(event, pEventData);
            default:
                break;
        } /* switch */
    }

    PLUGIN_UNLOCK();

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RBRetainerReceiveMsg (_in_  XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("RBRetainerReceiveMsg")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    RBRETAINER_PLUGIN_SESSION *this = XNULL; /* Transcode session to receive the message */

    /* lock the content streaming module data */
    PLUGIN_LOCK();

    this = (RBRETAINER_PLUGIN_SESSION *)msg ->PLUGIN_INSTANCE_HANDLE;

    /* Dispatch the message to the appropriate handler. */
    if (stat == X_OK)
    {
        switch (msg ->PLUGIN_MSG_TYPE)
        {
            case E_PLUGIN_MSG_TYPE_FSM:
                stat = RBRetainerFSMInput (this, msg ->PLUGIN_MSG_FSM_INPUT, XFALSE);
                break;
            default:
                XDEBUG_ASSERT_ZERO ("Unknown message type");
                break;
        }
    }

    PLUGIN_UNLOCK();

    return stat;
}

PRVFUNC XSTATUS RBRetainSendNotify(_in_ RBRETAINER_PLUGIN_SESSION *this, _in_ E_PSC_EVENT psc_event)
{
    XDEBUG_DEFINE_FUNC("RBRetainSendNotify")

    XSTATUS         stat = X_OK;
    PSC_EVENT_DATA  event_data = {{0}};

    stat = XTV_Notify (psc_event, &event_data);

    return stat;
}


PRVFUNC XSTATUS RBRetainerSendMsg(_in_  XMSG *pMsg)
{
    XDEBUG_DEFINE_FUNC("RBRetainerSendMsg")

    XSTATUS stat = X_OK;

    /* Add general fields used for all the messages of the transcode module. */
    pMsg -> XCLASS = PSC_MSG_CLASS;

    /* send the message */
    if (stat == X_OK)
    {
        stat = XTV_SendMessage (pMsg);
    }
    return stat;
}


PRVFUNC XSTATUS RBRetainerFSMInput(
                                    _in_ RBRETAINER_PLUGIN_SESSION * this,
                                    _in_ E_PLUGIN_INPUT         fsm_input,
                                    _in_ XBOOL is_async)

{
    XDEBUG_DEFINE_FUNC("RBRetainerFSMInput")

    XSTATUS stat = X_OK;
    XMSG msg;     /* message to be sent in case of asynchronous handling */

    if (is_async == XTRUE)
    {
        /* send message to handle state transitions */
        msg.PLUGIN_MSG_TYPE         = E_PLUGIN_MSG_TYPE_FSM;
        msg.PLUGIN_INSTANCE_HANDLE  = this;
        msg.PLUGIN_MSG_FSM_INPUT    = fsm_input;

        stat = RBRetainerSendMsg (&msg);
    }
    else
    {
        /* Process the input by the FSM immediately. */
        stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
    }

    return stat;
}

PRVFUNC XSTATUS RBRetainerHandleRBConflictEvent(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData )
{
    XDEBUG_DEFINE_FUNC("RBRetainerHandleRBConflictEvent")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XULONG  index;
    RB_HANDLE   rbMainHandle;
    XDEBUG_LOW_REPORT_0(0u, "Entering" );
    /* Lock the Review buffer streaming module data. */
    PLUGIN_LOCK();

    for(index = 0;index < RBRETAINER_MAX_SESSIONS; index++)
    {
        if(RBRetainerSession[index].IsInUse==XTRUE)
        {
            stat = Rb_GetMainRbHandle(RBRetainerSession[index].rb_handle,&rbMainHandle);

            XDEBUG_LOW_REPORT_4(0u, "RbGetMainRbHandle index:%d rb_handle:%x rbMainHandle:%x stat:%d",
                index,RBRetainerSession[index].rb_handle,rbMainHandle,stat);

            if((stat == X_OK ) && (rbMainHandle == pEventData->rb_data.rb_handle))
            {
                XDEBUG_LOW_REPORT_2(0u,"Posting RB_STOPPED[%d] notification to FSM at index %d", event,index);

                stat = RBRetainerFSMInput((RBRETAINER_PLUGIN_SESSION*)&RBRetainerSession[index], E_PLUGIN_INP_STOP, XFALSE);
            }
        }
    }

    PLUGIN_UNLOCK();
    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}


PRVFUNC XSTATUS RBRetainerHandleRBEvent(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData )
{
    XDEBUG_DEFINE_FUNC("RBRetainerHandleRBEvent")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XULONG  index;
    XDEBUG_LOW_REPORT_0(0u, "Entering" );
    /* Lock the Review buffer streaming module data. */
    PLUGIN_LOCK();
    for(index=0;index<RBRETAINER_MAX_SESSIONS;index++)
    {
        if(RBRetainerSession[index].IsInUse==XTRUE &&\
            RBRetainerSession[index].rb_handle==pEventData ->rb_data.rb_handle)
        {
            if(event==E_PSC_EVENT_RB_STARTED)
            {
                XDEBUG_LOW_REPORT_2(0u,"Posting RB_STARTED[%d] notification to FSM at index %d", event,index);
                RBRetainerFSMInput((RBRETAINER_PLUGIN_SESSION*)&RBRetainerSession[index], E_PLUGIN_INP_RB_STARTED, XFALSE);
            }
            if(event==E_PSC_EVENT_RB_STOPPED)
            {
                XDEBUG_LOW_REPORT_2(0u,"Posting RB_STOPPED[%d] notification to FSM at index %d", event,index);
                RBRetainerFSMInput((RBRETAINER_PLUGIN_SESSION*)&RBRetainerSession[index], E_PLUGIN_INP_RB_STOPPED, XFALSE);
            }

        }
    }


    PLUGIN_UNLOCK();
    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}

void RBRetainerNone (_in_ RBRETAINER_PLUGIN_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBRetainerNone")

    RBRetainerFree(this);

    XDEBUG_LOW_REPORT_0 (0u, "RBRetainer freed" );
}

PRVFUNC XSTATUS RBRetainerFree(_in_ RBRETAINER_PLUGIN_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBRetainerFree")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XDEBUG_LOW_REPORT_0(0u, "Entering" );
    PLUGIN_LOCK();

    this->rb_handle=RB_HANDLE_ILLEGAL;
    this->IsInUse = XFALSE;
    this->follow_me_pos_in_ms = FOLLOWME_POSITION_MAX;
    this->operation_type= RBRETAINER_OPERATION_TYPE_NONE;

    XMW_LOCATOR_MakeNull(&this->RBRecSrc);
    ALARM_ClearREL(&this->timer);
    NoOfSessionsInUse=NoOfSessionsInUse-1;

    PLUGIN_UNLOCK();
    XDEBUG_LOW_REPORT_2(0u, "Exiting with stat:%d NoOfSessionsInUse:%d", stat, NoOfSessionsInUse);
    return stat;

}

PUBFUNC XSTATUS RBRetainerStop  (_in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error)
{
    XDEBUG_DEFINE_FUNC("RBRetainerStop")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XDEBUG_LOW_REPORT_0(0u, "Entering" );
    PLUGIN_LOCK();

    if(pHandle==PLAYER_INVALID_SESSION_HANDLE)
    {
        XDEBUG_LOW_REPORT_0(0u, "Incorrect parameter");
        stat= XSTATUS_ERROR;
    }

    if(stat==X_OK)
    {
        stat = RBRetainerFSMInput((RBRETAINER_PLUGIN_SESSION*)pHandle, E_PLUGIN_INP_STOP, XFALSE);
    }


    PLUGIN_UNLOCK();
    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}

PUBFUNC XSTATUS RBRetainerGetFollowMePosition(_in_ XLOCATOR *p_src, _out_ XDURATION *pFollowMePosition)
{
    XDEBUG_DEFINE_FUNC("RBRetainerGetFollowMePosition")
    XSTATUS stat = XSTATUS_NOT_AVAILABLE;
    XSTATUS lock_stat = X_ERROR;
    XULONG  index;
    XBOOL   is_same_locator = XFALSE;

    XDEBUG_LOW_REPORT_0(0u, "Entering");

    if(pFollowMePosition==XNULL)
    {
        XDEBUG_LOW_REPORT_0(0u, "Incorrect parameter");
        stat= XSTATUS_ERROR;
        return stat;
    }

    /* Lock the Review buffer streaming module data. */
    PLUGIN_LOCK();

    XDEBUG_LOW_REPORT_9 (0u, "given pSrc tag:%x [%x,%x : %x,%x : %x,%x: %x,%x]",
                    p_src->type.event.tag,
                    p_src->type.event.service_id[0], p_src->type.event.service_id[1],
                    p_src->type.event.transport_stream_id[0],p_src->type.event.transport_stream_id[1],
                    p_src->type.event.original_network_id[0],p_src->type.event.original_network_id[1],
                    p_src->type.event.event_id[0],p_src->type.event.event_id[1]);

    for(index=0;index<RBRETAINER_MAX_SESSIONS;index++)
    {
        is_same_locator = XFALSE;

        stat = XMW_LOCATOR_IsSameService(
                        (XLOCATOR_EVENT*)&RBRetainerSession[index].RBRecSrc,
                        (XLOCATOR_EVENT*)p_src,
                        &is_same_locator);

        XDEBUG_LOW_REPORT_1(0u, "is_same_locator:%d", is_same_locator );

        if( RBRetainerSession[index].IsInUse==XTRUE
            && is_same_locator==XTRUE
            && RBRetainerSession[index].follow_me_pos_in_ms != FOLLOWME_POSITION_MAX)
        {
            XDEBUG_LOW_REPORT_5 (0u, "index:%d rb_handle:%x event[%x,%x] follow_me_pos:%u",
                index,
                RBRetainerSession[index].rb_handle,
                RBRetainerSession[index].RBRecSrc.type.event.event_id[0],RBRetainerSession[index].RBRecSrc.type.event.event_id[1],
                RBRetainerSession[index].follow_me_pos_in_ms);

            *pFollowMePosition = RBRetainerSession[index].follow_me_pos_in_ms;
            stat = X_OK;
            break;
        }
        else
        {
            stat = XSTATUS_NOT_AVAILABLE;
        }
    }

    PLUGIN_UNLOCK();

    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}


PRVFUNC XSTATUS RBRetainerStartRB (_in_ RBRETAINER_PLUGIN_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("RBRetainerStartRB")
    XSTATUS         stat = X_OK;
    XSTATUS         lock_stat = X_ERROR;
    XPVR_RB_CONFIG  RbConfig;
    XSTATUS         pbag_stat = X_OK;
    PBAG_HANDLE     hRbPbag;
    XUCHAR          locator_string[50];

    XDEBUG_LOW_REPORT_0(0u, "Entering" );
    PLUGIN_LOCK();

    RB_GetDefaultRBConfigValues(&RbConfig);
    RbConfig.ClientProfile=XPVR_RB_CLIENT_PROFILE_BACKGROUND;

    if (stat == X_OK)
    {
        pbag_stat = Rb_Pbag_CreateFromRbConfig( &hRbPbag, &RbConfig);

        stat = pbag_stat;
    }

    if(stat==X_OK)
    {
        TYPE2STR_Xlocator(
                    &this->RBRecSrc,
                    locator_string );
        XDEBUG_LOW_REPORT_2 (0u, "(instance:0x%08x)Calling RB_Start for src %s", this, locator_string );
        XDEBUG_LOW_REPORT_3 (0u, "RB_Start: pDest Type:%x tag:%x,context_id:%x",
            this->RBRecDest.type,
            this->RBRecDest.type.context.tag,
            this->RBRecDest.type.context.context_id);

        stat = RB_Start(&this->RBRecSrc, &this->RBRecDest, hRbPbag, &this->rb_handle );
        XDEBUG_LOW_REPORT_2(0u, "RB_Start returned stat:%d handle:%x", stat, this->rb_handle );
        if(stat != X_OK)
        {
            XDEBUG_LOW_REPORT_1(0u, "RB_Start failed! stat:%d", stat);

            this->rb_handle = RB_HANDLE_ILLEGAL;

            stat = XSTATUS_ERROR;
        }
        else
        {
            XDEBUG_LOW_REPORT_2(0u, "RB_Start returned stat:%d handle:%x", stat, this->rb_handle );
        }
    }

    pbag_stat = Rb_Pbag_Destroy( hRbPbag );

    PLUGIN_UNLOCK();
    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}

PRVFUNC XSTATUS RBRetainerUpdateUserPriorityForFollowMe (_in_ RBRETAINER_PLUGIN_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBRetainerUpdateUserPriorityForFollowMe")
    XSTATUS stat = X_ERROR;
    PSC_RCM_JOB_HANDLE psc_rcm_job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    static          XULONG user_priority = 0;

    if(this->operation_type == RBRETAINER_OPERATION_TYPE_FOLLOW_ME)
    {
        RB_GetPscRcmJob(this->rb_handle, &psc_rcm_job_handle);

        if(psc_rcm_job_handle != PSC_RCM_JOB_HANDLE_ILLEGAL)
        {
            XDEBUG_LOW_REPORT_2(0u, "calling PSC_RCM_SetUserPriority:psc_rcm_job_handle:%ld user_priority:%x", psc_rcm_job_handle, user_priority);
            PSC_RCM_SetUserPriority(psc_rcm_job_handle, user_priority++);
            stat = X_OK;
        }
    }
    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}

PRVFUNC XSTATUS RBRetainerHandleRBStarted (_in_ RBRETAINER_PLUGIN_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("RBRetainerHandleRBStarted")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XDEBUG_LOW_REPORT_0(0u, "Entering" );
    PLUGIN_LOCK();

    XDEBUG_LOW_REPORT_1(0u, "Starting STOP timer. this:0x0%08x", this );

    this->timer.timer_proc = (ALARM_REL_PROC)RBRetainerTimerCB;
    this->timer.userdata = this;
    this->timer.milli = this->retain_duration;

    stat = ALARM_SetREL(&this->timer);
    PLUGIN_UNLOCK();
    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}

PRVFUNC XSTATUS RBRetainerTimerCB(ALARM_REL *pTimer)
{
    XDEBUG_DEFINE_FUNC("RBRetainerTimerCB")

    RBRETAINER_PLUGIN_SESSION *this;

    this = pTimer ->userdata;
    this->follow_me_pos_in_ms = FOLLOWME_POSITION_MAX;

    XDEBUG_LOW_REPORT_0 (0u, "Timer notification arrived. Triggerring stop. " );

    RBRetainerFSMInput (this, E_PLUGIN_INP_STOP, XTRUE );
    return X_OK;
}



PRVFUNC XSTATUS RBRetainerStopRB (_in_ RBRETAINER_PLUGIN_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("RBRetainerStopRB")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XDEBUG_LOW_REPORT_0(0u, "Entering" );
    PLUGIN_LOCK();
    if(this!=XNULL && this->rb_handle!=RB_HANDLE_ILLEGAL)
    {
        XDEBUG_LOW_REPORT_1 (0u, "Calling to stop RB %d", this->rb_handle );
        stat = RB_Stop(this->rb_handle);
    }
    PLUGIN_UNLOCK();
    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}

PRVFUNC XSTATUS RBRetainerCleanupRB (_in_ RBRETAINER_PLUGIN_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("RBRetainerCleanupRB")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XDEBUG_LOW_REPORT_0(0u, "Entering" );
    PLUGIN_LOCK();
    if(this!=XNULL && this->rb_handle!=RB_HANDLE_ILLEGAL)
    {
        XDEBUG_LOW_REPORT_1 (0u, "Calling to cleanup RB:%d", this->rb_handle );
        stat = RbcleanupRBfile(this->rb_handle, XTRUE);

    }
    RBRetainerHandleEnded(this);
    RBRetainerFree(this);
    PLUGIN_UNLOCK();
    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}

PRVFUNC XSTATUS RBRetainerHandleEnded (_in_ RBRETAINER_PLUGIN_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("RBRetainerHandleEnded")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XDEBUG_LOW_REPORT_0(0u, "Entering" );
    PLUGIN_LOCK();

	/* notify other PSC modules that retaining stopped */
	if (stat == X_OK)
	{
        stat = RBRetainSendNotify (this, E_PSC_EVENT_RB_RETAINING_STOPPED);
	}
    PLUGIN_UNLOCK();
    XDEBUG_LOW_REPORT_1(0u, "Exiting with stat:%d", stat );
    return stat;
}

PRVFUNC XSTATUS PluginLock(void)
{
    XDEBUG_DEFINE_FUNC("PluginLock")

#if 1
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
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"PluginLock");
    }
    XDEBUG_ASSERT (stat == X_OK);
#endif
    return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PluginUnLock(void)
{
    XDEBUG_DEFINE_FUNC("PluginUnLock")
#if 1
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
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"PluginUnLock");
    }
    XDEBUG_ASSERT (stat == X_OK);
#endif
    return X_OK;
}



