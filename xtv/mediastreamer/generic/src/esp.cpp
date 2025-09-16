/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup esp esp
 * @{
 */
/**
 * 
 * @file   esp.cpp
 * @author Keren Tal
 * @date   Sun Feb 27 18:08:22 2011
 * 
 * @brief  ES Processor Filter. 
 *         This filter is used for handling splicing streaming from different
 *         sources into the same decoders, using CDI ES Processor device.
 *         The main goal of this filter is to handle the state of the transition 
 *         between two sources and handle the ES processor device's state.
 * 
 * <b>Module's FSM:</b> 
 * 
 *  \htmlonly <a href="../../low_level_design/esp.mdl"> Link to FSM diagram </a> \endhtmlonly
 */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/

/* system include files */

/* project include files */
extern "C" {
#include "ms_xdebug.h"
#include "ms_types.h"
#include "cdi_server.h"
#include "config_mgr.h"
} // extern "C"

#include "memory_mgr.hpp"
#include "ms_common.hpp"
#include "srcpush.hpp"
#include "destpush.hpp"
#include "esp.hpp"
#include "splicer.hpp"

using namespace MSCPP;

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/*****************************************************************************\
\Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_ESP_FILE_ID, "ESP");

#define HAS_VIDEO_COMPONENT (XBOOLIFY(m_video_pid != MS_INVALID_PID))
#define HAS_AUDIO_COMPONENT (XBOOLIFY(m_audio_pid != MS_INVALID_PID))

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* PTS tolerance value - drivers dependent? */
XLONG ESP_FILTER::EspProcUntilPTSToleranceVideo; /* PTS tolerance to give to the drivers */
XLONG ESP_FILTER::EspProcUntilPTSToleranceAudio; /* PTS tolerance to give to the drivers */
XLONG ESP_FILTER::EspProcFromPTSToleranceVideo; /* PTS tolerance to give to the drivers */
XLONG ESP_FILTER::EspProcFromPTSToleranceAudio; /* PTS tolerance to give to the drivers */


/* Start with Substitution - drivers dependent (if supported) */
XBOOL ESP_FILTER::EspIsStartWithSubstitutionByPTS; /* Should register to ProcessFrom PTS when starting with substitution? */

/* Audio splicing - H/E and customer specific definitions */
XBOOL ESP_FILTER::EspSpliceAudioPTS;    /* should register to audio PTS */
XLONG ESP_FILTER::EspAudioPTSDiffMpeg2; /* Audio PTS offset from video PTS */
XLONG ESP_FILTER::EspAudioPTSDiffMpeg4; /* Audio PTS offset from video PTS */
XLONG ESP_FILTER::EspStcDelta; /* STC offset to register clock sync */
XULONG ESP_FILTER::OutInPtsTimeoutInMilli; /* timeout in milliseconds waiting for in/out pts */ 
XULONG ESP_FILTER::EspPTSIntervalForJITNotification; 

/* Handling Playback Splicing with PTS */
/* XBOOL ESP_FILTER::EspEnablePlaybackPTSOutPoint; /\* should splice with PTS on playback (main asset only)? *\/ */
/* XLONG ESP_FILTER::EspPlaybackPTSRegOffsetMilli; /\* when to register to PTS on playback *\/ */
#define EspEnablePlaybackPTSOutPoint    XBOOLIFY(1)  /* always true, for main asset - can this define be removed? */
#define EspPlaybackPTSRegOffsetMilli    8      /* static number. can this define be removed? */


/*****************************************************************************\
\Functions bodies
\*****************************************************************************/
/*===========================================================================*/
MS_STATUS ESP_FILTER::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ESP_Init");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE2_0("");
    
    ms_status = LoadConfiguration();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

    ms_status = ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::EspNotificationArrayInit();
    MS_XERR_AB(ms_status == MS_STATUS_OK);

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
void ESP_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ESP_Term");
    XDEBUG_TRACE1_0("ESP terminates");
    
    ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::EspNotificationArrayTerm();

    return;
}

/*===========================================================================*/
MS_STATUS ESP_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*===========================================================================*/
ESP_FILTER::ESP_FILTER(_in_ ITEM *p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_FILTER");

    XDEBUG_TRACE2_0("");

    /* initialize fields */
    m_type = E_MS_FILTER_TYPE_ESP;

    /* set initial state in state machine */
    m_esp_transition_state = E_ESP_TRANSITION_ST_PASSTHROUGH;

    m_p_item = p_item;
    m_current_xcon = p_item->GetXconnection();
    m_primary_xcon = p_item->GetXconnection();
    m_is_live_main_asset = XFALSE ; 
    if (p_item->GetXconType() == MS_XCON_TYPE_LOCAL_LIVE)
    {
	m_is_live_main_asset = XTRUE ; 
    }

    m_video_pid = MS_INVALID_PID;
    m_audio_pid = MS_INVALID_PID;
    m_video_encoding_type = E_ITEM_VIDEO_ENCODING_TYPE_INVALID;
    memset(&m_current_speed, 0, sizeof(DEST_CMD_SET_SPEED_DATA));

    m_bytes_waiting_dwr = 0;

    memset(&m_pending_out_point, 0, sizeof(MS_SPLICE_DATA));
    memset(&m_primary_out_point, 0, sizeof(MS_SPLICE_DATA));
    memset(&m_current_splice_data, 0, sizeof(MS_SPLICE_DATA));
    memset(&m_splice_data_for_start_live_in_subst, 0, sizeof(MS_SPLICE_DATA));
    m_reset_p_user_data = NULL;
    m_reset_callback = NULL;
    m_switch_chain_p_user_data = NULL;
    m_switch_chain_callback = NULL;
    
    m_p_attached_dest = NULL;
    m_p_attached_src  = NULL;

    m_pts_alarm_handle = MS_CDI_PROXY_ALARM_HANDLE_INVALID;
    m_is_pts_alarm_set = XFALSE;

    m_splice_discontinuity_required = XFALSE; /* mark first RN after splice */
    m_vboundary_detected = XFALSE;  

    m_pts_timeout_is_set = XFALSE ; /* initially the timer is not set*/

    m_jit_alarm_set = XFALSE ;
    m_splice_discontinuity_was_sent = XFALSE ; 
    m_is_splice_point_crossed = XFALSE;
    m_is_in_cancel_read_needed_out_point_packet = XFALSE ; 

    /* needed when out PTS ("process until") after JIT is confirmed prior to its 
       (discontinuity) chunk. this would mess the states and can't be prevented. MSCQ1719073.
       so we have an extra state for this, the flag is on after jit, goes off when PTS is received.
    */
    m_waiting_for_out_point_reached_after_jit = XFALSE;
    m_wait_last_chunks_in_cancel = XFALSE;
    m_is_in_cancel_read_needed_discont_chunk = XFALSE ; /*when cancel is done in the in-between state mentioned above*/ 

    /* too late parameters */
    XI64SetLong(&m_leading_injected_packet_number, -1, 0);

    /* get notifications array singletone instance */
    m_p_notification_array_instance = ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::GetInstance();
    m_should_raise_fp_on_dwr = XFALSE;
    return;
}

/*===========================================================================*/
ESP_FILTER::~ESP_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_Destruct");
    XDEBUG_TRACE2_0("");

    if (XTRUE == m_pts_timeout_is_set) 
    {
	XDEBUG_TRACE1_0("canceling timer"); 
	PtsTimeoutTimerCancel(); 
    }

    return;
}

/*===========================================================================*/
void ESP_FILTER::SwitchChain(_in_ XCONNECTION  xcon, 
			     _in_ ITEM        *p_item,
			     _in_ MS_SRC_PUSH *p_src_push,
			      _in_ ESP_OPERATION_DONE_CALLBACK callback)
{
    XDEBUG_DEFINE_FUNC_INFO("SwitchChain");
    ESP_TRANSITION_EVENT    event;
    ESP_TRANSITION_EVENT_SWITCH_CHAIN_DATA switch_chain_data;

    XDEBUG_TRACE1_2("-MS_SPLICE- Switching chains old xcon = %d, new xcon = %d", 
		    m_current_xcon,
		    xcon);
    
    switch_chain_data.xcon = xcon;
    switch_chain_data.p_item = p_item;
    switch_chain_data.p_src_push = p_src_push;
    m_switch_chain_callback = callback;
    m_switch_chain_p_user_data=p_item;

    /* setup event */
    event.type = E_ESP_TRANSITION_EV_SWITCH_CHAIN;
    event.u.p_switch_chain_event = &switch_chain_data;
    
    /* send event to fsm */
    EspTransitionFsm(&event);

    return;
}

/*===========================================================================*/
void ESP_FILTER::ConfigureComponents(_in_ uint32_t    video_pid,
				     _in_ ITEM_VIDEO_ENCODING_TYPE video_encoding,
				     _in_ uint32_t    audio_pid)
{
    XDEBUG_DEFINE_FUNC_INFO("ConfigureComponents");
    
    XDEBUG_TRACE1_3("-MS_SPLICE- Configure A/V components, xcon=%d, video_pid=%d, audio_pid=%d", 
		    m_current_xcon, video_pid, audio_pid);

    /* No need to pass this event to the FSM, just verify that PIDs are not changed in
       the middle of injection. 
       note: also Evolution config component must also always be called before run! */
    MS_XERR_AB(((m_esp_transition_state == E_ESP_TRANSITION_ST_PASSTHROUGH) ||
		(m_esp_transition_state == E_ESP_TRANSITION_ST_WAIT_IN_POINT) ||
		(m_esp_transition_state == E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH) ||
		(m_esp_transition_state == E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH)) &&
	       (m_bytes_waiting_dwr == 0));

    /* video and audio PIDs are required for splice discontinuity */
    m_video_pid = video_pid;
    m_video_encoding_type = video_encoding;
    m_audio_pid = audio_pid;

XDEBUG_EXIT_POINT:
    return;
}
 
/*===========================================================================*/
void ESP_FILTER::SetOutPoint(_in_ MS_SPLICE_DATA *p_splice_data)
{
    XDEBUG_DEFINE_FUNC_INFO("SetOutPoint");

    if (!IsSplicePointValid(p_splice_data, E_MS_SPLICE_POINT_TYPE_OUT))
    {
        XDEBUG_WARN1_1("-MS_SPLICE- Splice point is invalid - xcon=%d", m_current_xcon);
    }
    else
    {
        XBOOL out_point_accepted = XTRUE;

        XDEBUG_TRACE1_3("-MS_SPLICE- SetOutPoint xcon=%d, is_estimated=%d, point_type_bitmask=%#x",
                m_current_xcon,
                p_splice_data->current_stream_data.is_estimated_time_packet,
                p_splice_data->current_stream_data.point_type_bitmask);

        /* If this is a non-estimated packet out-point from primary,
         * check the out-point against the leading injected packet */
        if ((m_current_xcon == m_primary_xcon) &&
            (p_splice_data->current_stream_data.point_type_bitmask & E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET) &&
            (XFALSE == p_splice_data->current_stream_data.is_estimated_time_packet))
        {
            if (MSUTILS::XI64Hi(&m_leading_injected_packet_number) == -1)
            {
                XDEBUG_TRACE1_0("Leading injected packet number not set, save out-point to check later");

                m_primary_out_point = *p_splice_data;
                out_point_accepted = XFALSE;
            }
            else /* The leading injected packet is available, so check the out-point now */
            {
                if (IsOutPointTooLate(p_splice_data))
                {
                    SPLICER::SplicePointIsTooLate(m_current_xcon);
                    out_point_accepted = XFALSE;
                }
            }
        }

        if (out_point_accepted)
        {
            ESP_TRANSITION_EVENT event;
            event.type = E_ESP_TRANSITION_EV_SET_OUT_POINT;
            event.u.p_splice_data_event = p_splice_data;
            EspTransitionFsm(&event);
        }
    }

    return;
}

/*===========================================================================*/
void ESP_FILTER::SetInPoint(_in_ MS_SPLICE_DATA *p_splice_data)
{
    XDEBUG_DEFINE_FUNC_INFO("SetInPoint");
    ESP_TRANSITION_EVENT    event;

    XDEBUG_TRACE1_1("-MS_SPLICE- SetInPoint xcon=%d.", 
		    m_current_xcon);
    
    /* setup event */
    event.type = E_ESP_TRANSITION_EV_SET_IN_POINT;
    event.u.p_splice_data_event = p_splice_data;
    
    /* send event to fsm */
    EspTransitionFsm(&event);
    
    return;
}

/*===========================================================================*/
void ESP_FILTER::ResetSplicePoints(_in_ ESP_OPERATION_DONE_CALLBACK callback,
				   _in_ void                        *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ResetSplicePoints");
    ESP_TRANSITION_EVENT         event;

    XDEBUG_TRACE1_1("-MS_SPLICE- xcon=%d.", 
		    m_current_xcon);

    if (m_reset_callback != NULL)
    {
	XDEBUG_ASSERT_ZERO("ESP is already handling a reset operation."
			   " Only one at a time allowed!");
	callback(p_user_data, MS_STATUS_ERROR);
    }
    else
    {
	m_reset_callback = callback;
	m_reset_p_user_data = p_user_data;
    }
    
    /* setup event */
    event.type = E_ESP_TRANSITION_EV_RESET;
    
    /* send event to fsm */
    EspTransitionFsm(&event);

    return;
}

/*===========================================================================*/
void ESP_FILTER::ForceReset(_in_ ESP_OPERATION_DONE_CALLBACK callback,
			    _in_ void                        *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO("ForceReset");
    ESP_TRANSITION_EVENT         event;

    XDEBUG_TRACE1_1("-MS_SPLICE- xcon=%d.", 
		    m_current_xcon);

    if (m_reset_callback != NULL)
    {
	XDEBUG_ASSERT_ZERO("ESP is already handling a reset operation."
			   " Only one at a time allowed!");
	callback(p_user_data, MS_STATUS_ERROR);
    }
    else
    {
	m_reset_callback = callback;
	m_reset_p_user_data = p_user_data;
    }
    
    /* setup event */
    event.type = E_ESP_TRANSITION_EV_FORCED_RESET;
    
    /* send event to fsm */
    EspTransitionFsm(&event);

    return;
}


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/*****************************************************************************\
\Filter implementation
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
void ESP_FILTER::AttachFilter(_in_ ITEM               *p_item,
			      _in_ ATTACH_FILTER_TYPE  type,
			      _in_ void               *p_other)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterAttach");
    MS_FILTER *p_other_filter;
    MS_DEST_PUSH *p_other_dest_push;
    MS_SRC_PUSH *p_other_src_push;

    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
					 E_ATTACH_SOURCE_PUSH,
					 (MS_SRC_PUSH*)this);
	    break;
	case E_ATTACH_DEST_PUSH:
	    p_other_dest_push = (MS_DEST_PUSH*)p_other;
	    p_other_dest_push->AttachSource(p_item, this);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    p_other_filter = (MS_FILTER*)p_other;
	    p_other_filter->AttachFilter(p_item,
					 E_ATTACH_DEST_PUSH,
					 (MS_DEST_PUSH*)this);
	    break;
	case E_ATTACH_SOURCE_PUSH:
	    p_other_src_push = (MS_SRC_PUSH*)p_other;
	    p_other_src_push->AttachDest(p_item, this);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid attach filter type");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::DetachFilter(_in_ ITEM               *p_item,
			      _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterDetach");
    
    switch (type) {
	case E_ATTACH_DEST_FILTER:
	    DetachDest(p_item);
	    break;
	case E_ATTACH_SOURCE_FILTER:
	    DetachSource(p_item);
	    break;

	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_DEST_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("invalid detach filter type");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *ESP_FILTER::GetSource(_in_ ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterGetSource");

    MS_XERR_AB(m_p_attached_src != NULL);

    return m_p_attached_src->SrcPushCast2Filter();

XDEBUG_EXIT_POINT:
    return NULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *ESP_FILTER::GetDest(_in_ ITEM *p_item)
{
    return m_p_attached_dest->DestPushCast2Filter();
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::Command(_in_ CMD *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("FilterCommand");

    MS_ASSERT((p_cmd->type >= E_CMD_TYPE_INVALID) &&
	      (p_cmd->type <= E_CMD_TYPE_LAST));

    switch (p_cmd->type)
    {
	case E_CMD_TYPE_SOURCE:
	    Command(NULL, &p_cmd->data.src_cmd);
	    break;
	case E_CMD_TYPE_DEST:
	    Command(NULL, &p_cmd->data.dest_cmd);
	    break;
	case E_CMD_TYPE_INVALID:
	case E_CMD_TYPE_LAST:
	    MS_ASSERT_ZERO("unknown command type");
	    break;
    }
    return;
}

/*****************************************************************************\
\SrcPush interface implementation
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
void ESP_FILTER::AttachDest(_in_ ITEM                *p_item,
			    _in_ MS_DEST_PUSH *p_attached_dest)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachDest");
    XDEBUG_TRACE2_0("");

    m_p_attached_dest = p_attached_dest;

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::DetachDest(_in_ ITEM          *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPushDetachDest");

    /* Dynamic: should not detach source while one item is being destructed.
       must be done only when the last item is destructed. */
    if (m_num_items == 0)
    {
	m_p_attached_dest = (MS_DEST_PUSH*)NULL;
    }
    else
    {
	XDEBUG_TRACE1_2("ESP detach dest 0x%x, num_items=%d, do nothing... ",
			m_p_attached_dest, 
			m_num_items);
    }

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *ESP_FILTER::SrcPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::Command(_in_ MS_DEST_PUSH   *p_caller,
			 _in_ const SRC_CMD         *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("Command");

    MS_ASSERT((p_command->tag > E_SRC_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_SRC_CMD_LAST_TAG));

    switch(p_command->tag)
    {
	case E_SRC_CMD_FRAME_PROCESSED_TAG:
	    /* cannot happen on live, since there is no 
	       pumping through filters in live! */
	    MS_ASSERT(m_p_item->GetXconType() != MS_XCON_TYPE_LOCAL_LIVE);
	    break;

	case E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG:
	    /* nothing to be done besides passing them on */
	    break;

	case E_SRC_CMD_FILE_READY:
	case E_SRC_CMD_SET_POSITION_TAG:
	case E_SRC_CMD_REMUX_RESET:
	case E_SRC_CMD_HIT_ME:
	case E_SRC_CMD_READ_REQUERIMENT_INFO_TAG:
	case E_SRC_CMD_FRAME_DECODED:
	case E_SRC_CMD_UNDEF_TAG:
	case E_SRC_CMD_LAST_TAG:
	    /* all the rest should not occur */
	    MS_ASSERT_ZERO("unexpected command");
	    break;
        default:
            if (NULL != m_p_attached_src)
            {
                XDEBUG_TRACE1_1("passing command (%d) to src" , p_command->tag);
                m_p_attached_src->Command(this, p_command);
            }
            break;
    }

    if (m_p_attached_src != NULL)
    {
	/* all commands are passed on to source */
	m_p_attached_src->Command(this, p_command);
    }
    else
    {
	/* need to add assert here that this can happen only
	   if connection type is Local Live. */
	/* workaround for DEST_FINISHED_CONSUMING_DATA - this event will be 
	   raised by the decoder immediately when the decoder is started, regardless
	   whether there is a chosen chain source or there is pumping. */
	MS_XERR_AB((m_p_item->GetXconType() == MS_XCON_TYPE_LOCAL_LIVE) ||
		   (p_command->tag == E_SRC_CMD_DEST_FINISHED_CONSUMING_DATA_TAG));
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::QueryProp(_in_ MS_DEST_PUSH *p_caller,
			   _in_ SRC_PUSH_QUERY      *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("QueryProp");

    MS_ASSERT((p_query->tag > E_SRC_PUSH_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_SRC_PUSH_QUERY_TAG_LAST));

    switch(p_query->tag)
    {
	case E_SRC_PUSH_QUERY_TAG_BUFFER:
	case E_SRC_PUSH_QUERY_TAG_READ_REQUIREMENTS:
	    /* passing on to source */
	    MS_XERR_AB(m_p_attached_src != NULL);
	    m_p_attached_src->QueryProp(this, p_query);
	    break;

	case E_SRC_PUSH_QUERY_TAG_NEXT_AVAILABLE_PACKET:
	case E_SRC_PUSH_QUERY_TAG_INVALID:
	case E_SRC_PUSH_QUERY_TAG_LAST:
	    MS_ASSERT_ZERO("Invalid query in ESP");
	    break;
    }

XDEBUG_EXIT_POINT:    
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::SetThreshold(_in_ MS_DEST_PUSH *p_caller,
			      _in_ XULONG               num_bytes)
{
    XDEBUG_DEFINE_FUNC_INFO("SetThreshold");

    MS_XERR_AB(m_p_attached_src != NULL);
    /* pass on to source */
    m_p_attached_src->SetThreshold(this, num_bytes);

XDEBUG_EXIT_POINT:    
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::DataWasRead(
    _in_ MS_DEST_PUSH               *p_caller,
    _in_ MS_STATUS                          ms_status,
    _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("DataWasRead");
    XDEBUG_TRACE3_0("");

    ESP_TRANSITION_EVENT event;
    ESP_TRANSITION_EVENT_DATA_WAS_READ data_was_read_event;

    data_was_read_event.info = *p_info;
    data_was_read_event.ms_status = ms_status;

    event.type = E_ESP_TRANSITION_EV_DATA_WAS_READ;
    event.u.p_data_was_read_event = &data_was_read_event;

    /* send event to fsm */
    EspTransitionFsm(&event);
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EmptyBuffersDone(
    _in_ MS_DEST_PUSH *p_caller,
    _in_ MS_STATUS            ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffersDone");
    
    MS_XERR_AB(m_p_attached_src != NULL);

    /* send event up stream */
    m_p_attached_src->EmptyBuffersDone(this, ms_status);

XDEBUG_EXIT_POINT:
    return;
}

/*****************************************************************************\
\DestPush interface implementation
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
void ESP_FILTER::AttachSource(_in_ ITEM               *p_item,
			      _in_ MS_SRC_PUSH *p_attached_src)
{
    XDEBUG_DEFINE_FUNC_INFO("AttachSource");
    
    XDEBUG_TRACE1_2("-MS_SPLICE- Attaching ESP source! attached=0x%x, current=0x%x.",
		    p_attached_src,
		    m_p_attached_src);

    /* KTAL we cannot overide the m_p_attached_src pointer here, since
       we're  maybe in the middle of injection from another source!
       When injection of current source is completed, the high level shall 
       call SwitchChain to switch to the correct source.
       Here we can do one of 2 things:
       1. ignore this attach, do nothing, wait for SwitchChain to set the source.
       2. put all the sources in a static array of pointers to sources - still do not
       choose the source! just wait to SwitchChain to choose it. 
      
       If the current attaches source is NULL, we will attach the current source - we are
       not injecting at this case, and in order to flush all buffers we need a chain.
    */
    if ( NULL == m_p_attached_src )
    {
	m_p_attached_src = p_attached_src ; 
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::DetachSource(_in_ ITEM            *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("DestPushDetachSource");

    XDEBUG_TRACE1_1("-MS_SPLICE- Detaching ESP source! current=0x%x.",
		    m_p_attached_src == NULL);

    /* Dynamic: should not detach source while one item is being destructed.
       must be done only when the last item is destructed. */
    if (m_num_items == 0)
    {
	m_p_attached_src = (MS_SRC_PUSH*)NULL;
    }
    else
    {
	XDEBUG_TRACE1_2("detach source 0x%x, num_items=%d, do nothing... ",
			m_p_attached_src, 
			m_num_items);
    }

    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *ESP_FILTER::DestPushCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::Command(_in_  MS_SRC_PUSH *p_caller,
			 _in_  const DEST_CMD     *p_command)
{
    XDEBUG_DEFINE_FUNC_INFO("Command");

    MS_ASSERT((p_command->tag > E_DEST_CMD_UNDEF_TAG) &&
	      (p_command->tag < E_DEST_CMD_LAST_TAG));

    /*
      pass the command ownwards
      better to do this before handling the command so that
      we will not get events related to the status before the command
      after we chagned our status
    */
    m_p_attached_dest->Command(this, p_command);

    switch (p_command->tag)
    {
	case E_DEST_CMD_SET_SPEED_TAG:
	    /* This command shall be called only if there is no splice point
	       set. If there is strategy change, Splicer/Item shall first
	       reset all previous splice points, only then change the strategy. 
	       sanity check:
	       1. Strategy was not changed OR
	       2. we're on passthrough. */
	    XDEBUG_ASSERT((!IsSpeedStrategyChanged(&m_current_speed, 
						   &(p_command->data.set_speed_data))) ||
			  (m_esp_transition_state == E_ESP_TRANSITION_ST_PASSTHROUGH));

	    m_current_speed = p_command->data.set_speed_data; 

	    if (0==m_current_speed.speed)
	    {
		PtsTimeoutTimerCancel(); 
	    }

	    break;

	case E_DEST_CMD_NEW_PACKET_OFFSET_TAG:
	case E_DEST_CMD_SEND_PMT_DATA:
	case E_DEST_CMD_SRC_REACHED_EDGE_OF_FILE:
	case E_DEST_CMD_STREAMING_MODE:
	    /* ignore */
	    break;

	case E_DEST_CMD_SEEK_WRITE_TAG:
	case E_DEST_CMD_UPDATE_FILE_TAG:
	case E_DEST_CMD_UPDATE_BUFFER_INFO:
	case E_DEST_CMD_ERROR_NOTIFICATION:
	case E_DEST_CMD_STEP_IFRAME:
	    MS_ASSERT_ZERO("Not supported");
	    break;

	case E_DEST_CMD_UNDEF_TAG:
	case E_DEST_CMD_LAST_TAG:
	    MS_ASSERT_ZERO("Unexpected Command");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::QueryProp(_in_ MS_SRC_PUSH *p_caller,
			   _in_ DEST_QUERY         *p_query)
{
    XDEBUG_DEFINE_FUNC_INFO("QueryProp");

    MS_ASSERT((p_query->tag > E_DEST_QUERY_TAG_INVALID) &&
	      (p_query->tag < E_DEST_QUERY_TYPE_LAST));

    /* pass on to destination */
    m_p_attached_dest->QueryProp(this, p_query);
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::ReadNeeded(
    _in_ MS_SRC_PUSH               *p_caller,
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    ESP_TRANSITION_EVENT event;

    /* setup event */
    event.type = E_ESP_TRANSITION_EV_READ_NEEDED;
    event.u.p_read_needed_event = p_info;

    /* send event to fsm */
    EspTransitionFsm(&event);
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::CancelReadNeeded(_in_ MS_SRC_PUSH      *p_caller)
{
    ESP_TRANSITION_EVENT event;

    /* setup event */
    event.type = E_ESP_TRANSITION_EV_CANCEL_READ_NEEDED;

    /* send event to fsm */
    EspTransitionFsm(&event);
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EmptyBuffers(_in_ MS_SRC_PUSH   *p_caller)
{
    XDEBUG_DEFINE_FUNC_INFO("EmptyBuffers");
    XDEBUG_TRACE2_0("");

    /* pass the command on */
    m_p_attached_dest->EmptyBuffers(this);
    return;
}

/*****************************************************************************\
\ESP TRANSITION FSM
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_SetState(_in_ ESP_TRANSITION_STATE new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_SetState");

    /* check if state has indeed changed */
    if (new_state != m_esp_transition_state)
    {
	/* leave in TRACE1, since this doesn't happen too often */
	XDEBUG_TRACE1_2("from %s, to %s",
			EspTransitionStateToString(m_esp_transition_state),
			EspTransitionStateToString(new_state));

	m_esp_transition_state = new_state;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm(_in_ ESP_TRANSITION_EVENT 	*p_event)
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm");

    /* sanity check */
    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
	      (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));
    MS_ASSERT((p_event->type > E_ESP_TRANSITION_EV_INVALID) &&
	      (p_event->type < E_ESP_TRANSITION_EV_LAST));

    XDEBUG_TRACE2_3("IN this=%p received event %s at state %s",
		    this, EspTransitionEventToString(p_event->type),
		    EspTransitionStateToString(m_esp_transition_state));

    /* dispatch to the correct handler */
    switch (p_event->type)
    {
	case E_ESP_TRANSITION_EV_READ_NEEDED:
	    EspTransitionFsm_HandleReadNeededEvent(p_event->u.p_read_needed_event);
	    break;
	case E_ESP_TRANSITION_EV_DATA_WAS_READ:
	    EspTransitionFsm_HandleDataWasReadEvent(p_event->u.p_data_was_read_event);
	    break;
	case E_ESP_TRANSITION_EV_CANCEL_READ_NEEDED:
	    EspTransitionFsm_HandleCancelReadNeededEvent();
	    break;
	case E_ESP_TRANSITION_EV_SET_OUT_POINT:
	    EspTransitionFsm_HandleSetOutPointEvent(p_event->u.p_splice_data_event);
	    break;
	case E_ESP_TRANSITION_EV_OUT_POINT_REACHED:
	    EspTransitionFsm_HandleOutPointReachedEvent(); 
	    break;
	case E_ESP_TRANSITION_EV_SWITCH_CHAIN:
	    EspTransitionFsm_HandleSwitchChainEvent(p_event->u.p_switch_chain_event);
	    break;
	case E_ESP_TRANSITION_EV_SET_IN_POINT:
	    EspTransitionFsm_HandleSetInPointEvent(p_event->u.p_splice_data_event);
	    break;
	case E_ESP_TRANSITION_EV_IN_POINT_REACHED:
	    EspTransitionFsm_HandleInPointReachedEvent();
	    break;
	case E_ESP_TRANSITION_EV_RESET:
	    EspTransitionFsm_HandleResetEvent();
	    break;
	case E_ESP_TRANSITION_EV_FORCED_RESET:
	    EspTransitionFsm_HandleForcedResetEvent();
	    break;
	case E_ESP_TRANSITION_EV_RESET_DONE:
	    EspTransitionFsm_HandleResetDoneEvent(p_event->ms_status);
	    break;
	case E_ESP_TRANSITION_EV_SELECT_SOURCE_DONE:
	    EspTransitionFsm_HandleSelectSourceDoneEvent(p_event->ms_status);
	    break;
	case E_ESP_TRANSITION_EV_JIT_EXPIRED:
	    EspTransitionFsm_HandleJitExpiredEvent();
	    break; 
	case E_ESP_TRANSITION_EV_INVALID:
	case E_ESP_TRANSITION_EV_LAST:
	    MS_ASSERT_ZERO("Invalid event");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleReadNeededEvent(
    _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleReadNeededEvent");
    DEST_PUSH_READ_NEEDED_INFO read_needed_info = *p_info;
    XBOOL                      should_send_read_needed = XTRUE;
    XBOOL                      should_fake_dwr = XFALSE;
    ITEM_EVENT                 item_event;
    XI64                       end_packet64;
    XULONG                     num_packet;
    /* this is used later in the function, for estimated packet fix*/
    XI64                       xi64_estimation_addition; 

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	    /* need to send initial splice discontinuity at the first 
	       read needed after splice */
	    if (m_splice_discontinuity_required == XTRUE)
	    {
		/* add splice discontinuity in-band command to the 
		   dest content header that was received from source */
		BuildDiscontinuityCmd(
		    &read_needed_info.header.in_band_command,
		    DEST_IN_BAND_CMD_ACTION_TIME_BEFORE,
		    DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_SPLICE_EX,
		    DEMUX_CHUNKINPUT_SPLICE_VALID_STREAM_PTS);
		/* clear the first RN flag */
		m_splice_discontinuity_required = XFALSE;
	    }
	    break;
	    
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	    if (XTRUE == m_splice_discontinuity_required) 
	    {
		XDEBUG_WARN1_0("-MS_SPLICE- building splice discontinuity for start live in subst in out point packet"); 
		BuildDiscontinuityCmd( 
		    &read_needed_info.header.in_band_command, 
		    DEST_IN_BAND_CMD_ACTION_TIME_BEFORE, 
		    DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_SPLICE_EX,
		    DEMUX_CHUNKINPUT_SPLICE_VALID_OFFSET_FROM_LIVEPCR); 
		m_splice_discontinuity_required = XFALSE;
	    }

        if (IsOutPtsEnabledAndShouldRegistered(&(p_info->header)))
	    {
		/* if we got here, this means that play->play substitution
		   shall be done with out PTS, and the time in the dest_contet_header
		   arrived to register to the out-PTS */
		XDEBUG_TRACE1_1("-MS_SPLICE- detect PTS registration time in header "
				"speed=%d.",
				m_current_speed.speed);
		    
		/* @note should hold the read needed request till the 
		   registration to proc until is done - to make sure we
		   won't miss the event. However, we can simply assume that 
		   both requests will go to same CDI server, and will be 
		   done one after another anyway. Since both display_chunk and remux
		   filters were written under the same assumption of 1 CDI server per 
		   connection, if we change it, the code will be changed all over */
		EspTransitionFsm_SetState(
		    E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS);	    
		    
		RegisterProcessUntil(MS_ESP_PROXY_TRIGGER_TYPE_PTS);
	    }
	    else /* packet boundary */
	    {	 /* check which speed we're at. In forward, go no further than splice point chunk, cut if needed.
		    stall the chain if boundary reached by holding off read needed. */
		if (IS_FORWARD(m_current_speed))
		{
		    /* if the current packet is estimated, we need to push it forward according to the 
		       estimated time of the switch point definition */
		    if (XTRUE == m_current_splice_data.current_stream_data.is_estimated_time_packet)
		    {
			if (XI64GE(&read_needed_info.header.last_packet_time_stamp,&m_current_splice_data.current_stream_data.time))
			{
			    XI64SetLong(&xi64_estimation_addition,0,1); 
			    XI64Sub(&m_current_splice_data.current_stream_data.packet, &read_needed_info.header.first_packet_number, &xi64_estimation_addition);
			}
			else
			{
			    XI64SetLong(&xi64_estimation_addition, 0, ((read_needed_info.header.num_bytes + read_needed_info.header.num_bytes_aux) / 188) + 1); 
			    XI64Add(&m_current_splice_data.current_stream_data.packet, &read_needed_info.header.first_packet_number, &xi64_estimation_addition); 
			}
		    }
		    SplitForwardHeaderIfNeeded(&read_needed_info.header, 
					       &m_vboundary_detected,
					       &should_send_read_needed);
		}
		else /*RW*/
		{ /*In (smooth) RW, it's more complex: */
		    SplitReverseHeaderIfNeeded(&read_needed_info.header,
					       &m_header,
					       &should_fake_dwr,
					       &should_send_read_needed,
					       &m_vboundary_detected);
		    
		}/*end if FORWARD*/		
	    }
	    if (m_vboundary_detected == XTRUE)
	    {
		XDEBUG_TRACE1_6("-MS_SPLICE- detect vboundary in header: splice_packet=[%ld, %lu], "
				"header.first_packet=[%ld, %lu], header.num_bytes=[%lu], speed=%d, ",
				MSUTILS::XI64Hi(&m_current_splice_data.current_stream_data.packet),
				MSUTILS::XI64Low(&m_current_splice_data.current_stream_data.packet),
				MSUTILS::XI64Hi(&read_needed_info.header.first_packet_number),
				MSUTILS::XI64Low(&read_needed_info.header.first_packet_number),
				read_needed_info.header.packet_bytes_data,
				m_current_speed.speed);
	    }
	    /* if we got till here and didn't find virtual boundary, we might hit 
	       a real edge of file.. */
	    num_packet = read_needed_info.header.packet_bytes_data / 188;
	    XI64SetLong(&end_packet64, 0, num_packet);
	    XI64Add(&end_packet64, &read_needed_info.header.first_packet_number, &end_packet64);

	    if ( XFALSE == m_current_splice_data.current_stream_data.is_main_asset )
	    {
		if (XTRUE == HasReachedRealEnd(p_info,end_packet64))
		{
		    XDEBUG_WARN1_7("-MS_SPLICE- detect REAL EDGE in header: splice_packet=[%ld, %lu], "
				   "header.first_packet=[%ld, %lu], header.num_bytes=[%lu], speed=%d, edge=%s.",
				   MSUTILS::XI64Hi(&m_current_splice_data.current_stream_data.packet),
				   MSUTILS::XI64Low(&m_current_splice_data.current_stream_data.packet),
				   MSUTILS::XI64Hi(&read_needed_info.header.first_packet_number),
				   MSUTILS::XI64Low(&read_needed_info.header.first_packet_number),
				   read_needed_info.header.packet_bytes_data,
				   m_current_speed.speed,
				   (read_needed_info.header.is_begin_of_file ? "BOF" : "EOF"));
		    /* if reached real BOF/EOF, consider that boundary was reached, since 
		       we may have cases that there is no packet boundary and Ad shall be played
		       from bof to eof. */
		    m_vboundary_detected = XTRUE;
		}
	    }
	    /* if 
	       1. reached vboundary 
	       2. whole header is after boundary
	       3. no in-band command in header   
	       no need to pass on the read needed request. 
	       Instead, check if need to raise injection_completed here. */

	    if ((m_vboundary_detected == XTRUE) && 
		(should_send_read_needed == XFALSE) &&
		(m_bytes_waiting_dwr == 0))
	    {
		/* if we are transitioning without discontinuity, we must have 
		   packet boundary for both current and next streams */
		XDEBUG_ASSERT((m_current_splice_data.next_stream_data.point_type_bitmask &
			       E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET) != 0);
	
		/* boundary was seen and also got DWR for all 
		   injected data with status OK */
		EspTransitionFsm_SetState(
		    E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH);
		    
		/* clear the flag */
		m_vboundary_detected = XFALSE;
		    
		/* raise injection completed event */
		item_event.type = E_ITEM_EVENT_TYPE_INJECTION_COMPLETED;
		m_p_item->RaiseEvent(&item_event);
	    }
	    
    
	    break;
	    
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	    if (XTRUE == m_splice_discontinuity_required) 
	    {
		XDEBUG_WARN1_0("-MS_SPLICE- building splice discontinuity for start live in subst in passthrough"); 
		BuildDiscontinuityCmd( 
		    &read_needed_info.header.in_band_command, 
		    DEST_IN_BAND_CMD_ACTION_TIME_BEFORE, 
		    DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_SPLICE_EX,
		    DEMUX_CHUNKINPUT_SPLICE_VALID_OFFSET_FROM_LIVEPCR); 
		m_splice_discontinuity_required = XFALSE;
	    }
	    break ; 
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
 	    /* @note if out-point is PTS, no need to cut the header at packet boundary
	       at all, since we expect the driver to stop us at PTS and start discard
	       any data afterwards (also the current state machine should ignore RN 
	       after PTS splice point has been detected. */
	    break;

	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	    /* since the rest of the chain is not aware to splice point, we may receive
	       the next read needed while raising "injection completed" and before 
	       the pumping had a chance to be stopped.
	       
	       In that case, we could just return DataWasRead immediately with processing_done, 
	       but this will cause the source filter to immediately call ReadNeeded again if
	       there is more data to push.
	       In order to prevent this loop, I prefer to ignore this read needed, which will stuck
	       the streaming, and wait for the stop pumping, which will cause CancelReadNeeded and 
	       return DataWasRead on all data. */
	    should_send_read_needed = XFALSE;

	    /* sanity check - if cut on packet, there should be no dwr bytes */
	    MS_ASSERT((m_esp_transition_state != E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH) ||
		      (m_bytes_waiting_dwr == 0));
	    break;

	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    /* the unregister must return a callback before any other action is allowed */
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at unexpected state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state. waiting for switch!");
	    break; 
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event ReadNeeded occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

    if (should_send_read_needed == XTRUE)
    {
        if (m_current_xcon == m_primary_xcon)
        {
            /* The Read needed command below tells the following filter
               that it can read data from the buffer. From a "TOO LATE" point
               of view, once the header was sent to the next filter, it is "injected",
               as it has passed the ESP filter and now it is under the following filter
               responsibility.
               So we mark the leading injected packet, in order to notify too late.
            */
            CalcHeaderEndPacket(&read_needed_info.header, &end_packet64);
            SetLeadingInjectedPacket(&read_needed_info.header.first_packet_number, &end_packet64);

            /* Check saved primary out-point, if any, for the "too late" condition */
            if (m_primary_out_point.splice_point_type == E_MS_SPLICE_POINT_TYPE_OUT)
            {
                if (IsOutPointTooLate(&m_primary_out_point))
                {
                    SPLICER::SplicePointIsTooLate(m_current_xcon);
                }
                else /* Out-point is in time */
                {
                    ESP_TRANSITION_EVENT event;
                    event.type = E_ESP_TRANSITION_EV_SET_OUT_POINT;
                    event.u.p_splice_data_event = &m_primary_out_point;
                    EspTransitionFsm(&event);
                }

                /* The saved out-point has been processed, so reset it */
                memset(&m_primary_out_point, 0, sizeof(MS_SPLICE_DATA));
            }
        }
        else /* Substitution */
        {
            SPLICER::SetLastInjectionData(m_current_xcon, read_needed_info.header.first_packet_time_stamp);
        }

        m_bytes_waiting_dwr += DESTINATION_HEADER_GET_TOTAL_BYTES(read_needed_info.header);
        m_p_attached_dest->ReadNeeded(this, &read_needed_info);
    }

    if (should_fake_dwr)
    {
        SRC_PUSH_DATA_WAS_READ_INFO dwr_info = {DESTINATION_HEADER_GET_TOTAL_BYTES(m_header), XFALSE};

        MS_ASSERT(!m_vboundary_detected); /*shouldn't get here if done with inj*/

        XDEBUG_TRACE1_1("Faking DWR for %lu bytes", dwr_info.bytes_read);
        SendDataWasRead(MS_STATUS_OK, &dwr_info);
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::RegisterJitAlarm(void)
{
    XI64 stc_value;

    m_jit_alarm_set = XTRUE ;

    XI64SetLong(&stc_value, 0, EspPTSIntervalForJITNotification); /* wait for a time diff from switch time */
    XI64Sub(&stc_value, &m_current_splice_data.current_stream_data.pts, &stc_value);
    RegisterClockSyncEvent(&stc_value);
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::NotifyDisplayedXconChanged(XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyDisplayedXconChanged");

    if ((m_vboundary_detected == XTRUE) &&
        (m_bytes_waiting_dwr == 0) &&
        (m_esp_transition_state == E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET) &&
        (m_is_in_cancel_read_needed_out_point_packet == XFALSE) &&
        (IS_SMOOTH(m_current_speed)) &&
        (IS_FORWARD(m_current_speed)) &&
        (XFALSE == m_jit_alarm_set))
    {
        MS_MIL_DBG_0("Register JIT alarm");
        RegisterJitAlarm();
    }
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleDataWasReadEvent(
    _in_ const ESP_TRANSITION_EVENT_DATA_WAS_READ *p_data_was_read)
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleDataWasReadEvent");
    ITEM_EVENT                  item_event;
    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;
    MS_STATUS                   status = MS_STATUS_OK;

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    /* sanity check */
    XERR_AB(p_data_was_read->ms_status == MS_STATUS_OK);

    XDEBUG_TRACE1_3("m_bytes_waiting_dwr=%lu, p_data_was_read->info.bytes_read= %lu "
		    "p_data_was_read->info.processing_done=%d", 
		    m_bytes_waiting_dwr,
		    p_data_was_read->info.bytes_read,
		    p_data_was_read->info.processing_done);
    
    if(p_data_was_read->info.processing_done == XTRUE)
    {
	m_bytes_waiting_dwr = 0;
    }
    else
    {
	XERR_AB(m_bytes_waiting_dwr >= p_data_was_read->info.bytes_read);
	m_bytes_waiting_dwr -= p_data_was_read->info.bytes_read;
    }
    if (m_should_raise_fp_on_dwr) 
    {
	XDEBUG_TRACE1_0("-MS_SPLICE- RAISING PTS SEEN event");
	item_event.type = E_ITEM_EVENT_TYPE_PTS_SEEN;
	item_event.u.error.status = MS_STATUS_OK; /* successful PTS_SEEN */
	m_p_item->RaiseEvent(&item_event);
	m_should_raise_fp_on_dwr = XFALSE;
    }
    
    
    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	    if ((m_vboundary_detected == XTRUE) && 
		(m_bytes_waiting_dwr == 0) &&
		(p_data_was_read->info.processing_done == XTRUE) && 
		(m_is_in_cancel_read_needed_out_point_packet == XFALSE))
	    {
		/* register Just In Time alarm */
		if (IS_SMOOTH(m_current_speed) && IS_FORWARD(m_current_speed))
		{
                    if (m_current_xcon == SPLICER::GetCurrentDisplayedXcon(m_current_xcon))
                    {
                        MS_MIL_DBG_0("Register JIT alarm");
                        RegisterJitAlarm();
                    }
                    else
                    {
                        XDEBUG_WARN1_0("jit alarm registration delayed, probably because of low bitrate of ad");
                    }
		}
		else
		{
		    /* boundary was seen and also got DWR for all 
		       injected data with status OK */
		    
		    EspTransitionFsm_SetState(
			E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH);
		    
		    /* clear the flag */
		    m_vboundary_detected = XFALSE;
		    
		    /* raise injection completed event */
		    item_event.type = E_ITEM_EVENT_TYPE_INJECTION_COMPLETED;
		    m_p_item->RaiseEvent(&item_event);
		}
	    }
	    else
	    {
		m_is_in_cancel_read_needed_out_point_packet = XFALSE ; 
		/* did not reach boundary yet - pass on the data was read */
		SendDataWasRead(p_data_was_read->ms_status,
				&p_data_was_read->info);
	    }
	    break;
	    
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	    /* pass on the data was read */
	    SendDataWasRead(p_data_was_read->ms_status,
			    &p_data_was_read->info);
	    break;
	    
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
	    if (XTRUE == m_is_in_cancel_read_needed_discont_chunk)
	    {
		if (XTRUE == p_data_was_read->info.processing_done)
		{
		    m_is_in_cancel_read_needed_discont_chunk = XFALSE;
		    data_was_read_info.processing_done = XTRUE;
		    data_was_read_info.bytes_read = 0;
		    SendDataWasRead(status,
				    &data_was_read_info);
		}
	    }
	    else if (XTRUE == m_waiting_for_out_point_reached_after_jit)
	    {
		if (XTRUE == p_data_was_read->info.processing_done)
		{
		    EspTransitionFsm_SetState(
			E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS);								
		    m_waiting_for_out_point_reached_after_jit = XFALSE; /*clear the flag, back to normal flow, 
									  expecting only out PTS now*/
		}
	    } 
	    else 
	    {
		MS_ASSERT(XTRUE == m_splice_discontinuity_was_sent);
		m_vboundary_detected = XFALSE;
		m_splice_discontinuity_was_sent = XFALSE  ; 
		EspTransitionFsm_SetState(E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH);
		item_event.type = E_ITEM_EVENT_TYPE_INJECTION_COMPLETED;
		m_p_item->RaiseEvent(&item_event);			
	    }
	    break; 
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	    /*send back the data was read only if discontinuity  was not set*/
	    if (XFALSE == m_splice_discontinuity_was_sent)
	    {
		SendDataWasRead(p_data_was_read->ms_status,
				&p_data_was_read->info);
	    }
	    m_is_in_cancel_read_needed_out_point_packet = XFALSE ; 
	    break;
	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
	    /* the unregister must return a callback before any other action is allowed */
	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	    /* if reached PTS boundary, the source filter will continue
	       sending read needed requests, but these requests shall not be 
	       passed to dest filter, since the injection must stop - 
	       So it is not reasonable to have DWR in this case! 
	       We can only expect one data was read for emptying the queue in 
	       display_chunk..
	       But now there is MSCQ1572774 drivers having trouble if we flush chunk input before switch..
	       So we son't empty display chunk in HandleCancelReadNeededEvent, but rather wait for DWR here.
	    */
	    XDEBUG_WARN1_1("Event DataWasRead occurred at %s, should occur only for last chunks after cancel", EspTransitionStateToString(m_esp_transition_state)); 
	    if (XTRUE == m_wait_last_chunks_in_cancel)
	    {
		if (0 == m_bytes_waiting_dwr)
		{
		    m_wait_last_chunks_in_cancel = XFALSE;
		    data_was_read_info.processing_done = XTRUE;
		    data_was_read_info.bytes_read = 0;
		    SendDataWasRead(status,
				    &data_was_read_info);
		}
		else/*otherwise we're in trouble:still not all data was read but we're in cancel already!*/
		{
		    XDEBUG_WARN1_0("Not sending *any* DWR until everything done: we were asked to cancel!");
		}
				
	    }
	    else
	    {
		/* pass on the data was read */
		SendDataWasRead(p_data_was_read->ms_status,
				&p_data_was_read->info);
	    }
	    break ; 

		   
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    XDEBUG_ERR1_1("Event DataWasRead occurred at unexpected state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event DataWasRead at unexpected state. waiting for switch!");
	    XERR_RAISE(status, MS_STATUS_ERROR);
	    break; 

	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event DataWasRead occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    XERR_RAISE(status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    if (status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_3("DWR Failed! m_bytes_waiting_dwr=%lu, bytes_read=%lu, status=%d.",
		      m_bytes_waiting_dwr,
		      p_data_was_read->info.bytes_read,
		      status);
	data_was_read_info.processing_done = XTRUE;
	data_was_read_info.bytes_read = 0;
	SendDataWasRead(status,
			&data_was_read_info);
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleCancelReadNeededEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleCancelReadNeededEvent");

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	    /* if we reached packet boundary, we must have received dwr
	       for all bytes from the destination */
            SendEmptyDataWasReadAtBoundary();
	    break;

	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	    /* if reached PTS by ES processor, we're not sure
	       whether there is still data waiting to be read at 
	       chunk input (both on CDI and on splicing guidelines there
	       are no rules of dependency between "chunk completed" event
	       and ES Processor events - we may want to have such rule in the 
	       future, that ESP event must be raised only after chunk is 
	       completed, but for now we must handle this case here) */
	    /* MSCQ1572774 : in HD we can send injection complete having few chunks still not reported, 
	       and then we get the cancel call*/
            /* In speed zero we are waiting for chunk completed, so the chain is stuck.
               an attemp to stop the connection will cause the chain to get stuck.
               so we need to flush on speed zero.
             */
            if(0 != m_bytes_waiting_dwr)
            {
                if (m_current_speed.speed == 0)
                {
                    m_p_attached_dest->CancelReadNeeded(this);
                }
                else
                {
                    m_wait_last_chunks_in_cancel = XTRUE;
                }
            }
            else
            {
                /* After reaching state PTS_REACHED_WAIT_SWITCH, we ignore any */
                /* ReadNeeded received from source. So when switch initiated, will get */
                /* CancelReadNeeded even if all m_bytes_waiting_dwr is 0 */
                /* If we get CancelReadNeeded, send an DataWasRead with processing_done */
                XDEBUG_TRACE1_0("SendEmptyDataWasRead for CancelReadNeeded as m_bytes_waiting_dwr == 0");
                SendEmptyDataWasReadAtBoundary();
            }
	    break;
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	case E_ESP_TRANSITION_ST_PASSTHROUGH:

	    XDEBUG_ASSERT(m_bytes_waiting_dwr != 0);
	    m_p_attached_dest->CancelReadNeeded(this);

	    break ; 
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
            XDEBUG_TRACE1_1("CancelReadNeeded requested in E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR. m_bytes_waiting_dwr=%lu",
                            m_bytes_waiting_dwr);
	    m_is_in_cancel_read_needed_discont_chunk = XTRUE;
            /* If CancelReadNeeded is requested while ESP is in E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR
             * (for eg.in the case set speed 0),issue a CancelReadNeeded to destination. And before that
             * make sure there is no bytes waiting to be read in the buffer.
             */
            XDEBUG_ASSERT(m_bytes_waiting_dwr == 0);
            m_p_attached_dest->CancelReadNeeded(this);
	    break;
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	    /* during simple injections - pass on CancelReadNeeded */
	    /* note - at all these cases, there is no check that the cancel
	       is indeed only when there is read needed pending... */
	    if (XFALSE == m_splice_discontinuity_was_sent)
	    {
		XDEBUG_ASSERT(m_bytes_waiting_dwr != 0);
		m_p_attached_dest->CancelReadNeeded(this);
	    }
	    else
	    {
	        /* if we reached packet boundary, we must have received dwr
		   for all bytes from the destination */
                SendEmptyDataWasReadAtBoundary();
	    }
	    break;
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
            /* We may be at the boundary but not have set the jit alarm,
             * so could get here with m_bytes_waiting_dwr == 0, but
             * m_jit_alarm_set == XFALSE
             */
	    if (XFALSE == m_jit_alarm_set)
            {       
                if (m_bytes_waiting_dwr != 0)
	        {
		    m_is_in_cancel_read_needed_out_point_packet = XTRUE;
		    m_p_attached_dest->CancelReadNeeded(this);
                }
                else
                {
                    XDEBUG_WARN1_0("jit_alarm must be delayed, send DWR");
                    SendEmptyDataWasReadAtBoundary();
                }
	    }
	    else
	    {
		/* if we reached packet boundary, we must have received dwr
		   for all bytes from the destination */
                SendEmptyDataWasReadAtBoundary();
	    }
	    break ;

	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    XDEBUG_ERR1_1("Event CancelReadNeeded occurred at unexpected state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event CancelReadNeeded at unexpected state. waiting for switch!");
	    break;
	    
	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event DataWasRead occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleSetOutPointEvent(
    _in_ MS_SPLICE_DATA *p_splice_data_event)
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleSetOutPointEvent");

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    /* sanity check */
    XERR_AB(IsSplicePointValid(p_splice_data_event, E_MS_SPLICE_POINT_TYPE_OUT) == XTRUE);

    switch(m_esp_transition_state)
    {
        case E_ESP_TRANSITION_ST_PASSTHROUGH:
            /* save current splice data - will need it for unregistration, if needed,
               and for sending splice discontinuity. */
            m_current_splice_data = *p_splice_data_event;

            if ((m_current_splice_data.current_stream_data.point_type_bitmask &
                 E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET) != 0)
            {
                /* if out point contains stream time (based on packet number), just
                   wait for vboundary in the header. No need to register to ESP device. */
                EspTransitionFsm_SetState(E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET);
            }
            else
            {
                /* sanity check - we must have PTS data at this point, otherwise out point
                   is not valid. */
                XERR_AB((m_current_splice_data.current_stream_data.point_type_bitmask &
                         E_MS_SPLICE_POINT_DATA_TYPE_PTS) != 0);

                /* there is no packet number data in the out-point given.
                   we may be in Live connection or in Playback connection that
                   in near-live - register to driver. */
                EspTransitionFsm_SetState(E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS);

                RegisterProcessUntil(MS_ESP_PROXY_TRIGGER_TYPE_PTS);
            }
            break;

        case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
            XDEBUG_TRACE1_0("-MS_SPLICE- Did we reach near-live scenarios already?");
            m_current_splice_data = *p_splice_data_event;
            break;

        case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
            /* queue event */
            m_pending_out_point = *p_splice_data_event;

            /* note that if the next out point is PTS only, we could register
               to the drivers - and let ES Processor device queue the requests.

               @tbd this is an optimization that we may need to implement in the
               future (for both packet and PTS out points) to solve possible case of
               starting live or play with substitution, while in-point is very close
               to the out-point back to main asset. */
            EspTransitionFsm_SetState(E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING);
            break;

        case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
            XDEBUG_TRACE1_0("-MS_SPLICE- Did we reach near-live scenarios already?");

            m_pending_out_point = *p_splice_data_event;
            break;

        case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
            XDEBUG_TRACE1_1("-MS_SPLICE- update of out point in state %s",
                            EspTransitionStateToString(m_esp_transition_state));

            m_current_splice_data = *p_splice_data_event;
            break;

        case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
        case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
        case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
        case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
            /* If out-point was already reached, and an event was raised to the high
               level, an update to the out-point is not expected. */
            XDEBUG_ERR1_1("-MS_SPLICE- Out point already reached! not expected at state %s",
                          EspTransitionStateToString(m_esp_transition_state));
            MS_ASSERT_ZERO("-MS_SPLICE- Out point already reached! not expecting update!");
            break;

            case E_ESP_TRANSITION_ST_INVALID:
            case E_ESP_TRANSITION_ST_LAST:
            XDEBUG_ERR1_1("Event SetOutPoint occurred at invalid state: %s",
                          EspTransitionStateToString(m_esp_transition_state));
            MS_ASSERT_ZERO("Event occurred at invalid state");
            break;
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleOutPointReachedEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleOutPointReachedEvent");
    ITEM_EVENT item_event;

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
	    m_waiting_for_out_point_reached_after_jit = XFALSE;
	    break; /*do nothing from the state below, will complete on DWR*/
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	    if (XTRUE == m_splice_discontinuity_was_sent)
	    {
		/* clear the flag */
		m_vboundary_detected = XFALSE;
		m_splice_discontinuity_was_sent = XFALSE  ; 
		EspTransitionFsm_SetState(E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH);	    
	    }
	    else
	    {
		EspTransitionFsm_SetState(E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH);	    
	    }
	    
	    /* raise injection completed event */
	    item_event.type = E_ITEM_EVENT_TYPE_INJECTION_COMPLETED;
	    m_p_item->RaiseEvent(&item_event);
	    break;

	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
	    /* according to CDI, reset function shall also flush all notifications.
	       however, there is a race between receiving the notification from 
	       CDI and calling reset, and we may receive the notification here.
	       Since the reset was not done yet in this case, and when it is 
	       done it will also fix the device's state, we can just ignore
	       this notification. */
	    XDEBUG_TRACE1_0("received PTS notification while waiting for "
			    "reset to be done - ignoring.");
	    break;
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	    XDEBUG_TRACE1_0("out point reached - Ignore");
	    break;
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:

	    /* clear the flag */
	    m_vboundary_detected = XFALSE;

	    EspTransitionFsm_SetState(E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH);	    
	    
	    /* raise injection completed event */
	    item_event.type = E_ITEM_EVENT_TYPE_INJECTION_COMPLETED;
	    m_p_item->RaiseEvent(&item_event);
	    break ; 
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    /* cannot reach PTS out point, unless we are in state that 
	       waits for out point PTS! */
	    XDEBUG_ERR1_1("-MS_SPLICE- Out point reached at unexpected state %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("-MS_SPLICE- Out point reached at unexpected state!");
	    break; 
	    
	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event OutPointReached occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleSwitchChainEvent(
    _in_ ESP_TRANSITION_EVENT_SWITCH_CHAIN_DATA *p_switch_chain_data)
{
    XBOOL should_call_switch_chain_callback = XTRUE;
    MS_STATUS ms_status = MS_STATUS_OK;
    ESP_OPERATION_DONE_CALLBACK callback = NULL;

    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleSwitchChainEvent");

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	    /* can happen at 2 cases:
	       1. set position between 2 items. need to switch to the new item.
	       2. start live with substitution - an in-point must be set. */
	    if (m_current_splice_data.splice_point_type == 
		E_MS_SPLICE_POINT_TYPE_INVALID)
	    {		
	        should_call_switch_chain_callback = XFALSE;
                EspTransitionFsm_SetState(
		E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE);

		/* changing item without splicing. 
		   no need to inject discontinuity or to do anything - 
		   just set the correct pointers and PIDs in demux. */
		SelectSource(p_switch_chain_data->p_item,
			     p_switch_chain_data->xcon,
			     p_switch_chain_data->p_src_push);
	    }
	    else /* start live with substitution? */
	    {
		XDEBUG_WARN1_1("-MS_SPLICE- start with substitution on packet boundary, xcon=%d.", 
			       m_current_splice_data.next_stream_data.xcon); 
		SelectSource(p_switch_chain_data->p_item,
			     p_switch_chain_data->xcon,
			     p_switch_chain_data->p_src_push);
		m_splice_discontinuity_required = XTRUE; 
	    }
	    break;

	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	    MS_ASSERT(m_current_splice_data.splice_point_type != 
		      E_MS_SPLICE_POINT_TYPE_INVALID);
	    MS_ASSERT(m_current_splice_data.next_stream_data.xcon == 
		      p_switch_chain_data->xcon);
	    
	    EspTransitionFsm_SetState(
		E_ESP_TRANSITION_ST_WAIT_IN_POINT);
	    
	    /* at this state, need to register process from
	       either PCR or discontinuity (going into playback)
	       1. select source
	       2. register clock sync event
	       3. register process from
	       4. inject discontinuity */
	    SelectSource(p_switch_chain_data->p_item,
			 p_switch_chain_data->xcon,
			 p_switch_chain_data->p_src_push);
	    
	    MS_ASSERT((m_current_splice_data.next_stream_data.point_type_bitmask &
		       E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET) != 0);
	    
	    RegisterProcessFrom(MS_ESP_PROXY_TRIGGER_TYPE_DISCONTINUITY);

	    /* will be added in the next read needed request -
	       note that the next read needed must arrive only 
	       after configuring new PIDs in the filter, for the new xcon
	       that injects the data. These PIDs will be used in the discontinuity. */
	    m_splice_discontinuity_required = XTRUE;
	    break;

	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	    MS_ASSERT(m_current_splice_data.splice_point_type != 
		      E_MS_SPLICE_POINT_TYPE_INVALID);
	    MS_ASSERT(m_current_splice_data.next_stream_data.xcon == 
		      p_switch_chain_data->xcon);
	    
	    if ( (!(IS_SMOOTH(m_current_speed))) || 
		 (!(IS_FORWARD(m_current_speed))) )
	    {
		/* packet->packet transition */
		EspTransitionFsm_SetState(
		    E_ESP_TRANSITION_ST_PASSTHROUGH);

		/* at this state, no need to register process from, since
		   there was no process until beforehead (play to play by packet).
		   Do:
		   1. select source
		   2. register clock sync event */
		SelectSource(p_switch_chain_data->p_item,
			     p_switch_chain_data->xcon,
			     p_switch_chain_data->p_src_push);
		if (!IS_SMOOTH(m_current_speed))
		{
		    XDEBUG_TRACE1_0("MARKING STATE TO RAISE PTS SEEN");
		    m_should_raise_fp_on_dwr = XTRUE;
		}

		MS_ASSERT((m_current_splice_data.next_stream_data.point_type_bitmask &
			   E_MS_SPLICE_POINT_DATA_TYPE_PTS) != 0);
	    }
	    else
	    {
		/* packet->PTS transition */
		MS_ASSERT((m_current_splice_data.next_stream_data.point_type_bitmask &
			   E_MS_SPLICE_POINT_DATA_TYPE_PTS) != 0);

		EspTransitionFsm_SetState(
		    E_ESP_TRANSITION_ST_WAIT_IN_POINT);
		
		/* at this state, need to register process 
		   from PTS (going into live/play main asset)
		   1. ProcessUntil(immediate)
		   2. select source
		   3. register clock sync event
		   4. register process from */
		/* KTAL and NL workaround: process until immediate was removed as BRCM didn't implement this yet
		   we moved it to the point we are injecting splice discontinuity
		   RegisterProcessUntil(MS_ESP_PROXY_TRIGGER_TYPE_IMMEDIATE);
		*/
		SelectSource(p_switch_chain_data->p_item,
			     p_switch_chain_data->xcon,
			     p_switch_chain_data->p_src_push);
		
		RegisterProcessFrom(MS_ESP_PROXY_TRIGGER_TYPE_PTS);
	    }	    
	    break;

	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    XDEBUG_ERR1_1("Event SwitchChain occurred at unexpected state: %s - "
			  "Cannot switch when out-point was not reached!",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");    
	    break;

	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event SwitchChain occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

    if ((should_call_switch_chain_callback == XTRUE) &&
	(m_switch_chain_callback))
    {
	XDEBUG_TRACE1_1("-MS_SPLICE- call switch chain callback, status=%s.",
			MS_COMMON::StatusToString(ms_status));
	/* clear the callback, handle re-entrance.. */
	callback = m_switch_chain_callback;
	m_switch_chain_callback = NULL;

	callback(m_switch_chain_p_user_data, ms_status);
    }
    else
    {
	XDEBUG_TRACE1_2("-MS_SPLICE- Hold the switch chain callback for now, should_call_switch_chain_callback=%s, status=%s.",
			XBOOL_TO_STRING(should_call_switch_chain_callback),
			MS_COMMON::StatusToString(ms_status));
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleSetInPointEvent(
    _in_ MS_SPLICE_DATA *p_splice_data_event)
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleSetInPointEvent");

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));
    
    /* sanity check */
    XERR_AB(IsSplicePointValid(p_splice_data_event, E_MS_SPLICE_POINT_TYPE_IN) == XTRUE);

    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	    /* PTS->packet transition or "start with PCR offset" */
	    /* save current splice data - will need it for unregistration, if needed. */
	    m_current_splice_data = *p_splice_data_event;
	    break ; 
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	    /* case: start live with substitution, set PCR offset */
	    /* save current splice data - will use it when SwitchChain is called. */
	    m_current_splice_data = *p_splice_data_event;
	    m_splice_data_for_start_live_in_subst = *p_splice_data_event;
	    break;

	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	    XDEBUG_WARN1_0("-MS_SPLICE- Got update to in-point. Is it play->play near live? "
			   "Is this scenario acceptable?");

	    /* if updating a splice point, the new data must include 
	       packet number (otherwise there shall be no updates) */
	    XERR_AB((p_splice_data_event->current_stream_data.point_type_bitmask &
		     E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET) != 0);

	    /* verify that the same in point arrived */
	    XERR_AB(SplicePointIsEqual(&m_current_splice_data, p_splice_data_event));
	    m_current_splice_data = *p_splice_data_event;
	    break;

	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    /* we only expect in-point event after out_point was reached */
	    XDEBUG_ERR1_1("Event set in-point occurred at unexpected state: %s - "
			  "Cannot accept in-point when out-point was not reached!",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");    
	    break;

	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event SetInPoint occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleInPointReachedEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleInPointReachedEvent");
    
    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	    XDEBUG_TRACE1_0("-MS_SPLICE- In point reached");
	    EspTransitionFsm_SetState(E_ESP_TRANSITION_ST_PASSTHROUGH);	    
	    break;

	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	    XDEBUG_TRACE1_0("-MS_SPLICE- In point reached, out point pending");

	    m_current_splice_data = m_pending_out_point;
	    memset(&m_pending_out_point, 0, sizeof(MS_SPLICE_DATA));

	    if ((m_current_splice_data.current_stream_data.point_type_bitmask &
		 E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET) != 0)
	    {
		/* if out point contains stream time (based on packet number), just 
		   wait for vboundary in the header. No need to register to ESP device. */
		EspTransitionFsm_SetState(
		    E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET);
	    }
	    else
	    {
		XDEBUG_TRACE1_0("-MS_SPLICE- Did we reach near-live scenarios already?");
		/* sanity check - we must have PTS data at this point, otherwise out point
		   is not valid. */
		XERR_AB((m_current_splice_data.current_stream_data.point_type_bitmask & 
			 E_MS_SPLICE_POINT_DATA_TYPE_PTS) != 0);

		/* there is no packet number data in the out-point given.
		   we may be in Live connection or in Playback connection that
		   in near-live - register to driver. */
		EspTransitionFsm_SetState(
		    E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS);
		
		RegisterProcessUntil(MS_ESP_PROXY_TRIGGER_TYPE_PTS);
	    }
	    break;
	
	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    XDEBUG_ERR1_1("Event in-point reached occurred at unexpected state: %s.",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");    
	    break; 

	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event InPointReached occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleResetEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleResetEvent");
    XBOOL should_call_reset_callback = XTRUE;
    MS_STATUS ms_status = MS_STATUS_OK;
    ESP_OPERATION_DONE_CALLBACK callback = NULL;

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));
    m_waiting_for_out_point_reached_after_jit = XFALSE;
    m_wait_last_chunks_in_cancel = XFALSE;
    m_is_in_cancel_read_needed_discont_chunk = XFALSE;
    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
 	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
	    EspTransitionFsm_SetState(
		E_ESP_TRANSITION_ST_WAIT_UNREGISTER);
	    m_splice_discontinuity_was_sent = XFALSE; 
	    
	    memset(&m_pending_out_point, 0, sizeof(MS_SPLICE_DATA));
	    memset(&m_primary_out_point, 0, sizeof(MS_SPLICE_DATA));
	    memset(&m_current_splice_data, 0, sizeof(MS_SPLICE_DATA));

	    ResetEspConditions();

	    /* reset the timer for out/in PTS timeout */ 
	    if (XTRUE == m_pts_timeout_is_set) 
	    {
		PtsTimeoutTimerCancel(); 
	    }

	    /* wait with the callback till the async command completes */
	    should_call_reset_callback = XFALSE;
	    m_splice_discontinuity_required = XFALSE ; 
	    break;

	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	    /* no need to reset the device, just cancel the 
	       splice data and move to passthrough state */

	    /* as reset is done after pumping was stopped and cancel read needed was sent, 
	       DWR will not return for the splice discontinuity. 
	    */
	    memset(&m_pending_out_point, 0, sizeof(MS_SPLICE_DATA));
	    memset(&m_primary_out_point, 0, sizeof(MS_SPLICE_DATA));
	    memset(&m_current_splice_data, 0, sizeof(MS_SPLICE_DATA));

	    if (XTRUE == m_jit_alarm_set)
	    {
		m_jit_alarm_set = XFALSE; 
		CancelClockSyncEvent();  
	    }   
   
	    EspTransitionFsm_SetState(
		E_ESP_TRANSITION_ST_PASSTHROUGH);	    
	    m_splice_discontinuity_required = XFALSE ; 
	    m_should_raise_fp_on_dwr = XFALSE;
	    break;

	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	    /* do not raise an error here, since if there is 
	       splicer/transition_controller code for set position, 
	       it is reasonable that reset will be called anyway, and 
	       just do nothing if there is no current splice data to reset. */
	    /* remove pending splice data */
	    memset(&m_pending_out_point, 0, sizeof(MS_SPLICE_DATA));
	    memset(&m_primary_out_point, 0, sizeof(MS_SPLICE_DATA));
	    memset(&m_current_splice_data, 0, sizeof(MS_SPLICE_DATA));
	    m_splice_discontinuity_required = XFALSE ; 
	    m_should_raise_fp_on_dwr = XFALSE;
	    break;

	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	    /* when dealing with splicing point, reset is not expected in the 
	       process, since there is no need to cancel any previous splice points. */
	    XDEBUG_TRACE1_1("Got Reset event at state %s. This is OK, but we assume "
			    "that the reset is part of the switch, and not part of stopping item!",
			    EspTransitionStateToString(m_esp_transition_state));
	    break;

        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER: /* already in the middle of reset action */
	    XDEBUG_ERR1_1("Event reset occurred at unexpected state: %s.",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");    
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break; 

	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event Reset occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    if ((should_call_reset_callback == XTRUE) &&
	(m_reset_callback))
    {
	XDEBUG_TRACE1_1("-MS_SPLICE- call reset callback, status=%s.",
			MS_COMMON::StatusToString(ms_status));
	/* clear the callback, handle re-entrance.. */
	callback = m_reset_callback;
	m_reset_callback = NULL;

	callback(m_reset_p_user_data, ms_status);
    }
    else
    {
	XDEBUG_TRACE1_2("-MS_SPLICE- Hold the callback for now, should_call_reset_callback=%s, status=%s.",
			XBOOL_TO_STRING(should_call_reset_callback),
			MS_COMMON::StatusToString(ms_status)); 
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleForcedResetEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleForcedResetEvent");
    XBOOL should_call_reset_callback = XTRUE;
    MS_STATUS ms_status = MS_STATUS_OK;
    ESP_OPERATION_DONE_CALLBACK callback = NULL;

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    /* We only notify MPM about substitution abort for LIVE connections where ForcedReset is */
    /* executed as part of an exception recovery sequence. */
    /* For playback, ForcedReset is only used in a case where we switch from speed 0 to any */
    /* non-smooth speed when in WAIT_SWITCH state so we ignore (not an exception recovery sequence) */
    if(XTRUE == m_is_live_main_asset)
    {
        CDISERVER_NotifyMPMSubstitutionAborted(((ITEM*)m_reset_p_user_data)->GetXconnection(), NULL, NULL);
    }

    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	    EspTransitionFsm_SetState(E_ESP_TRANSITION_ST_WAIT_UNREGISTER);
	    m_splice_discontinuity_was_sent = XFALSE; 
	    m_waiting_for_out_point_reached_after_jit = XFALSE;
	    m_wait_last_chunks_in_cancel = XFALSE;
	    m_is_in_cancel_read_needed_discont_chunk = XFALSE;
	    memset(&m_pending_out_point, 0, sizeof(MS_SPLICE_DATA));
	    memset(&m_primary_out_point, 0, sizeof(MS_SPLICE_DATA));
	    memset(&m_current_splice_data, 0, sizeof(MS_SPLICE_DATA));

	    ResetEspConditions();

	    /* reset the timer for out/in PTS timeout */ 
	    if (XTRUE == m_pts_timeout_is_set) 
	    {
		PtsTimeoutTimerCancel(); 
	    }

	    /* wait with the callback till the async command completes */
	    should_call_reset_callback = XFALSE;
	    m_splice_discontinuity_required = XFALSE ; 

	    m_should_raise_fp_on_dwr = XFALSE;
	    break;

	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    /* already in the middle of reset action */
	    XDEBUG_ERR1_1("Event reset occurred at unexpected state: %s.",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at unexpected state");    
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break; 

	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event Reset occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

XDEBUG_EXIT_POINT:
    if ((should_call_reset_callback == XTRUE) &&
	(m_reset_callback))
    {
	XDEBUG_TRACE1_1("-MS_SPLICE- call reset callback, status=%s.",
			MS_COMMON::StatusToString(ms_status));
	/* clear the callback, handle re-entrance.. */
	callback = m_reset_callback;
	m_reset_callback = NULL;

	callback(m_reset_p_user_data, ms_status);
    }
    else
    {
	XDEBUG_TRACE1_2("-MS_SPLICE- Hold the callback for now, should_call_reset_callback=%s, status=%s.",
			XBOOL_TO_STRING(should_call_reset_callback),
			MS_COMMON::StatusToString(ms_status)); 
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspTransitionFsm_HandleResetDoneEvent(_in_ MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleResetDoneEvent");
    ESP_OPERATION_DONE_CALLBACK  callback;

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
	    /* remove all related notification slots */
	    m_p_notification_array_instance->FreeAllConnectionSlots(m_current_xcon);

	    EspTransitionFsm_SetState(
		E_ESP_TRANSITION_ST_PASSTHROUGH);

	    /* call reset callback */
	    if (m_reset_callback)
	    {
		/* clear the callback, handle re-entrance.. */
		callback = m_reset_callback;
		m_reset_callback = NULL;

		callback(m_reset_p_user_data, ms_status);
	    }
	    break;

	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    XDEBUG_ERR1_1("Event ResetDone occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break; 

	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event ResetDone occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

    return;
}

void ESP_FILTER::EspTransitionFsm_HandleSelectSourceDoneEvent(_in_ MS_STATUS ms_status)
{
    ESP_OPERATION_DONE_CALLBACK  callback;

    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleSelectSourceDoneEvent");

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    switch(m_esp_transition_state)
    {
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:

            EspTransitionFsm_SetState(
                E_ESP_TRANSITION_ST_PASSTHROUGH);

            /* call reset callback */
            if (m_switch_chain_callback)
            {
                XDEBUG_TRACE1_0("MS_SPLICE-Notify Select Source done to item");
                /* clear the callback, handle re-entrance.. */
                callback = m_switch_chain_callback;
                m_switch_chain_callback = NULL;

                callback(m_switch_chain_p_user_data, ms_status);
            }
            break;

        case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
        case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
        case E_ESP_TRANSITION_ST_PASSTHROUGH:
            XDEBUG_TRACE1_1("Event Select Source Done Completed at state: %s",
                        EspTransitionStateToString(m_esp_transition_state));
            break;

        case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
        case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
        case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
        case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
        case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
        case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
            XDEBUG_WARN1_1("Event Select Source Done occurred at invalid state: %s",
                        EspTransitionStateToString(m_esp_transition_state));
            break;

        case E_ESP_TRANSITION_ST_INVALID:
        case E_ESP_TRANSITION_ST_LAST:
        XDEBUG_WARN1_1("Event Select Source Done occurred at invalid state: %s",
                        EspTransitionStateToString(m_esp_transition_state));
            break;
        }

    return;
}


/*****************************************************************************\
\ESP Helper functions
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
XBOOL ESP_FILTER::HasReachedRealEnd( _in_ const DEST_PUSH_READ_NEEDED_INFO *p_info , 
				     _in_ XI64 end_packet64)
{
    bool ret_val = false ; 
    XBOOL x_ret_val ; 
    DEST_PUSH_READ_NEEDED_INFO read_needed_info = *p_info;
    
    if (IS_SMOOTH(m_current_speed))
    {
	ret_val = ((m_vboundary_detected == XFALSE) &&
		   XI64Equal(&end_packet64,&m_current_splice_data.current_stream_data.packet)); 
    }
    else
    {
	ret_val = ((m_vboundary_detected == XFALSE) &&
		   DESTINATION_HEADER_IS_FILE_DONE(read_needed_info.header) && 
		   (XFALSE == read_needed_info.header.is_virtual_boundary_reached)); 
    }

    if (ret_val)
    {
	x_ret_val = XTRUE;  
    }
    else
    {
	x_ret_val = XFALSE;  
    }

    return x_ret_val ; 
    
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::SendEmptyDataWasReadAtBoundary(void)
{
    XDEBUG_DEFINE_FUNC_INFO("SendEmptyDataWasReadAtBoundary");

    SRC_PUSH_DATA_WAS_READ_INFO data_was_read_info;

    /* if we reached boundary, we must have received dwr
       for all bytes from the destination */
    XDEBUG_ASSERT(m_bytes_waiting_dwr == 0);

    /* just send data was read for all pending data */
    data_was_read_info.processing_done = XTRUE;
    data_was_read_info.bytes_read = 0;

    SendDataWasRead(MS_STATUS_OK,
                    &data_was_read_info);
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::SendDataWasRead(_in_ MS_STATUS ms_status,
				 _in_ const SRC_PUSH_DATA_WAS_READ_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("SendDataWasRead");

    MS_XERR_AB(m_p_attached_src != NULL);

    m_p_attached_src->DataWasRead(this, ms_status, p_info);
    
XDEBUG_EXIT_POINT:
    return;
}

/**
 * @brief calculate the end packet for the given header
 *
 * @param p_header dest content header to calculate
 * @param p_end_packet
 *
 * @temporal synchronous, immediate
 * @note     end_packet calculated does not include garbage_bytes from the header
 */
void ESP_FILTER::CalcHeaderEndPacket(_in_ const DEST_CONTENT_HEADER *p_header, _out_ XI64 *p_end_packet)
{
    XDEBUG_DEFINE_FUNC_INFO("CalcHeaderEndPacket");

    XULONG length_of_read_needed_req = p_header->packet_bytes_data;
    XULONG length_of_read_needed_req_in_packets = length_of_read_needed_req / MPEG_PACKET_SIZE;

    /* end packet number = first packet number + number of packets in header -1(as num packets include the first packet) */
    XI64SetLong(p_end_packet, 0, length_of_read_needed_req_in_packets);

    XI64Add(p_end_packet, p_end_packet, &(p_header->first_packet_number));
    XI64Sub(p_end_packet, p_end_packet, &ms_one64);
}

/*---------------------------------------------------------------------------*/
/* MSCQ1094378_KW_MISRA.LOGIC.SIDEEFF */
XBOOL ESP_FILTER::IsOutPtsEnabledAndShouldRegistered(_in_ const DEST_CONTENT_HEADER *p_header)
{
    XBOOL ret = XFALSE;
    if (EspEnablePlaybackPTSOutPoint == XTRUE)
    {
	if (ShouldRegisterOutPTS(p_header) == XTRUE)
	{
	    ret = XTRUE;
	}
    }
    return ret;
}

/*---------------------------------------------------------------------------*/
XBOOL ESP_FILTER::ShouldRegisterOutPTS(_in_ const DEST_CONTENT_HEADER *p_header)
{
    XDEBUG_DEFINE_FUNC_INFO("ShouldRegisterOutPTS");
    XI64 reg_time;
    XI64 header_end_packet;

    if ((m_current_splice_data.current_stream_data.point_type_bitmask &
	 E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET) == 0)
    {
	XDEBUG_TRACE1_0("has only PTS/PCR info, register immediately.");
	return XTRUE;
    }

    /* 1. Play->Play transition using PTS is enabled in config file
       2. current item is main asset - do not allow Ad transition with PTS
       Do we need it?
       3. next item also has time info, so it can use packet-based in-point
       4. Playing smooth and only forward */
    if ((EspEnablePlaybackPTSOutPoint == XTRUE) && /* 1 */
	(m_current_splice_data.current_stream_data.is_main_asset == XTRUE) && /* 2 */
	((m_current_splice_data.next_stream_data.point_type_bitmask & 
	  E_MS_SPLICE_POINT_DATA_TYPE_TIME_PACKET) != 0) &&  /* 3 */
	(IS_SMOOTH(m_current_speed) && IS_FORWARD(m_current_speed))) /* 4 */
    {
	/* calc whether time in header exceeds the PTS registration time:
	   reg_time = out point time - EspPlaybackPTSRegOffsetMilli */
	XI64SetLong(&reg_time, 0, EspPlaybackPTSRegOffsetMilli);
	if (XI64GE(&reg_time, &m_current_splice_data.current_stream_data.time))
	{
	    XDEBUG_WARN1_3("-MS_SPLICE- wired. EspPlaybackPTSRegOffsetMilli %d is bigger than "
			   "the out point time [%ld, %lu]!",
			   EspPlaybackPTSRegOffsetMilli,
			   MSUTILS::XI64Hi(&m_current_splice_data.current_stream_data.time), 
			   MSUTILS::XI64Low(&m_current_splice_data.current_stream_data.time));
	    /* register immediately */
	    /* @tbd do we want to drop such out point, due to time constraint? */
	    return XTRUE;
	}
	else
	{
		/* If current_stream_data (out_point info) is not estimated then it will contains packet_number, */
		/* so compare by packet since packet could be accurate while timer could have some interpolation errors in MW/drivers */
		if(m_current_splice_data.current_stream_data.is_estimated_time_packet == XFALSE)
		{
			/* Get last packet number */
			CalcHeaderEndPacket(p_header, &header_end_packet);

			/* Now see if header_end_packet greater than splice packet */
			/* (i.e) splice_point is present in this chunk */
			if(XI64GE(&header_end_packet, &(m_current_splice_data.current_stream_data.packet)))
			{
				/* PTS registration should be done as we are going to inject splice_point packet */
				XDEBUG_TRACE1_6("PTS registration by packet: header_start_time[%ld,%lu], header_end_time[%ld,%lu], splice_time[%ld,%lu],",
						MSUTILS::XI64Hi(&(p_header->first_packet_time_stamp)),
						MSUTILS::XI64Low(&(p_header->first_packet_time_stamp)),
						MSUTILS::XI64Hi(&(p_header->last_packet_time_stamp)),
						MSUTILS::XI64Low(&(p_header->last_packet_time_stamp)),
						MSUTILS::XI64Hi(&m_current_splice_data.current_stream_data.time),
						MSUTILS::XI64Low(&m_current_splice_data.current_stream_data.time));

				XDEBUG_TRACE1_6("header_start_packet[%ld,%lu], header_end_packet[%ld,%lu], splice_packet[%ld,%lu]",
						MSUTILS::XI64Hi(&(p_header->first_packet_number)),
						MSUTILS::XI64Low(&(p_header->first_packet_number)),
						MSUTILS::XI64Hi(&header_end_packet),
						MSUTILS::XI64Low(&header_end_packet),
						MSUTILS::XI64Hi(&m_current_splice_data.current_stream_data.packet),
						MSUTILS::XI64Low(&m_current_splice_data.current_stream_data.packet));

				return XTRUE;
			}
		}
		else
		{
			/* We only have estimated time so compare the estimated time to header timestamp */
			XI64Sub(&reg_time,
			    &m_current_splice_data.current_stream_data.time,
			    &reg_time);
			if (XI64GE(&(p_header->last_packet_time_stamp), &reg_time))
			{
			/* note: no need to consider smooth rewind, since we
			   only allowed to register PTS at smooth forward */
			return XTRUE;
			}
		}
	}
    }

    return XFALSE;
}

/*---------------------------------------------------------------------------*/
XBOOL ESP_FILTER::IsOutPointTooLate(_in_ const MS_SPLICE_DATA *p_splice_out_point)
{
    XDEBUG_DEFINE_FUNC_INFO("IsOutPointTooLate");
    XBOOL ret_val = XFALSE;

    XDEBUG_TRACE1_5("Checking out-point,speed=%d,leading injected packet=(%ld,%lu),out-point packet=(%ld,%lu)",
           m_current_speed.speed,
           MSUTILS::XI64Hi(&m_leading_injected_packet_number),
           MSUTILS::XI64Low(&m_leading_injected_packet_number),
           MSUTILS::XI64Hi(&p_splice_out_point->current_stream_data.packet),
           MSUTILS::XI64Low(&p_splice_out_point->current_stream_data.packet));

    if (IS_FORWARD(m_current_speed))
    {
        if (XI64GE(&m_leading_injected_packet_number, &p_splice_out_point->current_stream_data.packet))
        {
            ret_val = XTRUE;
        }
    }
    else /* Reverse playback */
    {
        if (XI64GE(&p_splice_out_point->current_stream_data.packet, &m_leading_injected_packet_number))
        {
            ret_val = XTRUE;
        }
    }

    if (XTRUE == ret_val)
    {
        XDEBUG_WARN1_5("Out point was given too late,speed=%d,leading injected packet=(%ld,%lu),out-point packet=(%ld,%lu)",
               m_current_speed.speed,
               MSUTILS::XI64Hi(&m_leading_injected_packet_number),
               MSUTILS::XI64Low(&m_leading_injected_packet_number),
               MSUTILS::XI64Hi(&p_splice_out_point->current_stream_data.packet),
               MSUTILS::XI64Low(&p_splice_out_point->current_stream_data.packet));
    }

    return ret_val;
}

/*---------------------------------------------------------------------------*/
XBOOL ESP_FILTER::IsSplicePointValid(_in_ const MS_SPLICE_DATA *p_splice_data,
				     _in_ MS_SPLICE_POINT_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("IsSplicePointValid");

    MS_ASSERT((type > E_MS_SPLICE_POINT_TYPE_INVALID) &&
              (type < E_MS_SPLICE_POINT_TYPE_LAST));

    /* received expected type */
    MS_XERR_AB(p_splice_data->splice_point_type == type);

    /* data is either both current and next, or it is only next with PCR offset */
    MS_XERR_AB((p_splice_data->data_type_bitmask ==
		(E_MS_SPLICE_STREAM_DATA_TYPE_CURRENT | E_MS_SPLICE_STREAM_DATA_TYPE_NEXT)) ||
	       ((p_splice_data->data_type_bitmask == 
		 E_MS_SPLICE_STREAM_DATA_TYPE_NEXT) &&
		(p_splice_data->next_stream_data.point_type_bitmask == 
		 E_MS_SPLICE_POINT_DATA_TYPE_PCR_OFFSET)));

    /* @tbd any other validations?? */
    return XTRUE;

XDEBUG_EXIT_POINT:
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
XBOOL ESP_FILTER::SplicePointIsEqual(_in_ const MS_SPLICE_DATA *p_splice_a, 
				     _in_ const MS_SPLICE_DATA *p_splice_b)
{
    XDEBUG_DEFINE_FUNC_INFO("SplicePointIsEqual");
    
    MS_XERR_AB(p_splice_a->splice_point_type == p_splice_b->splice_point_type);
    MS_XERR_AB(p_splice_a->data_type_bitmask == p_splice_b->data_type_bitmask);

    if ((p_splice_a->data_type_bitmask & E_MS_SPLICE_STREAM_DATA_TYPE_CURRENT) != 0)
    {
	MS_XERR_AB(p_splice_a->current_stream_data.xcon == 
		   p_splice_b->current_stream_data.xcon);
	MS_XERR_AB(p_splice_a->current_stream_data.xcon_type == 
		   p_splice_b->current_stream_data.xcon_type);
	if ((p_splice_a->current_stream_data.point_type_bitmask & 
	     E_MS_SPLICE_POINT_DATA_TYPE_PTS) != 0)
	{
	    MS_XERR_AB(XI64Equal(&p_splice_a->current_stream_data.pts,
				 &p_splice_b->current_stream_data.pts));
	}
    }
    if ((p_splice_a->data_type_bitmask & E_MS_SPLICE_STREAM_DATA_TYPE_NEXT) != 0)
    {
	if ((p_splice_a->next_stream_data.point_type_bitmask &
             E_MS_SPLICE_POINT_DATA_TYPE_PTS) != 0)
	{
	    MS_XERR_AB(XI64Equal(&p_splice_a->next_stream_data.pts,
				 &p_splice_b->next_stream_data.pts));
	}
	if ((p_splice_a->next_stream_data.point_type_bitmask &
	     E_MS_SPLICE_POINT_DATA_TYPE_PCR_OFFSET) != 0)
	{
	    MS_XERR_AB(XI64Equal(&p_splice_a->next_stream_data.pcr_offset,
                                 &p_splice_b->next_stream_data.pcr_offset));
	}
    }

    return XTRUE;

XDEBUG_EXIT_POINT:
    return XFALSE;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::SelectSource(_in_ ITEM               *p_new_item,
			      _in_ XCONNECTION         new_xcon,
			      _in_ MS_SRC_PUSH *p_attached_src)
{
    XDEBUG_DEFINE_FUNC_INFO("SelectSource");

    /* sanity - cannot switch chain when in the middle of pumping */
    MS_ASSERT(m_bytes_waiting_dwr == 0);

    XDEBUG_TRACE1_6("-MS_SPLICE- Select source: new=[item=0x%x, xcon=%d, src=0x%x], "
		    "old=[item=0x%x, xcon=%d, src=0x%x].",
		    p_new_item,
		    new_xcon,
		    p_attached_src,
		    m_p_item,
		    m_current_xcon,
		    m_p_attached_src);

    XI64SetLong(&m_leading_injected_packet_number, -1, 0);
    m_p_item = p_new_item;
    m_current_xcon = new_xcon;
    m_p_attached_src = p_attached_src;

    CDISERVER_EspSelectSource(m_current_xcon,
			      HAS_VIDEO_COMPONENT,
			      HAS_AUDIO_COMPONENT,
			      CDIServerDoneCallback,
			      this);

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::SetPtsTimeoutTimer(TIMER::TIMER_CALLBACK callback_function)
{
    if (XTRUE == m_is_live_main_asset)
    {
	m_pts_timeout_timer.Construct(callback_function,this); 
	m_pts_timeout_timer.Set(OutInPtsTimeoutInMilli); 
	m_pts_timeout_is_set = XTRUE ; 
    }
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::RegisterProcessUntil(_in_ MS_ESP_PROXY_TRIGGER_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterProcessUntil");
    MS_STATUS                 ms_status = MS_STATUS_OK;
    XULONG                    slot_id;
    MS_ESP_PROXY_TRIGGER_DATA trigger_data;

    ms_status = m_p_notification_array_instance->AllocateNotificationSlot(
	m_current_xcon,
	HAS_VIDEO_COMPONENT,
	XBOOLIFY((HAS_AUDIO_COMPONENT) && (EspSpliceAudioPTS == XTRUE)),		
	this,
	&slot_id);

    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("Failed to find notification slot! "
		      "Already queued MAX notifications??");
	MS_XERR_AB(ms_status == MS_STATUS_OK); 
    }

    MS_XERR_AB((m_current_splice_data.current_stream_data.point_type_bitmask &
		E_MS_SPLICE_POINT_DATA_TYPE_PTS) != 0);

    if (HAS_VIDEO_COMPONENT)
    {
	memset(&trigger_data, 0, sizeof(MS_ESP_PROXY_TRIGGER_DATA));

	trigger_data.type = type;

	if (type == MS_ESP_PROXY_TRIGGER_TYPE_PTS)
	{
	    XI64Set(&trigger_data.trigger_pts, 
		    &(m_current_splice_data.current_stream_data.pts));
	    trigger_data.pts_tolerance = EspProcUntilPTSToleranceVideo;
	}
	/* could be that the driver will not be able to handle that the 
	   same slot_id is given as a notification id twice throughout the connection
	   (note that our code does assure that the same id is not given twice at the 
	   same time!).
	   In that case, we can create a bitmask that will include slot_id & some growing
	   id. but I do not expect this problem to ever happen... */
	trigger_data.notification_id = slot_id;
	trigger_data.p_notification_func = wt_ctxt_VideoProcUntilReachedCallback;

	MS_MIL_DBG_3("-MS_SPLICE- set Process until for video type=%d pts=(%ld,%lu)",
		     type,
		     MSUTILS::XI64Hi(&trigger_data.trigger_pts),
		     MSUTILS::XI64Low(&trigger_data.trigger_pts));

        /* set process until PTS */
	CDISERVER_EspProcessUntil(
	    m_current_xcon,
	    XTRUE, /* is_video */
	    XFALSE, /* is_audio */
	    trigger_data,
	    CDIServerDoneCallback,
	    this);
    }
    else
    {
	XDEBUG_ERR1_0("HELP!!! Trying to splice with no video! "
		      "CURRENTLY NOT SUPPORTED!");
	MS_ASSERT_ZERO("HELP!!! Trying to splice with no video! "
		       "CURRENTLY NOT SUPPORTED!");
    }
    
    /*we can get here on any smooth speed, but not really having audio, like 500 in Sky, thus the comparison below
      the macro of HAS_AUDIO_COMPONENT only checks if PID is set
    */
    if ((HAS_AUDIO_COMPONENT) && (EspSpliceAudioPTS == XTRUE))
    {
	memset(&trigger_data, 0, sizeof(MS_ESP_PROXY_TRIGGER_DATA));
	
	if (type == MS_ESP_PROXY_TRIGGER_TYPE_PTS)
	{
	    /* calc audio PTS to register, see endless DW loop... :-)*/
	    CalculateAudioPts(&(m_current_splice_data.current_stream_data.pts),
			      &trigger_data.trigger_pts);
	    trigger_data.pts_tolerance = EspProcUntilPTSToleranceAudio;
	}

	trigger_data.type = type;
	trigger_data.notification_id = slot_id;
	trigger_data.p_notification_func = wt_ctxt_AudioProcUntilReachedCallback;

	MS_MIL_DBG_3("-MS_SPLICE- set Process Until for audio type=%d pts=(%ld,%lu)",
		     type,
		     MSUTILS::XI64Hi(&trigger_data.trigger_pts),
		     MSUTILS::XI64Low(&trigger_data.trigger_pts));

        /* set process until PTS */
	CDISERVER_EspProcessUntil(
	    m_current_xcon,
	    XFALSE, /* is_video */
	    XTRUE, /* is_audio */
	    trigger_data,
	    CDIServerDoneCallback,
	    this);
    }

    if (MS_ESP_PROXY_TRIGGER_TYPE_PTS == type)
    {
	SetPtsTimeoutTimer(OutPtsTimeoutTimerCallback); 
    }
XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::RegisterProcessFrom(_in_ MS_ESP_PROXY_TRIGGER_TYPE type)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterProcessFrom");
    MS_STATUS                 ms_status = MS_STATUS_OK;
    XULONG                    slot_id;
    MS_ESP_PROXY_TRIGGER_DATA trigger_data;

    /*we can get here on any smooth speed, but not really having audio, like 500 in Sky, thus the comparison below*/
    ms_status = m_p_notification_array_instance->AllocateNotificationSlot(
	m_current_xcon,
	HAS_VIDEO_COMPONENT,
	XBOOLIFY((HAS_AUDIO_COMPONENT) && (EspSpliceAudioPTS == XTRUE)),
	this,
	&slot_id);
    if (ms_status != MS_STATUS_OK)
    {
	XDEBUG_ERR1_0("Failed to find notification slot! "
		      "Already queued MAX notifications??");
	MS_XERR_AB(ms_status == MS_STATUS_OK); 
    }

    if ((HAS_AUDIO_COMPONENT) && (EspSpliceAudioPTS == XTRUE))
    {
	memset(&trigger_data, 0, sizeof(MS_ESP_PROXY_TRIGGER_DATA));

	trigger_data.type = type;
	if (type == MS_ESP_PROXY_TRIGGER_TYPE_PTS)
	{
	    /* I assume that for in-point there is no need to calculate
	       a specific audio PTS - we can splice in the exact PTS */
	    XI64Set(&trigger_data.trigger_pts, 
		    &(m_current_splice_data.next_stream_data.pts));
	    trigger_data.pts_tolerance = EspProcFromPTSToleranceAudio;
	}


	trigger_data.notification_id = slot_id;
	trigger_data.p_notification_func = wt_ctxt_AudioProcFromReachedCallback;

	MS_MIL_DBG_3("-MS_SPLICE- set Process From for audio type=%d pts=(%ld,%lu)",
		     type,
		     MSUTILS::XI64Hi(&trigger_data.trigger_pts),
		     MSUTILS::XI64Low(&trigger_data.trigger_pts));


	CDISERVER_EspProcessFrom(
	    m_current_xcon,
	    XFALSE, /* is_video */
	    XTRUE, /* is_audio */
	    trigger_data,
	    CDIServerDoneCallback,
	    this);
    }


    if (HAS_VIDEO_COMPONENT)
    {
	memset(&trigger_data, 0, sizeof(MS_ESP_PROXY_TRIGGER_DATA));

	trigger_data.type = type;
	if (type == MS_ESP_PROXY_TRIGGER_TYPE_PTS)
	{
	    XI64Set(&trigger_data.trigger_pts, 
		    &(m_current_splice_data.next_stream_data.pts));
	    trigger_data.pts_tolerance = EspProcFromPTSToleranceVideo;
	}
	trigger_data.notification_id = slot_id;
	trigger_data.p_notification_func = wt_ctxt_VideoProcFromReachedCallback;
	
	MS_MIL_DBG_3("-MS_SPLICE- set Process From for video type=%d pts=(%ld,%lu)",
		     type,
		     MSUTILS::XI64Hi(&trigger_data.trigger_pts),
		     MSUTILS::XI64Low(&trigger_data.trigger_pts));

	CDISERVER_EspProcessFrom(
	    m_current_xcon,
	    XTRUE, /* is_video */
	    XFALSE, /* is_audio */
	    trigger_data,
	    CDIServerDoneCallback,
	    this);
    }
    else
    {
	XDEBUG_ERR1_0("HELP!!! Trying to splice on audio only stream!!! "
		      "CURRENTLY NOT SUPPORTED!");
    }
    
    if (MS_ESP_PROXY_TRIGGER_TYPE_PTS == type)
    {
	SetPtsTimeoutTimer(InPtsTimeoutTimerCallback); 
    }    
XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::ResetEspConditions()
{
    XDEBUG_DEFINE_FUNC_INFO("ResetEspConditions");
    MS_MIL_DBG_2("-MS_SPLICE- Resetting esprocessors: video=%u, audio=%u",
                 HAS_VIDEO_COMPONENT, HAS_AUDIO_COMPONENT);

    /* Do not clean the EspNotificationSlot here, since there
       might be a race condition that the notification will arrive anyway.
       Clean the entry only when reset has returned */
    
    CDISERVER_EspReset(
	m_current_xcon,
	HAS_VIDEO_COMPONENT, /* is_video */
	HAS_AUDIO_COMPONENT, /* is_audio */
	CDIServerDoneCallback,
	this);

    /* note: No need to add here a call to select source (that moves 
       the device back to "processing" state). 
       We expect that after every "reset" request there must be a 
       call also to SwitchChain that will take care of selecting the correct
       source after setting the correct PIDs to the ESP filter */

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::CalculateAudioPts(_in_ const XI64 *p_video_pts,
				   _out_ XI64 *p_audio_pts)
{
    XDEBUG_DEFINE_FUNC_INFO("CalculateAudioPts");

    /* calc audio PTS to register, according to encoding type */
    if (m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2)
    {
	/* Is the EspAudioPTSDiffMpeg2 given in 90Khz, or should we
	   do the conversion here? */
	/* note: to splice the audio exactly at the video PTS, set the
	   diff to be zero in the confog file */
	XI64SetLong(p_audio_pts, 0, EspAudioPTSDiffMpeg2);
    }
    else if (m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4)
    {
	/* Is the EspAudioPTSDiffMpeg4 given in 90Khz, or should we
	   do the conversion here? */
	/* note: to splice the audio exactly at the video PTS, set the
	   diff to be zero in the confog file */
	XI64SetLong(p_audio_pts, 0, EspAudioPTSDiffMpeg4);
    }
    else
    {
	XDEBUG_ERR2_1("Video encoding type invalid, type=%d.",
		      m_video_encoding_type);
	MS_ASSERT((m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG2) ||
		  (m_video_encoding_type == E_ITEM_VIDEO_ENCODING_TYPE_MPEG4));
	*p_audio_pts = ms_zero64;
    }

    /* audio_pts = video_pts - audio_diff */
    XI64Sub(p_audio_pts, p_video_pts, p_audio_pts);

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::BuildDiscontinuityCmd(
    _out_ DEST_IN_BAND_CMD             *p_in_band_cmd,
    _in_  DEST_IN_BAND_CMD_ACTION_TIME  due_time_bitmask,
    _in_  uint32_t                      cmd_bitmask,
    _in_  uint32_t                      validity_bitmask)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildDiscontinuityCmd");

    memset(p_in_band_cmd, 0, sizeof(DEST_IN_BAND_CMD));

    p_in_band_cmd->type = DEST_IN_BAND_CMD_TYPE_SPLICE_DISCONT;
    p_in_band_cmd->time_bitmask = due_time_bitmask;
    p_in_band_cmd->data.splice_discont_data.validityBitmask = 
	validity_bitmask;
    if (DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_STREAM==cmd_bitmask)
    {
	MS_ASSERT((!IS_FORWARD(m_current_speed))&&(IS_SMOOTH(m_current_speed)));
	p_in_band_cmd->type = DEST_IN_BAND_CMD_TYPE_STREAM_DISCONT; /*no further data needed*/
    }
    else if (validity_bitmask == DEMUX_CHUNKINPUT_SPLICE_VALID_STREAM_PTS)
    {
	BuildPtsDiscontinuity(&p_in_band_cmd->data.splice_discont_data);
    }
    else if (validity_bitmask == DEMUX_CHUNKINPUT_SPLICE_VALID_OFFSET_FROM_LIVEPCR)
    {
	BuildPcrOffsetDiscontinuity(&p_in_band_cmd->data.splice_discont_data);
    }
    else
    {
	/* this case is never expected. this comment is to avoid MISRA warning */
	XDEBUG_ERR1_1("Splice Discontinuity validity bit 0x%x unknown!",
		      validity_bitmask);
	MS_ASSERT_ZERO("Splice Discontinuity validity bit unknown!");
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::BuildPtsDiscontinuity(
    _out_ DemuxChunkSpliceInfo *p_splice_info)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildPtsDiscontinuity");

    if (IS_SMOOTH(m_current_speed) && !IS_FORWARD(m_current_speed))
    {
	/* smooth reverse discontinuity */
	p_splice_info->flagsBitmask = DEMUX_CHUNKINPUT_SPLICE_FLAG_SMOOTH_REVERSE;
    }

    if ((m_current_splice_data.data_type_bitmask & 
	 E_MS_SPLICE_STREAM_DATA_TYPE_CURRENT) != 0)
    {
	XDEBUG_TRACE1_1("-MS_SPLICE- previous xcon type=%d", m_current_splice_data.current_stream_data.xcon_type); 
	p_splice_info->prevStreamSrc = 
	    ConvertXconTypeToSpliceSrc(m_current_splice_data.current_stream_data.xcon_type);

	MS_ASSERT((m_current_splice_data.current_stream_data.point_type_bitmask &
		   E_MS_SPLICE_POINT_DATA_TYPE_PTS) != 0);

	XDEBUG_TRACE1_2("-MS_SPLICE- previous PTS =(%ld,%lu)", MSUTILS::XI64Hi(&m_current_splice_data.current_stream_data.pts), MSUTILS::XI64Low(&m_current_splice_data.current_stream_data.pts)); 
	p_splice_info->prevStreamFirstPTSToBeDiscarded.high = 
	    MSUTILS::XI64Hi(&m_current_splice_data.current_stream_data.pts);
	p_splice_info->prevStreamFirstPTSToBeDiscarded.low = 
	    MSUTILS::XI64Low(&m_current_splice_data.current_stream_data.pts);
    }
    else
    {
	MS_ASSERT_ZERO("No current stream data for building splice discontinuity!");
    }

    if ((m_current_splice_data.data_type_bitmask & 
	 E_MS_SPLICE_STREAM_DATA_TYPE_NEXT) != 0)
    {
	XDEBUG_TRACE1_1("-MS_SPLICE- next xcon type=%d", m_current_splice_data.next_stream_data.xcon_type);
	p_splice_info->nextStreamSrc = 
	    ConvertXconTypeToSpliceSrc(m_current_splice_data.next_stream_data.xcon_type);

	MS_ASSERT((m_current_splice_data.next_stream_data.point_type_bitmask &
		   E_MS_SPLICE_POINT_DATA_TYPE_PTS) != 0);
	XDEBUG_TRACE1_2("-MS_SPLICE- next PTS =(%ld,%lu)", MSUTILS::XI64Hi(&m_current_splice_data.next_stream_data.pts), MSUTILS::XI64Low(&m_current_splice_data.next_stream_data.pts));

	p_splice_info->nextStreamFirstPTSToBeDisplayed.high = 
	    MSUTILS::XI64Hi(&m_current_splice_data.next_stream_data.pts);
	p_splice_info->nextStreamFirstPTSToBeDisplayed.low = 
	    MSUTILS::XI64Low(&m_current_splice_data.next_stream_data.pts);
    }
    else
    {
	MS_ASSERT_ZERO("No next stream data for building splice discontinuity!");
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::BuildPcrOffsetDiscontinuity(
    _out_ DemuxChunkSpliceInfo *p_splice_info)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildPcrOffsetDiscontinuity");
    XI64 offsetFromLivePCR; 
    XDEBUG_TRACE2_0("");

    XI64Sub(&offsetFromLivePCR,&m_splice_data_for_start_live_in_subst.next_stream_data.pts,&m_splice_data_for_start_live_in_subst.current_stream_data.pts); 
    if (XI64Negative(&offsetFromLivePCR))
    {
	/*gotta take wraparound into account: add 34th bit and reverse the subtraction if negative*/
	XI64SetLong(&offsetFromLivePCR, 2+MSUTILS::XI64Hi(&m_splice_data_for_start_live_in_subst.next_stream_data.pts), MSUTILS::XI64Low(&m_splice_data_for_start_live_in_subst.next_stream_data.pts));
	XI64Sub(&offsetFromLivePCR, &offsetFromLivePCR, &m_splice_data_for_start_live_in_subst.current_stream_data.pts);
    }
    
    XDEBUG_TRACE1_2("-MS_SPLICE- previous PTS =(%ld,%lu)", MSUTILS::XI64Hi(&m_splice_data_for_start_live_in_subst.current_stream_data.pts), MSUTILS::XI64Low(&m_splice_data_for_start_live_in_subst.current_stream_data.pts));
    XDEBUG_TRACE1_2("-MS_SPLICE- next PTS =(%ld,%lu)", MSUTILS::XI64Hi(&m_splice_data_for_start_live_in_subst.next_stream_data.pts), MSUTILS::XI64Low(&m_splice_data_for_start_live_in_subst.next_stream_data.pts));
    XDEBUG_TRACE1_2("-MS_SPLICE- offset from live pcr =(%ld,%lu)", MSUTILS::XI64Hi(&offsetFromLivePCR), MSUTILS::XI64Low(&offsetFromLivePCR));
    
    p_splice_info->offsetFromLivePCR.high = 
	MSUTILS::XI64Hi(&offsetFromLivePCR);
    p_splice_info->offsetFromLivePCR.low = 
	MSUTILS::XI64Low(&offsetFromLivePCR);

    return;
}

/*---------------------------------------------------------------------------*/
uint32_t ESP_FILTER::ConvertXconTypeToSpliceSrc(
    _in_ MS_XCON_TYPE xcon_type)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertXconTypeToSpliceSrc");

    switch(xcon_type)
    {
	case MS_XCON_TYPE_LOCAL_PLAYBACK:
	    return DEMUX_CHUNKINPUT_SPLICE_SRC_INPUT_BUFFER;
	case MS_XCON_TYPE_LOCAL_LIVE:
	    return DEMUX_CHUNKINPUT_SPLICE_SRC_TUNER;
	default:
	    XDEBUG_ERR1_1("Cannot convert xcon type %s to splice source! "
			  "xcon type not supported!!",
			  xcon_type);
	    MS_ASSERT_ZERO("xcon type not supported for splicing!");
	    return 0;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/
XBOOL ESP_FILTER::IsSpeedStrategyChanged(_in_ const DEST_CMD_SET_SPEED_DATA *p_orig, 
					 _in_ const DEST_CMD_SET_SPEED_DATA *p_new)
{
    XDEBUG_DEFINE_FUNC_INFO("IsSpeedStrategyChanged");

    if ((p_orig->is_reverse_blocks == p_new->is_reverse_blocks) &&
	(p_orig->is_key_frame == p_new->is_key_frame))
    {
	XDEBUG_TRACE2_0("speed strategy didn't change.");
	return XFALSE;
    }
    
    XDEBUG_TRACE1_0("speed strategy changed!");
    return XTRUE;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::SplitForwardHeaderIfNeeded(
    _in_  DEST_CONTENT_HEADER *p_header,
    _out_ XBOOL               *p_is_vboundary_reached,
    _out_ XBOOL               *p_should_header_be_pushed)
{
    XDEBUG_DEFINE_FUNC_INFO("SplitForwardHeaderIfNeeded");
    XI64	        end_packet64;
    XULONG	        num_packet;
    XULONG              split_point = 0;
    DEST_CONTENT_HEADER copy_header = *p_header;
    int                 packet_size = m_p_item->GetPacketSize();
    *p_is_vboundary_reached = XFALSE;
    *p_should_header_be_pushed = XTRUE;
     
    MS_ASSERT(IS_FORWARD(m_current_speed));
    MS_ASSERT((p_header->packet_bytes_data % 188) == 0);
    num_packet = (DESTINATION_HEADER_GET_TOTAL_BYTES(*p_header)-p_header->garbage_bytes_after-p_header->garbage_bytes_before) / packet_size;
    XI64SetLong(&end_packet64, 0, num_packet);
    
    XI64Add(&end_packet64, &p_header->first_packet_number, &end_packet64);
    
    if (XI64GR(&end_packet64, 
	       &m_current_splice_data.current_stream_data.packet))
    {
	/* playing forward and the header fully or partly following splice point  */
	*p_is_vboundary_reached = XTRUE;
	
	XDEBUG_TRACE1_7("intended splice packet: [%ld,%lu], header first packet: [%ld,%lu], last packet: [%ld,%lu], num_bytes: %lu",
			MSUTILS::XI64Hi(&m_current_splice_data.current_stream_data.packet),
			MSUTILS::XI64Low(&m_current_splice_data.current_stream_data.packet),			
			MSUTILS::XI64Hi(&p_header->first_packet_number),
			MSUTILS::XI64Low(&p_header->first_packet_number),
			MSUTILS::XI64Hi(&end_packet64),
			MSUTILS::XI64Low(&end_packet64),
			p_header->num_bytes);
	
	if (XI64GR(&p_header->first_packet_number, 
		   &m_current_splice_data.current_stream_data.packet)) 
	{ 
	    /* the whole header is beyond the vboundary. 
	       we must be at I-frame TM, since on smooth, the previous
	       header should have been cut and the chain stalled*/
	    MS_ASSERT(!IS_SMOOTH(m_current_speed)); 
	    XDEBUG_TRACE1_0("SplitForward: discarding!");
	    *p_should_header_be_pushed = XFALSE;
	} 
	else 
	{	
            if (!IS_SMOOTH(m_current_speed))
            {        
                *p_should_header_be_pushed = XFALSE;
            }
            else
	    {  
		/* actually split the header at the vboundary point, and add the correct 
		   flags. no need to save the second part of the header, as it  
		   shall never be injected.  */
		XDEBUG_ASSERT("Should not have been called in smooth forward in current implementation!");
		XI64 sp;
		XI64Sub(&sp, &m_current_splice_data.current_stream_data.packet, &p_header->first_packet_number);
		MS_ASSERT(0==MSUTILS::XI64Hi(&sp));
		split_point = MSUTILS::XI64Low(&sp);
		split_point *= packet_size;
		if (split_point <= p_header->garbage_bytes_before+p_header->packet_bytes_data)
		{
		    MSUTILS::SplitHeader(&copy_header, 
					 packet_size,
					 split_point, 
					 p_header,    /* header after split */
					 (DEST_CONTENT_HEADER*)NULL); 
		}
		/* add EOF flag, so that if destination is looking for end of injection 
		   it will be able to detect it */
		XDEBUG_TRACE1_2("Cut at %lu (%lu packets), EOF set", split_point, split_point/188);
	    }
            p_header->is_end_of_file = XTRUE;  
	} 
	
    }/*end if end packet after splice point*/
    
    return;
}

/*---------------------------------------------------------------------------*/
/*
  Based on speed and state of m_is_splice_point_crossed, set boundary reached for the caller.
  Also, decide whether the header should be pushed as is, pushed cut, not pushed,
  and whether further reads are needed.  
*/
void ESP_FILTER::SplitReverseHeaderIfNeeded(
    _in_out_  DEST_CONTENT_HEADER *p_rn_header,
    _out_     DEST_CONTENT_HEADER *p_dwr_header,
    _out_     XBOOL               *p_dwr_todo,
    _out_     XBOOL               *p_rn_todo,
    _out_     XBOOL               *p_is_vboundary_reached)
{
    XDEBUG_DEFINE_FUNC_INFO("SplitReverseHeaderIfNeeded");
    XI64     end_packet64;
    XULONG   num_packet;
    XULONG   split_point    = 0;
    int      packet_size    = m_p_item->GetPacketSize();

    *p_is_vboundary_reached = XFALSE;
    *p_dwr_todo = XFALSE;
    *p_rn_todo = XTRUE;

    MS_ASSERT(!IS_FORWARD(m_current_speed));
    MS_ASSERT((p_rn_header->packet_bytes_data % 188) == 0);
    num_packet = (DESTINATION_HEADER_GET_TOTAL_BYTES(*p_rn_header)-p_rn_header->garbage_bytes_after) / packet_size;
    XI64SetLong(&end_packet64, 0, num_packet);
    XI64Add(&end_packet64, &p_rn_header->first_packet_number, &end_packet64);

    /* if either : 1) splice point packet is first or last in header OR
       2) splice point is within the header
       - mark splice point crossed
    */
    if ( (XI64Equal(&m_current_splice_data.current_stream_data.packet,&p_rn_header->first_packet_number)) 
	 || (XI64Equal(&m_current_splice_data.current_stream_data.packet,&end_packet64))
	 || ((XI64GR(&m_current_splice_data.current_stream_data.packet,&p_rn_header->first_packet_number))
	     && (XI64GR(&end_packet64, &m_current_splice_data.current_stream_data.packet)))
	)
    {
	m_is_splice_point_crossed = XTRUE;
    }
    /*
      now we got to decide whether the injection should be stopped
    */
    /* packet preceding or containing splice point *and* TM*/
    if (!IS_SMOOTH(m_current_speed))
    {
	if ((XI64GE(&m_current_splice_data.current_stream_data.packet,&p_rn_header->first_packet_number))
	    || 
	    (XI64GE(&m_current_splice_data.current_stream_data.time,&p_rn_header->first_packet_time_stamp)))
	{
	    *p_is_vboundary_reached = XTRUE;
	    *p_rn_todo = XFALSE;
	}
    }

    /* header last in slock - might be boundary */
    if (p_rn_header->is_end_of_reverse_block)
    {
	/* if last packet in header is fully/partly following splice point AFTER splice point has been seen*/
	if (m_is_splice_point_crossed) /*implies we might be AT the header containing splice point*/
	{
	    if (XI64GE(&end_packet64,
		       &m_current_splice_data.current_stream_data.packet))
	    {
		*p_is_vboundary_reached = XTRUE;
	    }
	    else
	    {
		MS_ASSERT_ZERO("Splice point seen but this header is fully prior to it, chain not stalled!");
	    }	    
	}
    }

    /* header that should not be sent */ 
    if (XI64GR(&m_current_splice_data.current_stream_data.packet,
	       &end_packet64)
	&& (IS_SMOOTH(m_current_speed)))
    {
	*p_dwr_todo = XTRUE;
	*p_rn_todo = XFALSE;
	*p_dwr_header = *p_rn_header;
    }
    
    /*header that should be split */
    if (IS_SMOOTH(m_current_speed) 
	&& (m_is_splice_point_crossed)
	&& (XI64GR(&end_packet64,&m_current_splice_data.current_stream_data.packet)))
    {
	XI64 sp;
	XI64Sub(&sp, &m_current_splice_data.current_stream_data.packet, &p_rn_header->first_packet_number);
	split_point = MSUTILS::XI64Low(&sp);
	split_point *= packet_size;
	
	/* actually split the header at the vboundary point, and add the correct 
	   flags. the second part of the header should be reported read though! */
	if (split_point <= p_rn_header->garbage_bytes_before+p_rn_header->packet_bytes_data)
	{
	    DEST_CONTENT_HEADER copy_header = *p_rn_header;		    
	    *p_dwr_todo = XTRUE;
	    MSUTILS::SplitHeader(&copy_header,
				 packet_size,
				 split_point,
				 p_dwr_header,
				 p_rn_header);
	    XDEBUG_TRACE1_2("fake DWR partially, header %p, start packet %lu",
			    p_dwr_header,
			    MSUTILS::XI64Low(&p_dwr_header->first_packet_number));
	    
	}	
    }

    if (XI64GE(&m_current_splice_data.current_stream_data.packet,
	       &p_rn_header->first_packet_number))
    {	/* a chunk fully or partly preceding splice point */
	XDEBUG_TRACE1_6("header near splice packet! start_packet: [%ld,%lu], end_packet: [%ld,%lu],"
			" splice_packet: [%ld,%lu]",
			MSUTILS::XI64Hi(&p_rn_header->first_packet_number),
			MSUTILS::XI64Low(&p_rn_header->first_packet_number),
			MSUTILS::XI64Hi(&end_packet64),
			MSUTILS::XI64Low(&end_packet64),
			MSUTILS::XI64Hi(&m_current_splice_data.current_stream_data.packet),
			MSUTILS::XI64Low(&m_current_splice_data.current_stream_data.packet));
	XDEBUG_TRACE1_2("splice point crossed? %s boundary considered reached? %s",
			(m_is_splice_point_crossed)?"YES":"NO",
			(*p_is_vboundary_reached)?"YES":"NO");
	
    }	

    if (*p_is_vboundary_reached)
    {
	/* add EOF flag, so that if destination is looking for end of injection 
	   it will be able to detect it @todo WHY? */
	p_rn_header->is_begin_of_file = XTRUE; 
        if (IS_SMOOTH(m_current_speed))
	{
	    BuildDiscontinuityCmd(&p_rn_header->in_band_command,
				  DEST_IN_BAND_CMD_ACTION_TIME_AFTER,
				  DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_SPLICE_EX,
				  DEMUX_CHUNKINPUT_SPLICE_VALID_STREAM_PTS);
	    m_is_splice_point_crossed = XFALSE; 
	    /* remove the flag in order to avoid injecting 
	       reverse discontinuity in display_chunk at the end of 
	       reverse block.
	       @todo better way to solve it were to control the reverse discontinuity
	       from ESP filter, and not add it on the dest filter, but at non-dynamic
	       build, buffer_pump will have to add this instruction as in-band 
	       command - consider it when we get to trick modes. */
	    p_rn_header->is_end_of_reverse_block = XFALSE;
	}
    }

}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::RegisterClockSyncEvent(_in_ const XI64 *p_pts)
{
    XDEBUG_DEFINE_FUNC_INFO("RegisterClockSyncEvent");
    XDEBUG_TRACE2_0("");

    m_is_pts_alarm_set = XTRUE;
    XDEBUG_TRACE1_2("-MS_SPLICE- setting an alarm on pts=(%ld, %lu)",
		    MSUTILS::XI64Hi(p_pts),
		    MSUTILS::XI64Low(p_pts));

    /*
     * Fusion:
     * There is a problem that if the clock is not primed it is not possible to
     * set the alarm. Previously MPM would immediately call the callback under this
     * circumstance. This has changed and they now return NOT_READY, this is now
     * handled in cdi_server by calling the callback itself.
     * A particular issue discovered was that the clock only primes on decode of an
     * i-frame, but if the ad is played back near the end (moving from trickmode to
     * smooth play) an i-frame may not have been added, and the clock wouldn't prime.
     */
    CDISERVER_ClockSyncSetPtsAlarm(m_current_xcon,
				   p_pts,
				   wt_ctxt_ClockSyncAlarmCallback,
				   CDIServerDoneCallback,
				   this);
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::CancelClockSyncEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("CancelClockSyncEvent");

    XDEBUG_TRACE2_0("");

    CDISERVER_ClockSyncCancelAlarm(m_current_xcon,
				   m_pts_alarm_handle,
				   CDIServerDoneCallback,
				   this);
    return;
}

/*---------------------------------------------------------------------------*/
MS_STATUS ESP_FILTER::LoadConfiguration()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS status;

    /* Load EspProcUntilPTSToleranceVideo */
    status = CONFIG_MGR_GetValueSignedInt32("EspProcUntilPTSToleranceVideo",
					    &EspProcUntilPTSToleranceVideo);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EspProcUntilPTSToleranceVideo=%d",
		    EspProcUntilPTSToleranceVideo);

    /* Load EspProcUntilPTSToleranceAudio */
    status = CONFIG_MGR_GetValueSignedInt32("EspProcUntilPTSToleranceAudio",
					    &EspProcUntilPTSToleranceAudio);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EspProcUntilPTSToleranceAudio=%d",
		    EspProcUntilPTSToleranceAudio);

    /* Load EspProcFromPTSToleranceVideo */
    status = CONFIG_MGR_GetValueSignedInt32("EspProcFromPTSToleranceVideo",
					    &EspProcFromPTSToleranceVideo);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EspProcFromPTSToleranceVideo=%d",
		    EspProcFromPTSToleranceVideo);

    /* Load EspProcFromPTSToleranceAudio */
    status = CONFIG_MGR_GetValueSignedInt32("EspProcFromPTSToleranceAudio",
					    &EspProcFromPTSToleranceAudio);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EspProcFromPTSToleranceAudio=%d",
		    EspProcFromPTSToleranceAudio);


    /* Load EspAudioPTSDiffMpeg2 */
    status = CONFIG_MGR_GetValueSignedInt32("EspAudioPTSDiffMpeg2",
					    &EspAudioPTSDiffMpeg2);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EspAudioPTSDiffMpeg2=%d",
		    EspAudioPTSDiffMpeg2);

    /* Load EspAudioPTSDiffMpeg4 */
    status = CONFIG_MGR_GetValueSignedInt32("EspAudioPTSDiffMpeg4",
					    &EspAudioPTSDiffMpeg4);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EspAudioPTSDiffMpeg4=%d",
		    EspAudioPTSDiffMpeg4);

    /* Load EspStcDelta */
    status = CONFIG_MGR_GetValueSignedInt32("EspStcDelta",
					    &EspStcDelta);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EspStcDelta=%d",
		    EspStcDelta);

/*     /\* Load EspEnablePlaybackPTSOutPoint *\/ */
/*     status = CONFIG_MGR_GetValueBool("EspEnablePlaybackPTSOutPoint", */
/* 				     &EspEnablePlaybackPTSOutPoint); */
/*     MS_XERR_AB(status == MS_STATUS_OK); */

/*     XDEBUG_TRACE2_1("EspEnablePlaybackPTSOutPoint=%d", */
/* 		    EspEnablePlaybackPTSOutPoint); */

/*     /\* Load EspPlaybackPTSRegOffsetMilli *\/ */
/*     status = CONFIG_MGR_GetValueSignedInt32("EspPlaybackPTSRegOffsetMilli", */
/* 					    &EspPlaybackPTSRegOffsetMilli); */
/*     MS_XERR_AB(status == MS_STATUS_OK); */

/*     XDEBUG_TRACE1_1("EspPlaybackPTSRegOffsetMilli=%d", */
/* 		    EspPlaybackPTSRegOffsetMilli); */

    /* Load EspIsStartWithSubstitutionByPTS */
    status = CONFIG_MGR_GetValueBool("EspIsStartWithSubstitutionByPTS",
				     &EspIsStartWithSubstitutionByPTS);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EspIsStartWithSubstitutionByPTS=%d",
		    EspIsStartWithSubstitutionByPTS);

    /* Load EspSpliceAudioPTS */
    status = CONFIG_MGR_GetValueBool("EspSpliceAudioPTS",
				     &EspSpliceAudioPTS);
    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("EspSpliceAudioPTS=%d",
		    EspSpliceAudioPTS);

    /* Load timeout for out/in PTS wait */ 
    status = CONFIG_MGR_GetValueUnsignedInt32("OutInPtsTimeoutInMilli",
					      &OutInPtsTimeoutInMilli); 

    MS_XERR_AB(status == MS_STATUS_OK);

    XDEBUG_TRACE1_1("OutInPtsTimeoutInMilli=%lu",
		    OutInPtsTimeoutInMilli);

    /* Load jit PTS difference for setting the alarm on the clock synch */
    status = CONFIG_MGR_GetValueUnsignedInt32("EspPTSIntervalForJITNotification",
					      &EspPTSIntervalForJITNotification); 
    
    MS_XERR_AB(status == MS_STATUS_OK);
    
    XDEBUG_TRACE1_1("EspPTSIntervalForJITNotification=%lu",
		    EspPTSIntervalForJITNotification);

XDEBUG_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::CDIServerDoneCallback(_in_ CDISERVER_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CDIServerDoneCallback");
    ESP_TRANSITION_EVENT    event;
    ESP_FILTER             *p_esp_filter = (ESP_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
	case E_CDISERVER_NFY_TYPE_ESP_SOURCE_SELECTED:
	    XDEBUG_TRACE1_1("-MS_SPLICE- select source done, status=%s.",
			    MS_COMMON::StatusToString(p_data->ms_status));
	    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);

	    /* setup event */
	    event.type = E_ESP_TRANSITION_EV_SELECT_SOURCE_DONE;
	    event.ms_status = p_data->ms_status;

	    /* send event to fsm */
	    p_esp_filter->EspTransitionFsm(&event);
            break;

	case E_CDISERVER_NFY_TYPE_ESP_PROCESS_UNTIL_SET:
	case E_CDISERVER_NFY_TYPE_ESP_PROCESS_FROM_SET:
	    /*
	      we just got a notification that the registration to the
	      ESP device was finished successfully -
	      check the status and do nothing.
	      @tbd if the status is not ok, the ESP events may
	      not arrive! Do we need to raise an error? reset?
	    */
	    MS_XERR_AB(p_data->ms_status == MS_STATUS_OK);
	    break;

	case E_CDISERVER_NFY_TYPE_ESP_RESET:
	    XDEBUG_TRACE1_1("-MS_SPLICE- reset done, status=%s.",
			    MS_COMMON::StatusToString(p_data->ms_status));
	    MS_ASSERT(p_data->ms_status == MS_STATUS_OK);

	    /* setup event */
	    event.type = E_ESP_TRANSITION_EV_RESET_DONE;
	    event.ms_status = p_data->ms_status;

	    /* send event to fsm */
	    p_esp_filter->EspTransitionFsm(&event);
	    break;

	case E_CDISERVER_NFY_TYPE_CLOCKSYNC_SET_ALARM:
	    MS_XERR_AB(p_data->ms_status == MS_STATUS_OK);
	    p_esp_filter->m_pts_alarm_handle = 
		p_data->data.clocksync_set_alarm_data.alarm_handle;
	    break;

	case E_CDISERVER_NFY_TYPE_CLOCKSYNC_CANCEL_ALARM:
	    MS_XERR_AB(p_data->ms_status == MS_STATUS_OK);
	    p_esp_filter->m_pts_alarm_handle = 
		MS_CDI_PROXY_ALARM_HANDLE_INVALID;

	    XDEBUG_TRACE1_1("-MS_SPLICE- clock sync alarm canceled, status=%s.", 
			    MS_COMMON::StatusToString(p_data->ms_status));
	    break;

	default:
	    MS_ASSERT_ZERO("Unknown notification from CDI Server");
	    break;
    }

XDEBUG_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::wt_ctxt_VideoProcUntilReachedCallback(
    uint32_t   notificationID, 
    PTS        triggerPTS)
{
    ESP_NOTIFICATION_DATA nfy_data;
    
    nfy_data.is_video = XTRUE;
    nfy_data.is_audio = XFALSE;
    nfy_data.notification_id = notificationID;
    nfy_data.trigger_pts = triggerPTS;

    EVENTMGR::CallNfyFunc(EspProcUntilSatisfiedCallback,
			  NULL,
			  &nfy_data,
			  sizeof(nfy_data));
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::wt_ctxt_AudioProcUntilReachedCallback(
    uint32_t   notificationID, 
    PTS        triggerPTS)
{
    ESP_NOTIFICATION_DATA nfy_data;
    
    nfy_data.is_video = XFALSE;
    nfy_data.is_audio = XTRUE;
    nfy_data.notification_id = notificationID;
    nfy_data.trigger_pts = triggerPTS;

    EVENTMGR::CallNfyFunc(EspProcUntilSatisfiedCallback,
			  NULL,
			  &nfy_data,
			  sizeof(nfy_data));
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::wt_ctxt_VideoProcFromReachedCallback(
    uint32_t   notificationID, 
    PTS        triggerPTS)
{
    ESP_NOTIFICATION_DATA nfy_data;
    
    nfy_data.is_video = XTRUE;
    nfy_data.is_audio = XFALSE;
    nfy_data.notification_id = notificationID;
    nfy_data.trigger_pts = triggerPTS;

    EVENTMGR::CallNfyFunc(EspProcFromSatisfiedCallback,
			  NULL,
			  &nfy_data,
			  sizeof(nfy_data));
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::wt_ctxt_AudioProcFromReachedCallback(
    uint32_t   notificationID, 
    PTS        triggerPTS)
{
    ESP_NOTIFICATION_DATA nfy_data;
    
    nfy_data.is_video = XFALSE;
    nfy_data.is_audio = XTRUE;
    nfy_data.notification_id = notificationID;
    nfy_data.trigger_pts = triggerPTS;

    EVENTMGR::CallNfyFunc(EspProcFromSatisfiedCallback,
			  NULL,
			  &nfy_data,
			  sizeof(nfy_data));
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspProcUntilSatisfiedCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EspProcUntilSatisfiedCallback");

    ESP_NOTIFICATION_DATA *p_esp_data;
    XBOOL                  all_slot_satisfied = XFALSE;
    ESP_TRANSITION_EVENT   event;
    ESP_FILTER            *p_esp_filter = NULL;
    ESP_NOTIFICATIONS_ARRAY *p_notification_array_instance = NULL;

	
    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(ESP_NOTIFICATION_DATA));

    p_esp_data = (ESP_NOTIFICATION_DATA*)nfy_data.data.nfy_requested_data.p_arg;
    p_notification_array_instance = ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::GetInstance();
    p_esp_filter = 
	(ESP_FILTER *)p_notification_array_instance->GetSlotPrivateDataById(
	    p_esp_data->notification_id);
    MS_ASSERT(p_esp_filter != NULL);

    MS_MIL_DBG_4("-MS_SPLICE- is_video =%d, is_audio =%d pts=(%ld,%lu)",
		 p_esp_data->is_video,
		 p_esp_data->is_audio,
		 p_esp_data->trigger_pts.high,
		 p_esp_data->trigger_pts.low);

    p_notification_array_instance->FreeSlotComponentById(p_esp_data->notification_id,
							 p_esp_data->is_video, 
							 p_esp_data->is_audio, 
							 &all_slot_satisfied);
    if (all_slot_satisfied == XTRUE)
    {
	/* cancel timer */ 
	if (XTRUE == p_esp_filter->m_pts_timeout_is_set) 
	{
	    p_esp_filter->PtsTimeoutTimerCancel(); 
	}
	/* setup event */
	event.type = E_ESP_TRANSITION_EV_OUT_POINT_REACHED;
	/* send event to fsm */
	p_esp_filter->EspTransitionFsm(&event);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::PtsTimeoutTimerCancel(void) 
{
    if (XTRUE == m_is_live_main_asset)
    {
	if (m_pts_timeout_timer.IsSet())
	{
	    m_pts_timeout_timer.Cancel(); 
	}
	m_pts_timeout_timer.~TIMER(); 
	m_pts_timeout_is_set = XFALSE ; 
    }
}

/*---------------------------------------------------------------------------*/
void MSCPP::ESP_FILTER::TimeoutResetcallback(void *p_user_data, MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("TimeoutResetcallback");
    XDEBUG_WARN1_0(" ESP reset after timeout was done ");  
}
/*---------------------------------------------------------------------------*/
void ESP_FILTER::EspProcFromSatisfiedCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EspProcFromSatisfiedCallback");

    ESP_NOTIFICATION_DATA *p_esp_data;
    XBOOL                  all_slot_satisfied = XFALSE;
    ESP_TRANSITION_EVENT   event;
    ESP_FILTER            *p_esp_filter = NULL;
    ESP_NOTIFICATIONS_ARRAY *p_notification_array_instance = NULL;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(ESP_NOTIFICATION_DATA));

    p_esp_data = (ESP_NOTIFICATION_DATA*)nfy_data.data.nfy_requested_data.p_arg;
    p_notification_array_instance = ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::GetInstance();
    p_esp_filter = 
	(ESP_FILTER *)p_notification_array_instance->GetSlotPrivateDataById(
	    p_esp_data->notification_id);
    MS_ASSERT(p_esp_filter != NULL);

    MS_MIL_DBG_4("-MS_SPLICE- is_video =%d, is_audio =%d, pts=(%ld,%lu)",
		 p_esp_data->is_video,
		 p_esp_data->is_audio,
		 p_esp_data->trigger_pts.high,
		 p_esp_data->trigger_pts.low);

    p_notification_array_instance->FreeSlotComponentById(p_esp_data->notification_id,
							 p_esp_data->is_video, 
							 p_esp_data->is_audio, 
							 &all_slot_satisfied);
    if (all_slot_satisfied == XTRUE)
    {
	/* cancel timer */ 
	if (XTRUE == p_esp_filter->m_pts_timeout_is_set) 
	{
	    p_esp_filter->PtsTimeoutTimerCancel(); 
	}
	/* setup event */
	event.type = E_ESP_TRANSITION_EV_IN_POINT_REACHED;
	/* send event to fsm */
	p_esp_filter->EspTransitionFsm(&event);
    }

    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::wt_ctxt_ClockSyncAlarmCallback(
    _in_ uint32_t   alarm_handle,
    _in_ ClockValue pts,
    _in_ void*      p_user_data)
{
    CLOCKSYNC_ALARM_DATA nfy_data;
    
    nfy_data.alarm_handle = alarm_handle;
    XI64SetLong(&nfy_data.pts, pts.high, pts.low);

    EVENTMGR::CallNfyFunc(ClockSyncAlarmCallback,
			  (void *)p_user_data,
			  &nfy_data,
			  sizeof(nfy_data));
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::ClockSyncAlarmCallback(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ClockSyncAlarmCallback");
    CLOCKSYNC_ALARM_DATA  *p_clocksync_data = NULL;
    ESP_FILTER            *p_esp_filter = NULL;
    ESP_TRANSITION_EVENT   event;

    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(CLOCKSYNC_ALARM_DATA));

    p_esp_filter = 
	(ESP_FILTER *)nfy_data.data.nfy_requested_data.p_user_data;
    MS_ASSERT(p_esp_filter != NULL);

    p_clocksync_data = (CLOCKSYNC_ALARM_DATA*)nfy_data.data.nfy_requested_data.p_arg;

    /* MPM could return with an alarm callback before the CDI server returned
       from setting the callback, so m_pts_alarm_handle might be invalid. */
    MS_ASSERT(p_esp_filter->m_is_pts_alarm_set == XTRUE);

    p_esp_filter->m_pts_alarm_handle = MS_CDI_PROXY_ALARM_HANDLE_INVALID;
    p_esp_filter->m_is_pts_alarm_set = XFALSE;
    XDEBUG_TRACE1_0("-MS_SPLICE- jit alarm has expired"); 
    
    event.type = E_ESP_TRANSITION_EV_JIT_EXPIRED;
    p_esp_filter->EspTransitionFsm(&event); 

    return;
}

void MSCPP::ESP_FILTER::SetLeadingInjectedPacket(const XI64 *p_curr_injection_first_packet,
                             const XI64 *p_curr_injection_last_packet)
{
    XDEBUG_DEFINE_FUNC_INFO("SetLeadingInjectedPacket");

    /* Update the leading injected packet if this is the first injection since select source,
     * or the new packet is lower/higher than the current leading packet according to playback direction. */

    if (IS_FORWARD(m_current_speed))
    {
        if (MSUTILS::XI64Hi(&m_leading_injected_packet_number) == -1)
        {
            XI64Set(&m_leading_injected_packet_number, p_curr_injection_last_packet);

            XDEBUG_TRACE1_2("Leading injected packet reset (%ld,%lu)",
                           MSUTILS::XI64Hi(&m_leading_injected_packet_number),
                           MSUTILS::XI64Low(&m_leading_injected_packet_number));
        }
        else if (XI64GR(p_curr_injection_last_packet, &m_leading_injected_packet_number))
        {
            XI64Set(&m_leading_injected_packet_number, p_curr_injection_last_packet);
        }
        else
        {
            /* No update */
        }
    }
    else /* Reverse playback */
    {
        if (MSUTILS::XI64Hi(&m_leading_injected_packet_number) == -1)
        {
            XI64Set(&m_leading_injected_packet_number, p_curr_injection_first_packet);

            XDEBUG_TRACE1_2("Leading injected packet reset (%ld,%lu)",
                           MSUTILS::XI64Hi(&m_leading_injected_packet_number),
                           MSUTILS::XI64Low(&m_leading_injected_packet_number));
        }
        else if (XI64GR(&m_leading_injected_packet_number, p_curr_injection_first_packet))
        {
            XI64Set(&m_leading_injected_packet_number, p_curr_injection_first_packet);
        }
        else
        {
            /* No update */
        }
    }
}

void MSCPP::ESP_FILTER::EspTransitionFsm_HandleJitExpiredEvent()
{
    XDEBUG_DEFINE_FUNC_INFO("EspTransitionFsm_HandleJitExpiredEvent");
    DEST_PUSH_READ_NEEDED_INFO read_needed_info;

    MS_ASSERT((m_esp_transition_state > E_ESP_TRANSITION_ST_INVALID) &&
              (m_esp_transition_state < E_ESP_TRANSITION_ST_LAST));

    switch(m_esp_transition_state)
    {
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	    if ( m_jit_alarm_set != XFALSE)
	    {
		/*when setting a trigger on the esp filter, we need to move to wait "PTS". 
		  otherwise we will not reset properly
		  but we also can get out PTS prior to Data was read*/  
		EspTransitionFsm_SetState(
		    E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR);
		m_waiting_for_out_point_reached_after_jit = XTRUE;

		RegisterProcessUntil(MS_ESP_PROXY_TRIGGER_TYPE_DISCONTINUITY);

		m_jit_alarm_set = XFALSE; 
		m_splice_discontinuity_was_sent = XTRUE ; 
		memset(&read_needed_info, 0, sizeof(read_needed_info));
		
		/* inject discontinuity */
		BuildDiscontinuityCmd(
		    &read_needed_info.header.in_band_command,
		    DEST_IN_BAND_CMD_ACTION_TIME_AFTER,
		    DEMUX_CHUNKINPUT_CMD_DISCONTINUITY_SPLICE_EX,
		    DEMUX_CHUNKINPUT_SPLICE_VALID_STREAM_PTS);
		m_p_attached_dest->ReadNeeded(this, &read_needed_info);
	    }
	    else
	    {
		MS_ASSERT_ZERO("JIT alarm expired but esp thinks that it is not set");
	    }
	    break ; 
	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
	    XDEBUG_ERR1_1("Event JitExpiredEvent occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break; 

	case E_ESP_TRANSITION_ST_INVALID:
	case E_ESP_TRANSITION_ST_LAST:
	    XDEBUG_ERR1_1("Event JitExpiredEvent occurred at invalid state: %s",
			  EspTransitionStateToString(m_esp_transition_state));
	    MS_ASSERT_ZERO("Event occurred at invalid state");
	    break;
    }

    return;
}

void MSCPP::ESP_FILTER::PtsTimeoutTimerCalled(TIMER_EVENT event, ITEM_EVENT_TYPE event_type)
{
    XDEBUG_DEFINE_FUNC_INFO("PtsTimeoutTimerCalled");
    ITEM_EVENT cur_item_event;
    m_pts_timeout_is_set = XFALSE ; 

    if (E_TIMER_EVENT_TICKED == event) 
    {
	
	m_pts_timeout_timer.~TIMER(); 
	
	if (E_ITEM_EVENT_TYPE_OUT_PTS_TIMEOUT == event_type) 
	{
	    XDEBUG_TRACE1_0("Timer event ticked, out pts timeout"); 
	}
	else 
	{
	    XDEBUG_TRACE1_0("Timer event ticked, in pts timeout"); 
	}
	ResetSplicePoints(MSCPP::ESP_FILTER::TimeoutResetcallback, (void *) NULL); 
	SelectSource(m_p_item, m_current_xcon, m_p_attached_src ); 
	cur_item_event.type = event_type ; 
	m_p_item->RaiseEvent(&cur_item_event ); 
    }
} 

void MSCPP::ESP_FILTER::OutPtsTimeoutTimerCallback(TIMER_EVENT event, void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("OutPtsTimeoutTimerCallback");
    MSCPP::ESP_FILTER* p_cur_esp_filter = (MSCPP::ESP_FILTER*)  p_timer_owner; 
    XDEBUG_ASSERT( NULL != p_cur_esp_filter ); 
    p_cur_esp_filter->PtsTimeoutTimerCalled(event, E_ITEM_EVENT_TYPE_OUT_PTS_TIMEOUT); 
}

void MSCPP::ESP_FILTER::InPtsTimeoutTimerCallback(TIMER_EVENT event, void *p_timer_owner)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("InPtsTimeoutTimerCallback");
    MSCPP::ESP_FILTER* p_cur_esp_filter = (MSCPP::ESP_FILTER*)  p_timer_owner; 
    XDEBUG_ASSERT( NULL != p_cur_esp_filter ); 
    p_cur_esp_filter->PtsTimeoutTimerCalled(event, E_ITEM_EVENT_TYPE_IN_PTS_TIMEOUT); 
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
/*---------------------------------------------------------------------------*/
const char *ESP_FILTER::EspTransitionStateToString(_in_ ESP_TRANSITION_STATE state)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EspTransitionStateToString");
    switch(state)
    {
	case E_ESP_TRANSITION_ST_INVALID:
	    return "E_ESP_TRANSITION_ST_INVALID";
	case E_ESP_TRANSITION_ST_PASSTHROUGH:
	    return "E_ESP_TRANSITION_ST_PASSTHROUGH";
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS:
	    return "E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PTS";
	case E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET:
	    return "E_ESP_TRANSITION_ST_WAIT_OUT_POINT_PACKET";
	case E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH:
	    return "E_ESP_TRANSITION_ST_PTS_REACHED_WAIT_SWITCH";
	case E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH:
	    return "E_ESP_TRANSITION_ST_PACKET_REACHED_WAIT_SWITCH";
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT:
	    return "E_ESP_TRANSITION_ST_WAIT_IN_POINT";
	case E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING:
	    return "E_ESP_TRANSITION_ST_WAIT_IN_POINT_OUT_POINT_PENDING";
	case E_ESP_TRANSITION_ST_WAIT_UNREGISTER:
	    return "E_ESP_TRANSITION_ST_WAIT_UNREGISTER";
	case E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR:
	    return "E_ESP_TRANSITION_ST_WAIT_OUT_PTS_OR_DWR";
        case E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE:
            return "E_ESP_TRANSITION_ST_WAIT_SWITCH_CHAIN_COMPLETE";
	case E_ESP_TRANSITION_ST_LAST:
	    return "E_ESP_TRANSITION_ST_LAST";
    }
    MS_ASSERT_ZERO("Invalid ESP_TRANSITION_STATE to print");
    return "Illegal ESP_TRANSITION_STATE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1)
/*---------------------------------------------------------------------------*/
const char *ESP_FILTER::EspTransitionEventToString(_in_ ESP_TRANSITION_EVENT_TYPE event_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EspTransitionEventToString");

    switch(event_type)
    {
	case E_ESP_TRANSITION_EV_INVALID:
	    return "E_ESP_TRANSITION_EV_INVALID";
	case E_ESP_TRANSITION_EV_READ_NEEDED:
	    return "E_ESP_TRANSITION_EV_READ_NEEDED";
	case E_ESP_TRANSITION_EV_DATA_WAS_READ:
	    return "E_ESP_TRANSITION_EV_DATA_WAS_READ";
	case E_ESP_TRANSITION_EV_CANCEL_READ_NEEDED:
	    return "E_ESP_TRANSITION_EV_CANCEL_READ_NEEDED";
	case E_ESP_TRANSITION_EV_SET_OUT_POINT:
	    return "E_ESP_TRANSITION_EV_SET_OUT_POINT";
	case E_ESP_TRANSITION_EV_OUT_POINT_REACHED:
	    return "E_ESP_TRANSITION_EV_OUT_POINT_REACHED";
	case E_ESP_TRANSITION_EV_SWITCH_CHAIN:
	    return "E_ESP_TRANSITION_EV_SWITCH_CHAIN";
	case E_ESP_TRANSITION_EV_SET_IN_POINT:
	    return "E_ESP_TRANSITION_EV_SET_IN_POINT";
	case E_ESP_TRANSITION_EV_IN_POINT_REACHED:
	    return "E_ESP_TRANSITION_EV_IN_POINT_REACHED";
	case E_ESP_TRANSITION_EV_RESET:
	    return "E_ESP_TRANSITION_EV_RESET";
	case E_ESP_TRANSITION_EV_RESET_DONE:
	    return "E_ESP_TRANSITION_EV_RESET_DONE";
	case E_ESP_TRANSITION_EV_JIT_EXPIRED:
	    return "E_ESP_TRANSITION_EV_JIT_EXPIRED";
	case E_ESP_TRANSITION_EV_LAST:
	    return "E_ESP_TRANSITION_EV_LAST";
	case E_ESP_TRANSITION_EV_FORCED_RESET:
	    return "E_ESP_TRANSITION_EV_FORCED_RESET";
	case E_ESP_TRANSITION_EV_SELECT_SOURCE_DONE:
	    return "E_ESP_TRANSITION_EV_SELECT_SOURCE_DONE";
    }
    MS_ASSERT_ZERO("Invalid ESP_TRANSITION_EVENT_TYPE to print");
    return "Illegal ESP_TRANSITION_EVENT_TYPE";
}
#endif /* end of if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_TRACE1) */

/*================== Notification slot class ================================*/

/* static config file variables */
XLONG ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::MaxSlots; /* max number of notification slots */
/* static ESP_NOTIFICATIONS_ARRAY variables */
XBOOL ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::InstanceFlag = XFALSE;
ESP_FILTER::ESP_NOTIFICATIONS_ARRAY* ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::pSingletone = NULL;

/*---------------------------------------------------------------------------*/
MS_STATUS ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::EspNotificationArrayInit(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EspNotificationArrayInit");
    MS_STATUS ms_status = MS_STATUS_OK;

    /* load MaxSplicers - Use MaxSplicers as the max number of play/live connctions*/
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxSplicers", &MaxSlots);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    MS_ASSERT(MaxSlots > 0);
    XDEBUG_TRACE1_1("MaxSlots=%d", MaxSlots);

    /* allow up to 2 notification slots per connection (even though we 
       are not using caching of notifications, and we could use here 
       only one slot per connection */
    MaxSlots *= 2;

    /* declare needed memory for the notifications slots array */
    ms_status = MEMORY_MGR::DeclareNeededMemory(
	MaxSlots*sizeof(ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::ESP_NOTIFICATION_SLOT),
	MaxSlots);
    MS_ASSERT(ms_status == MS_STATUS_OK); 

    /* declare needed memory for the ESP_NOTIFICATIONS_ARRAY object itself */
    ms_status = MEMORY_MGR::DeclareNeededMemory(
        sizeof(ESP_NOTIFICATIONS_ARRAY), 1); /* singltone requires only 1 instance */
    MS_ASSERT(ms_status == MS_STATUS_OK);

    /* note: cannot actually allocate the singltone object at init time, since MEMORY_MGR
       expects all the declarations to be completed before any malloc can be called.
       The object will be allocated at the first GetInstance call */

XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::EspNotificationArrayTerm(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EspNotificationArrayTerm");

    if (ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::pSingletone != NULL)
    {
	ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::pSingletone->~ESP_NOTIFICATIONS_ARRAY();
	/* release the object itself */
	MEMORY_MGR::free(ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::pSingletone);
    }
    else
    {
	XDEBUG_TRACE1_0("No singletone to dealloc");
    }

    return;
}

/*---------------------------------------------------------------------------*/
ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::ESP_NOTIFICATIONS_ARRAY()
{
    XDEBUG_DEFINE_FUNC_INFO("ESP_NOTIFICATIONS_ARRAY");

    m_slots_array_length = MaxSlots;

    m_p_slots_array = (ESP_NOTIFICATION_SLOT*)MEMORY_MGR::malloc(
	MaxSlots*sizeof(ESP_NOTIFICATION_SLOT));
    memset((void*)m_p_slots_array, 0, 
	   MaxSlots*sizeof(ESP_NOTIFICATION_SLOT));

    XDEBUG_TRACE1_2("Allocated Singleton ESP notification Slots array=0x%x, size=[%d].", 
		    m_p_slots_array,
		    m_slots_array_length);

    return;
}

/*---------------------------------------------------------------------------*/
ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::~ESP_NOTIFICATIONS_ARRAY()
{
    XDEBUG_DEFINE_FUNC_INFO("~ESP_NOTIFICATIONS_ARRAY");

    XDEBUG_TRACE1_2("Dealloc Singleton ESP notification Slots array=0x%x, size=[%d].", 
		    m_p_slots_array,
		    m_slots_array_length);

    MEMORY_MGR::free((void*)m_p_slots_array);
    m_slots_array_length = 0;

    /* clear singletone instance flag */
    InstanceFlag = XFALSE;
    pSingletone = NULL;

    return;
}

/*---------------------------------------------------------------------------*/
ESP_FILTER::ESP_NOTIFICATIONS_ARRAY* ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::GetInstance()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("GetInstance");

    if (InstanceFlag == XFALSE)
    {
	/* allocate memory for the ESP_NOTIFICATIONS_ARRAY object */
	pSingletone =
	    (ESP_NOTIFICATIONS_ARRAY*)MEMORY_MGR::malloc(sizeof(ESP_FILTER::ESP_NOTIFICATIONS_ARRAY));
	MS_ASSERT(pSingletone != NULL);

	/* calls the object constructor without creating an object. */
	new(pSingletone) ESP_FILTER::ESP_NOTIFICATIONS_ARRAY();

	InstanceFlag = XTRUE;
	XDEBUG_TRACE1_1("Creating ESP_NOTIFICATIONS_ARRAY singletone=0x%x.", 
			pSingletone);
    }
    MS_ASSERT(pSingletone != NULL);

    XDEBUG_TRACE1_1("Returning ESP_NOTIFICATIONS_ARRAY singletone=0x%x.", 
		    pSingletone);
   
    return pSingletone;
}

/*---------------------------------------------------------------------------*/
MS_STATUS ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::AllocateNotificationSlot(
    _in_  XCONNECTION xcon,
    _in_  XBOOL       has_video, 
    _in_  XBOOL       has_audio,
    _in_  ESP_FILTER *p_esp_filter,
    _out_ XULONG     *p_slot_id)
{
    XDEBUG_DEFINE_FUNC_INFO("AllocateNotificationSlot");
    XULONG i;

    XDEBUG_TRACE2_0("");

    for (i = 0; i < m_slots_array_length; i++)
    {
	if (m_p_slots_array[i].is_valid == XFALSE)
	{
	    m_p_slots_array[i].is_valid = XTRUE;
	    m_p_slots_array[i].xcon = xcon;
	    m_p_slots_array[i].has_video = has_video;
	    m_p_slots_array[i].has_audio = has_audio;    
	    m_p_slots_array[i].p_user_data = p_esp_filter;    
	    *p_slot_id = i;
	    return MS_STATUS_OK;
	}
    }
    return MS_STATUS_ERROR;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::FreeSlotComponentById(
    _in_  XULONG slot_id,
    _in_  XBOOL  should_free_video,
    _in_  XBOOL  should_free_audio,
    _out_ XBOOL *p_was_slot_deleted)
{
    XDEBUG_DEFINE_FUNC_INFO("FreeSlotComponentById");
    *p_was_slot_deleted = XFALSE;
    
    MS_XERR_AB(m_slots_array_length >= slot_id);
    MS_XERR_AB(m_p_slots_array[slot_id].is_valid == XTRUE);

    if (should_free_video)
    {
	XDEBUG_ASSERT(m_p_slots_array[slot_id].has_video == XTRUE);
	m_p_slots_array[slot_id].has_video = XFALSE;
    }
    if (should_free_audio)
    {
	XDEBUG_ASSERT(m_p_slots_array[slot_id].has_audio == XTRUE);
	m_p_slots_array[slot_id].has_audio = XFALSE;
    }
    if (!m_p_slots_array[slot_id].has_video &&
	!m_p_slots_array[slot_id].has_audio)
    {
	m_p_slots_array[slot_id].is_valid = XFALSE;
	m_p_slots_array[slot_id].p_user_data = NULL;    
	*p_was_slot_deleted = XTRUE;
    }

XDEBUG_EXIT_POINT:    
    return;
}

/*---------------------------------------------------------------------------*/
void ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::FreeAllConnectionSlots(
    _in_ XCONNECTION xcon)
{
    XDEBUG_DEFINE_FUNC_INFO("FreeAllConnectionSlots");
    XULONG i;

    XDEBUG_TRACE2_0("");

    for (i = 0; i < m_slots_array_length; i++)
    {
	if ((m_p_slots_array[i].is_valid == XTRUE) &&
	    (m_p_slots_array[i].xcon == xcon))
	{
	    m_p_slots_array[i].is_valid = XFALSE;
	    m_p_slots_array[i].has_video = XFALSE;
	    m_p_slots_array[i].has_audio = XFALSE;    
	    m_p_slots_array[i].p_user_data = NULL;    
	}
    }
    return;
}

/*---------------------------------------------------------------------------*/
void * ESP_FILTER::ESP_NOTIFICATIONS_ARRAY::GetSlotPrivateDataById(
    _in_ XULONG slot_id)
{
    XDEBUG_DEFINE_FUNC_INFO("GetSlotPrivateDataById");

    MS_XERR_AB(m_slots_array_length >= slot_id);
    MS_XERR_AB(m_p_slots_array[slot_id].is_valid == XTRUE);

    return m_p_slots_array[slot_id].p_user_data;
    
XDEBUG_EXIT_POINT:
    return NULL;    
}

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup esp
 */

 
