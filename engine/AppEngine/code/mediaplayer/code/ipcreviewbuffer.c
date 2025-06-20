/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Review Buffer Client Application engine module      *
*  File Name           :  ipcreviewbuffer.c                                   *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with ReviewBuffer                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
******************************************************************************/


/* Std includes */
#include <time.h>
#include <string.h>

/* XTV includes */
#include "xtv1_037.h"

/* Core includes */
#include "type.h"
#include "apitype.h"
#include "apiinit.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_ieng.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "locator.h"
#include "appeng_mutex.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

/* Nvram */
#include "memcfg.h"

/* Engine Related includes */
#include "appevent.h"
#include "appbase.h"
#include "streamstate.h"
#include "xtvreviewbuffer.h"
#include "parental.h"

#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
/* For Logger */
#include "applog.h"

#include "dvbsim.h"

UBYTE   g_xtvrb_comp_id = INVALID_COMP_ID;

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_STREAMSTATE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define GETRBDEPTH      XTVCONTROL_GetReviewBufferDuration


/* Review buffer information structure */
typedef struct
    _REVIEWBUFFER_DATA
    {
        RB_STATES               state;
        RB_TRANSITION_ACTION    transition_action;
        XCONNECTION             xconn;
        XLOCATOR                xlocator;
        TIMEUTIL_TIMER          timer;
        BOOLEAN                 updateMode;
        BOOLEAN                 start_delay;
    }REVIEWBUFFER_DATA;

/* Declaration of global variables */

/*The review buffer data is cached */
static REVIEWBUFFER_DATA f_review_buffer_data;

RBStateHandler RBStateChangeCallback;

/* Notifies the application when there is a change in RB state*/
void
    NotifyJava_RBStateChange(_in_ REVIEWBUFFER_STATE newState);

/* Declaration of static functions */
static XSTATUS HandleCleanRBViewingStatus(void);
static XSTATUS HandleLiveToLiveTransition(void);
static XSTATUS HandleLiveToPlaybackTransition(void);
static XSTATUS HandlePlaybackToLiveTransition(void);
static XSTATUS HandleLiveToPlaybackTransition(void);
static XSTATUS HandleLiveToRBPlaybackTransition(void);
static XSTATUS HandlePlaybackToLiveTransition(void);
static XSTATUS HandleRBPlaybackToSameLiveTransition(void);
static XSTATUS HandleRBPlaybackToNewLiveTransition(void);
static XSTATUS HandleRBPlaybackToPlaybackTransition(void);
static XSTATUS HandleStreamStateStopRB(void);
static XSTATUS HandleStreamStateStartRB(void);
static XSTATUS HandleStreamStateStartLive(void);
static XSTATUS HandleStreamStateWarnLive(void);
static XSTATUS HandleStreamStateStopPlay(void);
static void    HandleNoneToLiveTransition(void);
static XSTATUS ReviewBufferTimerHandler(_in_ TIMEUTIL_TIMER *timer);
static XSTATUS StartReviewBuffer(void);
static XSTATUS StartRBdelayTimer(void);
static XSTATUS CleanupRB(void);
static void    DumpRBState(void);
STATUS ENGAPIContextGetPrimaryContextID(_out_ CONTEXT_ID *context_id);



/* Registers the application for notification of change in RB state */
void
    ENGAPIXTVReviewBufferRegisterRBStateHandler(_in_ RBStateHandler handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIXTVReviewBufferRegisterRBStateHandler"));
        EPGE_DBG(("ENGAPIXTVReviewBufferRegisterRBStateHandler[ handler = %u]",handler));
        RBStateChangeCallback =  handler;
        EPGE_EXIT_DBG(("ENGAPIXTVReviewBufferRegisterRBStateHandler"));
    }

XSTATUS
    ENGAPIXTVReviewBufferIsInReviewBufferDepth(_in_ XCONNECTION xconnection, _out_ XBOOL *result)
    {
        XSTATUS xstatus = XSTATUS_ERROR;

        return xstatus;
    }

XSTATUS
    ENGAPIXTVReviewBufferSetRBUpdateMode(_in_ BOOLEAN rbUpdate)
    {
        EPGE_ENTRY_DBG(("ENGAPIXTVReviewBufferSetRBUpdateMode"));
        f_review_buffer_data.updateMode = rbUpdate;
        EPGE_DBG(("ENGAPIXTVReviewBufferSetRBUpdateMode [rbUpdate = %ld]",rbUpdate));
        EPGE_EXIT_DBG(("ENGAPIXTVReviewBufferSetRBUpdateMode"));
        return XSTATUS_OK;
    }

XSTATUS
    ENGAPIXTVReviewBufferGetRBUpdateMode(_out_ BOOLEAN* rbUpdate)
    {
        XSTATUS xstatus = XSTATUS_OK;

        EPGE_ENTRY_DBG(("ENGAPIXTVReviewBufferGetRBUpdateMode"));

        if(rbUpdate != NULL )
        {
            *rbUpdate = f_review_buffer_data.updateMode;
            EPGE_DBG(("ENGAPIXTVReviewBufferGetRBUpdateMode[ rbUpdate = %d]",*rbUpdate));
        }
        else
        {
            xstatus = XSTATUS_ERROR;
            EPGE_ERROR_DBG(("ENGAPIXTVReviewBufferGetRBUpdateMode [NULL pointer passed]"));
        }
        EPGE_EXIT_DBG(("ENGAPIXTVReviewBufferGetRBUpdateMode"));
        return xstatus;
    }

XSTATUS
    ENGAPIXTVReviewBufferReStartReviewBuffer(void)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR;
        EPGE_EXIT_DBG(("ENGAPIXTVReviewBufferReStartReviewBuffer"));

        return xstatus;
    }
XSTATUS
    ENGAPIXTVReviewBufferGetReviewBufferInfo(_out_ XPROGRAM_ID* rb_progid,
        _out_ XULONG *rb_num_unsaved_items, _out_ XULONG *rb_total_num_items)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR;
        EPGE_EXIT_DBG(("ENGAPIXTVReviewBufferReStartReviewBuffer"));
        return xstatus;
    }

/****************Functions Internal To AppEngine ******************************/
XSTATUS
XTVREVIEWBUFFER_Init(void)
{
    f_review_buffer_data.state      = RB_STATE_NONE;
    f_review_buffer_data.updateMode = FALSE;

    #ifdef FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
        /* register with xdebug */
        XTVREVIEWBUFFER_RegisterForXDebug();
    #endif
    EPGE_DBG(("XTVREVIEWBUFFER_Init: Exit XSTATUS_OK"));
    return XSTATUS_OK;
}

void
    XTVREVIEWBUFFER_RegisterForXDebug()
    {
        EPGE_ENTRY_DBG(("XTVREVIEWBUFFER_RegisterForXDebug"));
        APPDebugRegisterCompXDebug("XTRB:EPGE", &g_xtvrb_comp_id);
        EPGE_EXIT_DBG(("XTVREVIEWBUFFER_RegisterForXDebug"));
    }

XSTATUS
XTVREVIEWBUFFER_HandleTranstion(_in_ TRANSITION_TYPE transtion_type)
{
    XSTATUS xstatus = XSTATUS_OK;

    EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion transtion_type =%d ",transtion_type));

    switch(transtion_type)
    {
        case TRANSITION_TYPE_LIVE_TO_LIVE:
            EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion [TRANSITION_TYPE_LIVE_TO_LIVE] "));
            xstatus = HandleLiveToLiveTransition();
            break;
        case TRANSITION_TYPE_LIVE_TO_PLAYBACK:
            EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion [TRANSITION_TYPE_LIVE_TO_PLAYBACK] "));
            xstatus = HandleLiveToPlaybackTransition();
            break;

        case TRANSITION_TYPE_LIVE_TO_RBPLAYBACK:
            EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion [TRANSITION_TYPE_LIVE_TO_RBPLAYBACK] "));
            xstatus = HandleLiveToRBPlaybackTransition();
            break;

        case TRANSITION_TYPE_PLAYBACK_TO_LIVE:
            EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion [TRANSITION_TYPE_PLAYBACK_TO_LIVE] "));
            xstatus = HandlePlaybackToLiveTransition();
            break;

        case TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE:
            EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion [TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE] "));
            xstatus = HandleRBPlaybackToSameLiveTransition();
            break;

        case TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE:
            EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion [TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE] "));
            xstatus = HandleRBPlaybackToNewLiveTransition();
            break;

        case TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK:
            EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion [TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK] "));
            xstatus = HandleRBPlaybackToPlaybackTransition();
            break;

        case TRANSITION_TYPE_NONE_TO_LIVE:
            EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion [TRANSITION_TYPE_NONE_TO_LIVE] "));
            HandleNoneToLiveTransition();
            break;

        default:
            /*Currently no RB action is required for the playback-playback transition */
            break;
    }
    EPGE_DBG(("XTVREVIEWBUFFER_HandleTranstion[ xstatus=%d ]",xstatus));
    DumpRBState();
    return xstatus;
}

XSTATUS
    XTVREVIEWBUFFER_HandleStreamState(_in_ XNOTIFY_TYPE notifiaction_type)
    {
        XSTATUS xstatus = XSTATUS_OK;

        EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState[notifiaction_type =%d]",notifiaction_type));
        DumpRBState();
        switch(notifiaction_type)
        {
            case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState [ E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD ]"));
                xstatus = HandleStreamStateStopRB();
                break;

            case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState [ E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD ]  "));
                xstatus = HandleStreamStateStartRB();
                break;

            case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState [ E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE ]  "));
                break;

            case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState [ E_XPVR_NOTIFY_END_REVIEW_BUFFER ]  "));
                break;

            case E_XPVR_NOTIFY_START_LIVE:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState [ E_XPVR_NOTIFY_START_LIVE ]  "));
                xstatus = HandleStreamStateStartLive();
                break;

            case E_XPVR_NOTIFY_STOP_PLAY:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState [ E_XPVR_NOTIFY_STOP_PLAY ]  "));
                xstatus = HandleStreamStateStopPlay();
                break;

            /* cq 2381319 - in LIVE suspended cases, to cleanup the RB of previous service,
                            WARN_LIVE is also notified to EPGEngine from XTV.
                            For more details refer to CQ details */
            case E_XPVR_NOTIFY_WARN_LIVE:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState [ E_XPVR_NOTIFY_WARN_LIVE ]  "));
                xstatus = HandleStreamStateWarnLive();
                break;

            default:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState [ DEFAULT CASE ]  "));
                break;
        }

        EPGE_DBG((" XTVREVIEWBUFFER_HandleStreamState[ xstatus =%d ] ",xstatus));
        DumpRBState();
        return xstatus;
    }

XSTATUS XTVREVIEWBUFFER_CardStatusHandler(_in_ PL_CA_CARD_STATUS *pl_card_status)
{
    EPGE_ENTRY_DBG((" XTVREVIEWBUFFER_CardStatusHandler "));
    DumpRBState();

    switch (pl_card_status->card_status)
    {
        case CA_CARD_REMOVED:
            /*TBD*/
            break;

        case CA_CARD_READY:
            /*TBD*/
            break;
    }

    EPGE_EXIT_DBG((" XTVREVIEWBUFFER_CardStatusHandler "));
    DumpRBState();
    return STATUS_CONTINUE;

}

XSTATUS
    XTVREVIEWBUFFER_GetReviewBufferInfo(_out_ XPROGRAM_ID* rb_progid,
        _out_ XULONG *rb_num_unsaved_items, _out_ XULONG *rb_total_num_items)
    {
        XSTATUS         xstatus              = XSTATUS_ERROR;

        EPGE_ENTRY_DBG((" XTVREVIEWBUFFER_GetReviewBufferInfo "));

        EPGE_EXIT_DBG((" XTVREVIEWBUFFER_GetReviewBufferInfo "));
        return xstatus;
    }

XSTATUS
    XTVREVIEWBUFFER_StartReviewBuffer(_in_ BOOLEAN delay)
    {
        XSTATUS         xstatus             = XSTATUS_OK;
        STREAM_TYPE     stream_type         = STREAM_TYPE_NONE;
        STREAM_TYPE     pending_stream_type = STREAM_TYPE_NONE;
        XLONG           depth               =  0;

        EPGE_DBG(("XTVREVIEWBUFFER_StartReviewBuffer"));
        DumpRBState();

        ENGAPIStreamStateGetCurrentDecoderInfo ((XCONNECTION *)NULL,  &stream_type);

        GETRBDEPTH(&depth);

        f_review_buffer_data.start_delay = delay;
        pending_stream_type = STREAMSTATE_GetPendingStreamType();

        /**
            The HDD SPIN notification comes during the
            LIVE->PLAYBACK transition.
            RB STOP->RB CLEANUP -> START PLAYBACK
            When EPGE requests for cleanup then the transition action
            is set to NONE.
            But the HDD spin notification arrives,since the stream type
            is live it changes the transition action to RB START PENDING.

        */

        if((stream_type == STREAM_TYPE_LIVE) &&
           (pending_stream_type != STREAM_TYPE_PLAYBACK) &&
            (depth > 0) )
        {
            switch(f_review_buffer_data.state)
            {

                case RB_STATE_CLEANED:
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                    xstatus = StartRBdelayTimer();
                break;

                case RB_STATE_STOPPED:
                    /****
                        When RB state is stopped the transition action can be RB cleanup/Rb start
                        When the transition action is RB cleanup  Rb cannot be started unless the RB cleanup has happened.
                        When the transition action Rb start then it should be started according to the transition
                    ***/
                    if(f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_NONE)
                    {
                        xstatus = CleanupRB();
                        f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_START_PENDING;
                        if(xstatus == XSTATUS_OK)
                        {
                            StartRBdelayTimer();
                        }
                    }
                    break;

                case RB_STATE_NONE:
                    f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_START_PENDING;
                    xstatus = StartRBdelayTimer();
                    break;

                case RB_STATE_STARTED:
                case RB_STATE_START_REQUESTED:
                     /***
                        This Fix has been added for CQ#ULive00966158 issue,if the RB state is
                        RB_STATE_STARTED or RB_STATE_STOP_REQUESTED f_review_buffer_data.start_delay value
                        should be true
                     ***/
                     f_review_buffer_data.start_delay = TRUE;
                     break;
                case RB_STATE_STOP_REQUESTED:
                    break;

                default:
                    break;
            }
        }
        else
        {
            EPGE_DBG(("XTVREVIEWBUFFER_StartReviewBuffer [NOT STARTING REVIEWBUFFER] "));
            EPGE_DBG(("XTVREVIEWBUFFER_StartReviewBuffer [stream_type = %d pending_stream_type =%d"
                " depth = %d] ",stream_type,pending_stream_type,depth));
        }

        EPGE_DBG(("XTVREVIEWBUFFER_StartReviewBuffer [ xstatus = %d] ",xstatus));
        DumpRBState();

        return xstatus;
    }

XSTATUS
   XTVREVIEWBUFFER_StopReviewBuffer(void)
    {
        XSTATUS         xstatus = XSTATUS_OK;
        EPGE_XNOTIFY_PAYLOAD payload;

        EPGE_DBG((" XTVREVIEWBUFFER_StopReviewBuffer"));
        DumpRBState();

        switch(f_review_buffer_data.state)
        {
            case RB_STATE_STARTED:
            case RB_STATE_START_REQUESTED:
                xstatus = XSTATUS_OK;

                payload.context_id = 0;
                payload.xnotify_payload.identifier = f_review_buffer_data.xconn;
                payload.xnotify_payload.reason = E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD;
                APISendSelfEvent(AP_EV_XPVR_NOTIFY_TUNER_RB, &payload, sizeof(EPGE_XNOTIFY_PAYLOAD));

                f_review_buffer_data.state  =  RB_STATE_STOPPED;

                if(f_review_buffer_data.transition_action  == RB_TRANSITION_ACTION_STOP_PENDING)
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                }
                break;

            case RB_STATE_CLEANED:
            case RB_STATE_STOPPED:
                if(f_review_buffer_data.transition_action  == RB_TRANSITION_ACTION_STOP_PENDING)
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                }
                xstatus = XSTATUS_OK;
                break;

            default:
                break;
        }

        if(f_review_buffer_data.transition_action  == RB_TRANSITION_ACTION_START_PENDING)
        {
            /* Clear the current timer if it is not expired for starting the RB*/
            TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
            EPGE_DBG(("XTVREVIEWBUFFER_StopReviewBuffer[clear RB timer ]"));
        }

        EPGE_DBG((" XTVREVIEWBUFFER_StopReviewBuffer[ status %d ]", xstatus));
        return xstatus;
    }

 void
    XTVREVIEWBUFFER_SetRBXconnection(_in_ XCONNECTION rbXconn)
    {
        f_review_buffer_data.xconn = rbXconn;
        EPGE_DBG(("XTVREVIEWBUFFER_SetRBXconnection[rbXconn =%d]",rbXconn));
    }

 void
    XTVREVIEWBUFFER_GetRBXconnection(_out_ XCONNECTION *rbXconn)
    {
        *rbXconn = f_review_buffer_data.xconn ;
        EPGE_DBG(("XTVREVIEWBUFFER_GetRBXconnection[rbXconn =%d]",*rbXconn));
    }

void
    XTVREVIEWBUFFER_GetRBXLocator(_out_ XLOCATOR  *xlocator)
    {
        memcpy(xlocator, &( f_review_buffer_data.xlocator),sizeof(XLOCATOR));
    }

RB_STATES
    XTVREVIEWBUFFER_GetRBSTATE(void)
    {
        DumpRBState();
        return f_review_buffer_data.state;
    }

void XTVREVIEWBUFFER_SetRBSTATE(_in_ RB_STATES rb_state)
{
    DumpRBState();
    f_review_buffer_data.state = rb_state;
}

void XTVREVIEWBUFFER_SetRBTransitionAction(_in_ RB_TRANSITION_ACTION rb_transition_action)
{
    DumpRBState();
    f_review_buffer_data.transition_action = rb_transition_action;
}

RB_TRANSITION_ACTION
     XTVREVIEWBUFFER_GetRBTransitionAction(void)
    {
        DumpRBState();
        return f_review_buffer_data.transition_action;
    }

void
    XTVREVIEWBUFFER_GetRBHandler(XPVR_RB_HANDLE  *rbHandler)
    {
        *rbHandler = XPVR_RB_HANDLE_ILLEGAL;
        EPGE_DBG(("XTVREVIEWBUFFER_GetRBHandler[ rbHandler =%d ]",*rbHandler));
    }

XSTATUS
    XTVREVIEWBUFFER_HandleStopDecoding(_in_ STREAM_TYPE   stream_type)
    {
        XSTATUS xstatus =XSTATUS_OK;

        EPGE_DBG(("XTVREVIEWBUFFER_HandleStopDecoding [stream_type =%d]",stream_type));
        DumpRBState();
        switch(stream_type)
        {
            case STREAM_TYPE_LIVE:
                xstatus = XTVREVIEWBUFFER_StopReviewBuffer();
                CleanupRB();
                break;

            case STREAM_TYPE_REVIEWBUFFER_PLAYBACK:
                 f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_STOP_PENDING;
                 xstatus =XSTATUS_ASYNCHRONOUS;
                 break;

              default:
                break;
        }

        /* CQ 762335: set start delay to TRUE, for timing issues to ensure that RB starts when
        live tune is called during standby scenarios. */
        f_review_buffer_data.start_delay = TRUE;

        DumpRBState();
        EPGE_DBG((" XTVREVIEWBUFFER_HandleStopDecoding[xstatus =%d ]",xstatus));
        return xstatus;
    }

/******************************************************************************
Function    :   XTVREVIEWBUFFER_HandleRBSTATE

Description :   Triggers Action for the last notified RB state.
                We will always disable PVR before initiating the scan, so this function will
                Handle RB states if streamstate doesn't get the next live notification before disabling the PVR

Parameters  :   void

Returns     :   void
******************************************************************************/
void XTVREVIEWBUFFER_HandleDisablePVR()
{
    switch(f_review_buffer_data.state)
        {
            case RB_STATE_STARTED:
            case RB_STATE_START_REQUESTED:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleRBSTATE:  Current RB State:[RB_STATE_STARTED]"));
                f_review_buffer_data.state = RB_STATE_STOPPED;
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                break;

            case RB_STATE_STOPPED:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleRBSTATE:  Current RB State:[RB_STATE_STOPPED]"));
                CleanupRB();
                break;

            case RB_STATE_STOP_REQUESTED:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleRBSTATE:  Current RB State:[RB_STATE_STOP_REQUESTED]"));
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                break;

            default:
                break;
        }
    DumpRBState();
}


/* Check if RB is requested to start */
BOOLEAN
    XTVREVIEWBUFFER_IsReviewBufferRequested(void)
    {
        BOOLEAN    rb_requested = FALSE ;

        EPGE_DBG(("XTVREVIEWBUFFER_IsReviewBufferRequested"));
        DumpRBState();

        if(f_review_buffer_data.state == RB_STATE_START_REQUESTED)
        {
            rb_requested =TRUE;
        }
        EPGE_DBG(("XTVREVIEWBUFFER_IsReviewBufferRequested[rb requetested =%d]",rb_requested));
        return rb_requested;
    }

BOOLEAN
    XTVREVIEWBUFFER_IsReviewBufferRunning(void)
    {
        BOOLEAN    rb_running ;

        EPGE_ENTRY_DBG(("XTVREVIEWBUFFER_IsReviewBufferRunning"));
        rb_running = (f_review_buffer_data.state == RB_STATE_STARTED)? TRUE : FALSE;
        EPGE_DBG((" XTVREVIEWBUFFER_IsReviewBufferRunning rb_running=%d",rb_running));
        EPGE_EXIT_DBG(("XTVREVIEWBUFFER_IsReviewBufferRunning"));

        return rb_running;
    }

/* Gets the review buffer xconnection information */
XSTATUS
    XTVREVIEWBUFFER_GetReviewBufferXconnInfo(_out_ XPVR_XCON_INFO *rb_xconn_info, _out_ XCONNECTION *rb_xconn)
    {
        XSTATUS         xstatus     = XSTATUS_ERROR;
        EPGE_DBG(("XTVREVIEWBUFFER_GetReviewBufferXconnInfo"));
        DumpRBState();
        /* ULive00615195 - This call should not fail even if the current state is RB_START_REQUESTED. */
        if(((f_review_buffer_data.state == RB_STATE_STARTED) || (f_review_buffer_data.state == RB_STATE_START_REQUESTED))
            && rb_xconn_info != NULL && rb_xconn != NULL)
        {
            *rb_xconn = f_review_buffer_data.xconn;
            xstatus = XPVR_GetXconnInfo(f_review_buffer_data.xconn, rb_xconn_info);
            EPGE_DBG(("XTVREVIEWBUFFER_GetReviewBufferXconnInfo[XPVR_GetXconnInfo xstatus = %d ]",xstatus));
        }

        return xstatus;
    }

XSTATUS
    XTVREVIEWBUFFER_TriggerLastRBStateChangeStatus()
    {
        RB_STATES notified_rb_state = RB_STATE_NONE;

        EPGE_ENTRY_DBG(("XTVREVIEWBUFFER_TriggerLastRBStateChangeStatus"));

        if (RBStateChangeCallback != NULL)
        {
            switch (f_review_buffer_data.state)
            {
                case RB_STATE_STARTED:
                case RB_STATE_STOP_REQUESTED:
                    notified_rb_state = REVIEWBUFFER_STARTED;
                    break;
                case RB_STATE_STOPPED:
                case RB_STATE_START_REQUESTED:
                case RB_STATE_CLEANUP_REQUESTED:
                case RB_STATE_CLEANED:
                case RB_STATE_NONE:
                    notified_rb_state = REVIEWBUFFER_STOPPED;
                    break;
                case RB_STATE_STOPPED_DISK_FULL:
                    notified_rb_state = REVIEWBUFFER_STOPPED_DISK_FULL;
                    break;
                default:
                    break;
            }
            RBStateChangeCallback(notified_rb_state);
        }
        EPGE_EXIT_DBG(("XTVREVIEWBUFFER_TriggerLastRBStateChangeStatus"));
        return XSTATUS_OK;
    }

BOOLEAN IsRBAllowedOnGivenService(_in_ LOCATOR *loc)
{
    ULONG   allowed_service_types = 0;
    ULONG   service_type_mask = SERV_TYPE_MASK_UNKNOWN;
    DVB_SERVICE_INFO    dvb_service_info = {0};
    STATUS  status = ERROR;
    BOOLEAN is_rb_allowed = FALSE;

    allowed_service_types = CLIENT_GetRBAllowedServiceTypes();

    status =  ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator(loc,
                                            &dvb_service_info);

    EPGE_DBG((" status %u serv type 0x%X serv type mask 0x%X allowed mask 0x%X \n"
        , status, dvb_service_info.serv_type, service_type_mask, allowed_service_types));

    if (status == OK)
    {
        service_type_mask = DVBSIM_ServTypeMaskFromServType(dvb_service_info.serv_type);

        if((service_type_mask & allowed_service_types) == service_type_mask)
        {
            is_rb_allowed = TRUE;
        }
    }

    return is_rb_allowed;
}


BOOLEAN XTVREVIEWBUFFER_IsRBStartAllowed(
    _out_ REVIEWBUFFER_START_STATE *rbstart_error, _out_ XLOCATOR *xlocator)
{
    REVIEWBUFFER_START_STATE error_info = REVIEWBUFFER_START_STATE_SUCCESS;
    LOCATOR current_live_locator =  {0};
    BOOLEAN is_rb_allowed = FALSE;

    RB_MODULE_LOCK;

    if (NULL == xlocator)
    {
        EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to check as xlocator is NULL] "));
        return FALSE;
    }

    STREAMSTATE_GetCurrentLiveLocator(&current_live_locator);

    if(OK == APPBASE_GetSourceLocatorFromServiceRef(&(current_live_locator.loc.srv_ref), xlocator, TRUE))
    {
        if (FALSE == STREAMSTATE_IsLiveInFastZapMode())
        {
            if (TRUE == IsRBAllowedOnGivenService(&current_live_locator))
            {
                is_rb_allowed = TRUE;
            }
            else
            {
                error_info = REVIEWBUFFER_START_STATE_NOT_ALLOWED_SERVICE;
                EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to StartRB as the service non-recordable/"
                                              "service type not allowed/RB not allowed on stored services.] "));
            }
        }
        else
        {
            error_info = REVIEWBUFFER_START_STATE_LIVE_IN_FASTZAP;
            EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to StartRB as Live in Fast Zap mode] "));
        }
    }
    else
    {
        error_info = REVIEWBUFFER_START_STATE_EVENT_NOT_FOUND;
        EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to StartRB as not able to get current event ref.] "));
    }

    if(NULL != rbstart_error)
    {
        *rbstart_error = error_info;
    }

    RB_MODULE_UNLOCK;

    EPGE_DBG ((" XTVREVIEWBUFFER_IsRBStartAllowed: PB requst status %d ", error_info));

    return is_rb_allowed;
}


XSTATUS XTVREVIEWBUFFER_ViewingStatusHandler(void)
{
    XSTATUS             xstatus             = XSTATUS_OK;

    if( f_review_buffer_data.state == RB_STATE_STARTED ||
        f_review_buffer_data.state == RB_STATE_START_REQUESTED)
      {
        xstatus = XTVREVIEWBUFFER_StopReviewBuffer();

        if(xstatus == XSTATUS_ASYNCHRONOUS)
          {
            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_PENDING;
          }
        else
          {
            xstatus = HandleCleanRBViewingStatus();
          }
      }
    else if( f_review_buffer_data.state == RB_STATE_STOP_REQUESTED)
      {
        f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_PENDING;
      }
    else if( f_review_buffer_data.state == RB_STATE_STOPPED)
      {
        xstatus = HandleCleanRBViewingStatus();
      }

    EPGE_DBG(("XTVREVIEWBUFFER_ViewingStatusHandler [xstatus] = %d ",xstatus));
    DumpRBState();
    return xstatus;
}

XSTATUS XTVREVIEWBUFFER_HandleContextSwap(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = XTVREVIEWBUFFER_StopReviewBuffer();
    xstatus = CleanupRB();

    return xstatus;
}

XSTATUS XTVREVIEWBUFFER_HandleEITPF(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    XLONG rb_duration = 0;
    RB_TRANSITION_ACTION rb_transition_action = RB_TRANSITION_ACTION_NONE;
    RB_STATES rb_state = RB_STATE_NONE;

    xstatus = GETRBDEPTH(&rb_duration);
    rb_transition_action = XTVREVIEWBUFFER_GetRBTransitionAction();
    rb_state = XTVREVIEWBUFFER_GetRBSTATE();
    EPGE_DBG(("XTVREVIEWBUFFER_HandleEITPF RBState[%d] RBTrState[%d] RBDur[%d] ",rb_state, rb_transition_action, rb_duration));
    if ((xstatus == OK) && (rb_duration > 0) && (rb_transition_action ==  RB_TRANSITION_ACTION_NONE)
          && (rb_state != RB_STATE_STARTED) && (rb_state != RB_STATE_START_REQUESTED)
          /* Below check added for CQ2369894 */
          && (rb_state != RB_STATE_CLEANUP_REQUESTED))
    {
        XTVREVIEWBUFFER_SetRBTransitionAction(RB_TRANSITION_ACTION_START_PENDING);
        XTVREVIEWBUFFER_StartReviewBuffer(FALSE);
    }

    EPGE_DBG(("XTVREVIEWBUFFER_HandleEITPF [xstatus] = %d ",xstatus));
    return xstatus;
}

/********************* Static methods   ***********************/
static
XSTATUS
    HandleCleanRBViewingStatus(void)
    {
     XSTATUS             xstatus             = XSTATUS_OK;
     XLONG               depth               =  0;

     xstatus = CleanupRB();

     GETRBDEPTH(&depth);
     if (depth > 0)
        {
          if(xstatus == XSTATUS_ASYNCHRONOUS)
            {
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_DEFFER;
            }
          else
            {
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
            }
        }
     return xstatus;
    }


static
XSTATUS
    HandleLiveToLiveTransition(void)
    {
        XLONG       depth                   =  0;
        XSTATUS     xstatus                 =  XSTATUS_OK;


        EPGE_DBG(("HandleLiveToLiveTransition "));
        DumpRBState();

        f_review_buffer_data.start_delay = TRUE;
        xstatus = GETRBDEPTH(&depth);

        switch(f_review_buffer_data.state)
        {
            case RB_STATE_NONE:
                TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
                if(0 != depth)
                {
                    f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_START_PENDING;
                }
            break;

            case RB_STATE_STOPPED:
                xstatus = CleanupRB();
                if((xstatus == XSTATUS_OK) && (0 != depth))
                {
                    /***
                        If cleanup xstatus is OK then clean event will not be notified.
                        So on getting the LIVE notification the cleanup should be RB Start pending.
                    ***/
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                }
                break;

            case RB_STATE_CLEANED:
                /***
                    If RB state xstatus is cleaned then clean event will not be notified.
                    So on getting the LIVE notification the cleanup should be RB Start pending.
                    Previous timer also needs to be cleared.
                ***/
                TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
                if((xstatus == XSTATUS_OK) && (0 != depth))
                {
                    f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_START_PENDING;
                }
                break;

            case RB_STATE_STARTED:
            case RB_STATE_START_REQUESTED:
                xstatus = XTVREVIEWBUFFER_StopReviewBuffer();
                xstatus = CleanupRB();
                if(depth > 0)
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                }

                EPGE_CHANNEL_CHANGE_DBG(("CCA: HandleLiveToLiveTransition RB next"
                    " action = %d & RB Unsaved items = %u", f_review_buffer_data.transition_action,rb_num_unsaved_items));

                break;

            default:
                break;
        }

        EPGE_DBG(("HandleLiveToLiveTransition xstatus =%d",xstatus));
        DumpRBState();

        return xstatus;
    }

static
XSTATUS
    HandleLiveToPlaybackTransition(void)
    {
        XSTATUS     xstatus =  XSTATUS_OK;

        EPGE_DBG(("HandleLiveToPlaybackTransition "));
        DumpRBState();

        switch(f_review_buffer_data.state)
        {
            case RB_STATE_STARTED:
            case RB_STATE_START_REQUESTED:
                xstatus = XTVREVIEWBUFFER_StopReviewBuffer();
                xstatus = CleanupRB();
                break;

            case RB_STATE_STOP_REQUESTED:
            case RB_STATE_STOPPED:
                xstatus = CleanupRB();
                break;

            case RB_STATE_NONE:
            case RB_STATE_CLEANED:
                TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
                f_review_buffer_data.transition_action  = RB_TRANSITION_ACTION_NONE;
                break;

            default:
                break;

        }

        EPGE_DBG(("HandleLiveToPlaybackTransition [ xstatus =%d ]",xstatus));
        DumpRBState();

        return xstatus;
    }

static
XSTATUS
    HandleLiveToRBPlaybackTransition()
    {
        XSTATUS xstatus = XSTATUS_OK;
        XLONG   depth   = 0;

        DumpRBState();

        xstatus = GETRBDEPTH(&depth);

        if((f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_CLEANUP_PENDING)
            ||(f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_CLEANUP_DEFER))
        {
            xstatus = CleanupRB();
        }


        if((xstatus == XSTATUS_OK) &&
               (0 == depth))
        {
            if(f_review_buffer_data.state != RB_STATE_STARTED)
            {
                xstatus = StartReviewBuffer();
            }
        }
        else
        {
            xstatus = XTVREVIEWBUFFER_StartReviewBuffer(FALSE);
        }


        EPGE_DBG(("HandleLiveToRBPlaybackTransition[xstatus =%d]",xstatus));
        DumpRBState();
        return xstatus;
    }

static
XSTATUS
    HandlePlaybackToLiveTransition(void)
    {
        XSTATUS     xstatus     =   XSTATUS_OK;
        XLONG       depth       =  0;

        EPGE_DBG(("HandlePlaybackToLiveTransition"));

        DumpRBState();
        if( (XSTATUS_OK == GETRBDEPTH(&depth)) &&
               (0 != depth))
        {
            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
        }
        f_review_buffer_data.start_delay = TRUE;
        EPGE_DBG(("HandlePlaybackToLiveTransition[xstatus =%d]",xstatus));
        DumpRBState();
        return xstatus;
    }

static
XSTATUS
    HandleRBPlaybackToSameLiveTransition(void)
    {
        XLONG       depth       = 0;
        XSTATUS     xstatus     =  XSTATUS_OK;

        EPGE_DBG(("HandleRBPlaybackToSameLiveTransition"));
        DumpRBState();
        xstatus = GETRBDEPTH(&depth);
        if((xstatus == XSTATUS_OK)&&
               (0 == depth))
        {
            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_STOP_PENDING;
            xstatus =XSTATUS_ASYNCHRONOUS;
        }

        EPGE_DBG(("HandleRBPlaybackToSameLiveTransition[ xstatus = %d ]",xstatus));
        DumpRBState();
        return xstatus;
    }

static
XSTATUS
    HandleRBPlaybackToNewLiveTransition(void)
    {
        XSTATUS xstatus =  XSTATUS_OK;

        EPGE_DBG(("HandleRBPlaybackToNewLiveTransition"));
        DumpRBState();
        f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_STOP_PENDING;
        f_review_buffer_data.start_delay = TRUE;
        EPGE_DBG(("HandleRBPlaybackToNewLiveTransition[ xstatus = %d ]",xstatus));
        DumpRBState();
        return  xstatus;
    }

static
XSTATUS
    HandleRBPlaybackToPlaybackTransition(void)
    {
        XSTATUS xstatus =  XSTATUS_ASYNCHRONOUS;

        EPGE_DBG(("HandleRBPlaybackToPlaybackTransition"));
        DumpRBState();
        f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_STOP_PENDING;

        EPGE_DBG(("HandleRBPlaybackToPlaybackTransition[ xstatus = %d ]",xstatus));
        DumpRBState();

        return xstatus;
    }

static
void
    HandleNoneToLiveTransition(void)
    {
        XSTATUS     xstatus =  XSTATUS_ERROR;
        XLONG       depth   = 0;

        EPGE_DBG(("HandleNoneToLiveTransition"));
        DumpRBState();

        xstatus = GETRBDEPTH(&depth);
        if((f_review_buffer_data.transition_action  == RB_TRANSITION_ACTION_NONE) && (depth !=0 && xstatus == XSTATUS_OK ))
        {
            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
            f_review_buffer_data.start_delay = TRUE;
        }
        else
        {
            EPGE_DBG(("HandleNoneToLiveTransition[GETRBDEPTH xstatus =%d]",xstatus));
        }
        DumpRBState();
    }

static
    XSTATUS
    HandleStreamStateStopRB(void)
    {
        XLONG           depth               = 0;
        XSTATUS         xstatus             =  XSTATUS_OK;
        STREAM_TYPE     pending_stream_type = STREAM_TYPE_NONE;
        TRANSITION_STATE      transition_state = TRANSITION_STATE_NONE;
        CONTEXT_ID          context_id              = CONTEXT_ID_INVALID;

        EPGE_DBG(("HandleStreamStateStopRB"));
        DumpRBState();
        xstatus = GETRBDEPTH(&depth);
        EPGE_DBG(("HandleStreamStateStopRB [GETRBDEPTH xstatus =%d ,depth =%d]",xstatus,depth));

        /*
        Inside the RB stop. the XTV is handling the cleanup also. So for the
        sceario like card removal there is no trigger from the stream module to
        change the RB transition state.So the RB transition needs to be updated
        as start pending in case CleanupRB() return XSTATUS_OK
        */

        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            pending_stream_type = STREAMSTATE_GetPendingStreamType();
            EPGE_DBG(("HandleStreamStateStopRB [pending_stream_type = %d ]",pending_stream_type));

            transition_state = STREAMSTATE_GetTransitonState(context_id);
            EPGE_DBG(("HandleStreamStateStopRB [transition_state = %d ]",transition_state));
        }
        if( ( pending_stream_type == STREAM_TYPE_NONE ) && ( transition_state == TRANSITION_STATE_NONE ))
        {
            ENGAPIStreamStateGetCurrentDecoderInfo((XCONNECTION *)NULL,&pending_stream_type);
        }
        EPGE_DBG(("HandleStreamStateStopRB [pending_stream_type = %d]",pending_stream_type));

        f_review_buffer_data.xconn = XCONNECTION_INVALID;

        switch(f_review_buffer_data.state)
        {
            case RB_STATE_STOP_REQUESTED:
                f_review_buffer_data.state = RB_STATE_STOPPED;
                switch(f_review_buffer_data.transition_action)
                {

                    case RB_TRANSITION_ACTION_RESTART:
                        CleanupRB();
                        break;

                    default:
                        /* ULive00864703: Reverting the fix of CQ670670 as XTV is now going to handle cleaning up of RB */
                        if(( pending_stream_type == STREAM_TYPE_LIVE)
                            &&
                            (f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_NONE)
                            &&(depth !=0))
                        {
                            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                        }
                        break;
                }

                NotifyJava_RBStateChange(RB_STATE_STOPPED);
                break;

            case RB_STATE_CLEANED:
                /* This is added to handle the scenario when XTV sends CLEANED UP RB notification
                   before STOP RB notification during a) safe removal of device or, b) Disable PVR */
                if(f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_NONE)
                {
                    f_review_buffer_data.state = RB_STATE_NONE;
                    EPGE_DBG(("STOP RB NOTIFIED after CLEANED UP RB FROM XTV "));
                }
                NotifyJava_RBStateChange(RB_STATE_STOPPED);
            break;

            /*
             * ULive00889272 - Added to notify RB stop to EPG whenever XTV sends
             * without Engine Request. First make the state as stopped and
             * Perform the RB cleanup here itself
             */
            case RB_STATE_STARTED:
                EPGE_DBG(("STOP RB NOTIFIED FROM XTV when RB_STATE_STARTED and with out ENGINE REQUEST"));
                f_review_buffer_data.state = RB_STATE_STOPPED;
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_PENDING;
                xstatus = CleanupRB();
                EPGE_DBG(("HandleStreamStateStopRB [CleanupRB: xstatus %d]", xstatus));
                NotifyJava_RBStateChange(RB_STATE_STOPPED);
                break;

            default:
                xstatus = XSTATUS_OK;
                f_review_buffer_data.state = RB_STATE_STOPPED;
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                EPGE_DBG(("STOP RB NOTIFIED FROM XTV with out ENGINE REQUEST"));
            break;
        }
        EPGE_DBG(("HandleStreamStateStopRB[xstatus =%d]",xstatus));
        DumpRBState();

        return xstatus;
    }

static
XSTATUS
    HandleStreamStateStartRB(void)
    {
        XSTATUS  xstatus  =  XSTATUS_OK;
        RB_STATES temp_state = f_review_buffer_data.state;

        EPGE_DBG(("HandleStreamStateStartRB"));
        DumpRBState();

        f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
        TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);

        /* CQ#2249479 Issue caused due to the RB state being updated after
           notifying to EPG. When Engine notifies EPG about the RB state change,
           EPG queries for the RB event list in the same context.
           In the list retrieval Engine has a check whether the RB state is
           RB_STATE_STARTED. Since the RB state was still not updated the
           list retrieval fails. Hence updating the RB state below before
           notifying to EPG.*/
        f_review_buffer_data.state = RB_STATE_STARTED;

        if (temp_state  == RB_STATE_START_REQUESTED)
        {
            NotifyJava_RBStateChange(RB_STATE_STARTED);
        }

        EPGE_DBG(("HandleStreamStateStartRB[xstatus =%d]",xstatus));
        DumpRBState();
        return xstatus;
    }

static
XSTATUS
    HandleStreamStateStartLive(void)
    {
        XSTATUS  xstatus  =  XSTATUS_ASYNCHRONOUS;

        EPGE_DBG(("HandleStreamStateStartLive"));
        DumpRBState();

        if (f_review_buffer_data.transition_action  ==  RB_TRANSITION_ACTION_RESTART)
        {
            ENGAPIXTVReviewBufferReStartReviewBuffer();
        }
        else
        {
            StartRBdelayTimer();
        }
        EPGE_DBG(("HandleStreamStateStartLive [xstatus =%d]",xstatus));
        DumpRBState();

        return xstatus;
    }

/* cq 2381319 - in LIVE suspended cases, to cleanup the RB of previous service,
                WARN_LIVE is also notified to EPGEngine from XTV.
                For more details refer to CQ details */
static
XSTATUS
    HandleStreamStateWarnLive(void)
    {
        XSTATUS  xstatus  =  XSTATUS_ASYNCHRONOUS;

        EPGE_DBG(("HandleStreamStateWarnLive"));
        DumpRBState();
        switch(f_review_buffer_data.state)
        {
            case RB_STATE_STOPPED:
                if (f_review_buffer_data.transition_action  ==  RB_TRANSITION_ACTION_CLEANUP_PENDING)
                {
                    xstatus = CleanupRB();
                }
                break;

            default:
                break;
        }
        EPGE_DBG(("HandleStreamStateWarnLive [xstatus =%d]",xstatus));
        DumpRBState();

        return xstatus;
}

static
XSTATUS
    HandleStreamStateStopPlay(void)
    {
        XSTATUS                 xstatus                 = XSTATUS_OK;
        TRANSITION_TYPE         transition_type         = TRANSITION_TYPE_NONE;
        XLONG                   depth                   = 0;

        EPGE_DBG(("HandleStreamStateStopPlay"));

        DumpRBState();
        if(f_review_buffer_data.transition_action  ==  RB_TRANSITION_ACTION_STOP_PENDING)
        {
            transition_type  = STREAMSTATE_GetTransitonType();

            xstatus = XTVREVIEWBUFFER_StopReviewBuffer();

            EPGE_DBG(("HandleStreamStateStopPlay [transition_type = %d ]",transition_type));

            switch(transition_type)
            {
                case TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE:
                    {
                        xstatus = CleanupRB();

                        if((xstatus == XSTATUS_OK) ||(f_review_buffer_data.state == RB_STATE_CLEANUP_REQUESTED))
                        {
                            GETRBDEPTH(&depth);
                            if(0 != depth)
                            {
                                f_review_buffer_data.start_delay = TRUE;

                                if(XSTATUS_OK == xstatus)
                                {
                                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                                }
                                else
                                {
                                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_DEFFER;
                                }
                            }
                            else
                            {
                              EPGE_DBG(("HandleStreamStateStopPlay [REVIEW BUFFER will Not start since Depth  zero]"));
                            }
                        }
                    }
                    break;

                case TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE:
                case TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK:
                case TRANSITION_TYPE_NONE: /*Case for Stop decoding*/
                        xstatus = CleanupRB();
                    break;

                default:
                    break;
            }
        }
        else if(f_review_buffer_data.transition_action  ==  RB_TRANSITION_ACTION_CLEANUP_PENDING )
        {
        /***
            live pause and remove the card.The RB is stopped called returns immedaitaly
            and transition action becomes RB cleanup pending.EPG call catch up with live on removal of card.
            The catch up with live is intiated should be intiated after cleanup.
         ***/
            xstatus = CleanupRB();
        }
        else if(f_review_buffer_data.transition_action  ==  RB_TRANSITION_ACTION_RESTART )
        {
            xstatus = XTVREVIEWBUFFER_StopReviewBuffer();
        }
        EPGE_DBG(("HandleStreamStateStopPlay [xstatus = %d]",xstatus));
        DumpRBState();

        return xstatus;
    }


static
XSTATUS
    ReviewBufferTimerHandler(_in_ TIMEUTIL_TIMER *timer)
    {
        XSTATUS             xstatus         = XSTATUS_ERROR;
        TRANSITION_TYPE     transition_type;
        STREAM_TYPE         stream_type = STREAM_TYPE_NONE;
        XLONG               depth           =  0;

        RB_MODULE_LOCK;

        EPGE_DBG(("ReviewBufferTimerHandler [xstatus = %d]",xstatus));
        DumpRBState();

        switch(f_review_buffer_data.transition_action)
        {
            case RB_TRANSITION_ACTION_CLEANUP_PENDING:
                xstatus = CleanupRB();
                transition_type = STREAMSTATE_GetTransitonType();
                if((xstatus == XSTATUS_OK) && (transition_type  == TRANSITION_TYPE_NONE))
                {
                    xstatus = ENGAPIStreamStateGetCurrentDecoderInfo((XCONNECTION *) NULL,  &stream_type);
                    if((xstatus == XSTATUS_OK) && (stream_type == STREAM_TYPE_LIVE))
                    {
                        if((XSTATUS_OK == GETRBDEPTH(&depth)) &&
                                (0 != depth))
                        {
                            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                            StartRBdelayTimer();
                        }
                    }
                }
                else
                {
                    stream_type = STREAMSTATE_GetPendingStreamType();
                    if((XSTATUS_OK == GETRBDEPTH(&depth)) &&
                        (0 != depth) && ( stream_type != STREAM_TYPE_PLAYBACK ))
                    {
                        f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                    }
                }
                break;

            case RB_TRANSITION_ACTION_START_PENDING:
                xstatus = StartReviewBuffer();
                if (xstatus == XSTATUS_TIME_NOT_AVAILABLE)
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                    XTVREVIEWBUFFER_StartReviewBuffer(TRUE);
                }
                break;

            default:
                break;
        }
        EPGE_DBG(("ReviewBufferTimerHandler [ xstatus = %d]",xstatus));
        DumpRBState();

        RB_MODULE_UNLOCK;

        return xstatus;
    }

#ifdef FEATURE_TBR_AND_LIVE_WITH_SAME_TUNER
static void PostRBFailure(XSTATUS xstatus)
{
    RB_PAYLOAD payload = {0};
    payload.reason = xstatus;

    ENGAPIContextGetPrimaryContextID (&payload.context);
    EPGE_DBG (("PostRBFailure: context %d for reason %d ",payload.context,payload.reason));
    if (OK != APISendSelfEvent (AP_EV_MISC_RB_FAILURE_EVENT, &payload, sizeof (payload)))
    {
        EPGE_DBG (("PostRBFailure failed !"));
    }
}
#endif

static XSTATUS
    StartReviewBuffer(void)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        STATUS status = ERROR;

        DumpRBState();
        f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_NONE;

        if (XTVREVIEWBUFFER_IsRBStartAllowed(NULL, &f_review_buffer_data.xlocator))
        {
            status = ENGAPIContextGetPrimaryContextID(&context_id);
            if (OK == status)
            {
                f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_NONE;
                f_review_buffer_data.state  = RB_STATE_START_REQUESTED;
                f_review_buffer_data.xconn = 0/*TO DO*/;
                f_review_buffer_data.start_delay = TRUE;
                STREAMSTATE_StartRB(context_id);

                xstatus   =  XSTATUS_ASYNCHRONOUS;
            }
        }
        DumpRBState();
        return xstatus;
    }

/* Start Timer for processing RB State change delay */
static XSTATUS
    StartRBdelayTimer(void)
    {
        ULONG delay = 0;
        XSTATUS xstatus = XSTATUS_ERROR;

        EPGE_DBG(("StartRBdelayTimer"));
        DumpRBState();

        EPGE_DBG(("StartRBdelayTimer: f_review_buffer_data.start_delay = %u",f_review_buffer_data.start_delay));

        switch(f_review_buffer_data.transition_action)
        {

            case RB_TRANSITION_ACTION_START_PENDING:
                if(f_review_buffer_data.start_delay == TRUE)
                {
                    delay = 10;
                }
                break;

            default:
                break;
        }
        EPGE_DBG(("StartRBdelayTimer[ delay =%d ]",delay));
        if (delay > 0)
        {
            TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
            f_review_buffer_data.timer.delay = delay;
            f_review_buffer_data.timer.timer_proc = ReviewBufferTimerHandler;
            TIMEUTIL_SetTimer(&f_review_buffer_data.timer);
            xstatus =XSTATUS_ASYNCHRONOUS;
        }
        else
        {
            TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
            xstatus = ReviewBufferTimerHandler( & (f_review_buffer_data.timer));
        }
        EPGE_DBG(("StartRBdelayTimer [xstatus =%d]",xstatus));
        DumpRBState();
        return xstatus;
    }

static XSTATUS
    CleanupRB(void)
    {
        XSTATUS xstatus = XSTATUS_OK;

        EPGE_DBG(("CleanupRB"));
        DumpRBState();

        switch(f_review_buffer_data.state)
        {
            case RB_STATE_CLEANED :
                break;

            case RB_STATE_STOP_REQUESTED:
            case RB_STATE_STOPPED :
                TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
                xstatus = XSTATUS_OK;
                f_review_buffer_data.state = RB_STATE_CLEANED;

                if((f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_CLEANUP_PENDING)
                   ||(f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_CLEANUP_DEFER))
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                }
                break;

            default:
                break;
        }

        EPGE_DBG(("CleanupRB [status =%d]",xstatus));
        DumpRBState();

        return xstatus;
    }

static void
    DumpRBState(void)
    {
    }

/* Notifies the application when there is a change in RB State*/
void
    NotifyJava_RBStateChange(_in_ REVIEWBUFFER_STATE newState)
    {
        if(RBStateChangeCallback != NULL)
        {
            RBStateChangeCallback(newState);
        }
    }

void XTVREVIEWBUFFER_HandleRBFailureForFullDisk(void* rb_payload)
{
    /*Do Nothing*/
}

