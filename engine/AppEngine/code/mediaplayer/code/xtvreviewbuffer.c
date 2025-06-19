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
*  Task/Module Name    :  XTV Review Buffer Application engine client module  *
*  File Name           :  XtvReviewbuffer.c                                   *
*  Author              :  Ruchid                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with ReviewBuffer                 *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.0.0.0  $$Author:   ruchid  $$Date:   Jul 17 2009 12:59:14  $ *
*                                                                             *
******************************************************************************/


/* Std includes */
#include <time.h>
#include <string.h>

/* XTV includes */
#include "xtv1_037.h"
#include "xt_t048.h"
#include "deviceman.h"

/* Core includes */
#include "type.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apievent.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_ieng.h"
#include "apimodem.h"
#include "apixdbg.h"
#include "apidld.h"
#include "apicontext.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"

#include "appeng_mutex.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* Engine Related includes */
#include "appevent.h"
#include "appbase.h"
#include "istorage.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "dvbsim.h"
#include "stream.h"
#include "xtvreviewbuffer.h"
#include "parental.h"
#include "videoguard.h"
#include "dvbeim.h"
#include "purchase.h"
#include "states.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "corestubs.h"
#include "blocked.h"
#include "onsim.h"
#include "biss.h"
#include "appmgr.h"
#include "autofav.h"
#include "favourites.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "epgads.h"
#include "dlna.h"
#include "context.h"

#ifdef FEATURE_USB_XTVLITE
#include "apidev.h"
#include "pluggabledevice.h"
#endif
#include "clientdef.h"

/* For Logger */
#include "applog.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_review_buffer_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

UBYTE   g_xtvrb_comp_id = INVALID_COMP_ID;

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_XTVREVIEWBUFFER_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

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
        XPVR_RB_HANDLE          rb_handle;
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
static XSTATUS HandleStreamStateCleanupRB(void);
static XSTATUS HandleStreamStateStartLive(void);
static XSTATUS HandleStreamStateWarnLive(void);
static XSTATUS HandleStreamStateStopPlay(void);
static XSTATUS HandleStreamStateEndOfRB(void);
static void    HandleNoneToLiveTransition(void);
static XSTATUS ReviewBufferTimerHandler(_in_ TIMEUTIL_TIMER *timer);
static XSTATUS StartReviewBuffer(void);
static BOOLEAN IsRBAllowedOnGivenService(_in_ LOCATOR *loc);
static XSTATUS StartRBdelayTimer(void);
static XSTATUS CleanupRB(void);
static void    DumpRBState(void);
static void HandleFixedRB (_in_ BOOLEAN fixed_rb_device, _out_ BOOLEAN* start_review_buffer);
static void PostRBFailureForDiskFull(void);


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

        EPGE_ENTRY_DBG(("ENGAPIXTVReviewBufferIsInReviewBufferDepth"));
        EPGE_DBG(("ENGAPIXTVReviewBufferIsInReviewBufferDepth[ _in_ xconn = %ld "
            "f_review_buffer_data.xconn =%d]",xconnection,f_review_buffer_data.xconn));

        if(result != NULL)
        {
            xstatus = XPVR_IsInReviewBufferDepth (xconnection, result);
            EPGE_DBG(("ENGAPIXTVReviewBufferIsInReviewBufferDepth[XPVR_IsInReviewBufferDepth"
                " xstatus = %d,IsInReviewBufferDepth = %d]",xstatus,*result));
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIXTVReviewBufferIsInReviewBufferDepth [NULL pointer passed]"));
        }

        EPGE_EXIT_DBG(("ENGAPIXTVReviewBufferIsInReviewBufferDepth"));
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
        STREAM_TYPE stream_type = STREAM_TYPE_NONE;

        EPGE_ENTRY_DBG(("ENGAPIXTVReviewBufferReStartReviewBuffer"));
        DumpRBState();

        ENGAPIStreamStateGetCurrentDecoderInfo ((XCONNECTION *)NULL,  &stream_type);

        if(stream_type  == STREAM_TYPE_LIVE )
        {
            if(f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_START_PENDING )
            {
                TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
                f_review_buffer_data.transition_action =RB_TRANSITION_ACTION_NONE;
            }
            switch(f_review_buffer_data.state)
            {
                case RB_STATE_STARTED:
                case RB_STATE_START_REQUESTED:
                    xstatus = XTVREVIEWBUFFER_StopReviewBuffer();
                    xstatus = CleanupRB();
                    break;
                case RB_STATE_STOPPED:
                case RB_STATE_STOP_REQUESTED:
                    xstatus = CleanupRB();
                    break;
                default:
                    break;
            }
            xstatus = XTVREVIEWBUFFER_StartReviewBuffer(FALSE);

            EPGE_DBG((" ENGAPIXTVReviewBufferReStartReviewBuffer[Status = %d ]",xstatus));
        }
        else if ((stream_type == STREAM_TYPE_REVIEWBUFFER_PLAYBACK) &&
            STREAM_TYPE_LIVE == STREAMSTATE_GetPendingStreamType())
        {
            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_RESTART;
        }
        EPGE_EXIT_DBG(("ENGAPIXTVReviewBufferReStartReviewBuffer"));

        return xstatus;
    }
XSTATUS
    ENGAPIXTVReviewBufferGetReviewBufferInfo(_out_ XPROGRAM_ID* rb_progid,
        _out_ XULONG *rb_num_unsaved_items, _out_ XULONG *rb_total_num_items)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR;
        EPGE_ENTRY_DBG(("ENGAPIXTVReviewBufferReStartReviewBuffer"));
        DumpRBState();
        xstatus = XTVREVIEWBUFFER_GetReviewBufferInfo(rb_progid,rb_num_unsaved_items,rb_total_num_items);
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
    DumpRBState();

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

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            if (IsEMSReviewBufferHandlingRequested())
            {
                EMS_SRV_MSG             msg={0};
                EPGE_DBG(("Sending Message to EMS"));
                msg.msg_class =E_EMS_SRV_CLASS_REVIEW_BUFFER_PLAYBACK_STATUS;
                msg.type = E_EMS_SRV_MSG_CLASS_TYPE_RB_PLAY_START_STOP;
                msg.info.ems_rb_playback_info.transtion_type=transtion_type;
                msg.info.ems_rb_playback_info.status=xstatus;
                EMS_SRV_SendMessage(&msg);
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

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
                xstatus = HandleStreamStateCleanupRB();
                break;

            case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleStreamState [ E_XPVR_NOTIFY_END_REVIEW_BUFFER ]  "));
                xstatus = HandleStreamStateEndOfRB();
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
    XULONG              rb_num_unsaved_items    = 0;
    XSTATUS             xstatus                 = XSTATUS_OK;
    XLONG               depth               =  0;
    EPGE_ENTRY_DBG((" XTVREVIEWBUFFER_CardStatusHandler "));
    DumpRBState();

    switch (pl_card_status->card_status)
    {
        case CA_CARD_REMOVED:
            if( f_review_buffer_data.state == RB_STATE_STARTED )
            {
                STREAMSTATE_HandleCardRemoval(f_review_buffer_data.xconn);
                XTVREVIEWBUFFER_GetReviewBufferInfo((XPROGRAM_ID*)NULL,&rb_num_unsaved_items,( ULONG *)NULL);
                xstatus = XTVREVIEWBUFFER_StopReviewBuffer();

                if(xstatus == XSTATUS_ASYNCHRONOUS)
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_PENDING;
                }
                else
                {
                    xstatus = CleanupRB();
                    XTVCONTROL_GetReviewBufferDuration(&depth);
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
                }
            }
            break;

        case CA_CARD_READY:
            XTVREVIEWBUFFER_StartReviewBuffer(TRUE);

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
        XPVR_RB_INFO    rb_info              = {{{{0}}}};

        EPGE_ENTRY_DBG((" XTVREVIEWBUFFER_GetReviewBufferInfo "));

        /* Get the total number of events within a review buffer recording,
           and the number of events that need to be saved  */
        xstatus = XPVR_RB_GetReviewBufferInfo(f_review_buffer_data.rb_handle,&rb_info);

        if(XSTATUS_OK == xstatus)
        {
            if(NULL != rb_num_unsaved_items)
            {
                *rb_num_unsaved_items = (XULONG)rb_info.num_save_items;
                EPGE_DBG(("XTVREVIEWBUFFER_GetReviewBufferInfo: *rb_num_unsaved_items =%u",*rb_num_unsaved_items));
            }

            if(NULL != rb_total_num_items)
            {
                *rb_total_num_items = rb_info.num_items;
                 EPGE_DBG(("XTVREVIEWBUFFER_GetReviewBufferInfo: *rb_total_num_items = %u",*rb_total_num_items));
            }

            if(NULL != rb_progid )
            {
                *rb_progid = rb_info.current_prog_id;
                EPGE_DBG(("XTVREVIEWBUFFER_GetReviewBufferInfo:*rb_progid= %u",*rb_progid));
            }
            xstatus = XSTATUS_OK;
        }
        else
        {
            EPGE_DBG(("XTVREVIEWBUFFER_GetReviewBufferInfo [XPVR_RB_GetReviewBufferInfo xstatus =%d]",xstatus));
        }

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

        XTVCONTROL_GetReviewBufferDuration(&depth);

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
                case RB_STATE_CLEANUP_REQUESTED:
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                break;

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

                case RB_STATE_START_REQUESTED:
                    /* StartReviewBuffer function will return ASYNC when it sets
                     * state to RB_STATE_START_REQUESTED so do the same here */
                    xstatus = XSTATUS_ASYNCHRONOUS;
                    /* deliberate fallthrough */
                case RB_STATE_STARTED:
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

        EPGE_DBG((" XTVREVIEWBUFFER_StopReviewBuffer"));
        DumpRBState();

        switch(f_review_buffer_data.state)
        {
            case RB_STATE_STARTED:
            case RB_STATE_START_REQUESTED:
                xstatus =  XPVR_RB_StopReviewBuffer(f_review_buffer_data.rb_handle);
                EPGE_DBG(("XTVREVIEWBUFFER_StopReviewBuffer [ XPVR_RB_StopReviewBuffer xstatus = %d ]",xstatus));

                EPGE_CHANNEL_CHANGE_DBG((" CCA: XTVREVIEWBUFFER_StopReviewBuffer "
                    "[ XPVR_RB_StopReviewBuffer xstatus = %d ]",xstatus));

                /* Condition check for ULive00651185  has been removed as XTV sends proper status
                    for unauthorised services.XTV has changed its desing and now XTV reports the
                    proper status.*/
                if (xstatus  !=  XSTATUS_OK )
                {
                    EPGE_ERROR_DBG(("XTVREVIEWBUFFER_StopReviewBuffer [ XPVR_RB_StopReviewBuffer"
                        " xstatus = %d EVEN RB STATE is STARTED ]",xstatus));
                    f_review_buffer_data.state  =  RB_STATE_STOPPED;
                    xstatus = XSTATUS_OK;
                }
                else
                {
                    f_review_buffer_data.state  =  RB_STATE_STOP_REQUESTED;
                    xstatus = XSTATUS_ASYNCHRONOUS;
                }
                if(f_review_buffer_data.transition_action  == RB_TRANSITION_ACTION_STOP_PENDING)
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                }
                break;

            case RB_STATE_STOP_REQUESTED:
                xstatus = XSTATUS_ASYNCHRONOUS;
                if(f_review_buffer_data.transition_action  == RB_TRANSITION_ACTION_STOP_PENDING)
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                }
                break;

            case RB_STATE_CLEANED:
            case RB_STATE_STOPPED:
            case RB_STATE_CLEANUP_REQUESTED:
                if(f_review_buffer_data.transition_action  == RB_TRANSITION_ACTION_STOP_PENDING)
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                }
                xstatus = XSTATUS_OK;
                break;

            default:
                break;
        }

        if(f_review_buffer_data.transition_action  == RB_TRANSITION_ACTION_START_PENDING )
        {
            /* Clear the current timer if it is not expired for starting the RB*/
            TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
            EPGE_DBG(("XTVREVIEWBUFFER_StopReviewBuffer[clear RB timer ]"));
        }

        EPGE_DBG((" XTVREVIEWBUFFER_StopReviewBuffer[ status %d ]", xstatus));
        DumpRBState();
        return xstatus;
    }

 void
    XTVREVIEWBUFFER_SetRBXconnection(_in_ XCONNECTION rbXconn)
    {
        f_review_buffer_data.xconn = rbXconn;

        XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_RB_XCONNECTION, &f_review_buffer_data.xconn);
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
        *rbHandler = f_review_buffer_data.rb_handle;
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
                f_review_buffer_data.state = RB_STATE_STOP_REQUESTED;
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_PENDING;
                break;

            case RB_STATE_STOPPED:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleRBSTATE:  Current RB State:[RB_STATE_STOPPED]"));
                CleanupRB();
                break;

            case RB_STATE_STOP_REQUESTED:
                EPGE_DBG(("XTVREVIEWBUFFER_HandleRBSTATE:  Current RB State:[RB_STATE_STOP_REQUESTED]"));
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_PENDING;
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

BOOLEAN XTVREVIEWBUFFER_IsRBStartAllowed(
    _out_ REVIEWBUFFER_START_STATE *rbstart_error, _out_ XLOCATOR *xlocator)
{
    REVIEWBUFFER_START_STATE error_info = REVIEWBUFFER_START_STATE_SUCCESS;
    LOCATOR current_live_locator =  {0};
    XPVR_ENABLED_INFO enabled_info = {0};
    VIDEOGUARD_CARD_ERR_STATE card_err_status = VIDEOGUARD_CARD_ERR_STATE_NONE;
    XBOOL pvr_enabled = XFALSE;
    UBYTE card_status = CA_CARD_REMOVED;
    BOOLEAN is_rb_allowed = FALSE;
    XSTATUS xstatus = XSTATUS_ERROR;
    XCONNECTION xconnection = XCONNECTION_INVALID;
#if defined(FEATURE_USB_XTVLITE)
    STATUS status = ERROR;
    BOOLEAN is_full_pvr = FALSE;
#endif
    ENGINE_DISK_PVRMODE pvr_mode = ENGINE_DISK_PVRMODE_NONE;
    ULONG power_state = E_DEVICEMAN_POWER_STATE_OFF;

    RB_MODULE_LOCK;

    if (NULL == xlocator)
    {
        EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to check as xlocator is NULL] "));
        return FALSE;
    }

    STREAMSTATE_GetCurrentLiveLocator(&current_live_locator);

    if(OK == APPBASE_GetSourceLocatorFromServiceRef(&(current_live_locator.loc.srv_ref ), xlocator, TRUE))
    {
        if (FALSE == STREAMSTATE_IsLiveInFastZapMode())
        {
            xstatus = ENGAPIStreamStateGetCurrentDecoderInfo(&xconnection,NULL);
            if (((xstatus == XSTATUS_OK) && STREAMSTATE_ISTunedToIPService(xconnection)) || (TRUE != IsRBAllowedOnGivenService(&current_live_locator)))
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

    if (REVIEWBUFFER_START_STATE_SUCCESS == error_info)
    {
        xstatus = XTVSIM_GetHDDPowerState(CLIENT_GetHDDSpinDownDeviceID(),  &power_state);

        if ( (xstatus == XSTATUS_OK) && (E_DEVICEMAN_POWER_STATE_ON == power_state) )
        {
            xstatus = XPVR_GetEnabled(&pvr_enabled, &enabled_info);
            pvr_mode = ENGINE_DISK_PVRMODE_PVR;
#if defined(FEATURE_USB_XTVLITE)
            status = PLUGGABLEDEVICE_IsStorageDeviceSupportsFullPVR(ENG_BUS_TYPE_USB,&is_full_pvr);
            if((status == OK) && (is_full_pvr == FALSE))
            {
                pvr_mode=ENGINE_DISK_PVRMODE_PDL;
            }
#endif
            if ( (xstatus == XSTATUS_OK) && (XTRUE == pvr_enabled) && (pvr_mode == ENGINE_DISK_PVRMODE_PVR) )
            {
                if (CLIENT_IsXtvSupportReqInCardlessOp())
                {
                    VIDEOGUARD_GetCardErrorStatus(&card_err_status);
                    if (VIDEOGUARD_CARD_ERR_STATE_NONE == card_err_status)
                    {
                        is_rb_allowed = TRUE;
                    }
                    else
                    {
                        error_info = REVIEWBUFFER_START_STATE_CARD_ERROR;
                        EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to StartRB as CARD error %d] ", card_err_status));
                    }
                }
                else
                {
                    ENGAPIVideoguardGetCardStatus(&card_status);
                    if (CA_CARD_REMOVED != card_status)
                    {
                        if (TRUE == ENGAPIVideoguardIsXtvSupported())
                        {
                            is_rb_allowed = TRUE;
                        }
                        else
                        {
                            error_info = REVIEWBUFFER_START_STATE_XTV_NOT_SUPPORTED;
                            EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to StartRB as XTV not supported] "));
                        }
                    }
                    else
                    {
                            error_info = REVIEWBUFFER_START_STATE_CARD_ERROR;
                            EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to StartRB as CARD error %d] ", card_status));
                    }
                }
            }
            else
            {
                error_info = REVIEWBUFFER_START_STATE_PVR_NOT_ENABLED;
                EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to StartRB as PVR not enabled] "));
            }
        }
        else
        {
            error_info = REVIEWBUFFER_START_STATE_HDD_POWER_OFF;
            EPGE_ERROR_DBG((" XTVREVIEWBUFFER_IsRBStartAllowed: [Failed to StartRB as HDD is not in ON sate] "));
        }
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

	xstatus = XTVCONTROL_GetReviewBufferDuration(&rb_duration);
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

     XTVCONTROL_GetReviewBufferDuration(&depth);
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
        XULONG      rb_num_unsaved_items    = 0;
        XLONG       depth                   =  0;
        XSTATUS     xstatus                 =  XSTATUS_OK;


        EPGE_DBG(("HandleLiveToLiveTransition "));
        DumpRBState();

        f_review_buffer_data.start_delay = TRUE;
        xstatus = XTVCONTROL_GetReviewBufferDuration(&depth);

        switch(f_review_buffer_data.state)
        {
            case RB_STATE_NONE:
                TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
                if((xstatus == XSTATUS_OK) && (0 != depth))
                {
                    f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_START_PENDING;
                }
            break;

            case RB_STATE_STOPPED:
                xstatus = CleanupRB();
                if((xstatus == XSTATUS_ASYNCHRONOUS) && (0 != depth))
                {
                    /***
                        If cleanup xstatus is async then clean event will be notified.
                        Since the cleanup is done before live start the RB start should not
                        be requested on getting the cleanup notification.
                    ***/
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_DEFFER;
                }
                else if((xstatus == XSTATUS_OK) && (0 != depth))
                {
                    /***
                        If cleanup xstatus is OK then clean event will not be notified.
                        So on getting the LIVE notification the cleanup should be RB Start pending.
                    ***/
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                }
                break;

            case RB_STATE_CLEANUP_REQUESTED:
                /***
                    If RB state xstatus is cleanup requested then clean event will be notified.
                    Since the cleanup is done before live start the RB start should not
                    be requested on getting the cleanup notification.
                ***/
                if((xstatus == XSTATUS_OK) && (0 != depth))
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_DEFFER;
                }
                xstatus = XSTATUS_ASYNCHRONOUS;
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
                /***
                    If RB state xstatus is started then RB should be stopped.
                    On RB stop notification only the new live can be created.
                ***/
                xstatus = XTVREVIEWBUFFER_GetReviewBufferInfo((XPROGRAM_ID*)NULL,&rb_num_unsaved_items, (XULONG *)NULL);
                xstatus = XTVREVIEWBUFFER_StopReviewBuffer();

                if(xstatus == XSTATUS_ASYNCHRONOUS)
                {
                     /***
                        If SRB event are there then cleanup should happen before the new live is
                        requested.
                     ***/
                    if(rb_num_unsaved_items > 0)
                    {
                        f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_PENDING;
                    }
                    else
                    {
                        f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_DEFER;
                    }
                }
                else
                {
                    xstatus = CleanupRB();
                    if( depth > 0)
                    {
                        if (xstatus == XSTATUS_ASYNCHRONOUS)
                        {
                            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_DEFFER;
                        }
                        else
                        {
                            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                        }
                    }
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
            case RB_STATE_CLEANUP_REQUESTED:
                xstatus = XSTATUS_ASYNCHRONOUS;
                break;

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

        xstatus = XTVCONTROL_GetReviewBufferDuration(&depth);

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
        if( (XSTATUS_OK == XTVCONTROL_GetReviewBufferDuration(&depth)) &&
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
        xstatus = XTVCONTROL_GetReviewBufferDuration(&depth);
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
        XSTATUS xstatus =  XSTATUS_ASYNCHRONOUS;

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

        xstatus = XTVCONTROL_GetReviewBufferDuration(&depth);
        if((f_review_buffer_data.transition_action  == RB_TRANSITION_ACTION_NONE) && (depth !=0 && xstatus == XSTATUS_OK ))
        {
            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
            f_review_buffer_data.start_delay = TRUE;
        }
        else
        {
            EPGE_DBG(("HandleNoneToLiveTransition[XTVCONTROL_GetReviewBufferDuration xstatus =%d]",xstatus));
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
        xstatus = XTVCONTROL_GetReviewBufferDuration(&depth);
        EPGE_DBG(("HandleStreamStateStopRB [XTVCONTROL_GetReviewBufferDuration xstatus =%d ,depth =%d]",xstatus,depth));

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
        XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_RB_XCONNECTION, &f_review_buffer_data.xconn);

        switch(f_review_buffer_data.state)
        {
            case RB_STATE_STOP_REQUESTED:
                f_review_buffer_data.state = RB_STATE_STOPPED;
                switch(f_review_buffer_data.transition_action)
                {
                    case RB_TRANSITION_ACTION_CLEANUP_DEFER:
                        f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_PENDING;
                        break;

                    case RB_TRANSITION_ACTION_CLEANUP_PENDING:
                        xstatus = CleanupRB();
                        if(( pending_stream_type == STREAM_TYPE_LIVE )
                            && (xstatus == XSTATUS_OK) &&(depth !=0))
                        {
                            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                            /*
                             * For CQ:ULive00798705 - SFRB case Xtv internally cleans the RB and doesnt
                             * notify. So EPGE should start the RB without waiting for cleanedup notification
                             */
                            if(!f_review_buffer_data.start_delay)
                            {
                                xstatus = StartRBdelayTimer();
                            }
                        }
                        else if(( pending_stream_type == STREAM_TYPE_LIVE )
                            && (xstatus == XSTATUS_ASYNCHRONOUS) &&(depth !=0))
                        {
                            if(f_review_buffer_data.start_delay == FALSE)
                            {
                             /**
                                Restart Review buffer immediately after
                                Cleanup.
                             */
                                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                            }
                            else
                            {
                                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_DEFFER;
                            }
                        }
                        break;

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
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_DEFER;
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
    HandleStreamStateCleanupRB(void)
    {
        XSTATUS             xstatus             = XSTATUS_OK;
        STREAM_TYPE         stream_type         = STREAM_TYPE_NONE;
        TRANSITION_STATE      transition_state = TRANSITION_STATE_NONE;
        XLONG               depth               = 0;
        CONTEXT_ID              context_id              = CONTEXT_ID_INVALID;

        EPGE_DBG(("HandleStreamStateCleanupRB"));
        DumpRBState();

        f_review_buffer_data.state = RB_STATE_CLEANED;

        TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);

        stream_type = STREAMSTATE_GetPendingStreamType();
        EPGE_DBG(("HandleStreamStateCleanupRB [pending_stream_type = %d ]",stream_type));

        if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
        {
            transition_state = STREAMSTATE_GetTransitonState(context_id);
            EPGE_DBG(("HandleStreamStateCleanupRB [transition_state = %d ]",transition_state));
        }
        if( ( stream_type == STREAM_TYPE_NONE ) && ( transition_state == TRANSITION_STATE_NONE ))
        {
            ENGAPIStreamStateGetCurrentDecoderInfo((XCONNECTION *)NULL,&stream_type);
        }
        EPGE_DBG(("HandleStreamStateCleanupRB [stream_type = %d]",stream_type));

        xstatus = XTVCONTROL_GetReviewBufferDuration(&depth);
        EPGE_DBG(("HandleStreamStateCleanupRB [RB depth = %ld]",depth));

        switch(f_review_buffer_data.transition_action)
        {
            case RB_TRANSITION_ACTION_START_PENDING:
                StartRBdelayTimer();
                xstatus = XSTATUS_OK;
            break;

            case RB_TRANSITION_ACTION_START_DEFFER:
                if ((xstatus == XSTATUS_OK) && (depth > 0))
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
                }
                else
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                }
            break;

            case RB_TRANSITION_ACTION_NONE:
            if ((stream_type == STREAM_TYPE_LIVE)
                && (f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_NONE)
                                                    && (xstatus == XSTATUS_OK) && (depth > 0))
            {
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_START_PENDING;
            }
            break;

            case RB_TRANSITION_ACTION_CLEANUP_PENDING:
                /* This is added to handle the scenario when XTV sends CLEANED UP RB notification
                   before STOP RB notification during a) safe removal of device or, b) Disable PVR */
                f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
            break;


                default:
                    break;
        }
        EPGE_DBG(("HandleStreamStateCleanupRB [xstatus =%d]",xstatus));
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
            if(f_review_buffer_data.transition_action  ==  RB_TRANSITION_ACTION_CLEANUP_DEFER)
            {
                f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_CLEANUP_PENDING;
            }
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
        XULONG                  rb_num_unsaved_items    = 0;
        XSTATUS                 xstatus                 = XSTATUS_OK;
        TRANSITION_TYPE         transition_type         = TRANSITION_TYPE_NONE;
        XLONG                   depth                   = 0;

        EPGE_DBG(("HandleStreamStateStopPlay"));

        DumpRBState();
        if(f_review_buffer_data.transition_action  ==  RB_TRANSITION_ACTION_STOP_PENDING )
        {
            xstatus =  XTVREVIEWBUFFER_GetReviewBufferInfo((XPROGRAM_ID*)NULL,&rb_num_unsaved_items, (ULONG *)NULL);
            transition_type  = STREAMSTATE_GetTransitonType();

            xstatus = XTVREVIEWBUFFER_StopReviewBuffer();

            EPGE_DBG(("HandleStreamStateStopPlay [transition_type = %d ]",transition_type));

            switch(transition_type)
            {
                case TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE:
                    if( rb_num_unsaved_items != 0)
                    {
                        xstatus = CleanupRB();

                        if((xstatus == XSTATUS_OK) ||(f_review_buffer_data.state == RB_STATE_CLEANUP_REQUESTED))
                        {
                            XTVCONTROL_GetReviewBufferDuration(&depth);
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
                    else
                    {
                        f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_CLEANUP_DEFER;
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
    HandleStreamStateEndOfRB(void)
    {
        XSTATUS xstatus =XSTATUS_ERROR;

        EPGE_DBG(("HandleStreamStateEndOfRB"));
        DumpRBState();

        if(( f_review_buffer_data.state != RB_STATE_STOPPED ) && ( f_review_buffer_data.state != RB_STATE_STOP_REQUESTED ))
        {
            xstatus = XTVREVIEWBUFFER_StopReviewBuffer();
            /* ULive00864703 - Reverting the fix of CQ670670, as XTV is now going to handle cleaning up of RB */
            f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_CLEANUP_PENDING;
        }

         if((xstatus == XSTATUS_OK) || (xstatus == XSTATUS_ASYNCHRONOUS))
        {
                NotifyJava_RBStateChange (RB_STATE_STOPPED_DISK_FULL);
        }

        EPGE_DBG(("HandleStreamStateEndOfRB [xstatus = %d]",xstatus));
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
                        if((XSTATUS_OK == XTVCONTROL_GetReviewBufferDuration(&depth)) &&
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
                    if((XSTATUS_OK == XTVCONTROL_GetReviewBufferDuration(&depth)) &&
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

static void PostRBFailureForDiskFull(void)
{
    RB_DISK_FULL_PAYLOAD payload = {0};
    payload.status = XSTATUS_DISK_FULL;

    EPGE_DBG (("PostRBFailureForDiskFull"));
    if (OK != APISendSelfEvent (AP_EV_MISC_RB_DISK_FULL_EVENT, &payload, sizeof (payload)))
    {
        EPGE_DBG (("PostRBFailureForDiskFull failed !"));
    }
}


static XSTATUS
    StartReviewBuffer(void)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        XPVR_RB_INFO rb_info = {{{{ 0 }}}};
        XPVR_RB_CONFIG rb_config = { 0 };
        XLOCATOR pDestLocator;
        XPVR_RB_HANDLE rb_handle;
        XLOCATOR xlocator;
        BOOLEAN fixed_rb_device_found = FALSE;
        BOOLEAN start_rb = TRUE;
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
        STATUS status = ERROR;

        DumpRBState();
        f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_NONE;

        if (XTVREVIEWBUFFER_IsRBStartAllowed(NULL, &xlocator))
        {
            status = ENGAPIContextGetPrimaryContextID(&context_id);
            if (OK == status)
            {
                rb_config.version  =  E_XPVR_RB_CONFIG_TYPE_VERSION1;
                ENGAPIStreamStateGetSourceLocAndDestLoc( context_id, ( SERVICE_REF* )NULL,&pDestLocator, (XLOCATOR*)NULL );

#ifdef FEATURE_USB_XTVLITE
                /* check if fixed RB device is the one currently PVR enabled */
                fixed_rb_device_found = PLUGGABLEDEVICE_IsCurrentPVRDeviceFixedRB ( );
#endif

                /* check if RB need to be started */
                HandleFixedRB (fixed_rb_device_found, &start_rb);

                if(TRUE == start_rb)
                {
                    /* start the RB */
                    xstatus = XPVR_RB_StartReviewBuffer(&(xlocator),&pDestLocator,
                         &rb_config, &(rb_handle));
#ifdef FEATURE_TBR_AND_LIVE_WITH_SAME_TUNER
                    if ((xstatus == XSTATUS_TUNER_CONFLICT) || (xstatus == XSTATUS_DISK_FULL))
                    {
                        PostRBFailure(xstatus);
                    }
#endif
                    /* If the review buffer fails to start due to disk being full, the same should
                     * be notified to EPG using the RB listener via posting an event
                     */
                    EPGE_DBG(("StartReviewBuffer[ XPVR_RB_StartReviewBuffer xstatus =%d  rb_handle =%d ]",
                            xstatus,rb_handle));
                    if(xstatus == XSTATUS_DISK_FULL)
                    {
                        PostRBFailureForDiskFull();
                    }
                }
            }

            f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_NONE;

            EPGE_DBG(("StartReviewBuffer[ XPVR_RB_StartReviewBuffer xstatus =%d  rb_handle =%d ]",
                            xstatus,rb_handle));
            EPGE_CHANNEL_CHANGE_DBG((" CCA: StartReviewBuffer[XPVR_RB_StartReviewBuffer() xstatus= %d ]",xstatus));
            if(  xstatus ==  XSTATUS_OK )
            {
                EPGE_DBG(("StartReviewBuffer: Review buffer started "));
                f_review_buffer_data.state  = RB_STATE_START_REQUESTED;
                f_review_buffer_data.rb_handle = rb_handle;
                memcpy(&(f_review_buffer_data.xlocator),&xlocator,sizeof(XLOCATOR));
                xstatus = XPVR_RB_GetReviewBufferInfo (f_review_buffer_data.rb_handle ,&rb_info);
                if(xstatus == XSTATUS_OK)
                {
                    f_review_buffer_data.xconn = rb_info.rec_xcon[0];
                    XTVCONTROL_SetLPSConfigParams(LPS_CONFIG_PARAM_RB_XCONNECTION, &f_review_buffer_data.xconn);
                }
                f_review_buffer_data.start_delay = TRUE;
                xstatus   =  XSTATUS_ASYNCHRONOUS;
            }
            else
            {
                EPGE_DBG(("StartReviewBuffer: [XPVR_RB_StartReviewBuffer xstatus =%d  rb_handle =%d ]",xstatus));
            }
        }
        DumpRBState();
        return xstatus;
    }

static BOOLEAN
    IsRBAllowedOnGivenService(_in_ LOCATOR *serv_loc)
    {
        BOOLEAN         is_rb_allowed           = FALSE;
        ULONG           allowed_service_types   = 0;
        ULONG           service_type_mask       = SERV_TYPE_MASK_UNKNOWN;
        UBYTE           epg_info                = 0;
        STATUS          status                  = ERROR;
        USHORT          info_buffer_length      = RECORD_REPLAY_DESC_LEN;
        USHORT          slot                    = INVALID_ONS_SERVICE_INDEX;
        BOOLEAN         is_stored_service       = FALSE;
        DVB_SERVICE_INFO service_info           = {0};

          /*  The API returns OK only if the descriptor is present in the SDT for this descriptor tag.
          If the descriptor is present & XTV record info returns the value as following
          then service is non recordable*/
        status = ENGAPIDvbSimGetPrivateEPGInfoBits(serv_loc,RECORD_REPLAY_DESC, &epg_info,&info_buffer_length);

        /* Engine should not start Review buffer on non recordable services */
        if( (status == OK)
            && ((epg_info & NON_RECORDABLE_MASK) == NON_RECORDABLE_MASK)
            && (CLIENT_IsRBAllowedOnNonRecordableService() == FALSE))
        {
            EPGE_DBG((" IsRBAllowedOnGivenService: RB is not allowed as it is non recordable service"));
            is_rb_allowed = FALSE;
        }
        else
        {
            if(( ENGAPIServiceQueryGetDVBServiceInfoFromServiceLocator(serv_loc,&service_info) == OK) &&
                    (XTVCONTROL_GetRBAllowedServiceTypes(&allowed_service_types)== XSTATUS_OK))
            {
                service_type_mask = DVBSIM_ServTypeMaskFromServType(service_info.serv_type);
                if((service_type_mask & allowed_service_types) == service_type_mask)
                {
                    is_rb_allowed = TRUE;
                }
            }

            if (is_rb_allowed == TRUE)
            {
                /* The function LPS_API_IsHEVCBookingSupported() returns true by default
                 * irrespective of the HEVC decoding capabilities, which is the expected
                 * behavior. Also HEVC capabilities should not override the RB state. Hence
                 * check for HEVC capabilities only if RB is enabled for the current service.
                */
                is_rb_allowed = LPS_API_IsHEVCBookingSupported(serv_loc);
                /* RB on Stored Service is enabled or disabled based on the
                   client configuration as it varies between projects */
                if (CLIENT_IsRBDisabledOnStoredServices() == TRUE)
                {
                    ONSIM_CheckIfServiceLocatorIsInTable(serv_loc, &is_stored_service, &slot);
                    if (is_stored_service == TRUE)
                    {
                        EPGE_DBG(("IsRBAllowedOnGivenService: RB Not allowed as"
                            " current service is stored service"));
                        is_rb_allowed = FALSE;
                    }
                }
            }
        }
        EPGE_DBG((" IsRBAllowedOnGivenService: Is RB Allowed = %ld", is_rb_allowed));
        return is_rb_allowed;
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
            case RB_TRANSITION_ACTION_CLEANUP_PENDING:
                delay = CLIENT_GetRBCleanupStartTime();
                break;

            case RB_TRANSITION_ACTION_START_PENDING:
                if(f_review_buffer_data.start_delay == TRUE)
                {
                    delay = CLIENT_GetRBStartTime();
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

            case RB_STATE_CLEANUP_REQUESTED:
                xstatus = XSTATUS_ASYNCHRONOUS;
                if((f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_CLEANUP_PENDING)
                    || (f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_CLEANUP_DEFER))
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                }
                break;

            case RB_STATE_STOPPED :
                TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
                xstatus = XPVR_RB_CleanupReviewBuffer(f_review_buffer_data.rb_handle);
                EPGE_DBG(("CleanupRB[ XPVR_RB_CleanupReviewBuffer xstatus = %d ]",xstatus));
                EPGE_CHANNEL_CHANGE_DBG(("CCA:CleanupRB[ XPVR_RB_CleanupReviewBuffer xstatus = %d ]",xstatus));
                if(xstatus  == XSTATUS_INVALID_HANDLE)
                {
                    xstatus = XSTATUS_OK;
                    f_review_buffer_data.state = RB_STATE_CLEANED;
                }
                else
                {
                    xstatus = XSTATUS_ASYNCHRONOUS;
                    f_review_buffer_data.state = RB_STATE_CLEANUP_REQUESTED;
                }
                if((f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_CLEANUP_PENDING)
                   ||(f_review_buffer_data.transition_action == RB_TRANSITION_ACTION_CLEANUP_DEFER))
                {
                    f_review_buffer_data.transition_action = RB_TRANSITION_ACTION_NONE;
                }
                break;

            case RB_STATE_STOP_REQUESTED:
                if(f_review_buffer_data.transition_action != RB_TRANSITION_ACTION_CLEANUP_PENDING)
                {
                    TIMEUTIL_ClearTimer(&f_review_buffer_data.timer);
                    f_review_buffer_data.transition_action  =  RB_TRANSITION_ACTION_CLEANUP_PENDING;
                }
                xstatus = XSTATUS_ASYNCHRONOUS;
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
        EPGE_DBG(("DumpRBState: RBState[ %d ] RBTrState[%d ]RBxconn[ %d ]",f_review_buffer_data.state,
            f_review_buffer_data.transition_action,f_review_buffer_data.xconn));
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

static void
    HandleFixedRB (_in_ BOOLEAN fixed_rb_device, _out_ BOOLEAN* start_review_buffer)
    {
        LONG fixed_rb_depth = 0;

        *start_review_buffer = TRUE;
        /* check if fixed RB depth has been defined */
        if (OK == CLIENT_GetFixedRBDepth (&fixed_rb_depth))
        {
            if(TRANSITION_TYPE_LIVE_TO_RBPLAYBACK != STREAMSTATE_GetTransitonType())
            {
                /* dont allow RB to start for PVR box */
            #ifdef FEATURE_USB_XTVLITE
                if(TRUE == fixed_rb_device)
                {
                    *start_review_buffer = FALSE;
                }
            #else
                *start_review_buffer = FALSE;
            #endif
            }
        }
        else
        {
            EPGE_DBG(("HandledFixedRB: Fixed RB depth not defined "));
        }
    }

void XTVREVIEWBUFFER_HandleRBFailureForFullDisk(void* rb_payload)
{
    RB_DISK_FULL_PAYLOAD* payload = (RB_DISK_FULL_PAYLOAD*)rb_payload;

    if(payload->status == XSTATUS_DISK_FULL)
    {
        EPGE_DBG(("XTVREVIEWBUFFER_HandleRBFailureForFullDisk: XSTATUS_DISK_FULL"));
        NotifyJava_RBStateChange(REVIEWBUFFER_STOPPED_DISK_FULL);
    }
    else
    {
        EPGE_DBG(("XTVREVIEWBUFFER_HandleRBFailureForFullDisk: unhadled status %d",payload->status));
    }
}

