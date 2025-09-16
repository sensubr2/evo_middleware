/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

   P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

    The splicer runs solely on the Event Manger thread.

\*****************************************************************************/

/* #undef  XDEBUG_CONFIG_COMPILE_LEVEL */
/* #define XDEBUG_CONFIG_COMPILE_LEVEL 6 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/


/* system include files */
#include <ctype.h>  /* for isspace() */
#include <string.h>
#include <stdlib.h>

#define MS_TIMER_POLLING_MAIN_ASSET_INTERVAL (550)

/* project include files */
extern "C"
{
#include "ms_xdebug.h"
#include "ms_types.h"
}
#include "ms_utils.hpp"
#include "ms_common.hpp" /* for MS_StatusToString and MS_Version */

#include "splicer.hpp"
#include "splicer_mgr.hpp"
#include "item.hpp"
#include "item_mgr.hpp"
#include "memory_mgr.hpp"
#include "display_chunk.hpp"

extern "C"
{
#include "config_mgr.h"
#include "cdi_server.h"
}

using namespace MSCPP;
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define SPLICER_QUEUE_CAPACITY()           (sizeof(m_requests_q)/sizeof(SPLICER_REQUEST))
#define IS_MAIN_ASSET(xcon)      (XBOOLIFY(m_main_asset_xcon == (xcon)))
#define INVALID_ENTRY_ID                 0xFFFFFFFF
#define IS_LIVE_XCON_TYPE(xcon)	 (XBOOLIFY((m_main_asset_xcon == (xcon)) \
					   && (m_main_xcon_type == MS_XCON_TYPE_LOCAL_LIVE)))
#define IS_PLAY_MAIN_ASSET(xcon) (XBOOLIFY((m_main_asset_xcon == (xcon)) \
					   && (m_main_xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)))
/*used in set position on main in point and in report of main pos to MDI, milli*/
#define MAIN_FW_SAFETY_MARGIN (200)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Flag for making sure item is initialized before any call are made */
XBOOL SPLICER::SplicerIsInitialized = XFALSE;

XLONG SPLICER::MaxSubstitutedPlaybacks= -1;
XLONG SPLICER::MaxXconDataArray=-1;
XLONG SPLICER::MaxSwitchDefsArray=-1;
XLONG SPLICER::MaxSplicers=-1;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ITEM_FILE_ID, "SPLICER");

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*********************   API FOR ABOVE   ************************************/
/*===========================================================================*/
MS_STATUS SPLICER::InitMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SPLICER::InitMemory");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_0("IN");

    /* required for calculating the size of memory to declare */
    LoadConfiguration();

    /* declare needed memory for the arrays holding the xcon_data per splicer*/
    ms_status = MEMORY_MGR::DeclareNeededMemory(XconDataBufferSize(), MaxSplicers);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    /* declare needed memory for the arrays holding the Switch points definition per splicer*/
    ms_status = MEMORY_MGR::DeclareNeededMemory(SwitchDefBufferSize(), MaxSplicers);
    MS_ASSERT(ms_status == MS_STATUS_OK);

    return ms_status;
}

/*===========================================================================*/
MS_STATUS SPLICER::Init(void)
{
    MS_STATUS ms_status = MS_STATUS_OK;

    SplicerIsInitialized = XTRUE;

    return ms_status;
}

/*===========================================================================*/
void SPLICER::Term(void)
{

    SplicerIsInitialized = XFALSE;

    return;
}

/*===========================================================================*/
XCONNECTION SPLICER::GetCurrentDisplayedXcon(_in_ XCONNECTION current_injected_xcon)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(current_injected_xcon);
    return p_splicer->GetDisplayedXconData()->xcon;
}

/*===========================================================================*/
void SPLICER::SplicePointIsTooLate(_in_ XCONNECTION main_asset_xcon)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(main_asset_xcon);
    p_splicer->CurrentOutPointIsTooLate();
}

/*===========================================================================*/
void SPLICER::SetLastInjectionData(_in_ XCONNECTION ad_asset_xcon, XI64 last_injection_time)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(ad_asset_xcon);
    p_splicer->SetMainPlaybackTime(ad_asset_xcon, last_injection_time);
}

/*===========================================================================*/
SPLICER::SPLICER(
    _in_ XCONNECTION     main_asset_xcon,
    _in_ MS_XCON_TYPE    xcon_type,
    _in_ ITEM_PARAMS    *p_params,
    _in_ SPLICER_ITEM_EVENT_CB   splicer_item_event_callback,
    _in_ SPLICER_EVENT_NOTIFICATION_CB splice_events_notification_callback)
{
    /* must be done first thing (before calling any XDEBUG trace macro), in order to facilitate XDEBUG */
    snprintf(m_self_association_context, MAX_SPLICER_ASSOCIATION_STRING, "splicer=0x%lx", main_asset_xcon);
    m_self_association_context[MAX_SPLICER_ASSOCIATION_STRING-1]=0;

    XDEBUG_DEFINE_FUNC_INFO("SPLICER::Construct");

    MS_STATUS ms_status = MS_STATUS_OK;

    MS_ASSERT(SplicerIsInitialized == XTRUE);

    /* sanity check */
    XDEBUG_TRACE1_3("-MS_API_SPLICER- xcon=%lu, xcon_type=%d, this=0x%x.",
		    main_asset_xcon,
		    xcon_type,
		    this);

    /* initialize object */
    m_main_asset_xcon = main_asset_xcon;
    m_main_xcon_type = xcon_type;
    m_req_handler_fsm_state = E_SPLICER_REQ_HANDLER_FSM_ST_IDLE;
    m_prev_entry_id = INVALID_ENTRY_ID;
    m_curr_entry_id = INVALID_ENTRY_ID;
    m_next_entry_id = INVALID_ENTRY_ID;
    m_is_splice_registered = XFALSE;
    m_should_ignore_frame_presented_event = XFALSE;
    m_get_position_stored_entry_id = INVALID_ENTRY_ID;
    m_is_in_missed_state = XFALSE ;
    m_in_api_triggered_item_switch = XFALSE;
    m_is_switch_stop = XFALSE;
    m_injection_complete_in_pause_state = XFALSE;
    m_is_in_start_live_in_substitution = XFALSE ;
    m_currnent_delayed_actions_bit_map = E_ITEM_LOCAL_PB_ACT_INVALID;

    memset(&m_item_switch_params, 0, sizeof(m_item_switch_params));

    memset(&m_stop_sub_in_live_params, 0, sizeof(SPLICER_STOP_SUB_IN_LIVE_PARAMS));
    memset(&m_is_switch_too_late_params, 0, sizeof(SPLICER_IS_SWITCH_DEF_TOO_LATE_PARAMS));
    memset(&m_start_live_in_subst_params, 0, sizeof(SPLICER_START_LIVE_IN_SUBST_PARAMS));
    memset(&m_complete_undo_action_list_params, 0, sizeof(SPLICER_UNDO_ACTION_LIST_PARAMS));
    memset(&m_complete_do_action_list_params, 0, sizeof(SPLICER_DO_ACTION_LIST_PARAMS));

    m_p_next_xcon_data = NULL;
    m_p_prev_xcon_data = NULL;
    m_current_req_get_params_cb = NULL;
    m_current_req_action_list_done_cb = NULL;
    m_current_req_action_list_undone_cb = NULL;
    m_is_waiting_for_display_switched_cb = XFALSE;
    m_current_req_action_list_done_xcon = 0;
    m_current_req_action_list_undone_xcon = 0;
    m_first_in_q = 0;
    m_num_in_q = 0;
    m_current_request.type = E_SPLICER_REQ_TYPE_INVALID;

    m_eof_bof_poll_timer_ticked = XFALSE ;
    m_polling_for_main_asset_EOF_state = POLLING_MAIN_ASSET_EOF_STATE_IDLE ;
    m_timer_polling_main_asset_EOF.Construct(HandlePollEOFOnMainAssetEvent,this);

    m_speed = 1000; /*illegal speed to distinct first use*/

    MS_ASSERT(splice_events_notification_callback != XNULL);
    m_splice_events_notification_callback = splice_events_notification_callback;

    XDEBUG_TRACE3_1("allocating xcon data array[%d].", MaxXconDataArray);
    m_xcon_data_array = (SPLICER_XCON_DATA*)MEMORY_MGR::malloc(XconDataBufferSize());
    memset((void*)m_xcon_data_array, 0, XconDataBufferSize());

    XDEBUG_TRACE3_1("allocating Switch def's array[%d].", MaxSwitchDefsArray);
    m_switch_data_array = (SPLICER_SWITCH_DATA*)MEMORY_MGR::malloc(SwitchDefBufferSize());
    memset((void*)m_switch_data_array, 0, SwitchDefBufferSize());

    /* add main asset item */
    ms_status = SplicerAddItem(main_asset_xcon,
			       xcon_type,
			       splicer_item_event_callback,
			       p_params,
			       XFALSE);

    m_p_curr_xcon_data = GetXconDataByXcon(main_asset_xcon);
    m_fsm_call_depth = 0;
}

/*===========================================================================*/
MS_STATUS SPLICER::Destruct(_in_ XCONNECTION  main_asset_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER::Destruct");
    MS_STATUS ms_status = MS_STATUS_OK;

    /* make sure we are not doing anything */
    MS_ASSERT(m_req_handler_fsm_state ==
	      E_SPLICER_REQ_HANDLER_FSM_ST_IDLE);

    HandleSplicerRemoveItem(main_asset_xcon);

    if (m_timer_polling_main_asset_EOF.IsSet())
    {
	m_timer_polling_main_asset_EOF.Cancel();
    }

    m_timer_polling_main_asset_EOF.~TIMER();

    MEMORY_MGR::free((void*)m_xcon_data_array);
    MEMORY_MGR::free((void*)m_switch_data_array);

    return ms_status;
}

/*===========================================================================*/
XBOOL SPLICER::IsXconInSplicer(XCONNECTION	xcon)
{
    SPLICER_XCON_DATA	*p_xcon_data = NULL;

    p_xcon_data = GetXconDataByXcon( xcon);

    return((XNULL == p_xcon_data)?XFALSE:XTRUE);
}


/*===========================================================================*/
void SPLICER::ItemUpdateParams(
    _in_ XCONNECTION			 item_xcon,
    _in_ ITEM_PARAMS             *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER::ItemUpdateParams");

    SPLICER_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE1_0("-MS_API_SPLICER-");

    MS_ASSERT(p_params != NULL);

    /* fire a new update params request */
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SPLICER_REQ_TYPE_UPDATE_PARAMS;
    event.user_request.u.update_params.xcon = item_xcon;
    event.user_request.u.update_params.params = *p_params;


    RequestHandlerFsm( &event);
}

/*===========================================================================*/
void SPLICER::ItemGetParams(
    _in_ XCONNECTION				item_xcon,
    _in_ SPLICER_GET_ITEM_PARAMS_CB splicer_get_item_params_callback)

{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER::ItemGetParams");

    SPLICER_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE1_0("");

    MS_ASSERT(splicer_get_item_params_callback != NULL);

    /* fire a new update params request */
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SPLICER_REQ_TYPE_GET_PARAMS;
    event.user_request.u.get_params.xcon = item_xcon;
    event.user_request.u.get_params.callback = splicer_get_item_params_callback;

    RequestHandlerFsm( &event);
}

/*===========================================================================*/
void SPLICER::ItemDoActionList(
    _in_ XCONNECTION					item_xcon,
    _in_ ITEM_ACTION_LIST				*p_action_list,
    _in_ ITEM_PARAMS					*p_params,
    _in_ SPLICER_ACTION_LIST_DONE_CB	callback)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemDoActionList");
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE2_0("Firing a new do action list request");
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SPLICER_REQ_TYPE_DO_ACTION_LIST;
    event.user_request.u.do_action_list.xcon = item_xcon;
    event.user_request.u.do_action_list.action_list = *p_action_list;
    event.user_request.u.do_action_list.callback = callback;

    if (!p_params)
    {
	memset(&event.user_request.u.do_action_list.params,
	       0,
	       sizeof (ITEM_PARAMS));
    }
    else
    {
	event.user_request.u.do_action_list.params = *p_params;
    }

    RequestHandlerFsm( &event);
}

/*===========================================================================*/
void SPLICER::ItemUndoActionList(
    _in_ XCONNECTION					item_xcon,
    _in_ ITEM_ACTION_LIST	     *p_action_list,
    _in_ SPLICER_ACTION_LIST_UNDONE_CB  callback)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemUndoActionList");
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE2_0("Firing a new undo action list");
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SPLICER_REQ_TYPE_UNDO_ACTION_LIST;
    event.user_request.u.undo_action_list.xcon = item_xcon;
    event.user_request.u.undo_action_list.action_list = *p_action_list;
    event.user_request.u.undo_action_list.callback = callback;

    RequestHandlerFsm( &event);
}

/*===========================================================================*/
MS_STATUS SPLICER::AddItem(
    _in_ XCONNECTION    ad_xcon,
    _in_ ITEM_PARAMS    *p_params,
    _in_ SPLICER_ITEM_EVENT_CB   splicer_item_event_callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER_AddItem");

    MS_STATUS ms_status = MS_STATUS_OK;

    MS_ASSERT(SplicerIsInitialized == XTRUE);

    /* sanity check */
    XDEBUG_TRACE1_1("-MS_API_SPLICER- xcon=%lu",
		    ad_xcon);

    /*add item can be done immediately without request Q*/
    /* initialize object */
    ms_status = SplicerAddItem(
	ad_xcon,
	MS_XCON_TYPE_LOCAL_PLAYBACK,
	splicer_item_event_callback,
	p_params,
	XTRUE);

    return ms_status;
}
/*===========================================================================*/
MS_STATUS SPLICER::RemoveItem(_in_ XCONNECTION    ad_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER::RemoveItem");
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    MS_STATUS ms_status = MS_STATUS_OK;

    MS_ASSERT(SplicerIsInitialized == XTRUE);
    /* sanity check */
    MS_ASSERT(ad_xcon != m_main_asset_xcon);

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SPLICER_REQ_TYPE_REMOVE_ITEM;
    event.user_request.u.remove_item.xconnection= ad_xcon;

    RequestHandlerFsm( &event);


    return ms_status;
}

/*===========================================================================*/
XBOOL SPLICER::IsMainAsset(_in_ XCONNECTION xcon)
{
    return XBOOLIFY(xcon == m_main_asset_xcon);
}

/*===========================================================================*/
MS_STATUS SPLICER::SwitchPointDef(_in_ SPLICER_SWITCH_POINT_DEFINITION		*p_switch_point_def)
{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER::SwitchPointDef");
    MS_STATUS                       ms_status = MS_STATUS_OK;
    SPLICER_REQ_HANDLER_FSM_EVENT   event;

    XDEBUG_TRACE1_4("-MS_API_SPLICER- from_xcon=%lu, to_xcon=%lu "
            "from_playlist_entry_id=%lu, to_playlist_entry_id=%lu.",
            p_switch_point_def->from_xcon,
            p_switch_point_def->to_xcon,
            p_switch_point_def->from_playlist_entry_id,
            p_switch_point_def->to_playlist_entry_id);

    XDEBUG_TRACE1_0("-MS_SPLICE- switch point def : ");
    PrintSwitchPointDefinition(p_switch_point_def);
    PrintTransitionPointDefinition(&p_switch_point_def->to_asset_estimated_end_transition_point,"to_asset_estimated_end_transition_point");
    PrintTransitionPointDefinition(&p_switch_point_def->from_asset_estimated_start_transition_point,"from_asset_estimated_start_transition_point");

    /* if SPLICER is in missed state, it will not address any splice point definition*/
    if ( XTRUE != m_is_in_missed_state )
    {
        event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
        if ((GetSpliceDataByFromEntryId(p_switch_point_def->from_playlist_entry_id) == NULL) &&
            (GetSpliceDataByToEntryId(p_switch_point_def->to_playlist_entry_id) == NULL))
        {
            event.user_request.type = E_SPLICER_REQ_TYPE_ADD_SWITCH_DEF;
        }
        else
        {
            event.user_request.type = E_SPLICER_REQ_TYPE_UPDATE_SWITCH_DEF;
        }
        event.user_request.u.switch_def.switch_point_def = *p_switch_point_def;

        RequestHandlerFsm( &event);
    }
    else
    {
        XDEBUG_WARN1_0("-MS_SPLICE- ignore switch point def as splicer is in missed state ");
    }
    return ms_status;
}

/*===========================================================================*/
MS_STATUS SPLICER::CancelSwitchPointDef(_in_ uint32_t from_playlist_entry_id,
                    _in_ uint32_t to_playlist_entry_id)
{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER::CancelSwitchPointDef");
    MS_STATUS                     ms_status = MS_STATUS_OK;
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE1_2("-MS_API_SPLICER- from_playlist_entry_id=%lu, to_playlist_entry_id=%lu.",
            from_playlist_entry_id,
            to_playlist_entry_id);

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SPLICER_REQ_TYPE_CANCEL_SWITCH_DEF;
    event.user_request.u.cancel_switch_def.from_playlist_entry_id = from_playlist_entry_id;
    event.user_request.u.cancel_switch_def.to_playlist_entry_id = to_playlist_entry_id;

    RequestHandlerFsm( &event);
    return ms_status;
}

/*===========================================================================*/
void SPLICER::SubstitutionReset()
{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER::SubstitutionReset");
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE1_0("-MS_API_SPLICER-");

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SPLICER_REQ_TYPE_RESET;
    RequestHandlerFsm( &event);

    return ;
}

/*===========================================================================*/
void SPLICER::SetStartLiveInSubstParams(uint32_t    starting_subst_entry_id,
                                        XBOOL       is_start_subst_offset_valid,
                                        XI64        shrec_msec_position)
{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER_SetStartLiveInSubstParams");
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    XDEBUG_TRACE1_0("-MS_API_SPLICER-");

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ;
    event.user_request.type = E_SPLICER_REQ_TYPE_SET_START_LIVE_IN_SUBST_PARAMS;
    event.user_request.u.set_start_live_in_subst_params.starting_subst_entry_id = starting_subst_entry_id ;
    event.user_request.u.set_start_live_in_subst_params.is_start_subst_offset_valid = is_start_subst_offset_valid ;
    event.user_request.u.set_start_live_in_subst_params.shrec_msec_position = shrec_msec_position ;

    RequestHandlerFsm( &event);

    return ;
}

/*===========================================================================*/
void SPLICER::IsSwitchPointDefTooLate(uint32_t from_playlist_entry_id,
                      uint32_t to_playlist_entry_id,
                      XI64     msec_position,
                      XI64     packet_number,
                      IS_SWITCH_POINT_DEF_TOO_LATE_CB callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SPLICER::IsSwitchPointDefTooLate");
    XDEBUG_TRACE1_0("-MS_API_SPLICER-");
    ITEM_ACTION_LIST action_list;

    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;

    m_is_switch_too_late_params.from_playlist_entry_id = from_playlist_entry_id;
    m_is_switch_too_late_params.to_playlist_entry_id   = to_playlist_entry_id;
    m_is_switch_too_late_params.msec_position          = msec_position;
    m_is_switch_too_late_params.packet_number          = packet_number;
    m_is_switch_too_late_params.callback               = callback;

    ItemDoActionList(m_main_asset_xcon, &action_list, NULL, SplicerPositionRetrievedForIsTooLateCB);
}

void SPLICER::SplicerPositionRetrievedForIsTooLateCBHandler(
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ ITEM_PARAMS	     *p_out_params,
    _in_ MS_STATUS	     result)
{
    XDEBUG_DEFINE_FUNC_INFO("SplicerPositionRetrievedForIsTooLateCBHandler");
    XBOOL is_too_late = XFALSE ;

    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    XDEBUG_TRACE1_5("m_speed=%d, actual position=(%ld,%lu), switch position=(%ld,%lu)",
		    m_speed,
		    MSUTILS::XI64Hi(&p_out_params->pos.time_pos),
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos),
		    MSUTILS::XI64Hi(&m_is_switch_too_late_params.msec_position),
		    MSUTILS::XI64Low(&m_is_switch_too_late_params.msec_position));

    if (MS_STATUS_OK == result)
    {
	if (m_speed >=0 )
	{
	    if (XI64GE(&p_out_params->pos.time_pos,&m_is_switch_too_late_params.msec_position))
	    {
		is_too_late = XTRUE;
	    }
	}
	else
	{
	    if (XI64GE(&m_is_switch_too_late_params.msec_position,&p_out_params->pos.time_pos))
	    {
		is_too_late = XTRUE;
	    }
	}
    }
    m_is_switch_too_late_params.callback(m_main_asset_xcon, m_is_switch_too_late_params.from_playlist_entry_id,
					 m_is_switch_too_late_params.to_playlist_entry_id, result, m_speed, is_too_late);
}

/*---------------------------------------------------------------------------*/
SPLICER_SWITCH_DATA* SPLICER::GetSpliceDataByFromEntryId(uint32_t from_playlist_entry_id)
/*!<
  \Description: get splice def for a given from play list entry id
  of actions.
  \Parameters:
  \- from_playlist_entry_id : the entry id to find
  \Returns: pointer to the switch data
  \*---------------------------------------------------------------------------*/
{
    int i;
    for (i=0; i<MaxSwitchDefsArray; i++)
    {
	if ((m_switch_data_array[i].in_use == XTRUE) &&
	    (m_switch_data_array[i].switch_point.from_playlist_entry_id == from_playlist_entry_id))
	{
	    return &(m_switch_data_array[i]);
	}
    }
    return NULL;
}
/*---------------------------------------------------------------------------*/
SPLICER_SWITCH_DATA* SPLICER::GetSpliceDataByFromEntryIdAndSpeed(uint32_t from_playlist_entry_id)
/*!<
  \Description: get splice def for a given from play list entry id
  of actions.
  \Parameters:
  \- from_playlist_entry_id : the entry id to find
  \Returns: pointer to the switch data
  \*---------------------------------------------------------------------------*/
{
    return GetSpliceDataByFromEntryIdAndSpeedEx(from_playlist_entry_id,m_speed);
}

/*---------------------------------------------------------------------------*/
SPLICER_SWITCH_DATA* SPLICER::GetSpliceDataByFromEntryIdAndSpeedEx(uint32_t from_playlist_entry_id, int given_speed)
/*!<
  \Description: get splice def for a given from play list entry id
  of actions.
  \Parameters:
  \- from_playlist_entry_id : the entry id to find
  \Returns: pointer to the switch data
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetSpliceDataByFromEntryIdAndSpeed");
    SPLICER_SWITCH_DATA *p_switch_data = NULL;
    if (given_speed < 0)
    {
	p_switch_data = GetSpliceDataByToEntryId(from_playlist_entry_id);
    }
    else
    {
	p_switch_data = GetSpliceDataByFromEntryId(from_playlist_entry_id);
    }
    if (!p_switch_data) {
	XDEBUG_WARN1_2("Splice point not found by from playlist entry %d with concern to current speed %d", from_playlist_entry_id, m_speed);
    }
    return p_switch_data;
}

/*---------------------------------------------------------------------------*/
SPLICER_SWITCH_DATA* SPLICER::GetSpliceDataByToEntryId(uint32_t to_playlist_entry_id)
/*!<
  \Description: get splice def for a given to play list entry id
  \Parameters:
  \- from_playlist_entry_id : the entry id to find
  \Returns: pointer to the switch data
  \*---------------------------------------------------------------------------*/
{
    int i;
    for (i=0; i<MaxSwitchDefsArray; i++)
    {
	if (	(m_switch_data_array[i].in_use == XTRUE) &&
		(m_switch_data_array[i].switch_point.to_playlist_entry_id == to_playlist_entry_id))
	{
	    return &(m_switch_data_array[i]);
	}
    }
    return NULL;
}
/*---------------------------------------------------------------------------*/
SPLICER_SWITCH_DATA* SPLICER::GetSpliceDataByToEntryIdAndSpeed(uint32_t to_playlist_entry_id)
/*!<
  \Description: get splice def for a given to play list entry id
  of actions. If the speed is backwards, actually, the *from* this entry is returned.
  \Parameters:
  \- from_playlist_entry_id : the entry id to find
  \Returns: pointer to the switch data
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetSpliceDataByToEntryIdAndSpeed");
    SPLICER_SWITCH_DATA *p_switch_data = NULL;
    if (m_speed<0)
    {
	p_switch_data = GetSpliceDataByFromEntryId(to_playlist_entry_id);
    }
    else
    {
	p_switch_data = GetSpliceDataByToEntryId(to_playlist_entry_id);
    }
    if (!p_switch_data)
    {
	XDEBUG_WARN1_2("Splice point not found by to playlist entry %d with concern to current speed %d", to_playlist_entry_id, m_speed);
    }
    return p_switch_data;
}

uint32_t SPLICER::GetFromPlaylistIdBySpeed(const SPLICER_SWITCH_DATA *p_switch_data)
{
    if (m_speed<0)
    {
	return p_switch_data->switch_point.to_playlist_entry_id;
    }
    else
    {
	return p_switch_data->switch_point.from_playlist_entry_id;
    }
}

uint32_t SPLICER::GetToPlaylistIdBySpeed(const SPLICER_SWITCH_DATA *p_switch_data)
{
    if (m_speed<0)
    {
	return p_switch_data->switch_point.from_playlist_entry_id;
    }
    else
    {
	return p_switch_data->switch_point.to_playlist_entry_id;
    }
}

XCONNECTION SPLICER::GetFromXconBySpeed(const SPLICER_SWITCH_DATA *p_switch_data)
{
    if (m_speed<0)
    {
	return p_switch_data->switch_point.to_xcon;
    }
    else
    {
	return p_switch_data->switch_point.from_xcon;
    }
}

XCONNECTION SPLICER::GetToXconBySpeed(const SPLICER_SWITCH_DATA *p_switch_data)
{
    if (m_speed<0)
    {
	return p_switch_data->switch_point.from_xcon;
    }
    else
    {
	return p_switch_data->switch_point.to_xcon;
    }
}

SPLICER_TRANSITION_POINT_DEFINITION* SPLICER::GetFromTransDefBySpeed(SPLICER_SWITCH_DATA *p_switch_data)
{
    return GetFromTransDefBySpeedEx(p_switch_data, m_speed);
}

SPLICER_TRANSITION_POINT_DEFINITION* SPLICER::GetFromTransDefBySpeedEx(SPLICER_SWITCH_DATA *p_switch_data, int given_speed)
{
    if (given_speed < 0)
    {
	return &p_switch_data->switch_point.to_transition_point;
    }
    else
    {
	return &p_switch_data->switch_point.from_transition_point;
    }
}


SPLICER_TRANSITION_POINT_DEFINITION* SPLICER::GetToTransDefBySpeed(SPLICER_SWITCH_DATA *p_switch_data)
{
    if (m_speed<0)
    {
	return &p_switch_data->switch_point.from_transition_point;
    }
    else
    {
	return &p_switch_data->switch_point.to_transition_point;
    }
}

XBOOL SPLICER::IsMainAssetPlaybackStarted()
{
    SPLICER_XCON_DATA *p_xcon_data = GetXconDataByXcon(m_main_asset_xcon);

    return XBOOLIFY(((p_xcon_data->done_delayed_actions_bit_map&E_ITEM_LOCAL_PB_ACT_START_PLAY)|
		     (p_xcon_data->delayed_actions_bit_map&E_ITEM_LOCAL_PB_ACT_START_PLAY))!=0);
}


/*---------------------------------------------------------------------------*/
SPLICER_SWITCH_DATA* SPLICER::AllocateSpliceDataEntry()
/*!<
  \Description: Allocate new Splice Data entry in the array
  \Parameters:
  \Returns: pointer to the allocated switch data
  \*---------------------------------------------------------------------------*/
{
    int i;

    for (i=0; i<MaxSwitchDefsArray; i++)
    {
	if (m_switch_data_array[i].in_use == XFALSE)
	{
	    return &(m_switch_data_array[i]);
	}
    }
    return NULL;
}

void SPLICER::CurrentOutPointIsTooLate()
{
    XDEBUG_DEFINE_FUNC_INFO("CurrentOutPointIsTooLate");

    SPLICER_SWITCH_DATA                  *p_switch_data;
    m_is_in_missed_state = XTRUE ;
    p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
    MS_ASSERT(p_switch_data != NULL);

    /* Avoid calling method if p_switch_data is NULL */
    if (p_switch_data)
    {
	NotifyTooLate(p_switch_data);
    }
}

void SPLICER::SetMainPlaybackTime(XCONNECTION ad_asset_xcon, XI64 last_injection_time)
{
    XDEBUG_DEFINE_FUNC_INFO("SetMainPlaybackTime");
    XI64 abs_time;
    bool do_update = XTRUE;
    XDEBUG_ASSERT(ad_asset_xcon!=m_main_asset_xcon);

    if (ad_asset_xcon == m_p_curr_xcon_data-> xcon)
    {
	if (XFALSE==IS_LIVE_XCON_TYPE(m_main_asset_xcon))
	{

	    GetAbsoluteTimeFromRelativeTime(&last_injection_time,
					    m_curr_entry_id,
					    &abs_time);
	    /*avoid notifying if smooth[FW] close to main*/
	    if (m_speed >=0)
	    {
		XI64 margin, diff_in_milli;
		SPLICER_SWITCH_DATA *p_switch_data;
		XI64SetLong(&margin, 0, MAIN_FW_SAFETY_MARGIN);
		p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
		if ( p_switch_data != NULL )
		{
		if (p_switch_data->switch_point.to_xcon==m_main_asset_xcon)
		{
		    XI64Sub(&diff_in_milli,
			    &p_switch_data->switch_point.main_transition_point.pos_time,
			    &abs_time);
		    if (XI64GE(&margin, &diff_in_milli))
		    {
			XDEBUG_TRACE1_2("Not updating main pos: %lu to main, margin %lu",
					MSUTILS::XI64Low(&diff_in_milli),
					MSUTILS::XI64Low(&margin));
			do_update = false;
		    }
		}
	    }
	    }
	    if (do_update)
	    {
		ITEM_ACTION_LIST action_list;
		ITEM_PARAMS item_params;

		action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
		action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_POSITION;
		item_params.params_bit_mask = E_ITEM_PARAM_TYPE_POSITION;
		item_params.pos.from_where = MS_REF_POINT_START;
		item_params.pos.type = MS_POSITION_TYPE_BY_TIME;

		XI64Set(&item_params.pos.time_pos, &abs_time);

                if ( m_req_handler_fsm_state != E_SPLICER_REQ_HANDLER_FSM_ST_IDLE)
                {
                    XDEBUG_ERR1_1("Running action list whilst FSM not IDLE, %s",
                        SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));
                }

		GetXconDataByXcon(m_main_asset_xcon)->p_item->DoActionList(
		    &action_list,
		    &item_params,
		    ItemSetMainPBPosCB);
	    }
	}
	else
	{
	    XDEBUG_TRACE2_0("Not updating main pos in Live");
	}
    }
}


void SPLICER::SetOutPoint()
{
    XDEBUG_DEFINE_FUNC_INFO("SetOutPoint");

    ITEM_PARAMS			item_params;
    ITEM_ACTION_LIST		action_list;
    ITEM                       *p_main_asset_item = NULL;
    SPLICER_XCON_DATA          *p_main_xcon_data  = NULL;
    SPLICER_SWITCH_DATA        *p_switch_data     = NULL;

    item_params.params_bit_mask = 0;

    p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
    MS_ASSERT(p_switch_data);

    CopySwitchOutItemParams(p_switch_data, &item_params);
    if (IS_LIVE_XCON_TYPE(m_p_curr_xcon_data->xcon))
    {
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE;
	action_list.actions_bit_map =
	    E_ITEM_LOCAL_LIVE_ACT_SET_OUT_POINT;

        p_main_asset_item = ITEM_MGR::GetItemByXcon(m_main_asset_xcon);
	p_main_xcon_data = GetXconDataByXcon(m_main_asset_xcon);
	XERR_GO(NULL != p_main_xcon_data);

        if (!(E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE & p_main_xcon_data->done_delayed_actions_bit_map))
        {
            action_list.actions_bit_map |= E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
        }

        /* in live we need to call the graph of run local live as we don't have another place to do this*/
	GetPlaybackPidsAndEncoding(m_p_next_xcon_data->p_item, &item_params);
    }
    else
    {
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT;

    }

    if ((XTRUE == IS_LIVE_XCON_TYPE(m_main_asset_xcon)) &&
	(XFALSE == IS_LIVE_XCON_TYPE(m_p_next_xcon_data->xcon)))
    {
	ITEM_VARIABLE audio_pid_var;
	m_p_next_xcon_data->p_item->GetVariable(E_ITEM_VAR_TYPE_AUDIO_PID,
						&audio_pid_var);

	if (ITEM_INVALID_PID==audio_pid_var.u.audio_pid.pid)
	{
	    ITEM_EVENT item_event;
	    SPLICER_REQ_HANDLER_FSM_EVENT event;
	    item_event.type = E_ITEM_EVENT_TYPE_ERROR;
	    item_event.u.error.status = MS_STATUS_NO_VALID_AUDIO;
	    XDEBUG_ERR1_2("No valid audio in item! Added=%s, PID=%d",
			  XBOOL_TO_STRING(item_params.is_audio_added),
			  audio_pid_var.u.audio_pid.pid);
	    m_p_next_xcon_data->
		splicer_item_event_callback(this,
					    m_p_next_xcon_data->p_item,
					    m_p_next_xcon_data->xcon,
					    &item_event);
	    /*arrange next for consistency, make it main*/
	    m_next_entry_id = INVALID_ENTRY_ID;
	    m_p_next_xcon_data = GetXconDataByXcon(m_main_asset_xcon);

	    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	    RequestHandlerFsm(&event);

	    XDEBUG_WARN1_0("-MS_SPLICE- ad in live has not valid audio pid, reset expected");
	    XERR_GO(ITEM_INVALID_PID != audio_pid_var.u.audio_pid.pid);
	}
    }
    else
    {
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT;
    }

    XDEBUG_TRACE1_0("-MS_SPLICE- setting out point");

    m_p_curr_xcon_data->p_item->DoActionList(
	&action_list,
	&item_params,
	ItemSetOutPointDone);
XDEBUG_EXIT_POINT:
    return;
}

void SPLICER::SetOutPointOnCurrentAd()
{
    XDEBUG_DEFINE_FUNC_INFO("SetOutPointOnCurrentAd");
    SPLICER_SWITCH_DATA		*p_switch_data;
    ITEM_PARAMS			item_params;
    ITEM_ACTION_LIST		action_list;
    item_params.params_bit_mask = 0;

    p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
    MS_ASSERT(p_switch_data);

    CopySwitchOutItemParams(p_switch_data, &item_params);
    action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT;

    XDEBUG_TRACE1_0("-MS_SPLICE- setting out point on current ad");

    m_p_curr_xcon_data->p_item->DoActionList(
	&action_list,
	&item_params,
	ItemSetOutPointOnCurrentAdDone);
}

void SPLICER::CopySwitchOutItemParams(
    SPLICER_SWITCH_DATA  *p_switch_data,
    ITEM_PARAMS		  *p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO("CopySwitchOutItemParams");
    XDEBUG_TRACE1_0("Copying OUT point");
    MS_SPLICE_DATA *p_params_splice_point = &p_item_params->out_point;
    memset(p_params_splice_point, 0, sizeof(*p_params_splice_point));
    p_item_params->params_bit_mask |= E_ITEM_PARAM_TYPE_OUT_POINT;
    p_params_splice_point->splice_point_type = E_MS_SPLICE_POINT_TYPE_OUT;
    p_params_splice_point->data_type_bitmask = E_MS_SPLICE_STREAM_DATA_TYPE_NEXT; /*might be non-existing in IN point so is defended in generic Copy*/
    CopySwitchItemParams(p_switch_data, p_params_splice_point);
    /* this is a fix introduced in 2546, where we add an estimation to the splice point
       if the above componenets add an estimation for the time and packet for an out point in a live connection,
       we treat it as if we only got a PTS.
    */
    if ( MS_XCON_TYPE_LOCAL_LIVE == p_params_splice_point->current_stream_data.xcon_type )
    {
        p_params_splice_point->current_stream_data.point_type_bitmask = E_MS_SPLICE_POINT_DATA_TYPE_PTS;
    }

}

void SPLICER::CopySwitchInItemParams(
    SPLICER_SWITCH_DATA  *p_switch_data,
    ITEM_PARAMS		  *p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO("CopySwitchInItemParams");
    XDEBUG_TRACE1_0("Copying IN point");
    MS_SPLICE_DATA *p_params_splice_point = &p_item_params->in_point;
    memset(p_params_splice_point, 0, sizeof(*p_params_splice_point));
    p_item_params->is_in_point_for_start_live_in_subst = XFALSE ;
    p_item_params->params_bit_mask |= E_ITEM_PARAM_TYPE_IN_POINT;
    p_params_splice_point->splice_point_type = E_MS_SPLICE_POINT_TYPE_IN;
    CopySwitchItemParams(p_switch_data, p_params_splice_point);
}


void SPLICER::CopySwitchItemParams(
    SPLICER_SWITCH_DATA  *p_switch_data,
    MS_SPLICE_DATA *p_params_splice_point)
{
    XDEBUG_DEFINE_FUNC_INFO("CopySwitchItemParams");
    SPLICER_TRANSITION_POINT_DEFINITION *p_from_tp, *p_to_tp;

    /*current data*/
    p_from_tp = GetFromTransDefBySpeed(p_switch_data);
    p_params_splice_point->data_type_bitmask = (MS_SPLICE_STREAM_DATA_TYPE)((int)p_params_splice_point->data_type_bitmask|(int)E_MS_SPLICE_STREAM_DATA_TYPE_CURRENT);
    p_params_splice_point->current_stream_data.xcon = GetFromXconBySpeed(p_switch_data);
    p_params_splice_point->current_stream_data.is_main_asset = IS_MAIN_ASSET(GetFromXconBySpeed(p_switch_data));
    if(IS_LIVE_XCON_TYPE(GetFromXconBySpeed(p_switch_data)))
    {
	p_params_splice_point->current_stream_data.xcon_type = MS_XCON_TYPE_LOCAL_LIVE;
    }
    else
    {
	p_params_splice_point->current_stream_data.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    }

    XDEBUG_TRACE1_3("-MS_SPLICE- from xcon=%d, type=%d (entry_id=%d)",
		    p_params_splice_point->current_stream_data.xcon,
		    p_params_splice_point->current_stream_data.xcon_type,
		    p_switch_data->switch_point.from_playlist_entry_id);

    if (p_from_tp->data_type_bitmask &
	SPLICER_TRANSITION_POINT_DATA_TYPE_PTS)
    {
	p_params_splice_point->current_stream_data.point_type_bitmask =
	    (MS_SPLICE_POINT_DATA_TYPE)((int)p_params_splice_point->current_stream_data.point_type_bitmask | E_MS_SPLICE_POINT_DATA_TYPE_PTS);
	p_params_splice_point->current_stream_data.pts =
	    p_from_tp->pts;
	XDEBUG_TRACE1_2("-MS_SPLICE- out pts=(%ld,%lu)",
			MSUTILS::XI64Hi(&p_params_splice_point->current_stream_data.pts),
			MSUTILS::XI64Low(&p_params_splice_point->current_stream_data.pts));
    }
    if (p_from_tp->data_type_bitmask &
	SPLICER_TRANSITION_POINT_DATA_TYPE_TIME)
    {
	p_params_splice_point->current_stream_data.point_type_bitmask =
	    (MS_SPLICE_POINT_DATA_TYPE) (p_params_splice_point->current_stream_data.point_type_bitmask |E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET);
	p_params_splice_point->current_stream_data.time =
	    p_from_tp->pos_time;
	p_params_splice_point->current_stream_data.packet =
	    p_from_tp->packet_number;

	XDEBUG_TRACE1_2("-MS_SPLICE- out time=(%ld,%lu)",
			MSUTILS::XI64Hi(&p_params_splice_point->current_stream_data.time),
			MSUTILS::XI64Low(&p_params_splice_point->current_stream_data.time));
	XDEBUG_TRACE1_2("-MS_SPLICE- out packet=(%ld,%lu)",
			MSUTILS::XI64Hi(&p_params_splice_point->current_stream_data.packet),
			MSUTILS::XI64Low(&p_params_splice_point->current_stream_data.packet));
    }
    p_params_splice_point->current_stream_data.is_estimated_time_packet = p_from_tp->is_estimated_packet_time ;
    XDEBUG_TRACE1_1("-MS_SPLICE- out is estimated packet_time=%d",p_params_splice_point->current_stream_data.is_estimated_time_packet );
    /*next data*/
    p_to_tp = GetToTransDefBySpeed(p_switch_data);

    p_params_splice_point->data_type_bitmask =
	(MS_SPLICE_STREAM_DATA_TYPE)(p_params_splice_point->data_type_bitmask | E_MS_SPLICE_STREAM_DATA_TYPE_NEXT);

    p_params_splice_point->next_stream_data.xcon = GetToXconBySpeed(p_switch_data);
    p_params_splice_point->next_stream_data.is_main_asset = IS_MAIN_ASSET(GetToXconBySpeed(p_switch_data));

    if (IS_LIVE_XCON_TYPE(GetToXconBySpeed(p_switch_data)))
    {
	p_params_splice_point->next_stream_data.xcon_type = MS_XCON_TYPE_LOCAL_LIVE;
    }
    else
    {
	p_params_splice_point->next_stream_data.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    }

    XDEBUG_TRACE1_3("-MS_SPLICE- to xcon=%d, type=%d (entry id=%d)",
		    p_params_splice_point->next_stream_data.xcon,
		    p_params_splice_point->next_stream_data.xcon_type,
		    p_switch_data->switch_point.to_playlist_entry_id);

    if (p_to_tp->data_type_bitmask &
	SPLICER_TRANSITION_POINT_DATA_TYPE_PTS)
    {
	p_params_splice_point->next_stream_data.point_type_bitmask =
	    (MS_SPLICE_POINT_DATA_TYPE)(p_params_splice_point->next_stream_data.point_type_bitmask | E_MS_SPLICE_POINT_DATA_TYPE_PTS);
	p_params_splice_point->next_stream_data.pts =
	    p_to_tp->pts;

	XDEBUG_TRACE1_2("-MS_SPLICE- in pts=(%ld,%lu)",
			MSUTILS::XI64Hi(&p_params_splice_point->next_stream_data.pts),
			MSUTILS::XI64Low(&p_params_splice_point->next_stream_data.pts));
    }
    if (p_to_tp->data_type_bitmask &
	SPLICER_TRANSITION_POINT_DATA_TYPE_TIME)
    {
	/*if time is set packet should be set also*/
	p_params_splice_point->next_stream_data.point_type_bitmask =
	    (MS_SPLICE_POINT_DATA_TYPE)(p_params_splice_point->next_stream_data.point_type_bitmask | E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET);
	p_params_splice_point->next_stream_data.time =
	    p_to_tp->pos_time;
	p_params_splice_point->next_stream_data.packet =
	    p_to_tp->packet_number;

	XDEBUG_TRACE1_2("-MS_SPLICE- in time=(%ld,%lu)",
			MSUTILS::XI64Hi(&p_params_splice_point->next_stream_data.time),
			MSUTILS::XI64Low(&p_params_splice_point->next_stream_data.time));
	XDEBUG_TRACE1_2("-MS_SPLICE- in packet=(%ld,%lu)",
			MSUTILS::XI64Hi(&p_params_splice_point->next_stream_data.packet),
			MSUTILS::XI64Low(&p_params_splice_point->next_stream_data.packet));
    }
    p_params_splice_point->next_stream_data.is_estimated_time_packet = p_to_tp->is_estimated_packet_time ;
    XDEBUG_TRACE1_1("-MS_SPLICE- in is estimated packet_time=%d",p_params_splice_point->next_stream_data.is_estimated_time_packet);

    /* main stream data */
    p_params_splice_point->data_type_bitmask =
        (MS_SPLICE_STREAM_DATA_TYPE)(p_params_splice_point->data_type_bitmask | E_MS_SPLICE_STREAM_DATA_TYPE_MAIN);

    p_params_splice_point->main_stream_data.xcon          = m_main_asset_xcon;
    p_params_splice_point->main_stream_data.is_main_asset = XTRUE;
    p_params_splice_point->main_stream_data.xcon_type     = m_main_xcon_type;

    if (p_switch_data->switch_point.main_transition_point.data_type_bitmask &
        SPLICER_TRANSITION_POINT_DATA_TYPE_PTS)
    {
        p_params_splice_point->main_stream_data.point_type_bitmask =
            (MS_SPLICE_POINT_DATA_TYPE)(p_params_splice_point->main_stream_data.point_type_bitmask | E_MS_SPLICE_POINT_DATA_TYPE_PTS);
        p_params_splice_point->main_stream_data.pts = p_switch_data->switch_point.main_transition_point.pts;

        XDEBUG_TRACE1_2("-MS_SPLICE- Main stream pts=(%ld,%lu)",
                         MSUTILS::XI64Hi(&p_params_splice_point->main_stream_data.pts),
                         MSUTILS::XI64Low(&p_params_splice_point->main_stream_data.pts));
    }

    if (p_switch_data->switch_point.main_transition_point.data_type_bitmask &
        SPLICER_TRANSITION_POINT_DATA_TYPE_TIME)
    {
        /*if time is set packet should be set also*/
        p_params_splice_point->main_stream_data.point_type_bitmask =
            (MS_SPLICE_POINT_DATA_TYPE)(p_params_splice_point->main_stream_data.point_type_bitmask | E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET);
        p_params_splice_point->main_stream_data.time = p_switch_data->switch_point.main_transition_point.pos_time;
        p_params_splice_point->main_stream_data.packet = p_switch_data->switch_point.main_transition_point.packet_number;

        XDEBUG_TRACE1_2("-MS_SPLICE- Main stream time=(%ld,%lu)",
                         MSUTILS::XI64Hi(&p_params_splice_point->main_stream_data.time),
                         MSUTILS::XI64Low(&p_params_splice_point->main_stream_data.time));
        XDEBUG_TRACE1_2("-MS_SPLICE- Main stream packet=(%ld,%lu)",
                         MSUTILS::XI64Hi(&p_params_splice_point->main_stream_data.packet),
                         MSUTILS::XI64Low(&p_params_splice_point->main_stream_data.packet));
    }

    p_params_splice_point->main_stream_data.is_estimated_time_packet = p_switch_data->switch_point.main_transition_point.is_estimated_packet_time ;
    XDEBUG_TRACE1_1("-MS_SPLICE- Main stream estimated packet_time=%d", p_params_splice_point->main_stream_data.is_estimated_time_packet);

}

/*
  before calling this function, we need to set the current and next item.
  In addition, we need to set the parameters in m_item_switch_params
*/
void SPLICER::PerformItemSwitch()
{
    XDEBUG_DEFINE_FUNC_INFO("PerformItemSwitch");
    ITEM_ACTION_LIST		action_list;
    ITEM_PARAMS             params;

    XDEBUG_TRACE1_4("-MS_SPLICE- curr_xcon=%d, curr_entry_id=%d "
		    "next_xcon=%d, next_entry_id=%d, stop current item",
		    m_p_curr_xcon_data->xcon,
		    m_curr_entry_id,
		    m_p_next_xcon_data->xcon,
		    m_next_entry_id);
    m_is_switch_stop = XTRUE;

    if (IS_LIVE_XCON_TYPE(m_p_curr_xcon_data->xcon))
    {
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE;
    }
    else
    {
	action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
    }

    action_list.actions_bit_map = m_p_curr_xcon_data->done_delayed_actions_bit_map | m_item_switch_params.undo_action_list.actions_bit_map;

    MS_ASSERT(action_list.actions_bit_map != 0);

    /*
      remove the out/in point params of the current item as in main asset we need to set the new
      parameters according to the entry id
    */
    params.params_bit_mask = (uint32_t)E_ITEM_PARAM_TYPE_OUT_POINT |
	(uint32_t)E_ITEM_PARAM_TYPE_IN_POINT;

    m_p_curr_xcon_data->p_item->RemoveParams(&params);

    /* stop polling if set*/
    m_polling_for_main_asset_EOF_state = POLLING_MAIN_ASSET_EOF_STATE_IDLE ;
    if (m_timer_polling_main_asset_EOF.IsSet())
    {
	m_timer_polling_main_asset_EOF.Cancel();
    }

    /* Always unset boundaries on the stopped item */
    if (MS_XCON_TYPE_LOCAL_LIVE != m_main_xcon_type)
    {
	m_p_curr_xcon_data->p_item->UnsetBoundaries();
    }
    /*
      stop pumping and buffering of current Item and on the CB run the next item
      for live just unregister ESP events.
    */
    m_p_curr_xcon_data->p_item->UndoActionList(&action_list,
					       SwitchStopDoneCB);
}

void SPLICER::HandleInjectionComplete(_in_ XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleInjectionComplete");
    SPLICER_SWITCH_DATA         *p_switch_data_out_of_destination_playlist_entry;
    SPLICER_SWITCH_DATA         *p_switch_data_out_of_current_playlist_entry;
    SPLICER_XCON_DATA           *p_main_xcon_data ;

    XDEBUG_TRACE1_4("-MS_SPLICE- curr_xcon=%d, curr_entry_id=%d "
		    "next_xcon=%d, next_entry_id=%d",
		    m_p_curr_xcon_data->xcon,
		    m_curr_entry_id,
		    (m_p_next_xcon_data == NULL) ? 0: m_p_next_xcon_data->xcon,
		    m_next_entry_id);

    p_main_xcon_data = GetXconDataByXcon(m_main_asset_xcon) ;
    XERR_GO(NULL != p_main_xcon_data);

    if ( (XFALSE == m_in_api_triggered_item_switch) && ( NULL != m_p_next_xcon_data))
    {
        /* prepare variables for running the next item  */
        m_item_switch_params.item_params.params_bit_mask = 0;
        p_switch_data_out_of_current_playlist_entry = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
        if (NULL != p_switch_data_out_of_current_playlist_entry)
        {
            CopySwitchInItemParams(p_switch_data_out_of_current_playlist_entry,
                                   &m_item_switch_params.item_params);
        }

        if (IS_LIVE_XCON_TYPE(m_p_next_xcon_data->xcon))
        {
            m_item_switch_params.action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE;
            m_item_switch_params.action_list.actions_bit_map = (E_ITEM_LOCAL_LIVE_ACT_SET_IN_POINT | E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE);
            GetPlaybackPidsAndEncoding(m_p_curr_xcon_data->p_item, &m_item_switch_params.item_params);
        }
        else
        {
            m_item_switch_params.action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
            m_item_switch_params.action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_IN_POINT;
            if  (MS_XCON_TYPE_LOCAL_LIVE != m_main_xcon_type)
            {
                m_item_switch_params.action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_SET_POSITION;
                m_item_switch_params.item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
                m_item_switch_params.item_params.pos.from_where = MS_REF_POINT_START;
                m_item_switch_params.item_params.pos.type = MS_POSITION_TYPE_BY_TIME;
                if (NULL != p_switch_data_out_of_current_playlist_entry)
                {
                    /* If we are going into the main asset, in forward playback, take a safety margin in order not to miss the injection point */
                    if ((m_speed >=0) &&
                        (m_p_curr_xcon_data->p_item->IsTrickplay(m_speed) == XFALSE) &&
                        (m_p_next_xcon_data->xcon == m_main_asset_xcon))
                    {
                        XI64 diff_in_milli;
                        XI64SetLong(&diff_in_milli, 0, MAIN_FW_SAFETY_MARGIN);
                        if ( XI64GE(&p_switch_data_out_of_current_playlist_entry->switch_point.to_transition_point.pos_time, &diff_in_milli) )
                        {
                            XI64Sub(&m_item_switch_params.item_params.pos.time_pos, &p_switch_data_out_of_current_playlist_entry->switch_point.to_transition_point.pos_time, &diff_in_milli );
                        }
                    }
                    else
                    {
                        XI64Set(&m_item_switch_params.item_params.pos.time_pos, &GetToTransDefBySpeed(p_switch_data_out_of_current_playlist_entry)->pos_time);
                    }
                }

                m_item_switch_params.action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_SET_SPEED;
                m_item_switch_params.item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
                m_item_switch_params.item_params.speed = m_speed;

                /* if in I-TM, have to flush ALL the undone item buffers */
                if (m_p_curr_xcon_data->p_item->IsTrickplay(m_speed))
                {
                    m_item_switch_params.undo_action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_FLUSH_ALL_BUFFERS;
                }
            }
        }

        XDEBUG_WARN1_1("before checking if we set an out point inside injection=%d", m_next_entry_id);
        if (m_next_entry_id != INVALID_ENTRY_ID)
        {
            p_switch_data_out_of_destination_playlist_entry = GetSpliceDataByFromEntryIdAndSpeed(m_next_entry_id);
            if (NULL != p_switch_data_out_of_destination_playlist_entry)
            {
                m_item_switch_params.action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT;
                CopySwitchOutItemParams(p_switch_data_out_of_destination_playlist_entry, &m_item_switch_params.item_params);
            }
        }
        /*
         * Set state of the request FSM to handle splicing too the Q will be released only after
         * both splicing and current action(if any) are done
         */
        RequestHandlerFsm_HandleStartSplicingEvent();
        m_item_switch_params.run_target_item_callback = SwitchRunDoneCB ;
        PerformItemSwitch();
    }
    else if (m_p_next_xcon_data == NULL)
    {
        if (m_req_handler_fsm_state == E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE)
        {
            SPLICER_REQ_HANDLER_FSM_EVENT event;
            event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
            XDEBUG_WARN1_1("The splice item was removed [%#x] and in PENDED_SPLICE state - sending REQ_COMPLETE event",
                           m_next_entry_id);
            RequestHandlerFsm(&event);
        } else {
            /* Ignoring if not in state PENDED_SPLICE */
            XDEBUG_WARN1_2("The splice item was removed [%#x] and state is %s - ignoring",
                           m_next_entry_id,
                           SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));
        }
    }
    else
    {
        /* a comment to avoid MISRA warning*/
        XDEBUG_WARN1_2("Injection Completed event should be ignored as item switch was already triggered by an API call[%u] or the splice item was removed[%#x]",
                       m_in_api_triggered_item_switch,
                       m_next_entry_id);
    }

XDEBUG_EXIT_POINT:
    return;
}

void SPLICER::HandleInjectionCompleteEvent(_in_ XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleInjectionCompleteEvent");

    MS_ASSERT(xcon == m_p_curr_xcon_data->xcon);

    if (m_speed ==0)
    {
        XDEBUG_WARN1_1("-MS_SPLICE- We need to postpone switch as we are PAUSED - m_req_handler_fsm_state %s",
        SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));
        m_injection_complete_in_pause_state = XTRUE;
    }
    else
    {
        XDEBUG_TRACE1_0("Injection Completed event was postponed after switch (start part) is done");
        RequestHandlerFsm_HandlePendSplicingEvent();
    }
}

void SPLICER::HandleFramePresentedEvent(_in_ XCONNECTION xcon, MS_STATUS ms_fp_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleFramePresentedEvent");

    SPLICER_SWITCH_DATA                  *p_switch_data;

    MS_ASSERT(xcon == m_p_curr_xcon_data->xcon);
    MS_ASSERT(m_is_waiting_for_display_switched_cb == XTRUE);

    XDEBUG_TRACE1_2("-MS_SPLICE- curr_xcon=%d, curr_entry_id=%d raise splice notification",
		    m_p_curr_xcon_data->xcon,
		    m_curr_entry_id);
    if (XFALSE == m_should_ignore_frame_presented_event)
    {
	p_switch_data = GetSpliceDataByToEntryIdAndSpeed(m_curr_entry_id);
	if (p_switch_data!=NULL)
	{
            if (ms_fp_status != MS_STATUS_OK)
            {
                XDEBUG_ERR2_0("Error seen in transition FRAME_PRESENTED detection !!!");
                NotifySplice(p_switch_data, ms_fp_status);
            }
            else
            {
                if (INVALID_ENTRY_ID == m_curr_entry_id)
                {
                    m_is_in_missed_state = XTRUE ;
                    NotifyMissed(p_switch_data);
                }
                else
                {
                    NotifySplice(p_switch_data, MS_STATUS_OK);
                }

                if (m_p_curr_xcon_data->xcon==m_main_asset_xcon &&
                    IS_LIVE_XCON_TYPE(m_main_asset_xcon))
                {
                    CDISERVER_NotifyMPMSubstitutionComplete(xcon, NULL, NULL);
                }

                CalculateAndNotifyOffsetFromMainAsset(NULL, p_switch_data->switch_point.from_xcon);
                CalculateAndNotifyOffsetFromMainAsset(p_switch_data, p_switch_data->switch_point.from_xcon);

                m_p_curr_xcon_data->p_item->SetDisplayedXcon(m_p_curr_xcon_data->xcon);
            }
	}
	else
	{
            XDEBUG_ERR1_0("Switch data is NULL, Frame presented event shouldn't be processed");
	}
    }
    else
    {
        XDEBUG_WARN1_0("m_should_ignore_frame_presented_event set so ignoring FramePresentedEvent !!!");
    }

    /* Only if display successfully switched, we reset this flag otherwise next GetPosition
     * will incorrectly think that currently injected ITEM is also displayed when it is not */
    if (ms_fp_status == MS_STATUS_OK)
    {
        m_is_waiting_for_display_switched_cb = XFALSE;
    }
}

void SPLICER::FillNotificationParamsBySwitchPoint(SPLICER_SWITCH_DATA *p_switch_data ,
						  SPLICER_EVENT_NOTIFICATION_PARAMETERS *p_notification_params)
{
    p_notification_params->previous_displayed_play_list_entry_id = GetFromPlaylistIdBySpeed(p_switch_data);
    p_notification_params->previous_media_connection = GetFromXconBySpeed(p_switch_data);
    if (GetFromTransDefBySpeed(p_switch_data)->data_type_bitmask & SPLICER_TRANSITION_POINT_DATA_TYPE_TIME )
    {
	XI64Set(&p_notification_params->position_in_prev_entry, &(GetFromTransDefBySpeed(p_switch_data)->pos_time));
    }
    else
    {
	XI64SetLong(&p_notification_params->position_in_prev_entry,0,0);
    }
    p_notification_params->cur_displayed_playlist_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
    p_notification_params->cur_media_connection = GetToXconBySpeed(p_switch_data);
    if (GetToTransDefBySpeed(p_switch_data)->data_type_bitmask & SPLICER_TRANSITION_POINT_DATA_TYPE_TIME)
    {
	XI64Set(&p_notification_params->position_in_cur_entry,&(GetToTransDefBySpeed(p_switch_data)->pos_time));
    }
    else
    {
	XI64SetLong(&p_notification_params->position_in_cur_entry,0,0);
	XI64SetLong(&p_notification_params->abs_main_position_in_entry ,0,0);
    }
}


void SPLICER::FillGeneralNotificationParams(SPLICER_EVENT_NOTIFICATION_PARAMETERS *p_notification_params)
{
    p_notification_params->speed = m_speed;
    p_notification_params->main_asset_media_connection = m_main_asset_xcon;
}

void SPLICER::NotifyTooLate(const SPLICER_SWITCH_DATA *p_switch_data)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyTooLate");
    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;
    FillGeneralNotificationParams(&notification_params);

    notification_params.event_status = MS_STATUS_OK;
    notification_params.event_type = MS_SPLICER_EVENT_TOO_LATE ;

    notification_params.from_playlist_entry_id_too_late = p_switch_data->switch_point.from_playlist_entry_id;
    notification_params.to_playlist_entry_id_too_late   = p_switch_data->switch_point.to_playlist_entry_id;

    if (NULL != m_splice_events_notification_callback)
    {
	m_splice_events_notification_callback(&notification_params);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("No notification callback registered ");
    }
}

void SPLICER::NotifyMissed(SPLICER_SWITCH_DATA *p_switch_data)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyMissed");
    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;

    FillNotificationParamsBySwitchPoint(p_switch_data ,&notification_params);
    FillGeneralNotificationParams(&notification_params);

    notification_params.event_status = MS_STATUS_OK;
    notification_params.event_type = MS_SPLICER_EVENT_MISSED ;

    if (NULL != m_splice_events_notification_callback)
    {
	m_splice_events_notification_callback(&notification_params);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("No notification callback registered ");
    }
}

void SPLICER::NotifySplice(SPLICER_SWITCH_DATA *p_switch_data, MS_STATUS splice_status)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifySplice");

    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;

    FillNotificationParamsBySwitchPoint(p_switch_data ,&notification_params);
    FillGeneralNotificationParams(&notification_params);

    notification_params.event_status = splice_status;
    notification_params.event_type = MS_SPLICER_EVENT_SPLICE;

    if (NULL != m_splice_events_notification_callback)
    {
	m_splice_events_notification_callback(&notification_params);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("No notification callback registered ");
    }
}

void SPLICER::NotifySetPosition(MS_STATUS    result,
				const XI64         *p_position_in_prev_entry,
				const XI64         *p_position_in_cur_entry,
				uint32_t     from_playlist_entry_id,
				uint32_t     to_playlist_entry_id,
				XCONNECTION  from_xcon,
				XCONNECTION  to_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifySetPosition");

    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;
    FillGeneralNotificationParams(&notification_params);

    notification_params.event_status = result ;
    notification_params.event_type = MS_SPLICER_EVENT_SET_POSITION ;

    notification_params.cur_displayed_playlist_entry_id = to_playlist_entry_id ;
    notification_params.cur_media_connection = to_xcon;
    XI64Set(&notification_params.position_in_cur_entry, p_position_in_cur_entry);
    GetAbsoluteTimeFromRelativeTime(&notification_params.position_in_cur_entry,
				    notification_params.cur_displayed_playlist_entry_id,
				    &notification_params.abs_main_position_in_entry );

    notification_params.previous_displayed_play_list_entry_id = from_playlist_entry_id ;
    notification_params.previous_media_connection = from_xcon;
    XI64Set(&notification_params.position_in_prev_entry, p_position_in_prev_entry);

    if (NULL != m_splice_events_notification_callback)
    {
	m_splice_events_notification_callback(&notification_params);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("No notification callback registered ");
    }
}

void SPLICER::NotifySetSpeed(void)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifySetSpeed");
    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;

    /* this part of code is to notify VRM that speed had changed */
    /* make sure we got the position by time */

    notification_params.event_status = MS_STATUS_OK;
    notification_params.event_type = MS_SPLICER_EVENT_SPEED_CHANGE;
    notification_params.main_asset_media_connection = m_main_asset_xcon;
    notification_params.speed = m_speed;

    notification_params.cur_displayed_playlist_entry_id = m_curr_entry_id ;

    notification_params.cur_media_connection = m_p_curr_xcon_data->xcon;
    XI64Set(&notification_params.position_in_cur_entry, &m_position_for_notification);
    GetAbsoluteTimeFromRelativeTime(&notification_params.position_in_cur_entry,
				    notification_params.cur_displayed_playlist_entry_id,
				    &notification_params.abs_main_position_in_entry );

    notification_params.previous_displayed_play_list_entry_id = m_prev_entry_id ;
    if (INVALID_ENTRY_ID != m_prev_entry_id)
    {
	notification_params.cur_media_connection = m_p_prev_xcon_data->xcon;
    }

    if (NULL != m_splice_events_notification_callback)
    {
	m_splice_events_notification_callback(&notification_params);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("No notification callback registered ");
    }
}

void SPLICER::NotifyTooCloseToLive(uint32_t    cur_displayed_id,
				   XCONNECTION cur_displayed_xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyTooCloseToLive");

    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;
    FillGeneralNotificationParams(&notification_params);

    notification_params.event_status = MS_STATUS_OK ;
    notification_params.event_type = MS_SPLICER_EVENT_TOO_CLOSE_TO_LIVE ;

    notification_params.cur_displayed_playlist_entry_id = cur_displayed_id ;
    notification_params.cur_media_connection = cur_displayed_xcon;

    if (NULL != m_splice_events_notification_callback)
    {
	m_splice_events_notification_callback(&notification_params);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("No notification callback registered ");
    }
}

void SPLICER::NotifyStartDisplayingAsset(MS_STATUS result,
					 uint32_t cur_displayed_id,
					 XCONNECTION cur_displayed_xcon,
					 const XI64* p_cur_position)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyStartDisplayingAsset");

    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;
    FillGeneralNotificationParams(&notification_params);

    notification_params.event_status = result ;
    notification_params.event_type = MS_SPLICER_EVENT_START_DISPLAYING_ASSET ;

    notification_params.cur_displayed_playlist_entry_id = cur_displayed_id ;
    notification_params.cur_media_connection = cur_displayed_xcon;
    XI64Set(&notification_params.position_in_cur_entry,p_cur_position);
    GetAbsoluteTimeFromRelativeTime(&notification_params.position_in_cur_entry,
				    notification_params.cur_displayed_playlist_entry_id,
				    &notification_params.abs_main_position_in_entry );

    if (NULL != m_splice_events_notification_callback)
    {
	m_splice_events_notification_callback(&notification_params);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("No notification callback registered ");
    }
}

void SPLICER::NotifyStopDisplayingAsset(MS_STATUS    result,
					uint32_t     stopped_playlist_entry_id,
					XCONNECTION  xcon_of_get_position_item,
					const XI64*        p_time_pos)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyStopDisplayingAsset");

    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;
    FillGeneralNotificationParams(&notification_params);

    notification_params.event_status = result ;
    notification_params.event_type   = MS_SPLICER_EVENT_STOP_DISPLAYING_ASSET ;

    notification_params.cur_displayed_playlist_entry_id = stopped_playlist_entry_id ;
    notification_params.cur_media_connection            = xcon_of_get_position_item;
    XI64Set(&notification_params.position_in_cur_entry, p_time_pos);

    /* For MAIN item, the position we received should already be absolute time */
    /* So convert the position_in_cur_entry from relative to absolute time only for non-main items */
    /* May need to move this to GetAbsoluteTimeFromRelativeTime if it can be applied to all uses */
    /* of GetAbsoluteTimeFromRelativeTime */
    if(XFALSE == IS_MAIN_ASSET(xcon_of_get_position_item))
    {
        GetAbsoluteTimeFromRelativeTime(&notification_params.position_in_cur_entry,
				    notification_params.cur_displayed_playlist_entry_id,
				    &notification_params.abs_main_position_in_entry );
    }
    else
    {
        XI64Set(&notification_params.abs_main_position_in_entry, &notification_params.position_in_cur_entry);
    }

    if (NULL != m_splice_events_notification_callback)
    {
	m_splice_events_notification_callback(&notification_params);
    }
    else
    {
	XDEBUG_ASSERT_ZERO("No notification callback registered ");
    }
}


void SPLICER::HandleOutInPtsTimeoutEvent(
    _in_ XCONNECTION xcon,
    _in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleOutInPtsTimeoutEvent");
    SPLICER_SWITCH_DATA*p_switch_data;
    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;

    XDEBUG_TRACE1_2("-MS_SPLICE- curr_xcon=%d, curr_entry_id=%d raise pts timeout notification",
		    m_p_curr_xcon_data->xcon,
		    m_curr_entry_id);

    MS_ASSERT(xcon == m_p_curr_xcon_data->xcon);

    MS_ASSERT(m_speed>=0); /*out PTS should only be registered in smooth FW*/

    if (MS_STATUS_OUT_PTS_TIMEOUT == ms_status)
    {
	p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
    }
    else
    {
	p_switch_data = GetSpliceDataByToEntryIdAndSpeed(m_curr_entry_id);
    }

    if ( NULL != p_switch_data )
    {
	notification_params.previous_displayed_play_list_entry_id = GetFromPlaylistIdBySpeed(p_switch_data);
	notification_params.previous_media_connection = GetFromXconBySpeed(p_switch_data);
	XI64SetLong(&notification_params.position_in_prev_entry,0,0);

	notification_params.cur_displayed_playlist_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
	notification_params.cur_media_connection = GetToXconBySpeed(p_switch_data);
	XI64SetLong(&notification_params.position_in_cur_entry,0,0);
	XI64SetLong(&notification_params.abs_main_position_in_entry ,0,0);

	notification_params.speed = m_speed;
	notification_params.main_asset_media_connection = m_main_asset_xcon;
	notification_params.event_status = ms_status;
	notification_params.event_type = MS_SPLICER_EVENT_SPLICE ;

	if (NULL != m_splice_events_notification_callback)
	{
	    m_splice_events_notification_callback(&notification_params);
	}
	else
	{
	    XDEBUG_ASSERT_ZERO("No notification callback registered ");
	}

        /* Note: We deliberately do not reset m_is_waiting_for_display_switched_cb here. If we reset
         * that flag in the case of IN_PTS_TIMEOUT, then that would make SPLICER think display has
         * switched from prev_entry to curr_entry. Then the STOP request from PLE would not send
         * the expected STOP_DISPLAYING_ASSET on prev_entry so we should not reset that flag */
    }
    else
    {
        XDEBUG_ERR2_2("Received %s, but there is no switch data with current_entry_id %u !!",
                      MS_COMMON::StatusToString(ms_status), m_curr_entry_id);
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRequestAddSwitchDef(_in_ const SPLICER_REQUEST *p_user_request)
/*!<
  \Description: handles user request to add switch def
  of actions.
  \Parameters:
  \- p_user_request : Pointer to the request data
  \Returns: void
  \*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC_INFO("HandleSplicerRequestAddSwitchDef");
    SPLICER_REQ_HANDLER_FSM_EVENT         event;
    SPLICER_SWITCH_DATA			  *p_switch_data;
    XBOOL				  is_req_complete = XTRUE;

    XDEBUG_TRACE1_4("From_entry id=%d, from_xcon=%d, to_entry_id=%d, to_xcon=%d",
		    p_user_request->u.switch_def.switch_point_def.from_playlist_entry_id,
		    p_user_request->u.switch_def.switch_point_def.from_xcon,
		    p_user_request->u.switch_def.switch_point_def.to_playlist_entry_id,
		    p_user_request->u.switch_def.switch_point_def.to_xcon);

    p_switch_data = AllocateSpliceDataEntry();
    MS_ASSERT(p_switch_data != XNULL);
    XERR_GO(p_switch_data != XNULL);

    p_switch_data->in_use = XTRUE;
    p_switch_data->switch_point = p_user_request->u.switch_def.switch_point_def;

    AddFakePointsIfNeeded(&p_switch_data->switch_point);

    /*
       if this is the first definition so set current entry id
       TBD - in start live with ad it should be updated
    */
    if ((m_curr_entry_id == INVALID_ENTRY_ID) && (XFALSE == m_is_waiting_for_display_switched_cb))
    {
	if ( m_main_asset_xcon == GetFromXconBySpeed(p_switch_data) )
	{
	    m_curr_entry_id = GetFromPlaylistIdBySpeed(p_switch_data);
	    m_p_curr_xcon_data = GetXconDataByXcon(GetFromXconBySpeed(p_switch_data));

	    if (XFALSE == m_is_in_start_live_in_substitution)
	    {
		m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
		m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));
	    }
	}
	else if ( m_main_asset_xcon == GetToXconBySpeed(p_switch_data) )
	{
	    m_curr_entry_id = GetToPlaylistIdBySpeed(p_switch_data);

	    m_p_curr_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));
	}
	else
	{
	    /* this case is never expected. this comment is to avoid MISRA warning */
	}
    }

    /*
       check if we need to register for next splicing
       in case we are going from main to ad we will register at run of the substitution
       if we are going from ad to main asset there will be no run so register now!!
    */
    if (	(m_is_splice_registered == XFALSE)
		&&	(m_next_entry_id == INVALID_ENTRY_ID)
		&&  (m_curr_entry_id != INVALID_ENTRY_ID)
		&&	(m_curr_entry_id == GetFromPlaylistIdBySpeed(p_switch_data))
		&&	(m_main_asset_xcon == GetToXconBySpeed(p_switch_data))
	)
    {
	m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
	m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));

	SetOutPoint();
	is_req_complete = XFALSE;
    }
    else
    {
	/*check if need to set the next entry id*/
	if((m_next_entry_id == INVALID_ENTRY_ID) &&
	   (GetFromPlaylistIdBySpeed(p_switch_data) == m_curr_entry_id) &&
	   (XFALSE == m_is_in_start_live_in_substitution))
	{
	    m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
            m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));
	    XDEBUG_TRACE1_1("set next entry ID=%u", m_next_entry_id);
	}
	if ((m_next_entry_id != INVALID_ENTRY_ID) &&
	    (m_p_next_xcon_data->delayed_actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY) &&
	    (XFALSE == m_is_splice_registered ))
	{
	    XDEBUG_TRACE1_1("setting out point as next item is running %u", m_next_entry_id);
	    SetOutPoint();
	    is_req_complete = XFALSE;
	}
    }


XDEBUG_EXIT_POINT:
    /* if set out point called request will complete on its CB*/
    if (is_req_complete == XTRUE)
    {
	event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm( &event);
    }

}

/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRequestCancelSwitchDef(_in_ const SPLICER_REQUEST *p_user_request)
/*!<
  \Description: handles user request to cancel switch def
  \Parameters:
  \- p_user_request : Pointer to the request data
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSplicerRequestCancelSwitchDef");

    SPLICER_REQ_HANDLER_FSM_EVENT  event;
    int                            i;
    SPLICER_SWITCH_DATA           *p_switch_data = NULL;

    XDEBUG_ASSERT(p_user_request->u.cancel_switch_def.from_playlist_entry_id != m_curr_entry_id);

    for (i=0; i < MaxSwitchDefsArray; i++)
    {
	if ((m_switch_data_array[i].in_use == XTRUE) &&
	    ((m_switch_data_array[i].switch_point.from_playlist_entry_id == p_user_request->u.cancel_switch_def.from_playlist_entry_id) &&
	     (m_switch_data_array[i].switch_point.to_playlist_entry_id == p_user_request->u.cancel_switch_def.to_playlist_entry_id))
	    )
	{
	    m_switch_data_array[i].in_use = XFALSE;
	    memset(&(m_switch_data_array[i]), 0, sizeof(SPLICER_SWITCH_DATA));
	}
    }
    p_switch_data = GetSpliceDataByToEntryId(p_user_request->u.cancel_switch_def.from_playlist_entry_id);
    if (NULL != p_switch_data)
    {
	/* if the point that enters into the from entry id is -1, meaning that it is a fake point, it should
	   be removed. Otherwise add a fake point, based on the point found.
	*/
	if (INVALID_ENTRY_ID == p_switch_data->switch_point.from_playlist_entry_id)
	{
	    p_switch_data->in_use = XFALSE ;
	}
	else
	{
	    AddFakePointsIfNeeded(&p_switch_data->switch_point);
	}
    }

    p_switch_data = GetSpliceDataByFromEntryId(p_user_request->u.cancel_switch_def.to_playlist_entry_id);
    if (NULL != p_switch_data)
    {
	/* we do the same for the fake point as described above */
	if (INVALID_ENTRY_ID == p_switch_data->switch_point.to_playlist_entry_id)
	{
	    p_switch_data->in_use = XFALSE ;
	}
	else
	{
	    AddFakePointsIfNeeded(&p_switch_data->switch_point);
	}
    }

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);
}
/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRequestSetStartLiveInSubstParams(_in_ const SPLICER_REQUEST *p_user_request)
/*!<
  \Description: handles request to set start live in substitution params
  \Parameters:
  \- p_user_request : Pointer to the request data
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    m_is_in_start_live_in_substitution = XTRUE ;
    m_start_live_in_subst_params.entry_id_of_subst = p_user_request->u.set_start_live_in_subst_params.starting_subst_entry_id ;
    m_start_live_in_subst_params.is_offset_valid = p_user_request->u.set_start_live_in_subst_params.is_start_subst_offset_valid ;
    m_start_live_in_subst_params.offset_in_msec_in_entry = p_user_request->u.set_start_live_in_subst_params.shrec_msec_position ;

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);
}

/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRequestUpdateSwitchDef(_in_ const SPLICER_REQUEST		*p_user_request)
/*!<
  \Description: handles user request to update switch def
  of actions.
  \Parameters:
  \- p_user_request : Pointer to the request data
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSplicerRequestUpdateSwitchDef");
    SPLICER_REQ_HANDLER_FSM_EVENT    event;
    SPLICER_SWITCH_DATA             *p_switch_data;
    SPLICER_SWITCH_DATA             *p_switch_data_out_of_to_entry;
    XBOOL                            is_req_complete = XTRUE;
    XBOOL                            perform_update = XTRUE ;

    XDEBUG_TRACE1_4("From_entry id=%d, from_xcon=%d, to_entry_id=%d, to_xcon=%d",
		    p_user_request->u.switch_def.switch_point_def.from_playlist_entry_id,
		    p_user_request->u.switch_def.switch_point_def.from_xcon,
		    p_user_request->u.switch_def.switch_point_def.to_playlist_entry_id,
		    p_user_request->u.switch_def.switch_point_def.to_xcon);


    /* We assume that we reached update if either the FROM entry id or the TO entry id
       is already found in a switch point definition. So Splicer tries to find which
       entry was defined, and sets the switch point as requested.
    */
    p_switch_data = GetSpliceDataByFromEntryId(p_user_request->u.switch_def.switch_point_def.from_playlist_entry_id);

    if (NULL == p_switch_data)
    {
	p_switch_data = GetSpliceDataByToEntryId(p_user_request->u.switch_def.switch_point_def.to_playlist_entry_id);
	if ((p_user_request->u.switch_def.switch_point_def.to_playlist_entry_id == m_prev_entry_id) &&
	    (XTRUE == m_is_waiting_for_display_switched_cb))
	{
	    perform_update = XFALSE ;
	}
    }
    else
    {
	if ((p_user_request->u.switch_def.switch_point_def.from_playlist_entry_id == m_prev_entry_id) &&
	    (XTRUE == m_is_waiting_for_display_switched_cb))
	{
	    perform_update = XFALSE ;
	    /* in case the next asset is main,
	       we will treat the splice as a missed scenario */

	    if (XTRUE == IS_MAIN_ASSET(p_switch_data->switch_point.to_xcon) &&
		(MS_XCON_TYPE_LOCAL_LIVE == m_main_xcon_type))
	    {
		p_switch_data->switch_point.to_playlist_entry_id = INVALID_ENTRY_ID;
		m_curr_entry_id = INVALID_ENTRY_ID ;
	    }
	}
    }

    if (XTRUE == perform_update)
    {
        /* If PLAYBACK (For LIVE, time not involved so nothing to do) is MAIN and the SWITCH_POINT */
        /* being updated was previously estimated, then remove next SWITCH_POINT if it is FAKE */
        /* (since it is based on estimate). AddFakePointsIfNeeded call after update will again */
        /* add more accurate fake point based on updated SWITCH_POINT. */
        /* Note that we only care about forward direction as this is where estimates */
        /* are expected when in Review Buffer Playback */
        if((XFALSE == IS_LIVE_XCON_TYPE(m_main_asset_xcon)) &&
            (XFALSE == IS_MAIN_ASSET(p_switch_data->switch_point.to_xcon)) &&
            (XTRUE == p_switch_data->switch_point.main_transition_point.is_estimated_packet_time))
        {
            /* Get the SWITCH_POINT out of to entry and if it is FAKE, remove it */
            p_switch_data_out_of_to_entry = GetSpliceDataByFromEntryId(p_switch_data->switch_point.to_playlist_entry_id);
            if((NULL != p_switch_data_out_of_to_entry) &&
               (INVALID_ENTRY_ID == p_switch_data_out_of_to_entry->switch_point.to_playlist_entry_id))
            {
                XDEBUG_TRACE1_4("SWITCH_POINT from %d to %d being updated was previously "
                                "estimated, so removing Fake SWITCH_POINT from %d to %d",
                                p_switch_data->switch_point.from_playlist_entry_id,
                                p_switch_data->switch_point.to_playlist_entry_id,
                                p_switch_data_out_of_to_entry->switch_point.from_playlist_entry_id,
                                p_switch_data_out_of_to_entry->switch_point.to_playlist_entry_id);
                p_switch_data_out_of_to_entry->in_use = XFALSE;
                memset(p_switch_data_out_of_to_entry, 0, sizeof(SPLICER_SWITCH_DATA));
            }
        }

	p_switch_data->switch_point = p_user_request->u.switch_def.switch_point_def;

	AddFakePointsIfNeeded(&p_switch_data->switch_point);

	/*
	  Only tell esp filter to update itself if the current asset related points
	  were updated
	*/
	if (GetFromPlaylistIdBySpeed(p_switch_data) == m_curr_entry_id)
	{
	    m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
	    m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));

	    SetOutPoint();
	    is_req_complete = XFALSE;
	}
    }
    else
    {
	XDEBUG_WARN1_0("-MS_SPLICE- switch point definition update was not performed") ;
    }
    /* if set out point called request will complete on its CB*/
    if (is_req_complete == XTRUE)
    {
	event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm(&event);
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::RequestHandlerFsm(_in_ SPLICER_REQ_HANDLER_FSM_EVENT *p_event)
/*!<
  \Description: Handles user request, queuing request if currently busy with a previous request
  of actions.
  \Parameters:
  \- p_event : Pointer to the event for the FSM
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm");

    m_fsm_call_depth++;

    /* sanity check */
    MS_ASSERT(
	(m_req_handler_fsm_state > E_SPLICER_REQ_HANDLER_FSM_ST_INVALID) &&
	(m_req_handler_fsm_state < E_SPLICER_REQ_HANDLER_FSM_ST_LAST));
    MS_ASSERT((p_event->type > E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_INVALID) &&
	      (p_event->type < E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_LAST));

    XDEBUG_TRACE2_2("Received event %s at state %s",
                    SplicerRequestHandlerFsmEventToString(p_event->type),
		    SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));

    /* call the event handler */
    switch (p_event->type)
    {
	case E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ:
	    RequestHandlerFsm_HandleNewRequestEvent(

		&p_event->user_request);
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE:
	    RequestHandlerFsm_HandleRequestCompletedEvent();
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_INVALID:
	case E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event type");
	    break;
    }

    m_fsm_call_depth--;
}

/*---------------------------------------------------------------------------*/
void SPLICER::RequestHandlerFsm_SetState(_in_ SPLICER_REQ_HANDLER_FSM_STATE  new_state)
/*!<
  \Description: Sets the state in the request handler fsm.
  \Parameters:
  \- new_state : the new state.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_SetState");

    XDEBUG_TRACE2_2("Changing state from %s to %s",
                    SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state),
                    SplicerRequestHandlerFsmStateToString(new_state));

    m_req_handler_fsm_state = new_state;
}



/*---------------------------------------------------------------------------*/
void SPLICER::RequestHandlerFsm_HandleNewRequestEvent(_in_ SPLICER_REQUEST  *p_user_request)
/*!<
  \Description: Handles a new user request (do/undo list or update params).
  If the splicer is idle - the splicer will handle the request. Otherwise
  it will queue the request and will execute it once the current request is
  complete
  \Parameters:
  \- p_user_request : Pointer to the user request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_HandleNewRequestEvent");

    int next_slot_in_q;

    XDEBUG_TRACE1_1("-MS_SPLICE- m_req_handler_fsm_state %s", SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));

    switch (m_req_handler_fsm_state)
    {
	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE:

	    /* change state */
	    RequestHandlerFsm_SetState(
		E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ);
	    /* execute request */
	    ExecuteRequest( p_user_request);
	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    if (m_num_in_q == SPLICER_QUEUE_CAPACITY())
	    {
		MS_ASSERT_ZERO("Splicer queue is full - dropping request");
	    }
	    else
	    {
		/* add request to queue */
		next_slot_in_q =
		    (m_first_in_q + m_num_in_q) % SPLICER_QUEUE_CAPACITY();
		m_requests_q[next_slot_in_q] = *p_user_request;
		++m_num_in_q;
	    }

	    /* Move to next queued state in case we haven't already */
	    RequestHandlerFsm_SetState(
		E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED);
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_SPLICE_PENDING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_SPLICE_PENDING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE:

	    if (m_num_in_q == SPLICER_QUEUE_CAPACITY())
	    {
		MS_ASSERT_ZERO("Splicer queue is full - dropping request");
	    }
	    else
	    {
		/* add request to queue */
		next_slot_in_q =
		    (m_first_in_q + m_num_in_q) % SPLICER_QUEUE_CAPACITY();
		m_requests_q[next_slot_in_q] = *p_user_request;
		++m_num_in_q;
	    }
	    /* No state advance, will probe the queue when pending splice done */
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_AND_SPLICING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_AND_SPLICING:
	    if (m_num_in_q == SPLICER_QUEUE_CAPACITY())
	    {
		MS_ASSERT_ZERO("Splicer queue is full - dropping request");
	    }
	    else
	    {
		/* add request to queue */
		next_slot_in_q =
		    (m_first_in_q + m_num_in_q) % SPLICER_QUEUE_CAPACITY();
		m_requests_q[next_slot_in_q] = *p_user_request;
		++m_num_in_q;
	    }

	    /* Move to next queued state in case we haven't already */
	    RequestHandlerFsm_SetState(
		E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_AND_SPLICING);
	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED:
	case E_SPLICER_REQ_HANDLER_FSM_ST_INVALID:
	case E_SPLICER_REQ_HANDLER_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::RequestHandlerFsm_HandleRequestCompletedEvent()

/*!<
  \Description: If there are no queued events - this will move the fsm to idle
  state. Otherwise will handle the next request in the queue.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_HandleRequestCompletedEvent");

    SPLICER_REQUEST *p_next_request;

    XDEBUG_TRACE1_1("-MS_SPLICE- m_req_handler_fsm_state %s", SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));

    m_current_request.type = E_SPLICER_REQ_TYPE_INVALID;
    switch (m_req_handler_fsm_state)
    {
	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE:
	    /* unexpected  */
	    MS_ASSERT_ZERO("This event is not expected at idle state");

	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	    /* move to idle */
	    MS_ASSERT(m_num_in_q == 0);
	    RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_IDLE);
	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_SPLICE_PENDING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_SPLICE_PENDING:
	    /* we had injection complete postponed, re-do now*/
	    RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE);
	    HandleInjectionComplete(m_p_curr_xcon_data->xcon);
	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    /* pop the next request from queue */
	    MS_ASSERT(m_num_in_q > 0);

	    /* Set state to indicate that current request completed but that there are still outstanding requests */
	    RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED);
	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE:
	    /* now we have to examine the q "manually" */
	    if (0==m_num_in_q)
	    {
		RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_IDLE);
	    }
	    else
	    {
		/* Set state to indicate that current request completed but there are still requests outstanding */
		RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED);
	    }
	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_AND_SPLICING:
	    RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED);
	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_AND_SPLICING:
	    RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ);
	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED:
	case E_SPLICER_REQ_HANDLER_FSM_ST_INVALID:
	case E_SPLICER_REQ_HANDLER_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }

    /* If at top of FSM call stack (depth = 1 for async completed event or 2 for sync completed event) and queued requests are ready to be processed */
    while ((m_fsm_call_depth <= 2) && (m_req_handler_fsm_state == E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED))
    {
        MS_ASSERT(m_num_in_q != 0);

        /* pop the next request */
        p_next_request = &m_requests_q[m_first_in_q];
        --m_num_in_q;
        ++m_first_in_q;
        if (m_first_in_q == SPLICER_QUEUE_CAPACITY())
        {
            m_first_in_q = 0;
        }

        /* Set new state */
        if (m_num_in_q == 0)
        {
            RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ);
        }
        else
        {
            RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED);
        }

        /* execute the request */
        ExecuteRequest( p_next_request);
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::RequestHandlerFsm_HandleStartSplicingEvent()
/*!<
  \Description: Handles a new user request (do/undo list or update params).
  If the splicer is idle - the splicer will handle the request. Otherwise
  it will queue the request and will execute it once the current request is
  complete
  \Parameters:
  \- p_user_request : Pointer to the user request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_HandleStartSplicingEvent");

    XDEBUG_TRACE1_1("-MS_SPLICE- m_req_handler_fsm_state %s", SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));

    switch (m_req_handler_fsm_state)
    {
	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE:
	    /* change state */
	    RequestHandlerFsm_SetState(
		E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ);
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE:
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	    /* change state */
	    RequestHandlerFsm_SetState(
		E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_AND_SPLICING);
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    /* change state */
	    RequestHandlerFsm_SetState(
		E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_AND_SPLICING);
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_AND_SPLICING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_SPLICE_PENDING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_AND_SPLICING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_SPLICE_PENDING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED:
	case E_SPLICER_REQ_HANDLER_FSM_ST_INVALID:
	case E_SPLICER_REQ_HANDLER_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::RequestHandlerFsm_HandlePendSplicingEvent()
/*!<
  \Description: Handles a special inner request when injection was complete during
  API-triggered switeth (set position or set speed).
  it will advance the state to one of "splice pending" states.
  And will re-execute injection complete event it once the current request is
  complete.
  Note this differs from "splicing" states that postpones the other requests.
  \Parameters:
  \- p_user_request : Pointer to the user request
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RequestHandlerFsm_HandlePendSplicingEvent");

    XDEBUG_TRACE1_1("-MS_SPLICE- m_req_handler_fsm_state %s", SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));

    switch (m_req_handler_fsm_state)
    {
	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE:
	    RequestHandlerFsm_SetState( E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE);
	    HandleInjectionComplete(m_p_curr_xcon_data->xcon);
	    break;

	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	    /* change state */
            XDEBUG_WARN1_0("-MS_SPLICE- Injection complete whilst handling req, pend");
	    RequestHandlerFsm_SetState(
		E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_SPLICE_PENDING);
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    /* change state */
            XDEBUG_WARN1_0("-MS_SPLICE- Injection complete whilst handling queued req, pend");
	    RequestHandlerFsm_SetState(
		E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_SPLICE_PENDING);
	    break;
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_AND_SPLICING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_SPLICE_PENDING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_AND_SPLICING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_SPLICE_PENDING:
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE:
	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED:
	case E_SPLICER_REQ_HANDLER_FSM_ST_INVALID:
	case E_SPLICER_REQ_HANDLER_FSM_ST_LAST:
	    MS_ASSERT_ZERO("Invalid state");
	    break;
    }
}
/*---------------------------------------------------------------------------*/
void SPLICER::ExecuteRequest(_in_ SPLICER_REQUEST  *p_user_request)
/*!<
  \Description: execute the request
  \Parameters:
  \- p_user_request : Pointer to the user request to execute.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("ExecuteRequest");

    XDEBUG_TRACE2_1("Request type: %s", SplicerRequestTypeToString(p_user_request->type));

    /* Store a copy of the request for debugging purposes */
    m_current_request = *p_user_request;

    /* execute the request */
    switch (p_user_request->type)
    {
	case E_SPLICER_REQ_TYPE_REMOVE_ITEM:
	    HandleSplicerReqRemoveItem( p_user_request);
	    break;
	case E_SPLICER_REQ_TYPE_UPDATE_PARAMS:
	    HandleSplicerRequestUpdateParams( p_user_request);
	    break;
	case E_SPLICER_REQ_TYPE_GET_PARAMS:
	    HandleSplicerRequestGetParams( p_user_request);
	    break;
	case E_SPLICER_REQ_TYPE_DO_ACTION_LIST:
	    HandleSplicerRequestDoActionList( p_user_request);
	    break;
	case E_SPLICER_REQ_TYPE_UNDO_ACTION_LIST:
	    HandleSplicerRequestUndoActionList( p_user_request);
	    break;
	case E_SPLICER_REQ_TYPE_ADD_SWITCH_DEF:
	    HandleSplicerRequestAddSwitchDef( p_user_request);
	    break;
	case E_SPLICER_REQ_TYPE_CANCEL_SWITCH_DEF:
	    HandleSplicerRequestCancelSwitchDef( p_user_request);
	    break;
	case E_SPLICER_REQ_TYPE_UPDATE_SWITCH_DEF:
	    HandleSplicerRequestUpdateSwitchDef( p_user_request);
	    break;
	case E_SPLICER_REQ_TYPE_RESET:
	    HandleSplicerRequestReset();
	    break ;
	case E_SPLICER_REQ_TYPE_SET_START_LIVE_IN_SUBST_PARAMS:
	    HandleSplicerRequestSetStartLiveInSubstParams(p_user_request);
	    break ;
	case E_SPLICER_REQ_TYPE_INVALID:
	case E_SPLICER_REQ_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid user request");
	    break;
    }
}


void SPLICER::AddFakePointsIfNeeded(const SPLICER_SWITCH_POINT_DEFINITION *p_switch_point_def_to_check)
{
    XDEBUG_DEFINE_FUNC_INFO("AddFakePointsIfNeeded");
    SPLICER_SWITCH_DATA	  *p_switch_data = NULL;
    XI64                  rounded_ad_duration_time;
    XI64                  rounded_ad_duration_in_pts;
    XI64                  convert_milli_to_pts ;

    XI64SetLong(&convert_milli_to_pts,0,90);

    /* add only for playback splicer */
    if (XFALSE == IS_LIVE_XCON_TYPE(m_main_asset_xcon))
    {
	/* if the "from" asset is an ad, and there is no splice point def into "from",
	   add a fake point.
	*/
	if ((XFALSE == IS_MAIN_ASSET(p_switch_point_def_to_check->from_xcon)) &&
	    (NULL == GetSpliceDataByToEntryId(p_switch_point_def_to_check->from_playlist_entry_id)))
	{
	    p_switch_data = AllocateSpliceDataEntry();
	    MS_ASSERT(p_switch_data != XNULL);
	    XERR_GO(p_switch_data != XNULL);
	    p_switch_data->in_use = XTRUE ;
	    /* add information to the allocated switch data */
	    RoundAdDuration(&p_switch_point_def_to_check->from_transition_point.pos_time,&rounded_ad_duration_time);
	    XI64Mul(&rounded_ad_duration_in_pts, &rounded_ad_duration_time, &convert_milli_to_pts);
	    p_switch_data->switch_point.from_playlist_entry_id = INVALID_ENTRY_ID ;
	    p_switch_data->switch_point.from_xcon = m_main_asset_xcon ;
	    p_switch_data->switch_point.to_playlist_entry_id = p_switch_point_def_to_check->from_playlist_entry_id ;
	    p_switch_data->switch_point.to_xcon = p_switch_point_def_to_check->from_xcon ;

	    /* the point of the main of the fake transition */
	    p_switch_data->switch_point.from_transition_point.data_type_bitmask = SPLICER_TRANSITION_POINT_DATA_TYPE_PTS | SPLICER_TRANSITION_POINT_DATA_TYPE_TIME ;
	    XI64Sub(&p_switch_data->switch_point.from_transition_point.pts,&p_switch_point_def_to_check->main_transition_point.pts,&rounded_ad_duration_in_pts);
	    XI64Sub(&p_switch_data->switch_point.from_transition_point.pos_time,&p_switch_point_def_to_check->main_transition_point.pos_time,&rounded_ad_duration_time);
	    p_switch_data->switch_point.from_transition_point.is_estimated_packet_time = XFALSE ;

	    /* start point of the ad. Only PTS is missing*/
	    p_switch_data->switch_point.to_transition_point = p_switch_point_def_to_check->from_asset_estimated_start_transition_point ;
	    p_switch_data->switch_point.to_transition_point.data_type_bitmask |= SPLICER_TRANSITION_POINT_DATA_TYPE_PTS ;
	    XI64Sub(&p_switch_data->switch_point.to_transition_point.pts,&p_switch_point_def_to_check->from_transition_point.pts,&rounded_ad_duration_in_pts);
	    p_switch_data->switch_point.to_transition_point.is_estimated_packet_time = XFALSE ;
	    /* main stream point  */
	    p_switch_data->switch_point.main_transition_point = p_switch_data->switch_point.from_transition_point;
	    XDEBUG_TRACE1_0("-MS_SPLICE- Added ad start fake point: ");
	    PrintSwitchPointDefinition(&p_switch_data->switch_point);
	}
    }

    /* if the "to" asset is an ad, and there is no splice point def out of "to",
       add a fake point.
    */
    if ((XFALSE == IS_MAIN_ASSET(p_switch_point_def_to_check->to_xcon)) &&
	(NULL == GetSpliceDataByFromEntryId(p_switch_point_def_to_check->to_playlist_entry_id)))
    {
	p_switch_data = AllocateSpliceDataEntry();
	MS_ASSERT(p_switch_data != XNULL);
	XERR_GO(p_switch_data != XNULL);
	p_switch_data->in_use = XTRUE ;
	/* add information to the allocated switch data */
	RoundAdDuration(&p_switch_point_def_to_check->to_asset_estimated_end_transition_point.pos_time,&rounded_ad_duration_time);
	XI64Mul(&rounded_ad_duration_in_pts, &rounded_ad_duration_time, &convert_milli_to_pts);
	p_switch_data->switch_point.from_playlist_entry_id = p_switch_point_def_to_check->to_playlist_entry_id ;
	p_switch_data->switch_point.from_xcon = p_switch_point_def_to_check->to_xcon ;
	p_switch_data->switch_point.to_playlist_entry_id = INVALID_ENTRY_ID ;
	p_switch_data->switch_point.to_xcon = m_main_asset_xcon ;

	/* end point of the ad, only PTS is needed */
	p_switch_data->switch_point.from_transition_point = p_switch_point_def_to_check->to_asset_estimated_end_transition_point;
	p_switch_data->switch_point.from_transition_point.data_type_bitmask |= SPLICER_TRANSITION_POINT_DATA_TYPE_PTS ;
	XI64Add(&p_switch_data->switch_point.from_transition_point.pts, &p_switch_point_def_to_check->to_transition_point.pts,&rounded_ad_duration_in_pts);
	p_switch_data->switch_point.from_transition_point.is_estimated_packet_time = XFALSE ;
	/* the point of the main of the fake transition */
	p_switch_data->switch_point.to_transition_point.data_type_bitmask = SPLICER_TRANSITION_POINT_DATA_TYPE_PTS | SPLICER_TRANSITION_POINT_DATA_TYPE_TIME ;
	XI64Add(&p_switch_data->switch_point.to_transition_point.pts,&p_switch_point_def_to_check->main_transition_point.pts,&rounded_ad_duration_in_pts);
	XI64Add(&p_switch_data->switch_point.to_transition_point.pos_time,&p_switch_point_def_to_check->main_transition_point.pos_time,&rounded_ad_duration_time);
	p_switch_data->switch_point.to_transition_point.is_estimated_packet_time = XFALSE ;

	/* main stream point */
	p_switch_data->switch_point.main_transition_point = p_switch_data->switch_point.to_transition_point;
	XDEBUG_TRACE1_0("-MS_SPLICE- Added ad end fake point: ");
	PrintSwitchPointDefinition(&p_switch_data->switch_point);
    }

XDEBUG_EXIT_POINT:
    return;
}

void SPLICER::RoundAdDuration(_in_  const XI64* p_duration,
			      _out_ XI64* p_rounded_duration)
{
    XDEBUG_DEFINE_FUNC_INFO("RoundAdDuration");
    XULONG duration;
    XULONG rounded_duration;
    XULONG duration_residue ;

    MS_ASSERT(MSUTILS::XI64Hi(p_duration) == 0 );

    duration = MSUTILS::XI64Low(p_duration);

    duration_residue = duration % 1000 ;

    if (duration_residue >= 500)
    {
	rounded_duration = duration - duration_residue + 1000 ;
    }
    else
    {
	rounded_duration = duration - duration_residue;
    }

    XI64SetLong(p_rounded_duration,0,rounded_duration);

    XDEBUG_TRACE1_2("Ad duration was rounded from %lu to %lu",duration, rounded_duration);
}

/*---------------------------------------------------------------------------*/
MS_STATUS SPLICER::SplicerAddItem(
    _in_ XCONNECTION  xcon,
    _in_ MS_XCON_TYPE xcon_type,
    _in_ SPLICER_ITEM_EVENT_CB splicer_item_event_callback,
    _in_ ITEM_PARAMS *p_params,
    _in_ XBOOL	    is_shared)
{
    XDEBUG_DEFINE_FUNC_INFO("SplicerAddItem");
    MS_STATUS          ms_status = MS_STATUS_OK;
    SPLICER_XCON_DATA *p_xconData;
    ITEM	      *p_linked_item = NULL;

    p_xconData = AllocateXconData();
    MS_XERR_AB(p_xconData != XNULL);

    ms_status = ITEM_MGR::NewItem(&p_xconData->p_item);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    p_xconData->xcon = xcon;
    p_xconData->splicer_item_event_callback = splicer_item_event_callback;
    p_xconData->delayed_actions_bit_map = E_ITEM_LOCAL_PB_ACT_INVALID;

    if (is_shared == XTRUE)
    {
	p_linked_item = GetXconDataByXcon(m_main_asset_xcon)->p_item;
    }

    new(p_xconData->p_item) ITEM(
	xcon,
	xcon_type,
	p_params,
	ItemEventCallback,
	this, /* as trace association parent */
	p_linked_item);

    MS_XERR_AB(ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_3("item=0x%x, xcon=%d, type=%d, was added to splicer",
		    p_xconData->p_item,
		    p_xconData->xcon,
		    xcon_type);

XDEBUG_EXIT_POINT:
    return ms_status;
}
/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerReqRemoveItem(_in_ const SPLICER_REQUEST  *p_user_request)
/*!<
  \Description: handle remove item to splicer request
  \Parameters:
  \- p_user_request : Pointer to the user request to execute.
  \*---------------------------------------------------------------------------*/
{
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    HandleSplicerRemoveItem(
	p_user_request->u.remove_item.xconnection);

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);
}

/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRemoveItem(_in_ XCONNECTION	 xcon)
/*!<
  \Description: handle remove item from splicer
  \Parameters:
  \- p_user_request : Pointer to the user request to execute.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSplicerRemoveItem");
    SPLICER_XCON_DATA	*p_xcon_data = NULL;

    p_xcon_data = GetXconDataByXcon(
	xcon);
    MS_ASSERT(XNULL != p_xcon_data);
    MS_XERR_AB(XNULL != p_xcon_data);

    /*Delete all the splice def that this xcon is in it*/
    RemoveSwitchDefByXcon( xcon);

    /* if the next entry is removed init data*/
    if ((m_p_next_xcon_data != NULL) &&
	(m_p_next_xcon_data->xcon == xcon))
    {
	m_p_next_xcon_data = NULL;
	m_next_entry_id = INVALID_ENTRY_ID;
    }

    p_xcon_data->p_item->~ITEM();

    if (ITEM_MGR::DeleteItem(p_xcon_data->p_item) != MS_STATUS_OK)
    {
	MS_ASSERT_ZERO("failed to delete item");
    }

    XDEBUG_TRACE1_1("xcon=%d, was removed from splicer",
		    p_xcon_data->xcon);
    InitXconData(p_xcon_data);

XDEBUG_EXIT_POINT:
    return;
}
/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRequestReset()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSplicerRequestReset");
    XBOOL                         complete_req = XTRUE ;
    ITEM*                         p_main_asset_item;
    SPLICER_XCON_DATA*            p_main_xcon_data ;
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    ITEM_ACTION_LIST              action_list;
    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;

    XDEBUG_TRACE2_0("In");

    /* remove all revelant parameters  */
    m_prev_entry_id = INVALID_ENTRY_ID;
    m_curr_entry_id = INVALID_ENTRY_ID;
    m_next_entry_id = INVALID_ENTRY_ID;

    m_p_prev_xcon_data = NULL ;
    m_p_next_xcon_data = NULL ;
    m_is_waiting_for_display_switched_cb = XFALSE ;
    memset((void*)m_switch_data_array, 0, SwitchDefBufferSize());
    m_currnent_delayed_actions_bit_map = 0;
    m_is_splice_registered = XFALSE ;
    m_is_in_missed_state = XFALSE ;

    /* If reset is called when live is main asset, splicer assumes here
       that the current xcon is the main xcon, and no item switch is needed.
       SPLICER only needs to undo RUN on live to unregister esp events
       and re-do it for select source.
    */
    if (MS_XCON_TYPE_LOCAL_LIVE == m_main_xcon_type)
    {
	p_main_asset_item = ITEM_MGR::GetItemByXcon(m_main_asset_xcon);
	p_main_xcon_data = GetXconDataByXcon(m_main_asset_xcon) ;
	XERR_GO(NULL != p_main_xcon_data);
	if (E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE & p_main_xcon_data->done_delayed_actions_bit_map)
	{
	    action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE ;
	    action_list.actions_bit_map = E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
	    action_list.actions_bit_map |= E_ITEM_LOCAL_LIVE_ACT_FORCE_FLUSH_RESET;

	    complete_req = XFALSE;

	    m_item_switch_params.item_params.params_bit_mask =
		(uint32_t)E_ITEM_PARAM_TYPE_OUT_POINT |
		(uint32_t)E_ITEM_PARAM_TYPE_IN_POINT;
	    p_main_asset_item->RemoveParams(&m_item_switch_params.item_params);

	    p_main_asset_item->UndoActionList(&action_list,
					      ResetStopLiveCB);
	}
    }
    /* if reset is called when playback is the main asset,
       splicer assumes that ms is going into overrun mode,
       or that it is in over run mode (no current entry id).
       Moreover, it assumes that if main is the current injected asset,
       no switch point definition exist in splicer.
       Reset in playback is triggered either by set position, in which
       main or ad can be the injected asset,
       or by "missed" or "too late" events, which are raised when
       main is the injected asset.
    */
    if ( MS_XCON_TYPE_LOCAL_PLAYBACK == m_main_xcon_type)
    {
	if (XFALSE == IS_MAIN_ASSET(m_p_curr_xcon_data->xcon))
	{
	    memset(&m_item_switch_params, 0, sizeof(m_item_switch_params));
	    complete_req = XFALSE ;
	    m_p_next_xcon_data = GetXconDataByXcon(m_main_asset_xcon);
	    m_item_switch_params.action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK ;
	    m_item_switch_params.run_target_item_callback = ResetReturnToMainCB ;
	    m_in_api_triggered_item_switch = XTRUE ;
	    PerformItemSwitch();
	}
    }
XDEBUG_EXIT_POINT:
    if (XTRUE == complete_req)
    {
        FillGeneralNotificationParams(&notification_params);
        notification_params.event_status = MS_STATUS_OK;
        notification_params.event_type = MS_SPLICER_EVENT_SUBSTITUTION_RESET_COMPLETE;

        if (NULL != m_splice_events_notification_callback)
        {
            m_splice_events_notification_callback(&notification_params);
        }
        else
        {
            XDEBUG_ASSERT_ZERO("No notification callback registered ");
        }

	event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm(&event);
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::ResetStopLiveCBHandler(_in_ ITEM             *p_item,
				     _in_ ITEM_ACTION_LIST *p_action_list,
				     _in_ MS_STATUS         result)
{
    /* need to set the done/delayed*/
    XDEBUG_DEFINE_FUNC_INFO("ResetStopLiveCB");

    /* set cur and next xcon data */
    XCONNECTION  xcon = p_item->GetXconnection();
    SPLICER_XCON_DATA             *p_xcon_data;
    ITEM_ACTION_LIST action_list;
    p_xcon_data = GetXconDataByXcon(xcon);
    if (p_xcon_data != NULL )
    {
	p_xcon_data->done_delayed_actions_bit_map = 0 ;
	p_xcon_data->delayed_actions_bit_map = p_action_list->actions_bit_map;
    }
    else
    {
	XDEBUG_ASSERT_ZERO("did not find xcon data for live main asset after reset");
    }

    XDEBUG_TRACE1_1("Done stopping live xcon=%d", xcon);
    action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE;
    action_list.actions_bit_map = E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
    p_item->DoActionList(&action_list, NULL,
			 RestartLiveCB);
}

/*---------------------------------------------------------------------------*/
void SPLICER::RestartLiveCBHandler(_in_ ITEM             *p_item,
				   _in_ ITEM_ACTION_LIST *p_action_list,
				   _in_ MS_STATUS         result)
{
    /* need to set the done/delayed*/
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    SPLICER_XCON_DATA             *p_xcon_data;
    SPLICER_EVENT_NOTIFICATION_PARAMETERS notification_params;

    XDEBUG_DEFINE_FUNC_INFO("RestartLiveCBHandler");
    XCONNECTION  xcon = p_item->GetXconnection();
    XDEBUG_TRACE1_1("Done starting live xcon=%d", xcon);

    p_xcon_data = GetXconDataByXcon(xcon);
    if (p_xcon_data != NULL )
    {
        p_xcon_data->delayed_actions_bit_map = 0 ;
        p_xcon_data->done_delayed_actions_bit_map = p_action_list->actions_bit_map;
    }
    else
    {
	XDEBUG_ASSERT_ZERO("did not find xcon data for live main asset after reset");
    }

    FillGeneralNotificationParams(&notification_params);

    notification_params.event_status = result;
    notification_params.event_type = MS_SPLICER_EVENT_SUBSTITUTION_RESET_COMPLETE;

    if (NULL != m_splice_events_notification_callback)
    {
        m_splice_events_notification_callback(&notification_params);
    }
    else
    {
        XDEBUG_ASSERT_ZERO("No notification callback registered ");
    }

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);
}

/*---------------------------------------------------------------------------*/
void SPLICER::ResetReturnToMainCBHandler(_in_ ITEM             *p_item,
					 _in_ ITEM_ACTION_LIST *p_action_list,
					 _in_ ITEM_PARAMS      *p_out_params,
					 _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ResetReturnToMainCB");
    XDEBUG_TRACE1_0("IN");
    /* set cur and next xcon data */
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    m_p_curr_xcon_data = m_p_next_xcon_data;
    StoreDoneDelayedActions(m_p_curr_xcon_data, p_action_list);
    m_p_next_xcon_data = NULL;

    m_in_api_triggered_item_switch = XFALSE ;

    /* as the transition done unlock the Q*/
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);
    return ;
}

/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRequestUpdateParams(_in_ SPLICER_REQUEST  *p_user_request)
/*!<
  \Description: handle add item to splicer request
  \Parameters:
  \- p_user_request : Pointer to the user request to execute.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSplicerRequestUpdateParams");
    SPLICER_XCON_DATA	*p_xcon_data;
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    p_xcon_data = GetXconDataByXcon( p_user_request->u.update_params.xcon);
    MS_ASSERT(XNULL != p_xcon_data);
    MS_XERR_AB(XNULL != p_xcon_data);

    p_xcon_data->p_item->UpdateParams(&p_user_request->u.update_params.params);

XDEBUG_EXIT_POINT:
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);
}

/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRequestGetParams(_in_ const SPLICER_REQUEST  *p_user_request)
/*!<
  \Description: handle add item to splicer request
  \Parameters:
  \- p_user_request : Pointer to the user request to execute.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSplicerRequestGetParams");
    SPLICER_XCON_DATA	*p_xcon_data;
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    MS_STATUS			ms_status = MS_STATUS_OK;
    p_xcon_data = GetXconDataByXcon( p_user_request->u.get_params.xcon);
    if (XNULL == p_xcon_data)
    {
	ms_status = MS_STATUS_ERROR;
	MS_ASSERT_ZERO("xcon not found in splicer");
	MS_XERR_AB(XNULL != p_xcon_data);

    }

    /* make sure that we are not already waiting for CB*/
    MS_ASSERT(XNULL == m_current_req_get_params_cb);
    MS_XERR_AB(XNULL == m_current_req_get_params_cb);

    /* save the CB function to return when ITEM is back with params*/
    m_current_req_get_params_cb = p_user_request->u.get_params.callback;
    p_xcon_data->p_item->GetParams(ItemGetParamsCB);

XDEBUG_EXIT_POINT:
    /* fire the event only in case of error, otherwise it will be sent in the CB*/
    if(MS_STATUS_OK != ms_status)
    {
	event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm( &event);
    }
}

void SPLICER::ItemGetParamsCBHandler(_in_ ITEM             *p_item,
				     _in_ ITEM_PARAMS      *p_params,
				     _in_ MS_STATUS         result)

{
    XDEBUG_DEFINE_FUNC_INFO("ItemGetParamsCBHandler");
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    XCONNECTION			 xcon = p_item->GetXconnection();

    MS_ASSERT(XNULL != m_current_req_get_params_cb);
    MS_XERR_AB(XNULL != m_current_req_get_params_cb);

    m_current_req_get_params_cb(this,xcon, p_params, result);
    m_current_req_get_params_cb = NULL;
XDEBUG_EXIT_POINT:
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);


}




/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRequestDoActionList(_in_ SPLICER_REQUEST  *p_user_request)
/*!<
  \Description: handle add item to splicer request
  \Parameters:
  \- p_user_request : Pointer to the user request to execute.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSplicerRequestDoActionList");
    ITEM                          *p_item_to_run;
    XBOOL                         should_perform_item_switch = XFALSE ;
    ITEM_PARAMS                   *p_item_params ;
    ITEM_ACTION_LIST_DONE_CB      callback;
    SPLICER_XCON_DATA	*p_xcon_data;
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    MS_STATUS			ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST	action_list = p_user_request->u.do_action_list.action_list;

    XDEBUG_TRACE1_2("xcon=%d, do_action_list.actions_bit_map = %s",
                p_user_request->u.do_action_list.xcon, ITEM::ItemActionListToString(&action_list));

    p_xcon_data = GetXconDataByXcon( p_user_request->u.do_action_list.xcon);
    if (p_xcon_data == XNULL)
    {
	ms_status = MS_STATUS_ERROR;
	MS_ASSERT_ZERO("xcon not found in splicer");
	MS_XERR_AB(XNULL != p_xcon_data);
    }

    if ((MS_XCON_TYPE_LOCAL_LIVE == action_list.xcon_type) ||
	(XFALSE == IS_MAIN_ASSET(p_user_request->u.do_action_list.xcon)))
    {
	DefaultPrepareHandleActionList(p_user_request,
				       p_xcon_data,
				       &p_item_to_run,
				       &action_list,
				       &p_item_params,
				       &callback);
    }
    /* if it is the main asset and it is not live: */
    else if (MS_XCON_TYPE_LOCAL_PLAYBACK == action_list.xcon_type)
    {
	/*
	   In fusion, the only way that set position is called from MS clients is with
	   MS_REF_POINT_START. From ms_fusion.c, we call with CURRENT_INJECTION in
	   case of video PMT change. This should not happen in BskyB, so we do not handle this
	   case here.
	*/
        if ((action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_SET_POSITION) &&
	    (MS_REF_POINT_START == p_user_request->u.do_action_list.params.pos.from_where))
	{
	    PrepareHandleSetPositionActionList(p_user_request,
					       p_xcon_data,
					       &p_item_to_run,
					       &action_list,
					       &p_item_params,
					       &callback,
					       &should_perform_item_switch);
	}
        else if ((action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_SET_SPEED))
	{
	    PrepareHandleSetSpeedActionList(p_user_request,
					    p_xcon_data,
					    &p_item_to_run,
					    &action_list,
					    &p_item_params,
					    &callback,
					    &should_perform_item_switch);
	}
	else if (action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION)
	{
	    PrepareHandleGetSpeedPositionActionList(p_user_request,
						    p_xcon_data,
						    &p_item_to_run,
						    &action_list,
						    &p_item_params,
						    &callback);
	}
	else if (action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY)
	{
	    PrepareHandleStartPlayActionList(p_user_request,
					     p_xcon_data,
					     &p_item_to_run,
					     &action_list,
					     &p_item_params,
					     &callback,
					     &should_perform_item_switch);
	}
	else
	{
	    DefaultPrepareHandleActionList(p_user_request,
					   p_xcon_data,
					   &p_item_to_run,
					   &action_list,
					   &p_item_params,
					   &callback);
	}
    }
    else
    {
	ms_status = MS_STATUS_ERROR;
	MS_ASSERT_ZERO("xcon type not supported in splicer");
	MS_XERR_AB(MS_STATUS_OK == ms_status);
    }

    MS_ASSERT(XNULL == m_current_req_action_list_done_cb);

    /* save the CB function to return when ITEM is back action list done*/
    m_current_req_action_list_done_cb = p_user_request->u.do_action_list.callback;
    m_current_req_action_list_done_xcon = p_user_request->u.do_action_list.xcon;
    /* for do action, if we for from the API level set speed or set position, MS calls get position on the current item and then performs the operation */
    /* save the relevant parameters that were calculated which are relevent for completing the operation */
    m_complete_do_action_list_params.should_perform_item_switch = should_perform_item_switch;
    m_complete_do_action_list_params.action_list = action_list;
    m_complete_do_action_list_params.p_item_to_run = p_item_to_run;
    m_complete_do_action_list_params.params = p_user_request->u.do_action_list.params;
    m_complete_do_action_list_params.callback = callback;

    if (MS_XCON_TYPE_LOCAL_LIVE != m_main_xcon_type)
    {

	if (((p_user_request->u.do_action_list.xcon == m_main_asset_xcon) &&
	     !(action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY)) &&
	    ((action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_SET_POSITION) ||
	     (action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_SET_SPEED)))
	{
	    ITEM_ACTION_LIST get_position_action_list;
	    ITEM*            p_item_for_get_position;
	    GetItemAndActionsForGetPosition(&p_item_for_get_position,&get_position_action_list);
	    p_item_for_get_position->DoActionList(&get_position_action_list, NULL, GetPositionBeforeCompleteActionList);
	}
	else
	{
	    /* if a run request was made on the main asset, and MS needs to perform a SWITCH,
	       we need to start video and audio decoder on the main. this will be done on the switch.
	       there is no need to serialize this as the item queue will do that.
	    */
	    if ((p_user_request->u.do_action_list.xcon == m_main_asset_xcon) &&
		(action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY) &&
		(XTRUE == should_perform_item_switch))
	    {
                /* If MS needs to start injecting SUBSITUTION after SWITCH, */
                /* we start video and audio decoder on MAIN */
                if(m_p_next_xcon_data->xcon != m_main_asset_xcon)
                {
		    ITEM_ACTION_LIST start_decoder_action_list;
		    start_decoder_action_list.xcon_type = p_user_request->u.do_action_list.action_list.xcon_type ;
		    start_decoder_action_list.actions_bit_map =
		        (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO |
		        (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO ;
		    p_xcon_data->p_item->DoActionList(&start_decoder_action_list, NULL, OnlyPrintDoActionListCallback);
                }
                /* If MS needs to start injecting MAIN after SWITCH, then just */
                /* add start decoder actions to switch destination (MAIN) */
                else
                {
                    XDEBUG_TRACE1_1("Adding START_DECODING actions to next xcon 0x%X",
                                m_p_next_xcon_data->xcon);
                    m_item_switch_params.action_list.actions_bit_map |=
                        ((uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO |
                        (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO);
                }
	    }
	    CompleteDoActionList();
	}
    }
    else
    {
	CompleteDoActionList();
    }

XDEBUG_EXIT_POINT:
    /* fire the event only in case of error, otherwise it will be sent in the CB*/
    if(MS_STATUS_OK != ms_status)
    {
	event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm(&event);
    }
}

void SPLICER::ExecuteStartLiveInSubstitution()
{
    XDEBUG_DEFINE_FUNC_INFO("ExecuteStartLiveInSubstitution");
    SPLICER_XCON_DATA* p_xcon_data = NULL ;

    XDEBUG_TRACE1_0("Start live in substitution scenario");

    /* 1. get the STC
       2. if the STC is close to ad end of after the ad, select source to live and raise TOO_CLOSE_TO_LIVE
       3. otherwise, find desired display point and start injecting the ad.
    */

    p_xcon_data = GetXconDataByXcon(m_main_asset_xcon);
    MS_XERR_AB(NULL != p_xcon_data);

    ((DISPLAY_FILTER * )p_xcon_data->p_item->GetLastFilter())->GetPtsFromClockSync(GetClockSyncCB ,this);
XDEBUG_EXIT_POINT:
    return ;
}

void SPLICER::GetClockSyncCB(_in_ void                    *p_user_data,
			     _in_ XBOOL                    has_advanced,
			     _in_ FILTER_GET_POSITION_DATA data,
			     _in_ MS_STATUS                ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetClockSyncCB");
    SPLICER *p_splicer = (SPLICER*) p_user_data;

    MS_ASSERT(MS_STATUS_OK == ms_status);
    MS_ASSERT(XTRUE == has_advanced);

    p_splicer->GetClockSyncCBHandler(&data.u.pts);
}

void SPLICER::GetClockSyncCBHandler(_in_ const XI64* p_clock_sync_value)
{
    XDEBUG_DEFINE_FUNC_INFO("GetClockSyncCBHandler");
    SPLICER_SWITCH_DATA *p_switch_data ;
    SPLICER_SWITCH_DATA *p_switch_data_out_of_destination_playlist_entry;
    XI64                 desired_display_point ;
    XI64                 pts_of_end_of_start_live_in_subst_region ;
    XI64                 ninety ;
    XI64                 safety_margin;
    XI64                 offset_in_ad ;
    ITEM_ACTION_LIST     action_list ;

    XDEBUG_TRACE1_2("-MS_SPLICE- Got clock sync value",
		    MSUTILS::XI64Hi(p_clock_sync_value),
		    MSUTILS::XI64Low(p_clock_sync_value));

    memset(&m_start_live_in_subst_params.item_params, 0, sizeof(m_start_live_in_subst_params.item_params));

    p_switch_data = GetSpliceDataByToEntryIdAndSpeed(m_start_live_in_subst_params.entry_id_of_subst);
    MS_XERR_AB(NULL != p_switch_data);

    XI64SetLong(&ninety, 0, 90) ;
    XI64SetLong(&safety_margin,0,500);
    XI64Mul(&safety_margin,&safety_margin,&ninety);

    RoundAdDuration(&p_switch_data->switch_point.to_asset_estimated_end_transition_point.pos_time, &pts_of_end_of_start_live_in_subst_region);
    XI64Mul(&pts_of_end_of_start_live_in_subst_region, &pts_of_end_of_start_live_in_subst_region, &ninety);
    XI64Add(&pts_of_end_of_start_live_in_subst_region, &pts_of_end_of_start_live_in_subst_region, &p_switch_data->switch_point.main_transition_point.pts);
    XI64Sub(&pts_of_end_of_start_live_in_subst_region,&pts_of_end_of_start_live_in_subst_region,&safety_margin);

    GetDesiredDisplayPoint(&p_switch_data->switch_point.main_transition_point.pts,
			   p_clock_sync_value,
			   &m_start_live_in_subst_params.offset_in_msec_in_entry,
			   m_start_live_in_subst_params.is_offset_valid,
			   &desired_display_point);

    XDEBUG_WARN1_8("-MS_SPLICE- main transition point=(%ld,%lu), clock_sync=(%ld,%lu), desired display=(%ld,%lu), region end=(%ld,%lu)",
		   MSUTILS::XI64Hi(&p_switch_data->switch_point.main_transition_point.pts),
		   MSUTILS::XI64Low(&p_switch_data->switch_point.main_transition_point.pts),
		   MSUTILS::XI64Hi(p_clock_sync_value),
		   MSUTILS::XI64Low(p_clock_sync_value),
		   MSUTILS::XI64Hi(&desired_display_point),
		   MSUTILS::XI64Low(&desired_display_point),
		   MSUTILS::XI64Hi(&pts_of_end_of_start_live_in_subst_region),
		   MSUTILS::XI64Low(&pts_of_end_of_start_live_in_subst_region));


    if (XI64GR(&p_switch_data->switch_point.main_transition_point.pts, &desired_display_point))
    {
	/* see design document, we are in the "blue" region R1
	   we just start live and notify start displaying asset on main
	*/
	XDEBUG_WARN1_0("-MS_SPLICE- PCR is before the substitution should start, runnnig subst and then starting live");

	m_curr_entry_id = GetFromPlaylistIdBySpeed(p_switch_data);
	m_p_curr_xcon_data = GetXconDataByXcon(GetFromXconBySpeed(p_switch_data));

	m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
	m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));

	CopySwitchOutItemParams(p_switch_data, &m_start_live_in_subst_params.item_params);
	GetPlaybackPidsAndEncoding(m_p_next_xcon_data->p_item, &m_start_live_in_subst_params.item_params);

	action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE;
	action_list.actions_bit_map =
	    E_ITEM_LOCAL_LIVE_ACT_SET_OUT_POINT |
	    E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE; /* in live we need to call the graph of run local live as we
						     don't have another place to do this*/

	m_p_curr_xcon_data->p_item->DoActionList(
	    &action_list,
	    &m_start_live_in_subst_params.item_params,
	    StartLiveBeforeSubstitutionDone);
    }
    else if (XI64GR(&desired_display_point,&pts_of_end_of_start_live_in_subst_region))
    {
	/* see design document, we are in the "red" or "black"  regions R3 and p
	   we start live and notify TOO_CLOSE_TO_LIVE
	*/
	XDEBUG_WARN1_0("-MS_SPLICE- too close to live");
	m_curr_entry_id = GetFromPlaylistIdBySpeed(p_switch_data);
	m_p_curr_xcon_data = GetXconDataByXcon(GetFromXconBySpeed(p_switch_data));

	action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE;
	action_list.actions_bit_map =
	    E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;

	GetPlaybackPidsAndEncoding(GetXconDataByXcon(GetToXconBySpeed(p_switch_data))->p_item, &m_start_live_in_subst_params.item_params);

	m_p_curr_xcon_data->p_item->DoActionList(
	    &action_list,
	    &m_start_live_in_subst_params.item_params,
	    StartLiveAfterSubstitutionDone);
    }
    else
    {
	/* we are in the "green" region R2 - start live in substitution and notify start substitution */

	m_curr_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
	m_p_curr_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));

	XI64Sub(&offset_in_ad, &desired_display_point, &p_switch_data->switch_point.main_transition_point.pts);
	XI64Div(&offset_in_ad,&offset_in_ad, &ninety);

	action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;
	action_list.actions_bit_map = m_p_curr_xcon_data->delayed_actions_bit_map | E_ITEM_LOCAL_PB_ACT_SET_POSITION ;
	m_start_live_in_subst_params.item_params.params_bit_mask = 0;

	m_start_live_in_subst_params.item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
	m_start_live_in_subst_params.item_params.pos.from_where = MS_REF_POINT_START;
	m_start_live_in_subst_params.item_params.pos.type = MS_POSITION_TYPE_BY_TIME;
	m_start_live_in_subst_params.item_params.pos.time_pos = offset_in_ad ;
	CopySwitchInItemParams(p_switch_data, &m_start_live_in_subst_params.item_params);

	p_switch_data_out_of_destination_playlist_entry = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
	if (NULL != p_switch_data_out_of_destination_playlist_entry)
	{
	    m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data_out_of_destination_playlist_entry);
	    m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data_out_of_destination_playlist_entry));

	    action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT;
	    CopySwitchOutItemParams(p_switch_data_out_of_destination_playlist_entry, &m_start_live_in_subst_params.item_params);
	}

	XDEBUG_WARN1_2("-MS_SPLICE- going to start live in substitution offset in ad = [%ld, %lu]",
		       MSUTILS::XI64Hi(&m_start_live_in_subst_params.item_params.pos.time_pos),
		       MSUTILS::XI64Low(&m_start_live_in_subst_params.item_params.pos.time_pos));

	m_start_live_in_subst_params.item_params.is_in_point_for_start_live_in_subst = XTRUE ;

	m_p_curr_xcon_data->p_item->DoActionList(
	    &action_list,
	    &m_start_live_in_subst_params.item_params,
	    StartLiveInSubstitutionDone);
    }

XDEBUG_EXIT_POINT:
    return ;
}

void SPLICER::GetDesiredDisplayPoint(_in_ const XI64  *p_main_transition_point_pts,
				     _in_ const XI64  *p_clock_synch_value,
				     _in_ const XI64  *p_msec_offset_in_entry,
				     _in_ const XBOOL is_offset_valid,
				     _out_      XI64  *p_desired_display_point)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDesiredDisplayPoint");
    XI64 main_pts_of_last_viewed_pts;
    XI64 ninety;

    XI64SetLong(&main_pts_of_last_viewed_pts,0,0) ;
    XI64SetLong(&ninety,0,90);

    if (XTRUE == is_offset_valid)
    {
	XI64Mul(&main_pts_of_last_viewed_pts, p_msec_offset_in_entry, &ninety);
	XI64Add(&main_pts_of_last_viewed_pts, &main_pts_of_last_viewed_pts, p_main_transition_point_pts);
    }

    if (XI64GR(p_clock_synch_value,&main_pts_of_last_viewed_pts) )
    {
	XI64Set(p_desired_display_point, p_clock_synch_value);
	XDEBUG_TRACE1_2("-MS_SPLICE- Desired display point is according to clock sync = (%ld,%lu)",
			MSUTILS::XI64Hi(p_desired_display_point),
			MSUTILS::XI64Low(p_desired_display_point));
    }
    else
    {
	XI64Set(p_desired_display_point, &main_pts_of_last_viewed_pts);
	XDEBUG_TRACE1_2("-MS_SPLICE- Desired display point is according to last viewed offset = (%ld,%lu)",
			MSUTILS::XI64Hi(p_desired_display_point),
			MSUTILS::XI64Low(p_desired_display_point));
    }
}

MS_STATUS SPLICER::StartLiveInSubstEpiloge(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("StartLiveInSubstEpiloge");
    SPLICER_XCON_DATA	         *p_xcon_data;
    XCONNECTION			 xcon = p_item->GetXconnection();
    MS_STATUS                    ret_val = MS_STATUS_ERROR ;

    p_xcon_data = GetXconDataByXcon(xcon);
    if (XNULL == p_xcon_data)
    {
	MS_ASSERT_ZERO("xcon not found in splicer");
	MS_XERR_AB(XNULL != p_xcon_data);
    }

    StoreDoneDelayedActions(p_xcon_data, p_action_list);

    MS_ASSERT(XNULL != m_current_req_action_list_done_cb);
    MS_XERR_AB(XNULL != m_current_req_action_list_done_cb);

    m_current_req_action_list_done_cb(
	this,
	m_current_req_action_list_done_xcon,
	p_action_list,
	p_out_params,
	result);

    m_current_req_action_list_done_cb = NULL;

    ret_val = MS_STATUS_OK ;

XDEBUG_EXIT_POINT:
    return ret_val ;
}

void SPLICER::StartLiveBeforeSubstitutionDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    NotifyStartDisplayingAsset(result, m_curr_entry_id, m_p_curr_xcon_data->xcon, &m_p_curr_xcon_data->p_item->GetParams()->pos.time_pos);

    StartLiveInSubstEpiloge(p_item, p_action_list, p_out_params, result);

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);
}


void SPLICER::StartLiveAfterSubstitutionDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    NotifyTooCloseToLive(m_curr_entry_id, m_p_curr_xcon_data->xcon);

    StartLiveInSubstEpiloge(p_item, p_action_list, p_out_params, result);

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);
}

void SPLICER::StartLiveInSubstitutionDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    NotifyStartDisplayingAsset(result, m_curr_entry_id, m_p_curr_xcon_data->xcon, &m_p_curr_xcon_data->p_item->GetParams()->pos.time_pos);

    StartLiveInSubstEpiloge(p_item, p_action_list, p_out_params, result);

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);

}

void SPLICER::OnlyPrintDoActionListCallback(_in_ ITEM             *p_item,
					    _in_ ITEM_ACTION_LIST *p_action_list,
					    _in_ ITEM_PARAMS      *p_out_params,
					    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OnlyPrintDoActionListCallback");
    XDEBUG_TRACE1_1("started decoder on main when starting subst in main asset=%d",p_item->GetXconnection() );

}

void SPLICER::GetPositionBeforeCompleteActionList(_in_ ITEM             *p_item,
						  _in_ ITEM_ACTION_LIST *p_action_list,
						  _in_ ITEM_PARAMS      *p_out_params,
						  _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPositionBeforeCompleteActionList");
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    MS_ASSERT(MS_STATUS_OK == result);
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    XDEBUG_TRACE1_4("Got Position for notification for xcon=%d, pos=(%ld,%lu), speed for this xcon =%d",
		    p_item->GetXconnection(),
		    MSUTILS::XI64Hi(&p_out_params->pos.time_pos),
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos),
		    p_out_params->speed);


    XI64Set(&p_splicer->m_position_for_notification, &p_out_params->pos.time_pos);

    p_splicer->ValidateAndSetPosition(&p_splicer->m_position_for_notification, &p_out_params->pos.time_pos, p_action_list, p_out_params->speed);
    p_splicer->CompleteDoActionList();
}

void SPLICER::ValidateAndSetPosition(XI64 *p_destination, const XI64 *p_source, ITEM_ACTION_LIST *p_action_list, int speed_of_halted_item)
{
    XDEBUG_DEFINE_FUNC_INFO("ValidateAndSetPosition");

    SPLICER_SWITCH_DATA *p_switch_data_out_of_queried_asset = NULL ;
    XI64                 time_by_polling;
    XBOOL                is_valid_time_by_polling = XFALSE ;
    XBOOL                is_in_polling            = XFALSE ;
    ITEM                *p_item = NULL;
    XI64                 out_of_range_high_limit;

    /* by default the out position is the same as the in position */
    XI64Set(p_destination, p_source);

    if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION_NOT_PLAYING)
    {
	/* if smooth, use polling. otherwise, just take the out point time */
	if ((0 == speed_of_halted_item) || (1000 == speed_of_halted_item))
	{

	    p_switch_data_out_of_queried_asset = GetSpliceDataByFromEntryIdAndSpeedEx(m_get_position_stored_entry_id, speed_of_halted_item);
	    if (NULL == p_switch_data_out_of_queried_asset)
	    {
		XDEBUG_ERR1_0("<SI-9619> Warning: crash averted, this is expected if main MC is currently stopping");
	    }
	    else
	    {
		XDEBUG_TRACE1_5("validating position while not playing, original position=(%ld,%lu), out_time=(%ld,%lu), switch point bitmask=%lu",
				MSUTILS::XI64Hi(p_source),
				MSUTILS::XI64Low(p_source),
				MSUTILS::XI64Hi(&p_switch_data_out_of_queried_asset->switch_point.from_transition_point.pos_time),
				MSUTILS::XI64Low(&p_switch_data_out_of_queried_asset->switch_point.from_transition_point.pos_time),
				p_switch_data_out_of_queried_asset->switch_point.from_transition_point.data_type_bitmask);


		/* if time of out point from the queried asset is defined */
		if (p_switch_data_out_of_queried_asset->switch_point.from_transition_point.data_type_bitmask & SPLICER_TRANSITION_POINT_DATA_TYPE_TIME)
		{
		    p_item = ITEM_MGR::GetItemByXcon(p_switch_data_out_of_queried_asset->switch_point.to_xcon);
		    p_item->GetPollingPosition(&time_by_polling, &is_valid_time_by_polling, &is_in_polling);
		    if (XFALSE == is_in_polling)
		    {
                        XDEBUG_WARN1_4("ITEM position when not injecting is (%ld,%lu), but using "
                                       "switch_point_time=(%ld,%lu) since not polling",
                                       MSUTILS::XI64Hi(p_source),
                                       MSUTILS::XI64Low(p_source),
                                       MSUTILS::XI64Hi(&p_switch_data_out_of_queried_asset->switch_point.from_transition_point.pos_time),
                                       MSUTILS::XI64Low(&p_switch_data_out_of_queried_asset->switch_point.from_transition_point.pos_time));
		        XI64Set(p_destination, &p_switch_data_out_of_queried_asset->switch_point.from_transition_point.pos_time);
		    }
		    else if (XTRUE == is_valid_time_by_polling)
		    {
			XI64Sub(p_destination ,&p_switch_data_out_of_queried_asset->switch_point.from_transition_point.pos_time, &time_by_polling);
			XDEBUG_WARN1_8("position when not playing not in range,switch point=(%ld,%lu) updating to out point original position=(%ld,%lu),time by polling=(%ld,%lu),updated position=(%ld,%lu)",
			           MSUTILS::XI64Hi(&p_switch_data_out_of_queried_asset->switch_point.from_transition_point.pos_time),
			           MSUTILS::XI64Low(&p_switch_data_out_of_queried_asset->switch_point.from_transition_point.pos_time),
			           MSUTILS::XI64Hi(p_source),
			           MSUTILS::XI64Low(p_source),
			           MSUTILS::XI64Hi(&time_by_polling),
			           MSUTILS::XI64Low(&time_by_polling),
			           MSUTILS::XI64Hi(p_destination),
			           MSUTILS::XI64Low(p_destination));

			XI64SetLong(&out_of_range_high_limit, 0, 30000);
			if (XI64Negative(p_destination))
			{
			    XDEBUG_ERR1_0("updated position is negative let set it to 0");
			    XI64SetLong(p_destination, 0, 0);
			}
			if (XI64GE(&time_by_polling,&out_of_range_high_limit))
			{
			    /* we think we are close to a splice point but when we calculate how far away it is we get a large value, implying that there is something wrong with either:
				- Current displayed PTS from drivers
				- PTS in the next switch point
				- We have the wrong switch point
				Symptom would be a backward jump in the playback of approx duration time_by_polling */
			    XDEBUG_ERR1_0("Too big value for the current displayed PTS");
			}
		    }
		    else
		    {
		        /* time is already set to what we got from get position*/
		    }
		} /* end of if time of out point specified in the switch point definition */
	    }
	}
	else
	{
	    p_switch_data_out_of_queried_asset = GetSpliceDataByFromEntryIdAndSpeedEx(m_get_position_stored_entry_id,speed_of_halted_item);
	    if (NULL != p_switch_data_out_of_queried_asset)
	    {
	        XI64Set(p_destination, &GetFromTransDefBySpeedEx(p_switch_data_out_of_queried_asset,speed_of_halted_item)->pos_time);
	        XDEBUG_WARN1_5("position when not playing not in range (Iframe TrickModes),"
	                "updating to out point original position=(%ld,%lu),updated position(from playlist)=(%ld,%lu),speed of halted item=%d",
	                MSUTILS::XI64Hi(p_source),
	                MSUTILS::XI64Low(p_source),
	                MSUTILS::XI64Hi(p_destination),
	                MSUTILS::XI64Low(p_destination),
	                speed_of_halted_item);
	    }
	}
    } /* end of if get speed position not playing*/
} /* END OF FUNCTION */

void SPLICER::GetPositionBeforeCompleteUndoActionList(_in_ ITEM             *p_item,
						      _in_ ITEM_ACTION_LIST *p_action_list,
						      _in_ ITEM_PARAMS      *p_out_params,
						      _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetPositionBeforeCompleteUndoActionList");
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    MS_ASSERT(MS_STATUS_OK == result);
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);
    XDEBUG_TRACE1_3("Got Position for notification for xcon=%d, pos=(%ld,%lu)",
		    p_item->GetXconnection(),
		    MSUTILS::XI64Hi(&p_out_params->pos.time_pos),
		    MSUTILS::XI64Low(&p_out_params->pos.time_pos));

    if (p_splicer->m_main_asset_xcon != p_item->GetXconnection())
    {
	p_item->UnsetBoundaries();
    }
    p_splicer->ValidateAndSetPosition(&p_splicer->m_position_for_notification, &p_out_params->pos.time_pos, p_action_list, p_out_params->speed);
    p_splicer->CompleteUndoActionList();
}

void SPLICER::StartLiveAfterSubstitutionDone (
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->StartLiveAfterSubstitutionDoneHandler(p_item, p_action_list ,p_out_params, result);
}

void SPLICER::StartLiveBeforeSubstitutionDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)

{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->StartLiveBeforeSubstitutionDoneHandler(p_item, p_action_list ,p_out_params, result);
}

void SPLICER::StartLiveInSubstitutionDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->StartLiveInSubstitutionDoneHandler(p_item, p_action_list ,p_out_params, result);
}

void SPLICER::StopVideoDecoderOnMainBeforeCompleteUndoActionListCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->m_complete_undo_action_list_params.p_item_to_run->UndoActionList(&p_splicer->m_complete_undo_action_list_params.action_list,
										p_splicer->m_complete_undo_action_list_params.callback);
}

void SPLICER::CompleteUndoActionList()
{
    XDEBUG_DEFINE_FUNC_INFO("CompleteUndoActionList");
    ITEM                         *p_main_asset_item ;

    XDEBUG_TRACE1_0("IN");
    if (XTRUE == m_complete_undo_action_list_params.should_stop_video_decoder_on_main )
    {
	ITEM_ACTION_LIST stop_video_decoder_action_list ;
	stop_video_decoder_action_list.xcon_type = m_complete_undo_action_list_params.action_list.xcon_type;
	stop_video_decoder_action_list.actions_bit_map =
	    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO |
	    (uint32_t)E_ITEM_LOCAL_PB_ACT_START_DECODING_AUDIO ;

	p_main_asset_item = ITEM_MGR::GetItemByXcon(m_main_asset_xcon);

	p_main_asset_item->UndoActionList(&stop_video_decoder_action_list, StopVideoDecoderOnMainBeforeCompleteUndoActionListCB );
    }
    else
    {
	m_complete_undo_action_list_params.p_item_to_run->UndoActionList(&m_complete_undo_action_list_params.action_list,
									 m_complete_undo_action_list_params.callback);
    }
}

void SPLICER::CompleteDoActionList()
{
    XDEBUG_DEFINE_FUNC_INFO("CompleteDoActionList");
    XDEBUG_TRACE1_0("IN");
    /* make sure that we are not waiting for CB*/
    SPLICER_SWITCH_DATA *p_switch_data_out_of_destination_playlist_entry;
    SPLICER_XCON_DATA   *p_xcon_data_for_doing_actions;

    if (XTRUE == m_complete_do_action_list_params.should_perform_item_switch)
    {
	/* store the position got before completing */
	if (m_complete_do_action_list_params.action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_SET_SPEED)
	{
	    m_item_switch_params.item_params.pos.from_where = MS_REF_POINT_START; /* null is sent for params in the doactionlist so we don't get valid ref point */
	    m_item_switch_params.item_params.pos.type = MS_POSITION_TYPE_BY_TIME;

	    /* Then, what is being viewed actually versus our item? Might be previous item
	       We will perform switch anyway, but may have to switch to prev if that's what is being displayed */
	    m_p_next_xcon_data = GetDisplayedXconData();
	    m_next_entry_id = GetDisplayedEntryId();

            /* Check if the retrived position was for the same entry id that we
             * are going to switch to, i.e. did the display switch occur
             * between retrieving the position and now
             */
            MS_ASSERT(INVALID_ENTRY_ID != m_get_position_stored_entry_id );
            if (m_next_entry_id != m_get_position_stored_entry_id)
            {
                /* Just switched on screen from prev to next entry id */

                /* The following logic assumes this issue will only occur when going from speed 1000 */
                /* Therefore we moved to the next entry in forward direction, so need the start pos  */
                /* of the next entry.                                                                */
                /* If it does occur when using a reverse speed the original speed would need to be   */
                /* stored and used in the logic for getting the position.                            */

                /* Get the switch data for going to entry id */
                SPLICER_SWITCH_DATA* p_switch_data = GetSpliceDataByToEntryId(m_next_entry_id);

                if (NULL != p_switch_data)
                {
                    XI64Set(&m_item_switch_params.item_params.pos.time_pos, &p_switch_data->switch_point.to_transition_point.pos_time);
                    XDEBUG_WARN1_6("Display switched whilst retrieving pos, pos (%d, %lu) retrieved from prev entry id %d now invalid, using next entry id %d pos (%d,%lu)",
                        MSUTILS::XI64Hi(&m_position_for_notification),
                        MSUTILS::XI64Low(&m_position_for_notification),
                        m_get_position_stored_entry_id,
                        m_next_entry_id,
                        MSUTILS::XI64Hi(&m_item_switch_params.item_params.pos.time_pos),
                        MSUTILS::XI64Low(&m_item_switch_params.item_params.pos.time_pos));
                }
                else
                {
                    /* Unexpected that switch data is unavailable, use pos retrieved before as best we can do in situation */
                    XI64Set(&m_item_switch_params.item_params.pos.time_pos, &m_position_for_notification);
                    XDEBUG_ERR1_3("Display switched whilst retrieving position, switch data unavailable for entry id %d, using pos (%d,%lu)",
                        m_get_position_stored_entry_id,
                        MSUTILS::XI64Hi(&m_item_switch_params.item_params.pos.time_pos),
                        MSUTILS::XI64Low(&m_item_switch_params.item_params.pos.time_pos));
                }
            }
            else
            {
                XI64Set(&m_item_switch_params.item_params.pos.time_pos, &m_position_for_notification);
            }

	    m_p_next_xcon_data->p_item->SetParameterSetSpeed();
	    /* we need to set the out point from the destination playlist entry (the entry that we are switching into. */
	    p_switch_data_out_of_destination_playlist_entry = GetSpliceDataByFromEntryIdAndSpeed(m_next_entry_id);
	    if (NULL != p_switch_data_out_of_destination_playlist_entry)
	    {
		m_item_switch_params.action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT;
		CopySwitchOutItemParams(p_switch_data_out_of_destination_playlist_entry,
					&m_item_switch_params.item_params);
	    }
	}
	PerformItemSwitch();
    }
    else
    {
	/*
	   if there are remaining actions call to item to do them otherwise
	   just call to action list done
	*/
	if ( m_complete_do_action_list_params.p_item_to_run != NULL)
	{
	    if (m_complete_do_action_list_params.action_list.actions_bit_map != E_ITEM_LOCAL_PB_ACT_INVALID)
	    {
		p_xcon_data_for_doing_actions = GetXconDataByXcon(m_complete_do_action_list_params.p_item_to_run->GetXconnection());
		m_complete_do_action_list_params.action_list.actions_bit_map &= ~p_xcon_data_for_doing_actions->done_delayed_actions_bit_map ;

		m_complete_do_action_list_params.p_item_to_run->DoActionList(&m_complete_do_action_list_params.action_list,
									     &m_complete_do_action_list_params.params,
									     m_complete_do_action_list_params.callback);
	    }
	    else
	    {
		m_complete_do_action_list_params.p_item_to_run->UpdateParams(&m_complete_do_action_list_params.params);

		m_complete_do_action_list_params.callback(m_complete_do_action_list_params.p_item_to_run,
							  &m_complete_do_action_list_params.action_list,
							  &m_complete_do_action_list_params.params,
							  MS_STATUS_OK);
	    }
	}
	else
	{
	    XDEBUG_WARN1_0("complete do action list was called with null item");
	    m_complete_do_action_list_params.action_list.actions_bit_map = m_currnent_delayed_actions_bit_map ;
	    m_complete_do_action_list_params.callback(ITEM_MGR::GetItemByXcon(m_main_asset_xcon),
						      &m_complete_do_action_list_params.action_list,
						      &m_complete_do_action_list_params.params,
						      MS_STATUS_ERROR);
	}
    }
}

void SPLICER::GetItemAndActionsForGetPosition(ITEM** p_p_item_for_get_position, ITEM_ACTION_LIST *p_get_position_action_list)
{
    XDEBUG_DEFINE_FUNC_INFO("GetItemAndActionsForGetPosition");

    p_get_position_action_list->xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK;

    if (XTRUE == m_is_waiting_for_display_switched_cb)
    {
	MS_ASSERT(NULL != m_p_prev_xcon_data);
	*p_p_item_for_get_position = m_p_prev_xcon_data->p_item;
	p_get_position_action_list->actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION_NOT_PLAYING ;
	m_get_position_stored_entry_id = m_prev_entry_id;
    }
    else
    {
	*p_p_item_for_get_position = m_p_curr_xcon_data->p_item;
	p_get_position_action_list->actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION ;
	m_get_position_stored_entry_id = m_curr_entry_id;
    }
}

SPLICER_XCON_DATA* SPLICER::GetDisplayedXconData(void)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDisplayedXconData");
    SPLICER_XCON_DATA* p_xcon_data = NULL ;

    if (XTRUE == m_is_waiting_for_display_switched_cb)
    {
	MS_ASSERT(NULL != m_p_prev_xcon_data);
	p_xcon_data = m_p_prev_xcon_data;
    }
    else
    {
	p_xcon_data = m_p_curr_xcon_data;
    }
    MS_ASSERT( NULL != p_xcon_data);
    return p_xcon_data;
}

uint32_t SPLICER::GetDisplayedEntryId(void)
{
    XDEBUG_DEFINE_FUNC_INFO("GetDisplayedEntryId");
    uint32_t id = INVALID_ENTRY_ID;
    if (XTRUE == m_is_waiting_for_display_switched_cb)
    {
	MS_ASSERT(INVALID_ENTRY_ID != m_prev_entry_id);
	id = m_prev_entry_id;
    }
    else
    {
	id = m_curr_entry_id;
    }

    return id;
}

void SPLICER::PrepareHandleSetPositionActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback,
    _out_ XBOOL            *p_should_perform_item_switch)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareHandleSetPositionActionList");
    uint32_t            playlist_entry;
    XI64                relative_time ;
    XI64                minimal_time ;
    XI64                zero ;
    SPLICER_XCON_DATA   *p_destination_xcon_data;
    SPLICER_SWITCH_DATA *p_next_transition_switch_point;
    SPLICER_SWITCH_DATA *p_switch_data_out_of_destination_playlist_entry;
    XCONNECTION         xcon;
    /* 1. if the request is for set position on a substituion, perform request as given.
       2. if the request is for set position on the main asset xcon, we find the new playlist id and
       the relative position in the item.

       *If it is the same item, perfrom regular set position + set out point.
       If it is not the same item, notify the caller that item switch is required.

       *ED: we wish to check what happens if we perform item switch in both cases (same item
       and not the same item).
       I the mean time we will perform item switch in both cases.

    */
    *p_item_to_run = p_xcon_data->p_item;
    *p_action_list = p_user_request->u.do_action_list.action_list ;
    *p_item_params = &p_user_request->u.do_action_list.params ;
    *p_callback = ItemActionListDoneSendCB;
    *p_should_perform_item_switch = XFALSE ;

    if (XTRUE == IS_MAIN_ASSET(p_xcon_data->xcon))
    {
	XI64Set(&m_last_position_set,&p_user_request->u.do_action_list.params.pos.time_pos) ;
    }

    if ((XTRUE == IS_MAIN_ASSET(p_xcon_data->xcon)) &&
	(m_p_curr_xcon_data->done_delayed_actions_bit_map != 0))
    {
	XI64SetLong(&minimal_time, 0, 1000);
	XI64SetLong(&zero, 0, 0);
	GetRelativeTimeFromAbsoluteTime(&p_user_request->u.do_action_list.params.pos.time_pos ,&playlist_entry, &xcon, &relative_time);
	p_next_transition_switch_point = GetSpliceDataByFromEntryIdAndSpeed(playlist_entry);
	/* if set position is too close to transition point, move to next asset */
	if (p_next_transition_switch_point != NULL)
	{
	    if (XTRUE == IsAbsoluteFirstArgMinusSecondArgSmallerThanThirdArg(&(GetFromTransDefBySpeed(p_next_transition_switch_point)->pos_time), &relative_time, &minimal_time))
	    {
		if (m_speed >=0)
		{
		    XI64Sub(&relative_time, &(GetFromTransDefBySpeed(p_next_transition_switch_point)->pos_time), &minimal_time) ;
		    if (XI64GR(&zero, &relative_time))
		    {
			XI64Set(&relative_time, &zero);
		    }
		}
		if (m_speed < 0)
		{
		    XI64Add(&relative_time, &(GetFromTransDefBySpeed(p_next_transition_switch_point)->pos_time), &minimal_time) ;
		}
		XDEBUG_TRACE1_3("-MS_SPLICE- set position to close to asset edge, calculate new position in destination asset entry=%d, new_pos=(%ld,%lu)",
				playlist_entry,
				MSUTILS::XI64Hi(&relative_time),
				MSUTILS::XI64Low(&relative_time));
	    }
	}

	p_destination_xcon_data = GetXconDataByXcon(xcon);
	XDEBUG_ASSERT(NULL != p_destination_xcon_data);

	/* as we are going to perform item switch, item to run is not used for anything.*/
	*p_item_to_run = NULL;
	*p_should_perform_item_switch = XTRUE ;
	m_in_api_triggered_item_switch = XTRUE ;
	m_should_ignore_frame_presented_event = XTRUE ;

	/* prepare splicer for item switch  */
	m_next_entry_id = playlist_entry ;
	m_p_next_xcon_data = p_destination_xcon_data ;

	m_item_switch_params.action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK  ;
	m_item_switch_params.action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_POSITION | E_ITEM_LOCAL_PB_ACT_SET_SPEED;
	m_item_switch_params.item_params.params_bit_mask = 0;

	m_item_switch_params.item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_POSITION;
	m_item_switch_params.item_params.pos.from_where = p_user_request->u.do_action_list.params.pos.from_where;
	m_item_switch_params.item_params.pos.type = p_user_request->u.do_action_list.params.pos.type;
	XI64Set(&m_item_switch_params.item_params.pos.time_pos, &relative_time); /*by this we alter the orig. req*/
	/*MSCQ1094157, a set position with switch after explicit "set speed"s was not setting new speed to item switched to, so the older one was used*/
	m_item_switch_params.item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED;
	m_item_switch_params.item_params.speed = m_speed;
	/* we need to set the out point from the destination playlist entry (the entry that we are switching into. */
	p_switch_data_out_of_destination_playlist_entry = GetSpliceDataByFromEntryIdAndSpeed(playlist_entry);
	if (NULL != p_switch_data_out_of_destination_playlist_entry)
	{
	    m_item_switch_params.action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT;
	    CopySwitchOutItemParams(p_switch_data_out_of_destination_playlist_entry, &m_item_switch_params.item_params);
	}
	m_item_switch_params.undo_action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_FLUSH_ALL_BUFFERS; /*we want to flush on Undo*/

        /* If there was a postponed switch because of PAUSED state, then we need to */
        /* force reset es processor as we are undoing current item as part of seek */
        /* The normal UNDO START_PLAY would not reset es processor as esp will be in */
        /* WAIT_SWITCH and it will not know whether we are undoing to switch or seek */
        if(XTRUE == m_injection_complete_in_pause_state)
        {
            m_item_switch_params.undo_action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_FORCE_ESP_RESET;

            /* we no longer want to handle the pended splice as we are changing stategy */
            m_injection_complete_in_pause_state = XFALSE;
        }

	m_item_switch_params.run_target_item_callback = ItemSetPositionAfterItemSwitchActionListDoneSendCB ;
    }
}

void SPLICER::PrepareHandleStartPlayActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback,
    _out_ XBOOL            *p_should_perform_item_switch)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareHandleStartPlayActionList");
    uint32_t            playlist_entry;
    XI64                relative_time ;
    XI64                minimal_time ;
    SPLICER_XCON_DATA   *p_destination_xcon_data;
    SPLICER_XCON_DATA   *p_main_xcon_data;
    SPLICER_SWITCH_DATA *p_switch_data_out_of_destination_playlist_entry;
    XCONNECTION         xcon;
    /*
       If the position in which MS is requested to start play is in the middle of a substitution,
       splicer will perform item switch into the substitution, as we must perform start buffering on the main asset.

       otherwise, continue with default behavior.
    */
    *p_item_to_run = p_xcon_data->p_item;
    *p_action_list = p_user_request->u.do_action_list.action_list ;
    *p_item_params = &p_user_request->u.do_action_list.params ;
    *p_callback = ItemActionListDoneSendCB;
    *p_should_perform_item_switch = XFALSE ;

    if (XTRUE == IS_MAIN_ASSET(p_xcon_data->xcon))
    {
	XI64SetLong(&minimal_time, 0, 1000);
	GetRelativeTimeFromAbsoluteTime(&m_last_position_set,&playlist_entry, &xcon, &relative_time);

	/* Prepare for item switch if */
	/* 1) We need to start running a SUB (not MAIN) asset (or) */
	/* 2) We are currently in SUB but need to start in MAIN */
	/* Otherwise just RUN MAIN */
	if ((xcon != m_main_asset_xcon)
           || ((NULL != m_p_curr_xcon_data)
               && (m_p_curr_xcon_data->xcon != m_main_asset_xcon)))
	{
	    p_main_xcon_data = GetXconDataByXcon(m_main_asset_xcon);
	    p_main_xcon_data->delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_PLAY;

	    p_destination_xcon_data = GetXconDataByXcon(xcon);
	    XDEBUG_ASSERT(NULL != p_destination_xcon_data);

	    /* as we are going to perform item switch, item to run is not used for anything.*/
	    *p_item_to_run = NULL;
	    *p_should_perform_item_switch = XTRUE ;
	    m_in_api_triggered_item_switch = XTRUE ;
	    m_should_ignore_frame_presented_event = XTRUE ;

	    /* prepare splicer for item switch  */
	    m_next_entry_id = playlist_entry ;
	    m_p_next_xcon_data = p_destination_xcon_data ;

	    m_item_switch_params.item_params.params_bit_mask = 0;
	    m_item_switch_params.action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK  ;
	    m_item_switch_params.action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_SPEED | E_ITEM_LOCAL_PB_ACT_SET_POSITION;

	    m_item_switch_params.item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED|E_ITEM_PARAM_TYPE_POSITION;
	    m_item_switch_params.item_params.pos.from_where = MS_REF_POINT_START ;
	    m_item_switch_params.item_params.pos.type = MS_POSITION_TYPE_BY_TIME ;
	    XI64Set(&m_item_switch_params.item_params.pos.time_pos, &relative_time);
	    m_item_switch_params.item_params.speed = m_speed ;

	    /* we need to set the out point from the destination playlist entry (the entry that we are switching into. */
	    p_switch_data_out_of_destination_playlist_entry = GetSpliceDataByFromEntryIdAndSpeed(playlist_entry);
	    if (NULL != p_switch_data_out_of_destination_playlist_entry)
	    {
		m_item_switch_params.action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT;
		CopySwitchOutItemParams(p_switch_data_out_of_destination_playlist_entry, &m_item_switch_params.item_params);
	    }
	    m_item_switch_params.undo_action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_FLUSH_ALL_BUFFERS; /*we want to flush on Undo*/
	    m_item_switch_params.run_target_item_callback = StartPlayWithsubstitutionSwitchRunDoneCB ;
	}
	else
	{
	    if (playlist_entry != INVALID_ENTRY_ID)
	    {
                m_curr_entry_id = playlist_entry;

		p_switch_data_out_of_destination_playlist_entry = GetSpliceDataByFromEntryIdAndSpeed(playlist_entry);
		if (NULL != p_switch_data_out_of_destination_playlist_entry)
		{
                    /* as it may be we get the switch points by reveerse order,  we need to adjust the next entry id */
                    XDEBUG_WARN1_2("before adjusting next entry id=%d and next xcon data=%p",
                                   m_next_entry_id,
                                   m_p_next_xcon_data);

                    m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data_out_of_destination_playlist_entry);
                    m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data_out_of_destination_playlist_entry));

                    XDEBUG_WARN1_2("after adjusting next entry id=%d and next xcon data=%p",
                                   m_next_entry_id,
                                   m_p_next_xcon_data);

		    p_action_list->actions_bit_map |= E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT;
		    CopySwitchOutItemParams(p_switch_data_out_of_destination_playlist_entry, *p_item_params);
		}
	    }
	}
    }
}

XBOOL SPLICER::IsAbsoluteFirstArgMinusSecondArgSmallerThanThirdArg(const XI64* p_first_arg, const XI64* p_second_arg, const XI64* p_third_arg)
{
    XI64 sub_result ;
    XI64 final_result ;
    XBOOL ret_val = XFALSE ;
    XI64 zero;
    /* calculate ABS(first - second) */
    XI64SetLong(&zero,0,0);
    XI64Sub(&sub_result, p_first_arg, p_second_arg);
    if (XI64GR(&zero, &sub_result))
    {
	XI64Sub(&final_result, &zero ,&sub_result);
    }
    else
    {
	XI64Set(&final_result, &sub_result);
    }
    /* find if ABS(first-second) < third */
    if (XI64GR(&final_result,p_third_arg))
    {
	ret_val = XFALSE ;
    }
    else
    {
	ret_val = XTRUE ;
    }
    return ret_val ;
}

void SPLICER::PrepareHandleSetSpeedActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback,
    _out_ XBOOL            *p_should_perform_item_switch)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareHandleSetSpeedActionList");
    /*Initialize out stuff for current item*/
    int32_t old_speed = m_speed;
    *p_action_list = p_user_request->u.do_action_list.action_list ;
    *p_item_params = &p_user_request->u.do_action_list.params ;
    *p_callback = ItemSetSpeedNoFlushActionListDoneSendCB;
    *p_should_perform_item_switch = XFALSE ;

    /* Sanity? Should be called on main */
    MS_ASSERT(IS_MAIN_ASSET(p_xcon_data->xcon));

    *p_item_to_run = m_p_curr_xcon_data->p_item;
    /* store the speed now 	as it will be used in accessors below and in switch*/
    m_speed = p_user_request->u.do_action_list.params.speed;

    XDEBUG_TRACE1_2("m_speed set to %d - m_req_handler_fsm_state %s", m_speed,
        SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));

    /* have to check if main is playing already, if not ("start with non-default speed"),
       then we just pass it on to item, no switch, no apply to ad..
    */
    if (!(p_xcon_data->done_delayed_actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_BUFFERING) &&
	!(p_xcon_data->delayed_actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_BUFFERING))
    {

	*p_item_to_run = p_xcon_data->p_item; /* main as is */
	*p_callback = ItemActionListDoneSendCB; /* as in default */
    }
    else if (m_speed == old_speed)
    {
	p_action_list->actions_bit_map = E_ITEM_LOCAL_PB_ACT_INVALID ;
    }
    else
    {

	if (IsFlushAllNeeded(old_speed, m_speed))
	{
	    *p_should_perform_item_switch = XTRUE;
	    *p_item_to_run = NULL;
	    m_in_api_triggered_item_switch = XTRUE ;
	    m_should_ignore_frame_presented_event = XTRUE ;

	    /*we prepare to switch but don't yet decide which items */
	    /*later on in CompleteDoActionList we'll check boundary and then maybe switch to next item*/

	    m_item_switch_params.item_params.params_bit_mask = 0;
	    m_item_switch_params.action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK  ;
	    m_item_switch_params.item_params.params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_SPEED | E_ITEM_PARAM_TYPE_POSITION;
	    m_item_switch_params.action_list.actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_SPEED | E_ITEM_LOCAL_PB_ACT_SET_POSITION;

	    m_item_switch_params.item_params.speed = p_user_request->u.do_action_list.params.speed;

	    m_item_switch_params.undo_action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_FLUSH_ALL_BUFFERS;

	    /* If there was a postponed switch because of PAUSED state, then we */
	    /* need to force reset es processor as we are changing strategy here */
	    /* The normal UNDO START_PLAY would not reset es processor as esp */
	    /* will be in WAIT_SWITCH and it will not know whether we are switching or changing strategy */
	    if(XTRUE == m_injection_complete_in_pause_state)
	    {
	        m_item_switch_params.undo_action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_FORCE_ESP_RESET;

	        /* we no longer want to handle the pended splice as we are changing stategy */
	        m_injection_complete_in_pause_state = XFALSE;
	    }

	    m_item_switch_params.run_target_item_callback = ItemSetSpeedPositionActionListDoneSendCB;
	}
    }

    /* if we had to postpone an Injection Complete call due to being paused now redo it */
    if ((old_speed == 0) && (m_speed > 0))
    {
        XDEBUG_TRACE1_2("m_speed was 0 now %d - state %s", m_speed,
            SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state));

        if (XTRUE == m_injection_complete_in_pause_state)
        {
            /* RequestHandlerFsm_HandleStartSplicingEvent call in HandleInjectionCompleteEvent will change state to E_SPLICER_REQ_HANDLER_FSM_ST_H ANDLING_REQ_AND_SPLICING */
            m_injection_complete_in_pause_state = XFALSE;
            XDEBUG_WARN1_0("m_injection_complete_in_pause_state true - call HandleInjectionCompleteEvent");
            HandleInjectionComplete(m_p_curr_xcon_data->xcon);
        }
    }
}

void SPLICER::ItemSetSpeedPositionActionListDoneSendCBHandler(_in_ ITEM             *p_item,
							      _in_ ITEM_ACTION_LIST *p_action_list,
							      _in_ ITEM_PARAMS      *p_out_params,
							      _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemSetSpeedPositionActionListDoneSendCBHandler");
    SPLICER *p_splicer;
    XCONNECTION xcon = p_item->GetXconnection();
    SPLICER_SWITCH_DATA          *p_switch_data ;
    SPLICER_REQ_HANDLER_FSM_EVENT event;

    p_splicer = SPLICER_MGR::GetSplicerByXcon(xcon);
    MS_ASSERT(XNULL != p_splicer);
    MS_XERR_AB(XNULL != p_splicer);
    XDEBUG_TRACE1_3("In xcon %d after switch from %d to %d", xcon, m_curr_entry_id, m_next_entry_id);

    m_in_api_triggered_item_switch = XFALSE ;
    m_should_ignore_frame_presented_event = XFALSE ;
    m_is_waiting_for_display_switched_cb = XFALSE;

    /* recalculate prev current and next */

    m_curr_entry_id = m_next_entry_id;
    m_p_curr_xcon_data = m_p_next_xcon_data;
    p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
    if (NULL != p_switch_data)
    {
	m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
	m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));
        m_is_splice_registered = XTRUE ;
    }
    else
    {
	m_next_entry_id = INVALID_ENTRY_ID;
	m_p_next_xcon_data = NULL;
        m_is_splice_registered = XFALSE ;
    }
    p_switch_data = GetSpliceDataByToEntryIdAndSpeed(m_curr_entry_id);
    if (NULL != p_switch_data)
    {
	m_prev_entry_id = GetFromPlaylistIdBySpeed(p_switch_data);
	if (INVALID_ENTRY_ID!=m_prev_entry_id)
	{
	    m_p_prev_xcon_data = GetXconDataByXcon(GetFromXconBySpeed(p_switch_data));
	}
    }
    else
    {
	m_prev_entry_id = INVALID_ENTRY_ID;
	m_p_prev_xcon_data = NULL;
    }

    /* store the done delayed actions */
    StoreDoneDelayedActions(m_p_curr_xcon_data, p_action_list);

    MS_ASSERT(XNULL != m_current_req_action_list_done_cb);
    MS_XERR_AB(XNULL != m_current_req_action_list_done_cb);

    m_p_curr_xcon_data->p_item->UnSetParameterSetSpeed();
    NotifySetSpeed();

    /* the original requested action list to do was set speed.
       Return the correct bitmap.
    */

    p_action_list->actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_SPEED;
    m_current_req_action_list_done_cb(
	p_splicer,
	m_current_req_action_list_done_xcon,
	p_action_list,
	p_out_params,
	result);

    m_current_req_action_list_done_cb = NULL;


XDEBUG_EXIT_POINT:
    /* as the transition done unlock the Q*/
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);
}



void SPLICER::PrepareHandleGetSpeedPositionActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback)
{
    XDEBUG_DEFINE_FUNC_INFO("PrepareHandleGetSpeedPositionActionList");
    ITEM_ACTION_LIST       action_list = p_user_request->u.do_action_list.action_list;

    /* This prepare function should only be called if getting a position on the main asset */
    MS_ASSERT(IS_MAIN_ASSET(p_xcon_data->xcon));

    if (XTRUE == m_is_waiting_for_display_switched_cb)
    {
	*p_item_to_run = m_p_prev_xcon_data->p_item;
	m_get_position_stored_entry_id = m_prev_entry_id;
	*p_action_list = action_list;
	p_action_list->actions_bit_map = E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION_NOT_PLAYING;
    }
    else
    {
	*p_item_to_run = m_p_curr_xcon_data->p_item;
	m_get_position_stored_entry_id = m_curr_entry_id;
	*p_action_list = action_list;
    }

    *p_item_params = &p_user_request->u.do_action_list.params ;
    *p_callback = ItemGetSpeedPositionActionListDoneSendCB ;
}


void SPLICER::DefaultPrepareHandleActionList(
    _in_ SPLICER_REQUEST   *p_user_request,
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _out_ ITEM             **p_item_to_run,
    _out_ ITEM_ACTION_LIST *p_action_list,
    _out_ ITEM_PARAMS      **p_item_params,
    _out_ ITEM_ACTION_LIST_DONE_CB *p_callback)
{
    XDEBUG_DEFINE_FUNC_INFO("DefaultPrepareHandleActionList");
    XDEBUG_TRACE1_0("IN");
    ITEM_ACTION_LIST action_list = p_user_request->u.do_action_list.action_list;

    /* check for delayed actions and if necessary store the delayed actions for later use*/
    CheckAndHandleDoDelayedActions(p_xcon_data, &action_list);

    /* in prepare_video_decoder of substitution remove flush action*/
    if ((XFALSE == (IS_PLAY_MAIN_ASSET(p_user_request->u.do_action_list.xcon)))
	&&(  (action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_PREPARE_VIDEO_DECODER)
	     || (action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_PREPARE_AUDIO_DECODER)))
    {
	action_list.actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS;
    }

    *p_item_params = &p_user_request->u.do_action_list.params ;

    *p_item_to_run = p_xcon_data->p_item ;

    *p_action_list = action_list ;
    *p_callback = ItemActionListDoneSendCB;
}


/*---------------------------------------------------------------------------*/
void SPLICER::CheckAndHandleDoDelayedActions(
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _in_out_ ITEM_ACTION_LIST *p_action_list )
/*!<
  \Description: handles delaying of DO actions for item
  \Parameters:
  \- p_xcon_data : the xcon data of the item
  \- p_action_list : the action list that should be handled
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CheckAndHandleDoDelayedActions");

    MS_ASSERT(E_ITEM_LOCAL_PB_ACT_INVALID == m_currnent_delayed_actions_bit_map);

    if (XTRUE == IS_LIVE_XCON_TYPE( p_xcon_data->xcon))
    {
	if (p_action_list->actions_bit_map & E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE)
	{
	    XDEBUG_TRACE1_0("E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE"
			    "- remove action from action list and store to return in job done");
	    p_action_list->actions_bit_map &= ~E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
	    m_currnent_delayed_actions_bit_map |= E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
	    p_xcon_data->delayed_actions_bit_map |= E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
	}
    }
    else
    {
	if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_BUFFERING )
	{
	    if ( (MS_XCON_TYPE_LOCAL_PLAYBACK != m_main_xcon_type) || (XFALSE == IS_MAIN_ASSET(p_xcon_data->xcon)) )
	    {
		XDEBUG_TRACE1_0("E_ITEM_LOCAL_PB_ACT_START_BUFFERING - delay start buffering");
		/* action should be delayed so store it to return action to client and to the item stored actions */
		p_action_list->actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
		m_currnent_delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
		p_xcon_data->delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
	    }
	}


	if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY)
	{
	    if ( (MS_XCON_TYPE_LOCAL_PLAYBACK != m_main_xcon_type) || (XFALSE == IS_MAIN_ASSET(p_xcon_data->xcon)) )
	    {
		XDEBUG_TRACE1_0("E_ITEM_LOCAL_PB_ACT_START_PLAY"
				"- remove action from action list and store to return in job done");
		/* action should be delayed so store it to return action to client and to the item stored actions */
		p_action_list->actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_PLAY;
		m_currnent_delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_PLAY;
		p_xcon_data->delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_PLAY;
	    } /* end if playback is not the main asset of this is a substitution connection*/
	} /* end if START PLAY was requested */
    } /* end of "else" is playback */
} /* end of function */


/*---------------------------------------------------------------------------*/
void SPLICER::StoreDoneDelayedActions(_in_ SPLICER_XCON_DATA	*p_xcon_data,
				      _in_ ITEM_ACTION_LIST	*p_action_list)
/*!<
  \Description: store delayed actions that were done for the given item
  \Parameters:
  \- p_xcon_data : the xcon data of the item
  \- p_action_list : the action list that should be handled
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StoreDoneDelayedActions");

    if (p_action_list->xcon_type == MS_XCON_TYPE_LOCAL_LIVE)
    {
	if (p_action_list->actions_bit_map & E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE )
	{
	    XDEBUG_TRACE1_0("E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE"
			    "- done store for next switch");
	    /* a delayed action was done store it for the next switch */
	    p_xcon_data->done_delayed_actions_bit_map |= E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
	    p_xcon_data->delayed_actions_bit_map &= ~E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
	}
    }
    else
    {
	if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_BUFFERING )
	{
	    XDEBUG_TRACE1_0("E_ITEM_LOCAL_PB_ACT_START_BUFFERING"
			    "- done store for next switch");
	    /* a delayed action was done store it for the next switch */
	    p_xcon_data->done_delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
	    p_xcon_data->delayed_actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
	}

	if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY)
	{
	    XDEBUG_TRACE1_0("E_ITEM_LOCAL_PB_ACT_START_PLAY"
			    "- done store for next switch");
	    /* a delayed action was done store it for the next switch */
	    p_xcon_data->done_delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_PLAY;
	    p_xcon_data->delayed_actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_PLAY;
	}
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::StoreUndoneDelayedActions(_in_ SPLICER_XCON_DATA	*p_xcon_data,
                                      _in_ ITEM_ACTION_LIST     *p_action_list)
/*!<
  \Description: store delayed actions that were undone for the given item
  \Parameters:
  \- p_xcon_data : the xcon data of the item
  \- p_action_list : the action list that should be handled
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StoreDoneDelayedActions");

    if(p_action_list->xcon_type == MS_XCON_TYPE_LOCAL_LIVE)
    {
        if(p_action_list->actions_bit_map & E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE)
        {
            /* a done_delayed action was undone store it for the next switch */
            p_xcon_data->done_delayed_actions_bit_map &= ~E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
            p_xcon_data->delayed_actions_bit_map |= E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
            XDEBUG_TRACE1_2("xcon 0x%X: RUN_LOCAL_LIVE undone store as delayed = %s", p_xcon_data->xcon,
                        ITEM::ItemActionBitmapToString(p_xcon_data->p_item->GetXconType(),
                                                        p_xcon_data->delayed_actions_bit_map));
            XDEBUG_TRACE1_2("xcon 0x%X: done_delayed = %s", p_xcon_data->xcon,
                        ITEM::ItemActionBitmapToString(p_xcon_data->p_item->GetXconType(),
                                                        p_xcon_data->done_delayed_actions_bit_map));
        }
    }
    else if(p_action_list->xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK)
    {
        if(p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_BUFFERING )
        {
            /* a done_delayed action was undone store it for the next switch */
            p_xcon_data->done_delayed_actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
            p_xcon_data->delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
            XDEBUG_TRACE1_2("xcon 0x%X: START_BUFFERING undone store as delayed = %s", p_xcon_data->xcon,
                        ITEM::ItemActionBitmapToString(p_xcon_data->p_item->GetXconType(),
                                                        p_xcon_data->delayed_actions_bit_map));
            XDEBUG_TRACE1_2("xcon 0x%X: done_delayed = %s", p_xcon_data->xcon,
                        ITEM::ItemActionBitmapToString(p_xcon_data->p_item->GetXconType(),
                                                        p_xcon_data->done_delayed_actions_bit_map));
        }

        if(p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY)
        {
            /* a done_delayed action was undone store it for the next switch */
            p_xcon_data->done_delayed_actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_PLAY;
            p_xcon_data->delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_PLAY;
            XDEBUG_TRACE1_2("xcon 0x%X: START_PLAY undone store as delayed = %s", p_xcon_data->xcon,
                        ITEM::ItemActionBitmapToString(p_xcon_data->p_item->GetXconType(),
                                                        p_xcon_data->delayed_actions_bit_map));
            XDEBUG_TRACE1_2("xcon 0x%X: done_delayed = %s", p_xcon_data->xcon,
                        ITEM::ItemActionBitmapToString(p_xcon_data->p_item->GetXconType(),
                                                        p_xcon_data->done_delayed_actions_bit_map));
        }
    }
    else
    {
        XDEBUG_WARN1_2("xcon 0x%X: unhandle xcon type %d", p_xcon_data->xcon, p_action_list->xcon_type);
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::CalculateAndNotifyOffsetFromMainAsset(SPLICER_SWITCH_DATA *p_switch_data, XCONNECTION last_xcon_that_was_offset_set)
/*!<
  \Description: Notifies MPM about a new offset from main
  \Parameters:
  \- p_this : Pointer to this splicer
  \- p_switch_data : Pointer to the switch definition data
  \Returns: void
  \*---------------------------------------------------------------------------*/
{
    XI64 offset ;
    XI64SetLong(&offset, 0,0);
    XCONNECTION xcon_to_notify = m_main_asset_xcon ;
    if (NULL != p_switch_data)
    {
	if (!IS_MAIN_ASSET(GetToXconBySpeed(p_switch_data)))
	{
	    XI64Sub(&offset, &p_switch_data->switch_point.main_transition_point.pts, &p_switch_data->switch_point.to_transition_point.pts);
	    xcon_to_notify = p_switch_data->switch_point.to_xcon ;
	}
    }
    else
    {
	xcon_to_notify = last_xcon_that_was_offset_set ;
    }

    /* we must only notify on xcon's that are not the main asset. */

    if (!IS_MAIN_ASSET(xcon_to_notify))
    {
	CDISERVER_NotifyMPMOffsetFromMainAsset(xcon_to_notify, offset, NULL, NULL);
    }
    return ;
}

void SPLICER::ItemGetSpeedPositionActionListDoneSendCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    /* This function is only called if get speed position was called on
       the main asset xcon.
    */
    XDEBUG_DEFINE_FUNC_INFO("ItemGetSpeedPositionActionListDoneSendCB");
    XCONNECTION xcon =            p_item->GetXconnection();
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    XI64                          validated_position;

    /* make sure we got a time position result, and that we look at the position from the start of the stream */
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(MS_POSITION_TYPE_BY_TIME == p_out_params->pos.type);

    /* if we are not getting the speed position on the main asset,
       we have a relative position. Now we have to see what is the
       absolute postition.
    */
    ValidateAndSetPosition(&validated_position, &p_out_params->pos.time_pos, p_action_list, p_out_params->speed);
    XI64Set(&p_out_params->pos.time_pos, &validated_position);

    if (XFALSE == IS_MAIN_ASSET(xcon))
    {
	MS_ASSERT(INVALID_ENTRY_ID != m_get_position_stored_entry_id );
	GetAbsoluteTimeFromRelativeTime( &p_out_params->pos.time_pos , m_get_position_stored_entry_id, &p_out_params->pos.time_pos);
    }

    MS_ASSERT(XNULL != m_current_req_action_list_done_cb);
    MS_XERR_AB(XNULL != m_current_req_action_list_done_cb);

    m_current_req_action_list_done_cb(
	this,
	m_current_req_action_list_done_xcon,
	p_action_list,
	p_out_params,
	result);

    m_current_req_action_list_done_cb = NULL;
    m_get_position_stored_entry_id = INVALID_ENTRY_ID;
XDEBUG_EXIT_POINT:
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);
}

void SPLICER::ItemSetSpeedNoFlushActionListDoneSendCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemSetSpeedNoFlushActionListDoneSendCBHandler");

    SPLICER_REQ_HANDLER_FSM_EVENT event;
    SPLICER_XCON_DATA	*p_xcon_data;

    p_xcon_data = GetXconDataByXcon(m_main_asset_xcon);

    if ((p_xcon_data->done_delayed_actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY) ||
	(p_xcon_data->delayed_actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY))
    {
	NotifySetSpeed(); /*no splice done, no switch data parameter*/
    }

    MS_ASSERT(XNULL != m_current_req_action_list_done_cb);
    MS_XERR_AB(XNULL != m_current_req_action_list_done_cb);

    m_current_req_action_list_done_cb(
	this,
	m_main_asset_xcon,
	p_action_list,
	p_out_params,
	result);

    m_current_req_action_list_done_cb = NULL;

XDEBUG_EXIT_POINT:

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);
}

void SPLICER::StartPlayWithsubstitutionSwitchRunDoneCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("StartPlayWithsubstitutionSwitchRunDoneCBHandler");
    SPLICER_REQ_HANDLER_FSM_EVENT  event;
    SPLICER_XCON_DATA	          *p_xcon_data;
    SPLICER_SWITCH_DATA           *p_switch_data ;
    XCONNECTION			   xcon = p_item->GetXconnection();

    m_in_api_triggered_item_switch = XFALSE ;
    m_should_ignore_frame_presented_event = XFALSE ;

    p_xcon_data = GetXconDataByXcon(xcon);
    if (XNULL == p_xcon_data)
    {
	MS_ASSERT_ZERO("xcon not found in splicer");
	MS_XERR_AB(XNULL != p_xcon_data);
    }

    StoreDoneDelayedActions(p_xcon_data, p_action_list);

    if (m_currnent_delayed_actions_bit_map != E_ITEM_LOCAL_PB_ACT_INVALID)
    {
	XDEBUG_TRACE1_0("add the delayed actions to the return action list");
	p_action_list->actions_bit_map |= m_currnent_delayed_actions_bit_map;

	m_currnent_delayed_actions_bit_map = E_ITEM_LOCAL_PB_ACT_INVALID;
    }

    m_curr_entry_id = m_next_entry_id;
    m_p_curr_xcon_data = m_p_next_xcon_data;
    m_is_splice_registered = XFALSE;

    NotifyStartDisplayingAsset(result, m_curr_entry_id, m_p_curr_xcon_data->xcon, &p_item->GetParams()->pos.time_pos);
    /* if we need to set the next entry data, do this now. */

    if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT)
    {
	p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
	if (NULL != p_switch_data)
	{
	    m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
	    m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));
	    m_is_splice_registered = XTRUE ;
	}
	else
	{
	    m_next_entry_id = INVALID_ENTRY_ID;
	    m_p_next_xcon_data = NULL;
	    m_is_splice_registered = XFALSE ;
	}
    }

    MS_ASSERT(XNULL != m_current_req_action_list_done_cb);
    MS_XERR_AB(XNULL != m_current_req_action_list_done_cb);

    m_current_req_action_list_done_cb(
	this,
	m_current_req_action_list_done_xcon,
	p_action_list,
	p_out_params,
	result);

    m_current_req_action_list_done_cb = NULL;



XDEBUG_EXIT_POINT:
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);
}



void SPLICER::ItemActionListDoneSendCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemActionListDoneSendCBHandler");
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    SPLICER_XCON_DATA	*p_xcon_data;
    SPLICER_SWITCH_DATA             *p_switch_data ;
    XBOOL				is_req_complete = XTRUE;
    XCONNECTION			 xcon = p_item->GetXconnection();
    p_xcon_data = GetXconDataByXcon( xcon);
    if (XNULL == p_xcon_data)
    {
	MS_ASSERT_ZERO("xcon not found in splicer");
	MS_XERR_AB(XNULL != p_xcon_data);
    }

    StoreDoneDelayedActions(p_xcon_data, p_action_list);

    if (m_currnent_delayed_actions_bit_map != E_ITEM_LOCAL_PB_ACT_INVALID)
    {
	XDEBUG_TRACE1_0("add the delayed actions to the return action list");
	p_action_list->actions_bit_map |= m_currnent_delayed_actions_bit_map;

	m_currnent_delayed_actions_bit_map = E_ITEM_LOCAL_PB_ACT_INVALID;
    }

    /*
       If we are in start live in substituion scenario, and we just "finished" running the substitution asset,
       we start the handling of the decision making of starting live with substitution
    */

    if ((XTRUE == m_is_in_start_live_in_substitution) &&
	(p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY))
    {
	is_req_complete = XFALSE;
	m_is_in_start_live_in_substitution = XFALSE;
	ExecuteStartLiveInSubstitution();
    }
    else
    {

	/*
	  We make an assumption here that start play will be called on an item
	  only if it is main, or as part of a splice (which is not relevant here).
	*/

	if ((XTRUE == IS_MAIN_ASSET(m_current_req_action_list_done_xcon)) &&
	    ((p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY) ||(p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_DECODING_VIDEO) ))
	{
	    NotifyStartDisplayingAsset(result, m_curr_entry_id, m_p_curr_xcon_data->xcon, &p_item->GetParams()->pos.time_pos);
	    /* if we need to set the next entry data, do this now. */

	    if (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_SET_OUT_POINT)
	    {
		p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
		if (NULL != p_switch_data)
		{
		    m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
		    m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));
		    m_is_splice_registered = XTRUE ;
		}
		else
		{
		    m_next_entry_id = INVALID_ENTRY_ID;
		    m_p_next_xcon_data = NULL;
		    m_is_splice_registered = XFALSE ;
		}
	    }

	}

	MS_ASSERT(XNULL != m_current_req_action_list_done_cb);
	MS_XERR_AB(XNULL != m_current_req_action_list_done_cb);

	m_current_req_action_list_done_cb(
	    this,
	    m_current_req_action_list_done_xcon,
	    p_action_list,
	    p_out_params,
	    result);

	m_current_req_action_list_done_cb = NULL;

	/* check if need to register for splice*/
	if ((m_is_splice_registered == XFALSE) &&
	    ((p_action_list->xcon_type == MS_XCON_TYPE_LOCAL_PLAYBACK) &&
	     (p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY)) &&
	    ((m_next_entry_id != INVALID_ENTRY_ID) &&
	     (xcon == m_p_next_xcon_data->xcon)))
	{
	    SetOutPoint();
	    is_req_complete = XFALSE;
	}
    }

XDEBUG_EXIT_POINT:
    /* if set out point called request will complete on its CB*/
    if (XTRUE == is_req_complete)
    {
	event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm( &event);
    }
}


void SPLICER::ItemSetOutPointDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemSetOutPointDoneHandler");
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    SPLICER_XCON_DATA	*p_xcon_data;
    XCONNECTION			 xcon = p_item->GetXconnection();

    m_is_splice_registered = XTRUE;
    XDEBUG_TRACE1_1("Set out point done for xcon=%d",
		    xcon);

    p_xcon_data = GetXconDataByXcon( xcon);
    if (XNULL == p_xcon_data)
    {
	MS_ASSERT_ZERO("xcon not found in splicer");
	MS_XERR_AB(XNULL != p_xcon_data);

    }

    StoreDoneDelayedActions(p_xcon_data, p_action_list);

XDEBUG_EXIT_POINT:
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);
}


void SPLICER::ItemSetOutPointOnCurrentAdDoneHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemSetOutPointOnCurrentAdDoneHandler");

    m_is_splice_registered = XTRUE;
    XDEBUG_TRACE1_0("Set out point done");
}

/*---------------------------------------------------------------------------*/
void SPLICER::StopSubstitutionWhenLiveIsMainAsset(SPLICER_XCON_DATA *p_xcon_data, const ITEM_ACTION_LIST* p_action_list_to_perform)
/*!<
  \Description: handle add item to splicer request
  \Parameters:
  \- p_xcon_data : The xcon data of the connection to stop
  \- p_action_list_to_perform : The action list to perform on the xcon
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("StopSubstitutionWhenLiveIsMainAsset");

    if ((XTRUE == m_is_waiting_for_display_switched_cb) &&
	(m_p_prev_xcon_data != NULL ) &&
	(m_p_prev_xcon_data->xcon == p_xcon_data->xcon))
    {
	ITEM_ACTION_LIST get_position_action_list;

	XDEBUG_TRACE1_0("Ad in Live was stopped while not injecting, but displaying");
	m_should_ignore_frame_presented_event = XTRUE ;
	get_position_action_list.xcon_type = p_action_list_to_perform->xcon_type;
	get_position_action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION_NOT_PLAYING ;
	m_get_position_stored_entry_id = m_prev_entry_id;

	m_stop_sub_in_live_params.stop_request_action_list = *p_action_list_to_perform;
	m_stop_sub_in_live_params.stop_request_xcon = p_xcon_data->xcon;
	m_stop_sub_in_live_params.stopped_entry_id = m_prev_entry_id;

	p_xcon_data->p_item->DoActionList(&get_position_action_list,
					  NULL,
					  GetPositionBeforeStopSubstitutionNotifyOnlyCB);
    }
    else if (XTRUE == XBOOLIFY(p_xcon_data->xcon == m_p_curr_xcon_data->xcon))
    {
	m_should_ignore_frame_presented_event = XTRUE;
	m_in_api_triggered_item_switch = XTRUE ;

	m_stop_sub_in_live_params.stop_request_action_list = *p_action_list_to_perform;
	m_stop_sub_in_live_params.stop_request_xcon = p_xcon_data->xcon;
	m_stop_sub_in_live_params.stopped_entry_id = m_curr_entry_id;

        /* If we have not yet displayed the STOPPING asset, then just stop it without
           sending STOP_DISPLAYING_ASSET since we have not sent a SPLICE for it. */
        if (XTRUE == m_is_waiting_for_display_switched_cb)
        {
            XDEBUG_TRACE1_0("-MS_SPLICE- Ad in Live was stopped while injecting but "
                            "not yet displayed - actually stopping");
            p_xcon_data->p_item->UndoActionList(p_action_list_to_perform,
                                                StopSubstitutionWhenLiveIsMainAssetCB);
        }
        else
        {
	    ITEM_ACTION_LIST get_position_action_list;

	    XDEBUG_TRACE1_0("Ad in Live was stopped while injecting and displaying");
	    get_position_action_list.xcon_type = p_action_list_to_perform->xcon_type;
	    get_position_action_list.actions_bit_map = (uint32_t)E_ITEM_LOCAL_PB_ACT_GET_SPEED_POSITION;

	    p_xcon_data->p_item->DoActionList(&get_position_action_list,
					      NULL,
					      GetPositionBeforeStopSubstitutionWhenLiveIsMainAssetCB);
        }
    }
    else
    {
	/*
	   if there are remaining actions call to item to do them otherwise
	   just call to action list done
	*/
	XDEBUG_TRACE1_0("Ad in Live was stopped while not injecting and not displaying");
	if (p_action_list_to_perform->actions_bit_map != E_ITEM_LOCAL_PB_ACT_INVALID)
	{
	    p_xcon_data->p_item->UndoActionList(p_action_list_to_perform,
						ItemActionListUndoneSendCB);
	}
	else
	{
	    ITEM_ACTION_LIST action_list = *p_action_list_to_perform;
	    action_list.actions_bit_map = m_currnent_delayed_actions_bit_map ;
	    ItemActionListUndoneSendCB(p_xcon_data->p_item,
				       &action_list,
				       MS_STATUS_OK);
	}
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::HandleSplicerRequestUndoActionList(_in_ const SPLICER_REQUEST  *p_user_request)
/*!<
  \Description: handle add item to splicer request
  \Parameters:
  \- p_user_request : Pointer to the user request to execute.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSplicerRequestUndoActionList");
    XCONNECTION                   xcon_to_undo = p_user_request->u.undo_action_list.xcon;
    SPLICER_XCON_DATA	*p_xcon_data;
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    MS_STATUS			ms_status = MS_STATUS_OK;
    ITEM_ACTION_LIST	action_list = p_user_request->u.undo_action_list.action_list;

    XDEBUG_TRACE1_2("xcon=%d, undo_action_list.actions_bit_map = %s",
                xcon_to_undo, ITEM::ItemActionListToString(&action_list));

    /* make sure that we are not waiting for CB*/
    MS_ASSERT(XNULL == m_current_req_action_list_undone_cb);
    /* save the CB function to return when ITEM is back action list done*/
    m_current_req_action_list_undone_cb = p_user_request->u.undo_action_list.callback;
    m_current_req_action_list_undone_xcon = p_user_request->u.undo_action_list.xcon ;

    /*
      In case playback in the main asset, and a stop request came, we must stop the current running
      item.
    */
    if ((XTRUE == IS_MAIN_ASSET(p_user_request->u.undo_action_list.xcon)) &&
	(XFALSE == IS_LIVE_XCON_TYPE(m_main_asset_xcon)) &&
	(action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY))
    {
	ITEM_ACTION_LIST get_position_action_list;
	ITEM *p_item_for_get_position;

        m_is_switch_stop = XTRUE;

	if (m_polling_for_main_asset_EOF_state == POLLING_MAIN_ASSET_EOF_STATE_POLLING)
	{
	    m_polling_for_main_asset_EOF_state = POLLING_MAIN_ASSET_EOF_STATE_IDLE ;
	    if (m_timer_polling_main_asset_EOF.IsSet())
	    {
		m_timer_polling_main_asset_EOF.Cancel();
	    }
	}

	/* do not change splicer data memebers due to events from lower level. */
	m_should_ignore_frame_presented_event = XTRUE ;
	m_in_api_triggered_item_switch = XTRUE ;

	/* prepare the undo operation on the current xcon data */
	CheckAndHandleUndoDelayedActions(m_p_curr_xcon_data, &action_list);
	/* save the information for finishing the undo action list operation */
	m_complete_undo_action_list_params.p_item_to_run = m_p_curr_xcon_data->p_item;
	if (XTRUE == IS_MAIN_ASSET( m_p_curr_xcon_data->xcon ))
	{
	    m_complete_undo_action_list_params.should_stop_video_decoder_on_main = XFALSE ;
	}
	else
	{
	    m_complete_undo_action_list_params.should_stop_video_decoder_on_main = XTRUE ;
	}
	m_complete_undo_action_list_params.action_list = action_list ;

        /* If we are doing STOP to apply AUDIO change, some platforms (ST) need an ESP RESET */
        /* in order to clear discontinuity_offset applied previously so we force a RESET always. */
        /* Note: It is possible to have a non-zero discontinuity_offset even if we are in MAIN */
        /* if we started PLAYBACK inside an SUB with no splice discontinuity injected. This can */
        /* happen when doing LIVE PAUSE inside SUB or doing SEEK from MAIN into middle of SUB */
        /* Note: We do not perform this inside esp.cpp as part of MS_JOB_ID_UNREGISTER_ESP_EVENTS to */
        /* not impact SET_POSITION/SPEED_CHANGE scenarios and LIVE_VIEWING. In LIVE_VIEWING, calling */
        /* MPM as part of MSM_SPLICER_SubstitutionEnd will FAIL since LIVE MC already gets destroyed. */
        m_complete_undo_action_list_params.action_list.actions_bit_map |= E_ITEM_LOCAL_PB_ACT_FORCE_ESP_RESET;
        /* we no longer want to handle the pended splice as we are resetting */
        m_injection_complete_in_pause_state = XFALSE;

	m_complete_undo_action_list_params.callback = ItemActionListUndoneSendCB;

	/* get the position of the current displayed asset */
	/* make sure that are actions to perform - this must be true, as the current injected must be asked to stop only if
	   not already stopped.
	*/
	MS_ASSERT(action_list.actions_bit_map != E_ITEM_LOCAL_PB_ACT_INVALID);
	GetItemAndActionsForGetPosition(&p_item_for_get_position,&get_position_action_list);
	p_item_for_get_position->DoActionList(&get_position_action_list, NULL, GetPositionBeforeCompleteUndoActionList);
    }
    else
    {
	p_xcon_data = GetXconDataByXcon(xcon_to_undo);
	if (XNULL == p_xcon_data)
	{
	    ms_status = MS_STATUS_ERROR;
	    MS_ASSERT_ZERO("xcon not found in splicer");
	    MS_XERR_AB(XNULL != p_xcon_data);

	}
	/* if we have delayed actions that were not done yet remove it from the list */
	CheckAndHandleUndoDelayedActions( p_xcon_data, &action_list);

	/* in undo of prepare_video_decoder of playback main asset add flush action*/
	if (!(IS_PLAY_MAIN_ASSET(xcon_to_undo)))
	{
	    action_list.actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_FLUSH_BUFFERS;
	}

	m_current_req_action_list_undone_xcon = p_user_request->u.undo_action_list.xcon ;
	/* Media streamer is not envolved in live. Therefore, there is no sequence to call
	   Media streamer when there is a Live exception (for example, signal loss).
	   This is why, if we get a stop request when we are in the middle of a substitution,
	   we "select source" to the the main asset (Live). We assume that if this stop came in a
	   channel change sequence (stop request can come in a channel change as well as during
	   signal loss), the main asset was already stopped.

	   If the stopped asset is also displayed, we also need to report the MS client
	   about the position in which it stopped.
	*/

	if ((XFALSE == IS_MAIN_ASSET( p_user_request->u.undo_action_list.xcon)) &&
	    (XTRUE == IS_LIVE_XCON_TYPE( m_main_asset_xcon)) &&
	    (p_user_request->u.undo_action_list.action_list.actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY))
	{
	    StopSubstitutionWhenLiveIsMainAsset(p_xcon_data, &action_list);
	}
	else
	{
	    /*
	       if there are remaining actions call to item to do them otherwise
	       just call to action list done
	    */
	    if (action_list.actions_bit_map != E_ITEM_LOCAL_PB_ACT_INVALID)
	    {
		p_xcon_data->p_item->UndoActionList(
		    &action_list,
		    ItemActionListUndoneSendCB);
	    }
	    else
	    {
		action_list.actions_bit_map = m_currnent_delayed_actions_bit_map ;
		ItemActionListUndoneSendCB(p_xcon_data->p_item,
					   &action_list,
					   MS_STATUS_OK);
	    }
	}
    }

XDEBUG_EXIT_POINT:
    /* fire the event only in case of error, otherwise it will be sent in the CB*/
    if(MS_STATUS_OK != ms_status)
    {
	event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
	RequestHandlerFsm( &event);
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::StopSubstitutionWhenLiveIsMainAssetCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("StopSubstitutionWhenLiveIsMainAssetCBHandler");
    ITEM_PARAMS                  main_asset_item_params;
    ITEM_ACTION_LIST             main_asset_action_list ;
    ITEM                         *p_main_asset_item ;

    /* get splicer by the xcon of the given item */
    XDEBUG_TRACE1_2("-MS_SPLICE- Stop of xcon=%d done, going back to live xcon=%d",
		    p_item->GetXconnection(), m_main_asset_xcon);


    MS_ASSERT(MS_XCON_TYPE_LOCAL_LIVE == m_main_xcon_type);

    /* EDinur @hack we keep the delayed action list in here, as we need to keep it somewhere */
    if (m_currnent_delayed_actions_bit_map != E_ITEM_LOCAL_PB_ACT_INVALID)
    {
	m_currnent_delayed_actions_bit_map |= p_action_list->actions_bit_map ;
    }
    else
    {
	m_currnent_delayed_actions_bit_map = p_action_list->actions_bit_map ;
    }
    /* this is the end of the hack */

    p_main_asset_item = ITEM_MGR::GetItemByXcon(m_main_asset_xcon);
    main_asset_action_list.xcon_type = MS_XCON_TYPE_LOCAL_LIVE ;
    main_asset_action_list.actions_bit_map = E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE ;

    main_asset_item_params.params_bit_mask = 0;
    /* get pids and enconding from the current item, so it will be used with the
       live item.
    */
    GetPlaybackPidsAndEncoding(p_item, &main_asset_item_params);

    p_main_asset_item->DoActionList(
	&main_asset_action_list,
	&main_asset_item_params,
	StartLiveAfterSusbsitutionStopCB);
}


/*---------------------------------------------------------------------------*/
void SPLICER::GetPositionBeforeStopSubstitutionWhenLiveIsMainAssetCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPositionBeforeStopSubstitutionWhenLiveIsMainAsset");
    XCONNECTION                           xcon_of_get_position_item = p_item->GetXconnection();
    XCONNECTION                           report_xcon;
    uint32_t                              report_entry_id;
    SPLICER_XCON_DATA                     *p_xcon_data;
    ITEM_ACTION_LIST                      action_list = m_stop_sub_in_live_params.stop_request_action_list;
    XI64                                  validated_position ;

    MS_ASSERT(MS_STATUS_OK == result);
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);

    ValidateAndSetPosition(&validated_position, &p_out_params->pos.time_pos, p_action_list, p_out_params->speed);
    XI64Set(&p_out_params->pos.time_pos, &validated_position);
    if (m_is_waiting_for_display_switched_cb && (XFALSE==IS_MAIN_ASSET(m_p_prev_xcon_data->xcon)))
    {
	report_xcon = m_p_prev_xcon_data->xcon;
	report_entry_id = m_prev_entry_id;
	XDEBUG_TRACE1_2("Reporting on previous (displayed) entry id: %d xcon: %d",
			report_entry_id, report_xcon);
    }
    else
    {
	report_xcon = m_p_curr_xcon_data->xcon;
	report_entry_id = m_curr_entry_id;
	MS_ASSERT(report_xcon==xcon_of_get_position_item);
	xcon_of_get_position_item = report_xcon; /*use it so we get no warnings in release*/
	XDEBUG_TRACE1_2("Reporting on current (injected) entry id: %d xcon: %d",
			report_entry_id, report_xcon);
    }
    MS_ASSERT(m_stop_sub_in_live_params.stopped_entry_id==report_entry_id);

    NotifyStopDisplayingAsset(result, report_entry_id,
			      report_xcon, &p_out_params->pos.time_pos);

    /* after we notify about the position where the ad was stopped, the splicer can be in one of two states:
       1. There was a change in injected asset
       2. There was no change in injected asset

       To simplify, we act as if we only now got the stop displaying asset.
    */
    p_xcon_data = GetXconDataByXcon(m_stop_sub_in_live_params.stop_request_xcon);

    XDEBUG_TRACE1_0("-MS_SPLICE- Ad in Live was stopped while injecting - actually stopping");
    p_xcon_data->p_item->UndoActionList(&action_list,
					StopSubstitutionWhenLiveIsMainAssetCB);
}


/*---------------------------------------------------------------------------*/
void SPLICER::GetPositionBeforeStopSubstitutionNotifyOnlyCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("GetPositionBeforeStopSubstitutionNotifyOnlyCBHandler");
    SPLICER_XCON_DATA                     *p_xcon_data;
    ITEM_ACTION_LIST                      action_list = m_stop_sub_in_live_params.stop_request_action_list;
    XI64                                  validated_position ;

    MS_ASSERT(MS_STATUS_OK == result);
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);
    MS_ASSERT( p_item->GetXconnection() == m_p_prev_xcon_data->xcon);

    ValidateAndSetPosition(&validated_position, &p_out_params->pos.time_pos, p_action_list, p_out_params->speed);
    XI64Set(&p_out_params->pos.time_pos, &validated_position);
    XDEBUG_TRACE1_2("Reporting on previous (displayed) entry id: %d xcon: %d",
		    m_prev_entry_id,
		    m_p_prev_xcon_data->xcon);

    NotifyStopDisplayingAsset(result, m_prev_entry_id,
			      m_p_prev_xcon_data->xcon, &p_out_params->pos.time_pos);

    /* after we notify about the position where the ad was stopped, the splicer can be in one of two states:
       1. There was a change in injected asset
       2. There was no change in injected asset

       To simplify, we act as if we only now got the stop displaying asset.
    */
    p_xcon_data = GetXconDataByXcon(m_stop_sub_in_live_params.stop_request_xcon);

    XDEBUG_TRACE1_0("-MS_SPLICE- Ad in Live was stopped while displayed");
    p_xcon_data->p_item->UndoActionList(&action_list,
					ItemActionListUndoneSendCB);
}
/*---------------------------------------------------------------------------*/
void SPLICER::StartLiveAfterSusbsitutionStopCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("StartLiveAfterSusbsitutionStopCBHandler");
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    XCONNECTION			  xcon = p_item->GetXconnection();
    ITEM_ACTION_LIST              notified_action_list;
    SPLICER_XCON_DATA             *p_xcon_data;

    XDEBUG_TRACE1_0("-MS_SPLICE- finished start live action list, notifying caller");

    p_xcon_data = GetXconDataByXcon( xcon);
    StoreDoneDelayedActions(p_xcon_data, p_action_list);

    /* As we returned to live we need to set the offset back to zero. */
    CalculateAndNotifyOffsetFromMainAsset(NULL, m_p_curr_xcon_data->xcon);

    /* clean splicer playlist pointers */
    m_prev_entry_id = INVALID_ENTRY_ID;
    m_p_prev_xcon_data = NULL;
    m_curr_entry_id = INVALID_ENTRY_ID;
    m_p_curr_xcon_data = GetXconDataByXcon(m_main_asset_xcon);
    m_next_entry_id = INVALID_ENTRY_ID;
    m_p_next_xcon_data = NULL;

    m_should_ignore_frame_presented_event = XFALSE;
    m_in_api_triggered_item_switch = XFALSE ;
    m_is_waiting_for_display_switched_cb = XFALSE;

    MS_ASSERT(XNULL != m_current_req_action_list_undone_cb);
    if (XNULL != m_current_req_action_list_undone_cb)
    {
	notified_action_list.xcon_type = MS_XCON_TYPE_LOCAL_PLAYBACK ;
	notified_action_list.actions_bit_map = m_currnent_delayed_actions_bit_map ;
	m_current_req_action_list_undone_cb(
	    this,
	    m_current_req_action_list_undone_xcon,
	    &notified_action_list,
	    MS_STATUS_OK);
	m_current_req_action_list_undone_cb = NULL;
	m_currnent_delayed_actions_bit_map = E_ITEM_LOCAL_PB_ACT_INVALID;
    }

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);

}

void SPLICER::ItemSetMainPBPosCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemSetMainPBPosCBHandler");
    if (result == MS_STATUS_OK)
    {
	XDEBUG_TRACE1_0("Informed MDI of MAIN \"playback\" position");
    }
    else
    {
	XDEBUG_ERR1_1("Failed to inform MDI of MAIN \"playback\" position. "
		      "status=%d",
		      result);
    }
}

/*---------------------------------------------------------------------------*/
void SPLICER::CheckAndHandleUndoDelayedActions(
    _in_ SPLICER_XCON_DATA *p_xcon_data,
    _in_out_ ITEM_ACTION_LIST *p_action_list )
/*!<
  \Description: handles delaying of UNDO actions for item
  \Parameters:
  \- p_xcon_data : the xcon data of the item
  \- p_action_list : the action list that should be handled
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("CheckAndHandleUndoDelayedActions");

    /*
       check if we need to delay the delayed actions for this xcon
       if the action is still delayed in splicer no need to call item to undo it
       so just store it for later use, it is done seperatlly for live and playback
    */
    if (XTRUE == IS_LIVE_XCON_TYPE( p_xcon_data->xcon))
    {
	if ((p_action_list->actions_bit_map & E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE) &&
	    (p_xcon_data->delayed_actions_bit_map & E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE))
	{
	    XDEBUG_TRACE1_0("E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE- was delayed remove from action list and store for CB");
	    p_action_list->actions_bit_map &= ~E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
	    p_xcon_data->delayed_actions_bit_map &= ~E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
	    m_currnent_delayed_actions_bit_map |= E_ITEM_LOCAL_LIVE_ACT_RUN_LOCAL_LIVE;
	}
    }
    else
    {
	if ((p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_BUFFERING) &&
	    (p_xcon_data->delayed_actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_BUFFERING))
	{
	    XDEBUG_TRACE1_0("E_ITEM_LOCAL_PB_ACT_START_BUFFERING- was delayed remove from action list and store for CB");
	    p_action_list->actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
	    p_xcon_data->delayed_actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
	    m_currnent_delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_BUFFERING;
	}

	if ((p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY ) &&
	    (p_xcon_data->delayed_actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY))
	{
	    XDEBUG_TRACE1_0("E_ITEM_LOCAL_PB_ACT_START_PLAY - was delayed remove form action list and store for CB");
	    p_action_list->actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_PLAY;
	    p_xcon_data->delayed_actions_bit_map &= ~E_ITEM_LOCAL_PB_ACT_START_PLAY;
	    m_currnent_delayed_actions_bit_map |= E_ITEM_LOCAL_PB_ACT_START_PLAY;
	}
    }
}


void SPLICER::ItemActionListUndoneSendCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)

{
    XDEBUG_DEFINE_FUNC_INFO("ItemActionListUndoneSendCBHandler");
    SPLICER_REQ_HANDLER_FSM_EVENT  event;
    XCONNECTION                    xcon = p_item->GetXconnection();
    SPLICER_XCON_DATA             *p_xcon_data;
    SPLICER_ACTION_LIST_UNDONE_CB  cur_req_action_list_undone_cb;
    XCONNECTION                    cur_req_action_list_undone_xcon;

    if ((XTRUE == IS_PLAY_MAIN_ASSET(m_main_asset_xcon)) &&
	(p_action_list->actions_bit_map & E_ITEM_LOCAL_PB_ACT_START_PLAY) &&
	(m_current_req_action_list_undone_xcon == m_main_asset_xcon))
    {
	p_xcon_data = GetDisplayedXconData();
	if (NULL != p_xcon_data)
	{
	    NotifyStopDisplayingAsset(result, GetDisplayedEntryId(), p_xcon_data->xcon, &m_position_for_notification);

	    m_should_ignore_frame_presented_event = XFALSE ;
	    m_in_api_triggered_item_switch = XFALSE ;
            m_is_switch_stop                      = XFALSE;
	}
	else
	{
	    XDEBUG_ERR1_0("current displayed xcon data is null");
	}
    }

    p_xcon_data = GetXconDataByXcon(xcon);

    if(xcon != m_current_req_action_list_undone_xcon)
    {
        /* If there is an UNDO START_PLAY request on MAIN while SUB is */
        /* current_xcon, we undo START_PLAY on SUB. So in that case, */
        /* Store the delayed actions which are undone for next switch */
        StoreUndoneDelayedActions(p_xcon_data, p_action_list);
    }
    else
    {
        /* remove all actions from the done delayed and the delayed*/
        p_xcon_data->done_delayed_actions_bit_map &= ~p_action_list->actions_bit_map ;
        p_xcon_data->delayed_actions_bit_map &= ~m_currnent_delayed_actions_bit_map ;
    }

    if (m_currnent_delayed_actions_bit_map != E_ITEM_LOCAL_PB_ACT_INVALID)
    {
	XDEBUG_TRACE1_0("add the delayed actions to the return action list");
	p_action_list->actions_bit_map |= m_currnent_delayed_actions_bit_map;
	m_currnent_delayed_actions_bit_map = E_ITEM_LOCAL_PB_ACT_INVALID;
    }

    /* store the undone callback, send REQ_COMPLETE and then trigger the callback.
     * This is because the callback may trigger destruction of the SPLICER from MS_MOR
     * and this could mean calling RequestHandlerFsm after destroying SPLICER.
     * Note that SESSION class follow similar model to handle this case.
     */
    MS_ASSERT(XNULL != m_current_req_action_list_undone_cb);
    cur_req_action_list_undone_cb = m_current_req_action_list_undone_cb;
    cur_req_action_list_undone_xcon = m_current_req_action_list_undone_xcon;
    m_current_req_action_list_undone_cb = NULL;

    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);

    if (XNULL != cur_req_action_list_undone_cb)
    {
        XDEBUG_TRACE1_2("xcon %u, notify undone for action_list %s",
                        cur_req_action_list_undone_xcon,
                        ITEM::ItemActionListToString(p_action_list));
        cur_req_action_list_undone_cb(this,
                                      cur_req_action_list_undone_xcon,
                                      p_action_list,
                                      result);
    }
}

void SPLICER::SwitchStopDoneCBHandler(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)

{
    XDEBUG_DEFINE_FUNC_INFO("SwitchStopDoneCBHandler");
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
    XCONNECTION			 xcon = p_item->GetXconnection();
#endif

    MS_ASSERT(m_p_curr_xcon_data->xcon == xcon);

    XDEBUG_TRACE1_2("-MS_SPLICE- Stop of xcon=%d done, running next item=%d",
		    xcon, m_p_next_xcon_data->xcon);

    /* delete the done delayed actions as we undone them now*/
    m_p_curr_xcon_data->done_delayed_actions_bit_map = 0;
    /* store the delayed action for close/switch */
    m_p_curr_xcon_data->delayed_actions_bit_map |= (p_action_list->actions_bit_map & ~m_item_switch_params.undo_action_list.actions_bit_map);

    /* clear the undo list, so performing the next undo operation will not include these actions*/
    m_item_switch_params.undo_action_list.actions_bit_map = 0;

    m_item_switch_params.action_list.actions_bit_map |= m_p_next_xcon_data->delayed_actions_bit_map;

    m_is_switch_stop = XFALSE;

    if ((XFALSE == IS_LIVE_XCON_TYPE(m_main_asset_xcon)) &&
	(m_p_next_xcon_data->xcon != m_main_asset_xcon))
    {
	if (m_speed >=0)
	{
	    SetUpperBoundaryIfNeededAndCompleteSwitch();
	}
	else
	{
	    SetLowerBoundaryIfNeededAndCompleteSwitch();
	}
    }
    else
    {
	m_p_next_xcon_data->p_item->DoActionList(&m_item_switch_params.action_list,
						 &m_item_switch_params.item_params,
						 m_item_switch_params.run_target_item_callback);
    }

    return;
}

void SPLICER::SetUpperBoundaryIfNeededAndCompleteSwitch()
{
    XDEBUG_DEFINE_FUNC_INFO("SetUpperBoundaryIfNeededAndCompleteSwitch");
    SPLICER_XCON_DATA* main_xcon_data = GetXconDataByXcon(m_main_asset_xcon);

    XDEBUG_TRACE1_0("-MS_SPLICE- getting EOF edge");
    main_xcon_data->p_item->GetEdgeTime(GetEofTimeFromMainAssetCB, this);
}

void SPLICER::SetLowerBoundaryIfNeededAndCompleteSwitch()
{
    XDEBUG_DEFINE_FUNC_INFO("SetLowerBoundaryIfNeededAndCompleteSwitch");
    SPLICER_XCON_DATA* main_xcon_data = GetXconDataByXcon(m_main_asset_xcon);

    XDEBUG_TRACE1_0("-MS_SPLICE- getting BOF edge");
    main_xcon_data->p_item->GetEdgeTime(GetBofTimeFromMainAssetCB, this);
}

void SPLICER::GetBofEofTimeFromMainAssetCBHandler(_in_  MS_STATUS ms_status,
						  _in_  XI64 mdi_time_pos)
{
    XDEBUG_DEFINE_FUNC_INFO("GetBofEofTimeFromMainAssetCBHandler");
    uint32_t            playlist_entry;
    XI64                relative_time ;
    XI64                time_pos;
    XCONNECTION         xcon;
    SPLICER_XCON_DATA  *p_xcon_data;
    uint32_t            ad_playlist_entry = m_curr_entry_id ;

    XDEBUG_ASSERT(ms_status == MS_STATUS_OK);
    XI64SetLong(&time_pos,0,200);
    XI64Add(&time_pos,&time_pos,&mdi_time_pos);

    XDEBUG_TRACE1_4("-MS_SPLICE- mdi_time_pos=(%ld,%lu), time_pos=(%ld,%lu)",
		    MSUTILS::XI64Hi(&mdi_time_pos),
		    MSUTILS::XI64Low(&mdi_time_pos),
		    MSUTILS::XI64Hi(&time_pos),
		    MSUTILS::XI64Low(&time_pos)
	);

    if ( (XTRUE == m_eof_bof_poll_timer_ticked) &&
	 (POLLING_MAIN_ASSET_EOF_STATE_IDLE == m_polling_for_main_asset_EOF_state) )
    {
	XDEBUG_TRACE1_0("-MS_SPLICE- polling was canceled between get edge info and current function. ");
	m_eof_bof_poll_timer_ticked = XFALSE ;
    }
    else
    {
	if (POLLING_MAIN_ASSET_EOF_STATE_IDLE == m_polling_for_main_asset_EOF_state)
	{
	    ad_playlist_entry = m_next_entry_id;
	}

	GetRelativeTimeFromAbsoluteTime(&time_pos ,&playlist_entry, &xcon, &relative_time);

	if (playlist_entry == ad_playlist_entry)
	{
	    if (m_speed >= 0)
	    {
		XDEBUG_TRACE1_2("-MS_SPLICE- main asset end time inside ad display time, relative time=(%ld,%lu)",
				MSUTILS::XI64Hi(&relative_time),
				MSUTILS::XI64Low(&relative_time)) ;

	    }
	    else
	    {
		XDEBUG_TRACE1_2("-MS_SPLICE- main asset bof time inside ad display time, relative time=(%ld,%lu)",
				MSUTILS::XI64Hi(&relative_time),
				MSUTILS::XI64Low(&relative_time)) ;
	    }


	    XDEBUG_TRACE1_2("-MS_SPLICE- relative time after safety margin=(%ld,%lu)",
			    MSUTILS::XI64Hi(&relative_time),
			    MSUTILS::XI64Low(&relative_time)) ;

	    p_xcon_data = GetXconDataByXcon(xcon);
	    p_xcon_data->p_item->GetPacketTime(&relative_time, GetTimeAndPacketForAdCB);
	}
	else
	{
	    XDEBUG_TRACE1_0("-MS_SPLICE- main asset edge time not inside ad display time");

	    if (m_polling_for_main_asset_EOF_state == POLLING_MAIN_ASSET_EOF_STATE_POLLING)
	    {
		m_eof_bof_poll_timer_ticked = XFALSE ;

		m_polling_for_main_asset_EOF_state = POLLING_MAIN_ASSET_EOF_STATE_IDLE ;
		if (m_timer_polling_main_asset_EOF.IsSet())
		{
		    m_timer_polling_main_asset_EOF.Cancel();
		}

		m_p_curr_xcon_data->p_item->UnsetBoundaries();
		SetOutPointOnCurrentAd();
	    }
	    else
	    {
		m_p_next_xcon_data->p_item->DoActionList(&m_item_switch_params.action_list,
							 &m_item_switch_params.item_params,
							 m_item_switch_params.run_target_item_callback);
	    }
	}
    }
}

void SPLICER::GetTimeAndPacketForAdCBHandler(XI64 time_pos,
					     XI64 packet_pos)
{
    XDEBUG_DEFINE_FUNC_INFO("GetTimeAndPacketForAdCBHandler");
    XBOOL do_action_list = XTRUE ;
    SPLICER_XCON_DATA* ad_xcon_data;

    XDEBUG_TRACE1_4("-MS_SPLICE- relative time of edge=(%ld,%lu), packet=(%ld,%lu)",
		    MSUTILS::XI64Hi(&time_pos),
		    MSUTILS::XI64Low(&time_pos),
		    MSUTILS::XI64Hi(&packet_pos),
		    MSUTILS::XI64Low(&packet_pos)) ;

    if ( (XTRUE == m_eof_bof_poll_timer_ticked) &&
	 (POLLING_MAIN_ASSET_EOF_STATE_IDLE == m_polling_for_main_asset_EOF_state) )
    {
	XDEBUG_TRACE1_0("-MS_SPLICE- polling was canceled between get edge info and current function. ");
    }
    else
    {
	if (POLLING_MAIN_ASSET_EOF_STATE_IDLE == m_polling_for_main_asset_EOF_state)
	{
	    ad_xcon_data = m_p_next_xcon_data;
	}
	else
	{
	    XDEBUG_ASSERT(POLLING_MAIN_ASSET_EOF_STATE_POLLING == m_polling_for_main_asset_EOF_state);
	    ad_xcon_data = m_p_curr_xcon_data;
	}

	if (m_speed >= 0)
	{
	    ad_xcon_data->p_item->SetUpperVirtualBoundary(time_pos, packet_pos);
	    m_timer_polling_main_asset_EOF.Set(MS_TIMER_POLLING_MAIN_ASSET_INTERVAL);
	    if (POLLING_MAIN_ASSET_EOF_STATE_IDLE == m_polling_for_main_asset_EOF_state)
	    {
		m_polling_for_main_asset_EOF_state = POLLING_MAIN_ASSET_EOF_STATE_POLLING;
	    }
	    else
	    {
		do_action_list = XFALSE ; /* if splicer got to this function during polling, do not perform the action list */
	    }
	}
	else
	{
	    ad_xcon_data->p_item->SetLowerVirtualBoundary(time_pos, packet_pos);
	}

	if (XTRUE == do_action_list)
	{
	    /* if we set a virtual boudnary on an item, we need to remove the out point for the item.*/
	    m_p_next_xcon_data->p_item->DoActionList(&m_item_switch_params.action_list,
						     &m_item_switch_params.item_params,
						     m_item_switch_params.run_target_item_callback);
	}
    }
    m_eof_bof_poll_timer_ticked = XFALSE ;
}

void SPLICER::HandlePollEOFOnMainAssetEvent(TIMER_EVENT event, void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePollEOFOnMainAssetEvent");
    SPLICER *p_splicer = (SPLICER*) p_timer_owner;

    if (E_TIMER_EVENT_TICKED == event)
    {
	if (POLLING_MAIN_ASSET_EOF_STATE_POLLING == p_splicer->m_polling_for_main_asset_EOF_state)
	{
	    if (p_splicer->m_speed >=0)
	    {
		p_splicer->m_eof_bof_poll_timer_ticked = XTRUE ;
		p_splicer->SetUpperBoundaryIfNeededAndCompleteSwitch();
	    }
	    else
	    {
		MS_ASSERT_ZERO("should not poll when speed is negative");
	    }
	}
    }
}

void SPLICER::SwitchRunDoneCBHandler(_in_ ITEM             *p_item,
				     _in_ ITEM_ACTION_LIST *p_action_list,
				     _in_ ITEM_PARAMS      *p_out_params,
				     _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("SwitchRunDoneCBHandler");
    SPLICER_REQ_HANDLER_FSM_EVENT event;
    SPLICER_SWITCH_DATA           *p_switch_data;
    XDEBUG_TRACE1_2("-MS_SPLICE- performed switch from id=%d to id=%d",
		    m_curr_entry_id,
		    m_next_entry_id);
    m_prev_entry_id = m_curr_entry_id;
    m_p_prev_xcon_data = m_p_curr_xcon_data;
    m_curr_entry_id = m_next_entry_id;
    m_p_curr_xcon_data = m_p_next_xcon_data;
    m_is_splice_registered = XFALSE;

    /*
       mark that we are waiting for switched CB to raise to the client on display time
       this flag can be used for set speed to identify the case that we are displaying a different item
       than the current
    */
    m_is_waiting_for_display_switched_cb = XTRUE;

    p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);

    StoreDoneDelayedActions(m_p_curr_xcon_data, p_action_list);

    if (NULL != p_switch_data)
    {
	m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
	m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));
	m_is_splice_registered = XTRUE ;
    }
    else
    {
	/* there is no next switch just reset the data in this*/
	m_next_entry_id = INVALID_ENTRY_ID;
	m_p_next_xcon_data = NULL;
	m_is_splice_registered = XFALSE ;
    }

    /* as the transition done unlock the Q*/
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm( &event);
}

void SPLICER::ItemSetPositionAfterItemSwitchActionListDoneSendCBHandler(_in_ ITEM             *p_item,
									_in_ ITEM_ACTION_LIST *p_action_list,
									_in_ ITEM_PARAMS      *p_out_params,
									_in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemSetPositionAfterItemSwitchActionListDoneSendCB");
    SPLICER_SWITCH_DATA                   *p_switch_data ;
    SPLICER_REQ_HANDLER_FSM_EVENT         event;

    /* notify about the set position, before updating splicer data members*/
    NotifySetPosition(result, &m_position_for_notification , &p_out_params->pos.time_pos, m_curr_entry_id, m_next_entry_id, m_p_curr_xcon_data->xcon, m_p_next_xcon_data->xcon);
    /* reset waiting for display switch */
    m_is_waiting_for_display_switched_cb = XFALSE ;
    /* recalculate prev current and next */
    m_curr_entry_id = m_next_entry_id;
    m_p_curr_xcon_data = m_p_next_xcon_data;
    p_switch_data = GetSpliceDataByFromEntryIdAndSpeed(m_curr_entry_id);
    if (NULL != p_switch_data)
    {
	m_next_entry_id = GetToPlaylistIdBySpeed(p_switch_data);
	m_p_next_xcon_data = GetXconDataByXcon(GetToXconBySpeed(p_switch_data));
        m_is_splice_registered = XTRUE ;
    }
    else
    {
	m_next_entry_id = INVALID_ENTRY_ID;
	m_p_next_xcon_data = NULL;
        m_is_splice_registered = XFALSE ;
    }
    p_switch_data = GetSpliceDataByToEntryIdAndSpeed(m_curr_entry_id);
    if (NULL != p_switch_data)
    {
	m_prev_entry_id = GetFromPlaylistIdBySpeed(p_switch_data);
	m_p_prev_xcon_data = GetXconDataByXcon(GetFromXconBySpeed(p_switch_data));
    }
    else
    {
	m_prev_entry_id = INVALID_ENTRY_ID;
	m_p_prev_xcon_data = NULL;
    }

    /* store the done delayed actions */
    StoreDoneDelayedActions(m_p_curr_xcon_data, p_action_list);

    MS_ASSERT(XNULL != m_current_req_action_list_done_cb);
    MS_XERR_AB(XNULL != m_current_req_action_list_done_cb);

    /* the original requested action list to do was set position.
       Return the correct bitmap.
    */

    p_action_list->actions_bit_map = E_ITEM_LOCAL_PB_ACT_SET_POSITION ;
    if (IS_MAIN_ASSET(m_current_req_action_list_done_xcon) && !IS_MAIN_ASSET(m_p_curr_xcon_data->xcon))
    {
	/*we might have to alter the parameters: if we switched into ad by request on main,
	  the position in p_out_params is now of the ad.
	*/
	XI64 abs_pos;
	GetAbsoluteTimeFromRelativeTime(&p_out_params->pos.time_pos, m_curr_entry_id, &abs_pos);
	XI64Set(&p_out_params->pos.time_pos, &abs_pos);
	XDEBUG_TRACE1_2("Restored reported position set: %ld,%lu",
			MSUTILS::XI64Hi(&p_out_params->pos.time_pos),
			MSUTILS::XI64Low(&p_out_params->pos.time_pos));

    }
    m_current_req_action_list_done_cb(
	this,
	m_current_req_action_list_done_xcon,
	p_action_list,
	p_out_params,
	result);

    m_current_req_action_list_done_cb = NULL;

    /* Mark that the switch that was triggered by set position has ended
     */

    m_in_api_triggered_item_switch = XFALSE ;
    m_should_ignore_frame_presented_event = XFALSE ;

    /* this part of code is to notify VRM that a "splice" has occurred as a result of the set position.
     */
    /* make sure we got the position by time */
    MS_ASSERT(p_out_params->params_bit_mask & (uint32_t)E_ITEM_PARAM_TYPE_POSITION);
    MS_ASSERT(p_out_params->pos.type == MS_POSITION_TYPE_BY_TIME);


XDEBUG_EXIT_POINT:
    /* as the transition done unlock the Q*/
    event.type = E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE;
    RequestHandlerFsm(&event);
}

/**
 * @brief Callback for handling Item events
 * @param p_item item on which the event has occurred
 * @param p_event the event which occurred
 */
void SPLICER::ItemEventCallbackHandler(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("ItemEventCallback");
    XCONNECTION			 xcon = p_item->GetXconnection();
    SPLICER_XCON_DATA	*p_xcon_data;
    XBOOL                should_raise_cb = XTRUE;

    p_xcon_data = GetXconDataByXcon(xcon);
    MS_ASSERT(XNULL != p_xcon_data);
    MS_XERR_AB(XNULL != p_xcon_data);

    MS_ASSERT((p_event->type > E_ITEM_EVENT_TYPE_INVALID) &&
	      (p_event->type < E_ITEM_EVENT_TYPE_LAST));

    switch (p_event->type)
    {
	case E_ITEM_EVENT_TYPE_INJECTION_COMPLETED:
	    HandleInjectionCompleteEvent( xcon);
	    should_raise_cb = XFALSE;
	    break;

	case E_ITEM_EVENT_TYPE_PTS_SEEN:
	    HandleFramePresentedEvent(xcon, p_event->u.error.status);
	    should_raise_cb = XFALSE;
	    break;
	case E_ITEM_EVENT_TYPE_OUT_PTS_TIMEOUT:
    	    HandleOutInPtsTimeoutEvent( xcon, MS_STATUS_OUT_PTS_TIMEOUT);
	    should_raise_cb = XFALSE;
	    break;

	case E_ITEM_EVENT_TYPE_IN_PTS_TIMEOUT:
	    HandleOutInPtsTimeoutEvent( xcon, MS_STATUS_IN_PTS_TIMEOUT);
	    should_raise_cb = XFALSE;
	    break;

	case E_ITEM_EVENT_TYPE_EDGE_REACHED:
	    if(!IS_MAIN_ASSET( xcon))
	    {
		XDEBUG_TRACE1_2("-MS_SPLICE- Edge reached while displaying ad,main xcon=%d, ad xcon=%d, ",
				m_main_asset_xcon,
				xcon);
		xcon = m_main_asset_xcon;
	    }
	    break;
	case E_ITEM_EVENT_TYPE_INITIAL_BUFFERING_COMPLETE:
	case E_ITEM_EVENT_TYPE_ERROR:
	case E_ITEM_EVENT_TYPE_NET_SRC_EVENT:
	case E_ITEM_EVENT_TYPE_PTS_TO_NPT_EVENT:
	case E_ITEM_EVENT_TYPE_PMT:
	case E_ITEM_EVENT_TYPE_POSITION_PROGRESSED:
	case E_ITEM_EVENT_TYPE_BYTES_PROGRESSED:
	    break;
	case E_ITEM_EVENT_TYPE_ECM:
	case E_ITEM_EVENT_TYPE_SIGNAL_LOCKED:
	case E_ITEM_EVENT_TYPE_SIGNAL_UNLOCKED:
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_ACQUISITION_FAILURE:
	case E_ITEM_EVENT_TYPE_ABR_POSITION_EXPIRED:
	case E_ITEM_EVENT_TYPE_ABR_DIAGNOSTIC:
	case E_ITEM_EVENT_TYPE_IP_STREAMING_SERVICE_FAILURE:
	case E_ITEM_EVENT_TYPE_ABR_EARLY_POSITION_NOTICE:
	case E_ITEM_EVENT_TYPE_ABR_SEGMENTED_DOWNLOAD_FAILURE:
	case E_ITEM_EVENT_TYPE_DECODER_STARVATION:
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION:
	case E_ITEM_EVENT_TYPE_NETWORK_STARVATION_RECOVERD:
	case E_ITEM_EVENT_TYPE_UNDERFLOW:
	case E_ITEM_EVENT_TYPE_UNDERFLOW_RECOVERED:
	case E_ITEM_EVENT_TYPE_SRC_REACHED_EDGE_OF_FILE:
	case E_ITEM_EVENT_TYPE_NON_TS_STREAM_COMPONENTS:
	case E_ITEM_EVENT_TYPE_RUN_TIMER_EXPIRED:
	case E_ITEM_EVENT_TYPE_ABR_POINTER_FILE_CORRUPT:
	case E_ITEM_EVENT_TYPE_ABR_POINTER_DOWNLOAD_NO_CONNECTION:
	case E_ITEM_EVENT_TYPE_TOB_DATA_ARRIVED:
	case E_ITEM_EVENT_TYPE_STEAMING_INACTIVITY:
	case E_ITEM_EVENT_TYPE_TRANSITION_FINISHED:
	case E_ITEM_EVENT_TYPE_SET_EOF_STATUS:
	case E_ITEM_EVENT_TYPE_INVALID:
	case E_ITEM_EVENT_TYPE_LAST:
	    MS_ASSERT_ZERO("Invalid event type");
	    break;
    }
    /*todo we need to filter these notification during splicing and raise only what relevant
      on the item raised it or main asset
    */
    if (should_raise_cb == XTRUE)
    {
	p_xcon_data->splicer_item_event_callback(this, p_item, xcon, p_event);
    }
XDEBUG_EXIT_POINT:
    return;
}

SPLICER_XCON_DATA *SPLICER::GetXconDataByXcon(_in_ XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("GetXconDataByXcon");
    SPLICER_XCON_DATA	*p_temp=NULL;
    int i;

    for (i=0; i< MaxXconDataArray; i++)
    {
	if (xcon == m_xcon_data_array[i].xcon)
	{
	    p_temp =&(m_xcon_data_array[i]);
	    break;
	}
    }
    XDEBUG_TRACE2_4("xcon=%d data found at [%d] p_xcon_data=%p, p_temp=%p", xcon,i, &(m_xcon_data_array[i]), p_temp);
    return p_temp;
}

SPLICER_XCON_DATA *SPLICER::AllocateXconData()
{
    XDEBUG_DEFINE_FUNC_INFO("AllocateXconData");
    SPLICER_XCON_DATA	*p_xcon_data;

    p_xcon_data = GetXconDataByXcon( XCONNECTION_INVALID);

    MS_ASSERT(XNULL != p_xcon_data);

    return p_xcon_data;
}


void SPLICER::InitXconData(SPLICER_XCON_DATA	*p_splicer_xcon_data)
{
    memset(p_splicer_xcon_data, 0, sizeof(SPLICER_XCON_DATA));
}

/*---------------------------------------------------------------------------*/
MS_STATUS SPLICER::LoadConfiguration(void)
/*!<
  \Description: Loads global params from the configuration manager
  \Temporal Properties: Synchronous, Long
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS            ms_status = MS_STATUS_ERROR;

    /* load MaxSplicers */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MAX_SUBSTITUTED_PLAYBACKS",
					       &MaxSubstitutedPlaybacks);
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    MaxXconDataArray = MaxSubstitutedPlaybacks + 1; /* add one for main asset*/
    MaxSwitchDefsArray = MaxSubstitutedPlaybacks * 2;
    XDEBUG_TRACE1_2("MaxSubstitutedPlaybacks=%d. set MaxXconDataArray=%d",
		    MaxSubstitutedPlaybacks,
		    MaxXconDataArray);

    /* load MaxSplicers */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxSplicers",
					       &MaxSplicers);

    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxSplicers >= 0);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
XULONG SPLICER::XconDataBufferSize(void)
/*!<
  \Description: returns the size (in bytes) of the buffer which is sotring the
  array of xcon data.
  \Returns: the size (in bytes) of the xcon data buffer (the SIZE not the length)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("XconDataBufferSize");

    MS_ASSERT(MaxXconDataArray >= 0);

    /* array length is MaxItems+1 because of static_list implementation */
    return (MaxXconDataArray * sizeof(SPLICER_XCON_DATA));
}

/*---------------------------------------------------------------------------*/
XULONG SPLICER::SwitchDefBufferSize(void)
/*!<
  \Description: returns the size (in bytes) of the buffer which is storing the
  array of switch def's.
  \Returns: the size (in bytes) of the xcon data buffer (the SIZE not the length)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SwitchDefBufferSize");

    MS_ASSERT(MaxSwitchDefsArray >= 0);

    /* array length is MaxItems+1 because of static_list implementation */
    return (MaxSwitchDefsArray * sizeof(SPLICER_SWITCH_DATA));
}

/*---------------------------------------------------------------------------*/
void SPLICER::RemoveSwitchDefByXcon(_in_ XCONNECTION xcon)
{
    int i;
    SPLICER_SWITCH_DATA* p_switch_data ;
    uint32_t from_asset_id = INVALID_ENTRY_ID;
    XCONNECTION from_xcon = -1;
    uint32_t to_asset_id = INVALID_ENTRY_ID;
    XCONNECTION to_xcon = -1;

    for (i=0; i < MaxSwitchDefsArray; i++)
    {
	if (	(m_switch_data_array[i].in_use == XTRUE)
		&&	(	(m_switch_data_array[i].switch_point.from_xcon == xcon)
				|| (m_switch_data_array[i].switch_point.to_xcon == xcon))
	    )
	{
	    if (m_switch_data_array[i].switch_point.from_xcon == xcon)
	    {
		to_asset_id = m_switch_data_array[i].switch_point.to_playlist_entry_id ;
		to_xcon = m_switch_data_array[i].switch_point.to_xcon ;
	    }
	    else
	    {
		from_asset_id = m_switch_data_array[i].switch_point.from_playlist_entry_id;
		from_xcon = m_switch_data_array[i].switch_point.from_xcon ;
	    }

	    m_switch_data_array[i].in_use = XFALSE;
	    memset(&(m_switch_data_array[i]), 0, sizeof(SPLICER_SWITCH_DATA));
	}
    }

    p_switch_data = GetSpliceDataByToEntryId(from_asset_id);
    if ((NULL != p_switch_data) &&
        (from_xcon != m_main_asset_xcon))
    {
	AddFakePointsIfNeeded(&p_switch_data->switch_point);
    }

    p_switch_data = GetSpliceDataByFromEntryId(to_asset_id);
    if ((NULL != p_switch_data) &&
	(to_xcon != m_main_asset_xcon))
    {
	AddFakePointsIfNeeded(&p_switch_data->switch_point);
    }

}

/*---------------------------------------------------------------------------*/
void SPLICER::GetPlaybackPidsAndEncoding(ITEM			*p_item,
					 ITEM_PARAMS		*p_item_params)
/*!<
  \Description:  get the pids and the encoding type from playback it is a hack
  as ESP filter needs to know the encoding type and pids to know what events to register for
  \Returns: the audio and video pids and encoding type
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("GetPlaybackPidsAndEncoding");
    ITEM_VARIABLE item_var;

    p_item->GetVariable(
	E_ITEM_VAR_TYPE_VIDEO_PID,
	&item_var);
    p_item_params->params_bit_mask |= E_ITEM_PARAM_TYPE_VIDEO_PID;
    p_item_params->video_pid = item_var.u.video_pid.pid;

    p_item->GetVariable(
	E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE,
	&item_var);
    p_item_params->params_bit_mask |= E_ITEM_PARAM_TYPE_VIDEO_ENCODING;
    p_item_params->video_enc_type = item_var.u.video_encoding.type;

    XDEBUG_TRACE1_2("Video PID = %d, enc_type = %d", p_item_params->video_pid, p_item_params->video_enc_type);
    p_item->GetVariable(
	E_ITEM_VAR_TYPE_AUDIO_PID,
	&item_var);
    p_item_params->params_bit_mask |= E_ITEM_PARAM_TYPE_AUDIO_PID;
    p_item_params->audio_pid = item_var.u.audio_pid.pid;
    XDEBUG_TRACE1_1("Audio PID = %d", p_item_params->audio_pid);
}

void SPLICER::ItemEventCallback(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->ItemEventCallbackHandler(p_item,p_event);
}

void SPLICER::SplicerPositionRetrievedForIsTooLateCB(
    _in_ SPLICER	     *p_this,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ ITEM_PARAMS	     *p_out_params,
    _in_ MS_STATUS	     result)
{
    p_this->SplicerPositionRetrievedForIsTooLateCBHandler(xcon,p_action_list,p_out_params,result);
}

void SPLICER::GetEofTimeFromMainAssetCB(MS_STATUS ms_status, XI64 bof_time, XI64 eof_time, void * p_user_data)
{
    SPLICER *p_splicer = (SPLICER*)p_user_data;

    p_splicer->GetBofEofTimeFromMainAssetCBHandler(ms_status, eof_time);
}

void SPLICER::GetBofTimeFromMainAssetCB(MS_STATUS ms_status, XI64 bof_time, XI64 eof_time, void * p_user_data)
{
    SPLICER *p_splicer = (SPLICER*)p_user_data;

    p_splicer->GetBofEofTimeFromMainAssetCBHandler(ms_status, bof_time);
}


void SPLICER::GetTimeAndPacketForAdCB(_in_ XCONNECTION xcon,
				      _in_ XI64 time_pos,
				      _in_ XI64 packet_pos)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(xcon);

    p_splicer->GetTimeAndPacketForAdCBHandler(time_pos,packet_pos);
}

void SPLICER::SwitchRunDoneCB(_in_ ITEM             *p_item,
			      _in_ ITEM_ACTION_LIST *p_action_list,
			      _in_ ITEM_PARAMS      *p_out_params,
			      _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->SwitchRunDoneCBHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::StartPlayWithsubstitutionSwitchRunDoneCB(_in_ ITEM             *p_item,
						       _in_ ITEM_ACTION_LIST *p_action_list,
						       _in_ ITEM_PARAMS      *p_out_params,
						       _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->StartPlayWithsubstitutionSwitchRunDoneCBHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::SwitchStopDoneCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)

{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->SwitchStopDoneCBHandler(p_item,p_action_list,result);
}

void SPLICER::ItemActionListUndoneSendCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)

{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->ItemActionListUndoneSendCBHandler(p_item,p_action_list,result);
}

void SPLICER::StartLiveAfterSusbsitutionStopCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->StartLiveAfterSusbsitutionStopCBHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::ItemSetMainPBPosCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());
    p_splicer->ItemSetMainPBPosCBHandler(p_item,p_out_params,result);
}

void SPLICER::GetPositionBeforeStopSubstitutionWhenLiveIsMainAssetCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->GetPositionBeforeStopSubstitutionWhenLiveIsMainAssetCBHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::GetPositionBeforeStopSubstitutionNotifyOnlyCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->GetPositionBeforeStopSubstitutionNotifyOnlyCBHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::StopSubstitutionWhenLiveIsMainAssetCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->StopSubstitutionWhenLiveIsMainAssetCBHandler(p_item,p_action_list,result);
}

void SPLICER::ResetStopLiveCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->ResetStopLiveCBHandler(p_item,p_action_list,result);
}

void SPLICER::RestartLiveCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->RestartLiveCBHandler(p_item,p_action_list,result);
}

void SPLICER::ItemSetOutPointDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->ItemSetOutPointDoneHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::ItemSetOutPointOnCurrentAdDone(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->ItemSetOutPointOnCurrentAdDoneHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::ItemGetSpeedPositionActionListDoneSendCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());
    p_splicer->ItemGetSpeedPositionActionListDoneSendCBHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::ItemSetPositionAfterItemSwitchActionListDoneSendCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());
    p_splicer->ItemSetPositionAfterItemSwitchActionListDoneSendCBHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::ItemSetSpeedPositionActionListDoneSendCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());
    p_splicer->ItemSetSpeedPositionActionListDoneSendCBHandler(p_item,p_action_list,p_out_params,result);
}


void SPLICER::ResetReturnToMainCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());
    p_splicer->ResetReturnToMainCBHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::ItemGetParamsCB(_in_ ITEM             *p_item,
			      _in_ ITEM_PARAMS      *p_params,
			      _in_ MS_STATUS         result)

{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->ItemGetParamsCBHandler(p_item,p_params,result);
}

void SPLICER::ItemActionListDoneSendCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->ItemActionListDoneSendCBHandler(p_item,p_action_list,p_out_params,result);
}

void SPLICER::ItemSetSpeedNoFlushActionListDoneSendCB(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result)
{
    SPLICER *p_splicer = SPLICER_MGR::GetSplicerByXcon(p_item->GetXconnection());

    p_splicer->ItemSetSpeedNoFlushActionListDoneSendCBHandler(p_item,p_action_list,p_out_params,result);
}

/*---------------------------------------------------------------------------*/
void SPLICER::GetAbsoluteTimeFromRelativeTime(_in_ const XI64* p_relative_time_in_milli,
					      _in_ uint32_t play_list_entry_id,
					      _out_ XI64* p_absolute_time_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO("GetAbsoluteTimeFromRelativeTime");
    SPLICER_SWITCH_DATA* p_switch_data;

    XDEBUG_TRACE1_3("p_relative_time_in_milli=(%ld,%lu),play_list_entry_id=%d",
		    MSUTILS::XI64Hi(p_relative_time_in_milli),
		    MSUTILS::XI64Low(p_relative_time_in_milli),
		    play_list_entry_id);

    /* take the switch data where the given entry id is the "to" asset.
       add the relative time in the asset to the main asset time that was stated
       in the switch data.
    */

    p_switch_data = GetSpliceDataByToEntryId(play_list_entry_id);
    if (NULL != p_switch_data)
    {
	XI64Add(p_absolute_time_in_milli, p_relative_time_in_milli, &p_switch_data->switch_point.main_transition_point.pos_time);
    }
    else
    { /* we don't have a switch - assume single main */
	XI64Set(p_absolute_time_in_milli, p_relative_time_in_milli);
    }
    XDEBUG_TRACE1_2("p_absolute_time_in_milli=(%ld,%lu)",
		    MSUTILS::XI64Hi(p_absolute_time_in_milli),
		    MSUTILS::XI64Low(p_absolute_time_in_milli));
}


void SPLICER::GetRelativeTimeFromAbsoluteTime(_in_ XI64* p_absolute_time_in_milli,
					      _out_ uint32_t* p_play_list_entry_id,
					      _out_ XCONNECTION *p_xcon,
					      _out_ XI64* p_relative_time_in_milli)
{
    XDEBUG_DEFINE_FUNC_INFO("GetRelativeTimeFromAbsoluteTime");
    SPLICER_SWITCH_DATA* p_switch_data = NULL ;
    int                  i;
    int                  index_of_closest_time;
    XI64                 closest_time ;
    int                  index_of_closest_time_from_above ;
    XI64                 closest_time_from_above;
    XI64                 substraction_result ;
    XI64                 substraction_result_after_abs ;
    XI64                 zero ;

    /*
      Go over all of the switch point definitions, and find the closest point to the given absolute time.
      We also keep track of the closest switch point from above, to find the starting entry id if before the
      first switch point.
    */

    /* if no switch data array is in use, use the absolute time to be relative time */
    index_of_closest_time = -1 ;
    index_of_closest_time_from_above = -1 ;
    XI64SetLong(&zero,0,0);
    XI64SetLong(&closest_time,100,0);
    XI64SetLong(&closest_time_from_above, 100, 0);
    for (i=0; i<MaxSwitchDefsArray; i++)
    {
	if (XTRUE == m_switch_data_array[i].in_use)
	{
	    p_switch_data = &(m_switch_data_array[i]);
	    XI64Sub(&substraction_result, p_absolute_time_in_milli, &(p_switch_data->switch_point.main_transition_point.pos_time));

	    XDEBUG_TRACE1_2("p_absolute_time_in_milli=(%ld,%lu)",
			    MSUTILS::XI64Hi(p_absolute_time_in_milli),
			    MSUTILS::XI64Low(p_absolute_time_in_milli));

	    XDEBUG_TRACE1_2("switch point pos time=(%ld,%lu)",
			    MSUTILS::XI64Hi(&(p_switch_data->switch_point.main_transition_point.pos_time)),
			    MSUTILS::XI64Low(&(p_switch_data->switch_point.main_transition_point.pos_time)));

	    XDEBUG_TRACE1_2("switch point pos time no pointer=(%ld,%lu)",
			    MSUTILS::XI64Hi(&(m_switch_data_array[i].switch_point.main_transition_point.pos_time)),
			    MSUTILS::XI64Low(&(m_switch_data_array[i].switch_point.main_transition_point.pos_time)));

	    XDEBUG_TRACE1_2("substraction_result=(%ld,%lu)",
			    MSUTILS::XI64Hi(&substraction_result),
			    MSUTILS::XI64Low(&substraction_result));

	    if (XI64GE(&substraction_result,&zero))
	    {
		XDEBUG_TRACE1_2("substraction_result greater than zero=(%ld,%lu)",
				MSUTILS::XI64Hi(&substraction_result),
				MSUTILS::XI64Low(&substraction_result));

		if (XI64GE(&closest_time, &substraction_result))
		{
		    XI64Set(&closest_time,&substraction_result);
		    index_of_closest_time = i ;
		    XDEBUG_TRACE1_2("setting closest time=(%ld,%lu)",
				    MSUTILS::XI64Hi(&closest_time),
				    MSUTILS::XI64Low(&closest_time));
		}
	    }
	    else
	    {
		XDEBUG_TRACE1_2("substraction_result smaller than zero=(%ld,%lu)",
				MSUTILS::XI64Hi(&substraction_result),
				MSUTILS::XI64Low(&substraction_result));

		XI64Sub(&substraction_result_after_abs, &(p_switch_data->switch_point.main_transition_point.pos_time), p_absolute_time_in_milli);
		XDEBUG_TRACE1_2("substraction_result_abs =(%ld,%lu)",
				MSUTILS::XI64Hi(&substraction_result_after_abs),
				MSUTILS::XI64Low(&substraction_result_after_abs));

		/*if the switch point is larger than the position requested */
		if (XI64GR(&closest_time_from_above,&substraction_result_after_abs))
		{
		    XI64Set(&closest_time_from_above,&substraction_result_after_abs);
		    index_of_closest_time_from_above = i ;
		    XDEBUG_TRACE1_2("setting closest time from above =(%ld,%lu)",
				    MSUTILS::XI64Hi(&closest_time_from_above),
				    MSUTILS::XI64Low(&closest_time_from_above));

		}
	    }
	}
    }
    /* if a switch point that its time position is smaller than the given poisiton was found  */
    if (-1 != index_of_closest_time)
    {
	*p_play_list_entry_id = m_switch_data_array[index_of_closest_time].switch_point.to_playlist_entry_id ;
	if (XFALSE == IS_MAIN_ASSET(m_switch_data_array[index_of_closest_time].switch_point.to_xcon))
	{
	    XI64Set(p_relative_time_in_milli, &closest_time);
	    XDEBUG_TRACE1_2("Relative time inside ad: p_relative_time_in_milli=(%ld,%lu)",
			    MSUTILS::XI64Hi(p_relative_time_in_milli),
			    MSUTILS::XI64Low(p_relative_time_in_milli));
	}
	else
	{
	    XI64Set(p_relative_time_in_milli, p_absolute_time_in_milli);
	    XDEBUG_TRACE1_2("Relative time inside main:  p_relative_time_in_milli=(%ld,%lu)",
			    MSUTILS::XI64Hi(p_relative_time_in_milli),
			    MSUTILS::XI64Low(p_relative_time_in_milli));

	}
	*p_xcon = m_switch_data_array[index_of_closest_time].switch_point.to_xcon ;
    }
    else
    {
	/* if no switch points with "bigger" time than given time were found:
	   1. if no switch points were found, use the current entry.
	   2. if switch points were found, find the entry of the closest switch point from above*/
	if (-1 == index_of_closest_time_from_above)
	{
	    *p_play_list_entry_id = m_curr_entry_id ;
	    *p_xcon = m_p_curr_xcon_data->xcon ;
	}
	else
	{
	    *p_play_list_entry_id = m_switch_data_array[index_of_closest_time_from_above].switch_point.from_playlist_entry_id ;
	    *p_xcon = m_switch_data_array[index_of_closest_time_from_above].switch_point.from_xcon ;
	}
	XI64Set(p_relative_time_in_milli, p_absolute_time_in_milli);
	XDEBUG_TRACE1_2("Relative time inside main, as the earliast switch def is later than given position: p_relative_time_in_milli=(%ld,%lu)",
			MSUTILS::XI64Hi(p_relative_time_in_milli),
			MSUTILS::XI64Low(p_relative_time_in_milli));

    }
    XDEBUG_TRACE1_4("p_relative_time_in_milli=(%ld,%lu),play_list_entry_id=%d,xcon=%d",
		    MSUTILS::XI64Hi(p_relative_time_in_milli),
		    MSUTILS::XI64Low(p_relative_time_in_milli),
		    *p_play_list_entry_id,
		    *p_xcon);
}

void SPLICER::PrintSwitchPointDefinition(SPLICER_SWITCH_POINT_DEFINITION* p_switch_point)
{
    XDEBUG_DEFINE_FUNC_INFO("PrintSwitchPointDefinition");
    XDEBUG_TRACE1_4("-MS_SPLICE- from id=%d, to id=%d, from xcon=%d, to xcon=%d",
		    p_switch_point->from_playlist_entry_id,
		    p_switch_point->to_playlist_entry_id,
		    p_switch_point->from_xcon,
		    p_switch_point->to_xcon);
    PrintTransitionPointDefinition(&p_switch_point->from_transition_point,"from");
    PrintTransitionPointDefinition(&p_switch_point->to_transition_point,"to");
    PrintTransitionPointDefinition(&p_switch_point->main_transition_point,"main");
}

void SPLICER::PrintTransitionPointDefinition(SPLICER_TRANSITION_POINT_DEFINITION* p_transition_point_definition, const char* const description)
{
    XDEBUG_DEFINE_FUNC_INFO("PrintTransitionPointDefinition");

    XDEBUG_TRACE1_9("-MS_SPLICE- %s point:pts=(%ld,%lu), packet_number=(%ld,%lu), pos_time=(%ld,%lu), data_type_bitmask=0x%x, is_estimated=%d",
		    description,
		    MSUTILS::XI64Hi(&p_transition_point_definition->pts),
		    MSUTILS::XI64Low(&p_transition_point_definition->pts),
		    MSUTILS::XI64Hi(&p_transition_point_definition->packet_number),
		    MSUTILS::XI64Low(&p_transition_point_definition->packet_number),
		    MSUTILS::XI64Hi(&p_transition_point_definition->pos_time),
		    MSUTILS::XI64Low(&p_transition_point_definition->pos_time),
		    p_transition_point_definition->data_type_bitmask,
		    p_transition_point_definition->is_estimated_packet_time);
}

XBOOL SPLICER::IsFlushAllNeeded(int old_speed, int new_speed)
{
    XDEBUG_DEFINE_FUNC_INFO("IsFlushAllNeeded");
    XBOOL is_it = XFALSE;
    ITEM *p_item = GetXconDataByXcon(m_main_asset_xcon)->p_item;
    XBOOL is_trick_play_new_speed = XFALSE;

    is_trick_play_new_speed = p_item->IsTrickplay(new_speed);
    if (IsMainAssetPlaybackStarted())
    {
        /* is x500 a change from another smooth FW ? */
        if ( (p_item->IsTrickplay(old_speed))
	     || (XTRUE == is_trick_play_new_speed)
	     || (old_speed < 0)
	     || (new_speed < 0))
	{
	    is_it = XTRUE;
	}
    }
    XDEBUG_TRACE1_3("Speed goes from %d to %d flush all needed? %s",
		    old_speed,
		    new_speed,
		    (is_it)?"YES":"NO");
    return is_it;
}

MS_STATUS SPLICER::UpdateItemPIDsAndEncoding(
    _in_ XCONNECTION h_media_connection,
    _in_ uint32_t video_pid,
    _in_ uint32_t audio_pid,
    _in_ uint32_t video_encoding)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateItemPIDsAndEncoding");
    ITEM_PARAMS           params, *p_item_params;
    ITEM                 *p_item = ITEM_MGR::GetItemByXcon(h_media_connection);

    /*
     * LIVE : Ignore updates on already prepared Ad
     * PLAYBACK : Process updates (MCM will ensure Media Connection is Stopped
     * before sending SCSI, and then Run the Media Connection
    */
    MS_ASSERT(XFALSE==IS_MAIN_ASSET(h_media_connection));
    XDEBUG_TRACE1_6("-MS_SPLICE- Updating item params h_media_connection = %d ,"
		    "video_found=%s, audio_found=%s, "
		    "video_pid=%d, audio_pid=%d, enc_type=%s ",
		    h_media_connection,
		    XBOOL_TO_STRING(ITEM_INVALID_PID!=video_pid),
		    XBOOL_TO_STRING(ITEM_INVALID_PID!=audio_pid),
		    video_pid, audio_pid,
		    (video_encoding==E_ITEM_VIDEO_ENCODING_TYPE_MPEG2)?
		    "E_ITEM_VIDEO_ENCODING_TYPE_MPEG2" :(video_encoding==E_ITEM_VIDEO_ENCODING_TYPE_MPEG4)?
		    "E_ITEM_VIDEO_ENCODING_TYPE_MPEG4" : "E_ITEM_VIDEO_ENCODING_TYPE_HEVC");

    if (ITEM_INVALID_PID==video_pid) {
	XDEBUG_WARN1_0("Invalid video PID, not allowed");
	XERR_GO((ITEM_INVALID_PID!=video_pid));
    }

    /* retrieve audio and video info */
    p_item_params = p_item->GetParams();
    if (XTRUE == IS_LIVE_XCON_TYPE(m_main_asset_xcon) && ITEM_INVALID_PID != p_item_params->video_pid) {
        XDEBUG_WARN1_1("PID[s] already set: %d, update not allowed on LIVE SUBSTITUTION", p_item_params->video_pid);
    }
    else
    {
	/* create the param bag */
	memset(&params, 0, sizeof(params));
	/* add encoding and pid. */
	params.params_bit_mask |=
	    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ADDED |
	    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_ENCODING |
	    (uint32_t)E_ITEM_PARAM_TYPE_VIDEO_PID;

	params.is_video_added = XTRUE;
	params.video_pid = (uint16_t)video_pid;
	params.video_enc_type = (video_encoding==E_ITEM_VIDEO_ENCODING_TYPE_MPEG2)?
	    E_ITEM_VIDEO_ENCODING_TYPE_MPEG2:(video_encoding==E_ITEM_VIDEO_ENCODING_TYPE_MPEG4)?
	    E_ITEM_VIDEO_ENCODING_TYPE_MPEG4 : E_ITEM_VIDEO_ENCODING_TYPE_HEVC;/*either that or casting*/

	/* audio params */
	if (ITEM_INVALID_PID!=audio_pid)
	{
	    /* add pid */
	    params.params_bit_mask |=
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED |
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
	    params.is_audio_added = XTRUE;
	    params.audio_pid = (uint16_t)audio_pid;
	}
	else  /* audio not found */
	{
	    params.params_bit_mask |=
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_ADDED |
		(uint32_t)E_ITEM_PARAM_TYPE_AUDIO_PID;
	    params.is_audio_added = XFALSE;
	    params.audio_pid = ITEM_INVALID_PID;
	    XDEBUG_WARN1_0("No valid audio!");
	}
	p_item->UpdateParams(&params);
    }
    return MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return MS_STATUS_ERROR;
}

const char* SPLICER::GetSelfAssociationContext() const
{
    return m_self_association_context;
}

/* printing functions are not compiled in non_debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *SPLICER::SplicerRequestTypeToString(
        _in_ SPLICER_REQUEST_TYPE type)
/*!<
  \Description: Returns a string representing the event
  \Parameters:
  \- event - the event to convert to string
  \Returns: a string representing the event
  \*---------------------------------------------------------------------------*/
{
    switch (type)
    {
        case E_SPLICER_REQ_TYPE_REMOVE_ITEM:
            return "E_SPLICER_REQ_TYPE_REMOVE_ITEM";
        case E_SPLICER_REQ_TYPE_UPDATE_PARAMS:
            return "E_SPLICER_REQ_TYPE_UPDATE_PARAMS";
        case E_SPLICER_REQ_TYPE_GET_PARAMS:
            return "E_SPLICER_REQ_TYPE_GET_PARAMS";
        case E_SPLICER_REQ_TYPE_DO_ACTION_LIST:
            return "E_SPLICER_REQ_TYPE_DO_ACTION_LIST";
        case E_SPLICER_REQ_TYPE_UNDO_ACTION_LIST:
            return "E_SPLICER_REQ_TYPE_UNDO_ACTION_LIST";
        case E_SPLICER_REQ_TYPE_ADD_SWITCH_DEF:
            return "E_SPLICER_REQ_TYPE_ADD_SWITCH_DEF";
        case E_SPLICER_REQ_TYPE_CANCEL_SWITCH_DEF:
            return "E_SPLICER_REQ_TYPE_CANCEL_SWITCH_DEF";
        case E_SPLICER_REQ_TYPE_UPDATE_SWITCH_DEF:
            return "E_SPLICER_REQ_TYPE_UPDATE_SWITCH_DEF";
        case E_SPLICER_REQ_TYPE_RESET:
            return "E_SPLICER_REQ_TYPE_RESET";
        case E_SPLICER_REQ_TYPE_SET_START_LIVE_IN_SUBST_PARAMS:
            return "E_SPLICER_REQ_TYPE_SET_START_LIVE_IN_SUBST_PARAMS";
        case E_SPLICER_REQ_TYPE_LAST:
            return "E_SPLICER_REQ_TYPE_LAST";
        case E_SPLICER_REQ_TYPE_INVALID:
            return "E_SPLICER_REQ_TYPE_INVALID";
    }
    return "Request type not found";
}

const char *SPLICER::SplicerRequestHandlerFsmEventToString(
    _in_ SPLICER_REQ_HANDLER_FSM_EVENT_TYPE event)
/*!<
  \Description: Returns a string representing the event
  \Parameters:
  \- event - the event to convert to string
  \Returns: a string representing the event
  \*---------------------------------------------------------------------------*/
{
    switch (event)
    {
	case E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_INVALID:
	    return "E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_INVALID";
	case E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ:
	    return "E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_NEW_REQ";
	case E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE:
	    return "E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_REQ_COMPLETE";
	case E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_LAST:
	    return "E_SPLICER_REQ_HANDLER_FSM_EV_TYPE_LAST";
    }
    return "Event type not found";
}


/*---------------------------------------------------------------------------*/
const char *SPLICER::SplicerRequestHandlerFsmStateToString(
    _in_ SPLICER_REQ_HANDLER_FSM_STATE state)
/*!<
  \Description: Returns a string representing the state
  \Parameters:
  \- event - the event to convert to string
  \Returns: a string representing the state
  \*---------------------------------------------------------------------------*/
{
    switch (state)
    {
	case E_SPLICER_REQ_HANDLER_FSM_ST_INVALID:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_INVALID";
	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_IDLE";
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ";
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED";
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_AND_SPLICING:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_AND_SPLICING";
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_AND_SPLICING:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_AND_SPLICING";
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_SPLICE_PENDING:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_SPLICE_PENDING";
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_SPLICE_PENDING:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_REQ_NEXT_QUEUED_SPLICE_PENDING";
	case E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_HANDLING_PENDED_SPLICE";
	case E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_IDLE_NEXT_QUEUED";
	case E_SPLICER_REQ_HANDLER_FSM_ST_LAST:
	    return "E_SPLICER_REQ_HANDLER_FSM_ST_LAST";
    }
    return "State not found";
}


void SPLICER::DumpRequestInfo(SPLICER_REQUEST *p_request, uint32_t request_index)
{
    XDEBUG_DEFINE_FUNC_INFO("DumpRequestInfo");

    MS_MIL_DBG_2("%d - RequestType(%s)", request_index, SplicerRequestTypeToString(p_request->type));

    switch(p_request->type)
    {
        case E_SPLICER_REQ_TYPE_REMOVE_ITEM:
            MS_MIL_DBG_1("  xcon(0x%x)", p_request->u.remove_item.xconnection);
            break ;
        case E_SPLICER_REQ_TYPE_UPDATE_PARAMS:
            MS_MIL_DBG_3("  xcon(0x%x) params_bit_mask(0x%X) ext_params_bit_mask(0x%X)",
                p_request->u.update_params.xcon,
                p_request->u.update_params.params.params_bit_mask,
                p_request->u.update_params.params.ext_params_bit_mask
                );
            break ;
        case E_SPLICER_REQ_TYPE_GET_PARAMS:
            MS_MIL_DBG_1("  xcon(0x%x)", p_request->u.get_params.xcon);
            break ;
        case E_SPLICER_REQ_TYPE_DO_ACTION_LIST:
            MS_MIL_DBG_2("  xcon(0x%x) action_list=%s",
                p_request->u.do_action_list.xcon,
                ITEM::ItemActionListToString(&p_request->u.do_action_list.action_list)
                );

            break ;
        case E_SPLICER_REQ_TYPE_UNDO_ACTION_LIST:
            MS_MIL_DBG_2("  xcon(0x%x) action_list=%s",
                p_request->u.undo_action_list.xcon,
                ITEM::ItemActionListToString(&p_request->u.undo_action_list.action_list)
                );
            break ;
        case E_SPLICER_REQ_TYPE_ADD_SWITCH_DEF:
        case E_SPLICER_REQ_TYPE_UPDATE_SWITCH_DEF:
            MS_MIL_DBG_4("  from_playlist_entry_id(%lu) to_playlist_entry_id(%lu) from_xcon(0x%x) to_xcon(0x%x)",
                p_request->u.switch_def.switch_point_def.from_playlist_entry_id,
                p_request->u.switch_def.switch_point_def.to_playlist_entry_id,
                p_request->u.switch_def.switch_point_def.from_xcon,
                p_request->u.switch_def.switch_point_def.to_xcon
                );
            break ;
        case E_SPLICER_REQ_TYPE_CANCEL_SWITCH_DEF:
            MS_MIL_DBG_2("  from_playlist_entry_id(%lu) to_playlist_entry_id(%lu)",
                p_request->u.cancel_switch_def.from_playlist_entry_id,
                p_request->u.cancel_switch_def.to_playlist_entry_id
                );
            break ;
        case E_SPLICER_REQ_TYPE_SET_START_LIVE_IN_SUBST_PARAMS:
            MS_MIL_DBG_2("  starting_subst_entry_id(%lu) is_start_subst_offset_valid(%lu)",
                p_request->u.set_start_live_in_subst_params.starting_subst_entry_id,
                p_request->u.set_start_live_in_subst_params.is_start_subst_offset_valid
                );
            break ;
        case E_SPLICER_REQ_TYPE_RESET:
        case E_SPLICER_REQ_TYPE_INVALID:
        case E_SPLICER_REQ_TYPE_LAST:
            break ;
    }
}

void SPLICER::DumpSplicerInfo(void)
{
    XDEBUG_DEFINE_FUNC_INFO("DumpSplicerInfo");

    SPLICER_REQUEST *p_request;

    MS_MIL_DBG_0("Dumping SPLICER debug ...");

    MS_MIL_DBG_2("Splicer(%p) State(%s)",
        this,
        SplicerRequestHandlerFsmStateToString(m_req_handler_fsm_state)
        );

    MS_MIL_DBG_4("Main xcon (0x%x) Current xcon(0x%x) Prev xcon(0x%x) Next xcon(0x%x)",
        m_main_asset_xcon,
        (m_p_curr_xcon_data != NULL) ? m_p_curr_xcon_data->xcon : 0,
        (m_p_prev_xcon_data != NULL) ? m_p_prev_xcon_data->xcon : 0,
        (m_p_next_xcon_data != NULL) ? m_p_next_xcon_data->xcon : 0
        );


    MS_MIL_DBG_0("Requests:");
    DumpRequestInfo(&m_current_request, 0U);
    for (uint32_t i = 0U; i < m_num_in_q; i++)
    {
        p_request = &m_requests_q[(m_first_in_q + i) % SPLICER_QUEUE_CAPACITY()];
        DumpRequestInfo(p_request, i + 1U);
    }

    MS_MIL_DBG_0("Xcon Data Array:");
    for (int32_t i = 0U; i < MaxXconDataArray; i++)
    {
        if (XCONNECTION_INVALID != m_xcon_data_array[i].xcon)
        {
            MS_MIL_DBG_3("  i(%lu) xcon(0x%x) type %d", i, m_xcon_data_array[i].xcon,
                         m_xcon_data_array[i].p_item->GetXconType());
#if 0 // ITEM in EVO does not support DumpStateInfo
            m_xcon_data_array[i].p_item->DumpStateInfo();
#endif
            MS_MIL_DBG_1("  Delayed actions %s",
                ITEM::ItemActionBitmapToString(m_xcon_data_array[i].p_item->GetXconType(),
                                               m_xcon_data_array[i].delayed_actions_bit_map));
            MS_MIL_DBG_1("  Done Delayed actions %s",
                ITEM::ItemActionBitmapToString(m_xcon_data_array[i].p_item->GetXconType(),
                                               m_xcon_data_array[i].done_delayed_actions_bit_map));
        }
    }

    MS_MIL_DBG_0("Switch Defs Array:");
    for (int32_t i = 0U; i < MaxSwitchDefsArray; i++)
    {
        if (m_switch_data_array[i].in_use == XTRUE)
        {
            MS_MIL_DBG_4("  from id=%d, to id=%d, from xcon=0x%x, to xcon=0x%x",
                    m_switch_data_array[i].switch_point.from_playlist_entry_id,
                    m_switch_data_array[i].switch_point.to_playlist_entry_id,
                    m_switch_data_array[i].switch_point.from_xcon,
                    m_switch_data_array[i].switch_point.to_xcon);

            MS_MIL_DBG_8("  from point:pts=(%ld,%lu), packet_number=(%ld,%lu), pos_time=(%ld,%lu), data_type_bitmask=0x%x, is_estimated=%d",
                MSUTILS::XI64Hi(&m_switch_data_array[i].switch_point.from_transition_point.pts),
                MSUTILS::XI64Low(&m_switch_data_array[i].switch_point.from_transition_point.pts),
                MSUTILS::XI64Hi(&m_switch_data_array[i].switch_point.from_transition_point.packet_number),
                MSUTILS::XI64Low(&m_switch_data_array[i].switch_point.from_transition_point.packet_number),
                MSUTILS::XI64Hi(&m_switch_data_array[i].switch_point.from_transition_point.pos_time),
                MSUTILS::XI64Low(&m_switch_data_array[i].switch_point.from_transition_point.pos_time),
                m_switch_data_array[i].switch_point.from_transition_point.data_type_bitmask,
                m_switch_data_array[i].switch_point.from_transition_point.is_estimated_packet_time);

            MS_MIL_DBG_8("  to point:pts=(%ld,%lu), packet_number=(%ld,%lu), pos_time=(%ld,%lu), data_type_bitmask=0x%x, is_estimated=%d",
                MSUTILS::XI64Hi(&m_switch_data_array[i].switch_point.to_transition_point.pts),
                MSUTILS::XI64Low(&m_switch_data_array[i].switch_point.to_transition_point.pts),
                MSUTILS::XI64Hi(&m_switch_data_array[i].switch_point.to_transition_point.packet_number),
                MSUTILS::XI64Low(&m_switch_data_array[i].switch_point.to_transition_point.packet_number),
                MSUTILS::XI64Hi(&m_switch_data_array[i].switch_point.to_transition_point.pos_time),
                MSUTILS::XI64Low(&m_switch_data_array[i].switch_point.to_transition_point.pos_time),
                m_switch_data_array[i].switch_point.to_transition_point.data_type_bitmask,
                m_switch_data_array[i].switch_point.to_transition_point.is_estimated_packet_time);

            MS_MIL_DBG_8("  main point:pts=(%ld,%lu), packet_number=(%ld,%lu), pos_time=(%ld,%lu), data_type_bitmask=0x%x, is_estimated=%d",
                MSUTILS::XI64Hi(&m_switch_data_array[i].switch_point.main_transition_point.pts),
                MSUTILS::XI64Low(&m_switch_data_array[i].switch_point.main_transition_point.pts),
                MSUTILS::XI64Hi(&m_switch_data_array[i].switch_point.main_transition_point.packet_number),
                MSUTILS::XI64Low(&m_switch_data_array[i].switch_point.main_transition_point.packet_number),
                MSUTILS::XI64Hi(&m_switch_data_array[i].switch_point.main_transition_point.pos_time),
                MSUTILS::XI64Low(&m_switch_data_array[i].switch_point.main_transition_point.pos_time),
                m_switch_data_array[i].switch_point.main_transition_point.data_type_bitmask,
                m_switch_data_array[i].switch_point.main_transition_point.is_estimated_packet_time);
        }
    }

    MS_MIL_DBG_0("Dump SPLICER completed.");
}


#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
