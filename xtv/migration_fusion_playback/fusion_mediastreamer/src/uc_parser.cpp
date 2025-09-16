/*****************************************************************************\
Copyright (C) 2011  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Purpose:


\*****************************************************************************/

/*****************************************************************************\
\Include files								    
\*****************************************************************************/
extern "C" {
    /* system include files */							    
#include <string.h>
#include <stddef.h>
#include <stdlib.h>

    /* project include files */
#include "ms_xdebug.h"
#include "config_mgr.h"
#include "graphs.h"
} 
#include "ms_utils.hpp"

#include "memory_mgr.hpp"  /* for memory allocation */
#include "item.hpp"
#include "filter.hpp"
#include "srcpull.hpp"
#include "uc_parser.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XULONG UC_PARSER_FILTER::m_audio_only_first_burst_timeout_in_milli;
XULONG UC_PARSER_FILTER::m_audio_only_continuous_burst_timeout_in_milli;


/*****************************************************************************\
\Filter interface implementation
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_UcParser_FILE_ID, "UC_PARSER");

void UC_PARSER_FILTER::AttachFilter(_in_ ITEM    *p_item,
					   _in_ ATTACH_FILTER_TYPE  type,
					   _in_ void        *p_other)
{

    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachFilter");

    MS_DEST_PULL *p_other_dest_pull;

    switch (type)
    {
	case E_ATTACH_SOURCE_FILTER:
	case E_ATTACH_SOURCE_PULL:
	case E_ATTACH_SOURCE_PUSH:
	case E_ATTACH_DEST_PUSH:
	case E_ATTACH_COPIER:
	    MS_ASSERT_ZERO("Invalid attach filter type");
	    break;

	case E_ATTACH_DEST_FILTER:
	    MS_ASSERT_ZERO("ATTACH_DEST_FILTER is not expected. "
			   "UC_PARSER_AttachVideoDest or UC_PARSER_AttachAudioDest or UC_PARSER_AttachSubtitlesDest should be used.");
	    break;

	case E_ATTACH_DEST_PULL:

	    p_other_dest_pull = (MS_DEST_PULL*)p_other;
	    p_other_dest_pull->AttachSource(p_item,	this);
	    break;
    }

}


/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::DetachFilter(_in_ ITEM    *p_item,
					   _in_ ATTACH_FILTER_TYPE  type)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::DetachFilter");

    MS_ASSERT_ZERO("Detach not expected for UC_PARSER");
    return;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *UC_PARSER_FILTER::GetSource(_in_ ITEM  *p_item)
{
    return (MS_FILTER*)XNULL;
}

/*---------------------------------------------------------------------------*/
MS_FILTER *UC_PARSER_FILTER::GetDest(ITEM  *p_item)
{
    return (MS_FILTER *)XNULL;
}

MS_FILTER *UC_PARSER_FILTER::SrcPullCast2Filter()
{
    return this;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::Command(_in_ CMD       *p_cmd)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::Command");
    MS_ASSERT_ZERO("Command not expected for UC_PARSER");  
    return;
}


/*****************************************************************************\
\SrcPull interface implementation
\*****************************************************************************/
void UC_PARSER_FILTER::AttachDest(_in_ ITEM     *p_item,
					 _in_ MS_DEST_PULL *p_attached_dest)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachDest");
    MS_ASSERT_ZERO("call not expected");
    return;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::DetachDest(_in_ ITEM    *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::DetachDest");
    MS_ASSERT_ZERO("call not expected");
    return;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::Command(_in_ MS_DEST_PULL  *p_caller,
				      _in_ const SRC_CMD *command)
{
    XDEBUG_DEFINE_FUNC_INFO("SrcPullCommand");
    MS_ASSERT_ZERO("call not expected");
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::QueryProp(_in_ MS_DEST_PULL       *p_caller,
					_in_out_ SRC_PULL_QUERY *p_query)
{

    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::QueryPro");
    MS_ASSERT_ZERO("call not expected");

    return;
}

/*---------------------------------------------------------------------------*/
/*
  - Update that a new caller (sub-chain) has issues a read request.
  - If all active components made a request do following:
  - 
      
*/
void UC_PARSER_FILTER::Read(_in_ MS_DEST_PULL *p_caller,
				   _in_ const SRC_PULL_READ_INFO 	*p_params)
{


    m_is_after_seek = XFALSE;

    /* 
       This function is called by the different destination filters. 
       It stores the requests until all the components are currently "playing" have issued their requests.
    */
    StoreReadRequest(p_caller, p_params);

    if(AllActiveComponentsRequested())
    {
	EventsFsm(E_UC_PARSER_EV_READ,NULL);
    }
}
void MSCPP::UC_PARSER_FILTER::HandleRead()
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRead");
    UCSRV_READ_REQUEST   request;
    int                               num_streams = 0;
	XBOOL is_bof;
	BuildRequestAndUpdateTmInfo(&request, &is_bof);

	/* if we reach negative position return BOF immediately without going to AVCU server */
	if (is_bof)
	{					
	    DEST_PULL_READ_DONE_INFO    read_done_info;
	    
	    XDEBUG_TRACE1_1("Reached read BOF, hMC=0x%x", 
			    p_m_item->GetXconnection());
			   
	    
	    memset(&read_done_info, 0, sizeof(read_done_info));
	    read_done_info.header.is_begin_of_file = XTRUE;
	    if(m_video_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
	    {
		XDEBUG_TRACE1_0("bof - returning read done immediately for video");
		m_is_pending_video_request = XFALSE;
		p_m_video_dest->ReadDone(this, MS_STATUS_OK, &read_done_info);
	    }
	    
	    if(m_audio_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
	    {
		XDEBUG_TRACE1_0("bof - returning read done immediately for audio");
		m_is_pending_audio_request = XFALSE;
		p_m_audio_dest->ReadDone(this, MS_STATUS_OK, &read_done_info);
	    }
	    if(m_subs_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
	    {
		XDEBUG_TRACE1_0("bof - returning read done immediately for subtitles");
		m_is_pending_subtitles_request = XFALSE;
		p_m_subtitles_dest->ReadDone(this, MS_STATUS_OK, &read_done_info);
	    }
	EventsFsm_SetState(E_UC_PARSER_ST_IDLE);	
	}
	else
	{
	    /* go ahead and issue the request to the server */
	    if(m_video_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
	    {
		BuildVideoRequest(&request.requests[num_streams]);
		m_is_pending_video_request = XFALSE;
		num_streams++;
	    }
	    
	    if(m_audio_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
	    {
		BuildAudioRequest(&request.requests[num_streams]);   
		m_is_pending_audio_request = XFALSE;
		num_streams++;
	    }	   	    
	    if(m_subs_stream_id != AVCU_API_STREAM_ID_ILLEGAL)
            {
                BuildSubtitlesRequest(&request.requests[num_streams]);
                m_is_pending_subtitles_request = XFALSE;
                num_streams++;
            }

	    
	    request.num_requests = num_streams;
	    
	    m_is_right_after_continuity = XFALSE;
	    
	    m_cancel_token = XFALSE;
	    request.p_cancel_token = &m_cancel_token;
	    
	    UCSRV_Read(&request, UcSrvCb, (void*)this);
	}

    return;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::CancelRead(_in_ MS_DEST_PULL  *p_caller)
{

    XDEBUG_DEFINE_FUNC_INFO("HandleCancelRead");
    DEST_PULL_READ_DONE_INFO    read_done_info;
    XBOOL                       call_read_done = XFALSE;

    InitDestContentHeader(&read_done_info.header);
    
    m_cancel_token = XTRUE;
    
    if(p_caller == p_m_video_dest)
    {
	XDEBUG_TRACE1_2("Read Cancelled for VIDEO component of hMC=0x%x. %s", 
			p_m_item->GetXconnection(),
			(m_is_pending_video_request == XTRUE) ? "Request is pending. Calling read done with no data" : "No pending request");

	if (m_is_pending_video_request == XTRUE)
    {
	m_is_pending_video_request = XFALSE;
	call_read_done = XTRUE;
    }
    }
    
    if(p_caller == p_m_audio_dest)
    {
	XDEBUG_TRACE1_2("Read Cancelled for AUDIO component of hMC=0x%x. %s",
                        p_m_item->GetXconnection(),
                        (m_is_pending_video_request == XTRUE) ? "Request is pending. Calling read done with no data" : "No pending request");
    
	if ( m_is_pending_audio_request == XTRUE )
    {
	m_is_pending_audio_request = XFALSE;	
	call_read_done = XTRUE;	
    }
    }

    if(p_caller == p_m_subtitles_dest)
    {
	XDEBUG_TRACE1_2("Read Cancelled for SUBTITLES component of hMC=0x%x. %s",
                        p_m_item->GetXconnection(),
                        (m_is_pending_video_request == XTRUE) ? "Request is pending. Calling read done with no data" : "No pending request");

	if (m_is_pending_subtitles_request == XTRUE)
    {
        m_is_pending_subtitles_request = XFALSE;
        call_read_done = XTRUE;
    }
    }

    if (call_read_done == XTRUE)
    {
	p_caller->ReadDone(this,
			   MS_STATUS_OK,
			   &read_done_info);
    }
    /* TBD: currently cancellation of one component cancels all of them. Requires design. */
    EventsFsm(E_UC_PARSER_EV_CANCEL,NULL);
}


/*****************************************************************************\
\Public Functions Bodies
\*****************************************************************************/
MS_STATUS UC_PARSER_FILTER::Init(void)
{
	XDEBUG_DEFINE_FUNC_INFO_STATIC("UC_PARSER_FILTER::Init");
    MS_STATUS status = MS_STATUS_OK;
    XDEBUG_TRACE1_0("In");

    status = LoadConfiguration();
    MS_XERR_AB(status == MS_STATUS_OK);
	
    XDEBUG_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UC_PARSER_FILTER::Term");

    XDEBUG_TRACE1_0("In (and out)");
}

/*---------------------------------------------------------------------------*/
MS_STATUS UC_PARSER_FILTER::DeclareMemory(int num_instances)
{
    /* This filter has no additional allocations */
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
UC_PARSER_FILTER::UC_PARSER_FILTER(_in_ ITEM             	*p_item) :
    MS_FILTER(p_item)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::Construct");

    XDEBUG_TRACE3_2("Enter this=0x%p, p_item=0x%p\n", this, p_item);

    /* init super classes */
    /* init super classes */
    m_type = E_MS_FILTER_TYPE_UC_PARSER;
    m_num_items = 0;

    p_m_item = p_item;



    p_m_video_dest = (MS_DEST_PULL*)XNULL;
    p_m_audio_dest = (MS_DEST_PULL*)XNULL;
    p_m_subtitles_dest = (MS_DEST_PULL*)XNULL;

    m_video_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    m_audio_stream_id = AVCU_API_STREAM_ID_ILLEGAL;
    m_subs_stream_id = AVCU_API_STREAM_ID_ILLEGAL;

    memset(&m_last_video_request, 0, sizeof(m_last_video_request));
    memset(&m_last_audio_request, 0, sizeof(m_last_audio_request));
    memset(&m_last_subtitles_request, 0, sizeof(m_last_subtitles_request));

    m_is_pending_video_request = XFALSE;
    m_is_pending_audio_request = XFALSE;
    m_is_pending_subtitles_request = XFALSE;

    m_avcu_context = AVCU_API_CONTEXT_HANDLE_ILLEGAL;

    m_is_right_after_continuity = XTRUE;

    m_cancel_token = XFALSE;

    p_m_streams_info = (AVCU_API_STREAM_INFO*)XNULL;

    InitFrameRateMatrixEntry(&m_frame_rate_matrix[0], 7.493,	E_MS_DECODER_FRAME_RATE_VALUE_7_493);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[1], 10,		E_MS_DECODER_FRAME_RATE_VALUE_10);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[2], 11.988,	E_MS_DECODER_FRAME_RATE_VALUE_11_988);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[3], 12,		E_MS_DECODER_FRAME_RATE_VALUE_12);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[4], 12.5,		E_MS_DECODER_FRAME_RATE_VALUE_12_5);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[5], 14.985,	E_MS_DECODER_FRAME_RATE_VALUE_14_985);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[6], 15,		E_MS_DECODER_FRAME_RATE_VALUE_15);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[7], 20,		E_MS_DECODER_FRAME_RATE_VALUE_20);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[8], 23.976,	E_MS_DECODER_FRAME_RATE_VALUE_23_976);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[9], 24,		E_MS_DECODER_FRAME_RATE_VALUE_24);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[10], 25,		E_MS_DECODER_FRAME_RATE_VALUE_25);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[11], 29.97,	E_MS_DECODER_FRAME_RATE_VALUE_29_97);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[12], 30,		E_MS_DECODER_FRAME_RATE_VALUE_30);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[13], 50,		E_MS_DECODER_FRAME_RATE_VALUE_50);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[14], 59.94,	E_MS_DECODER_FRAME_RATE_VALUE_59_94);
    InitFrameRateMatrixEntry(&m_frame_rate_matrix[15], 60,		E_MS_DECODER_FRAME_RATE_VALUE_60);

    memset(&m_components, 0, sizeof(m_components));

    m_is_after_seek = XFALSE;

    m_position_in_incomplete_frame = 0;

    m_current_strategy = E_UC_PLAY_STRATEGY_NONE;
    
    m_current_state = E_UC_PARSER_ST_IDLE;

    m_need_to_cancel_avcu = XFALSE;

    m_should_swap_endianes = XFALSE;

    memset(&m_tm_info, 0, sizeof(m_tm_info));

    ITEM::RegisterJobHandlerByFilterInstance(MS_JOB_ID_OPEN_AVCU_CONTEXT, 
					    (MS_FILTER*)(this),
					    p_item,
					    HandleOpenContextJob);

    return;
}

/*---------------------------------------------------------------------------*/
UC_PARSER_FILTER::~UC_PARSER_FILTER()
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::Destruct");

    XDEBUG_TRACE3_1("Enter this= 0x%p", this);

    ITEM::UnRegisterJobHandlerByFilterInstance(MS_JOB_ID_OPEN_AVCU_CONTEXT,
					      (MS_FILTER*)(this));
    return;
}
/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::AttachVideoDest(MS_DEST_PULL *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachVideoDest");

    XDEBUG_TRACE3_2("Enter: Attaching video dest %p to UC Parser %p",p_dest_filter, this);    

    p_m_video_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::AttachAudioDest(MS_DEST_PULL *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachAudioDest");

    XDEBUG_TRACE3_2("Enter: Attaching audio dest %p to UC Parser %p",p_dest_filter, this);

    p_m_audio_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::AttachSubtitlesDest(MS_DEST_PULL *p_dest_filter)
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::AttachSubtitlesDest");

    XDEBUG_TRACE3_2("Enter: Attaching subtitles dest %p to UC Parser %p",p_dest_filter, this);

    p_m_subtitles_dest = p_dest_filter;
}

/*---------------------------------------------------------------------------*/
MS_STATUS UC_PARSER_FILTER::GetStreamTMCaps(uint32_t  *p_stream_caps)
{
    /* Convert the stored stream caps (contained in the AVCU_API_STREAM_INFO struct) into 
       a Media Streamer's enum and store it the given out argument */
    *p_stream_caps = m_stream_caps;
    return MS_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
MS_STATUS UC_PARSER_FILTER::GetComponents(MS_USER_CONTENT_COMPONENTS  **p_p_components_info)
{

    *p_p_components_info = &m_components;

    /* The assumption here is that the m_components field is initialized 
       if p_m_streams_info was retrieved from the AVCU component. */
    return (p_m_streams_info  != XNULL) ? MS_STATUS_OK : MS_STATUS_ERROR;
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::SetInitialPosition(XI64 pos_time, XBOOL is_playback_direction_forward) 
{
    XDEBUG_DEFINE_FUNC_INFO("UC_PARSER_FILTER::SetInitialPosition");
    AVCU_API_SEEK_DIRECTION seek_direction = AVCU_API_SEEK_DIRECTION_NEXT_KEY;
		
    XDEBUG_TRACE1_1("set position to %d", MSUTILS::XI64Low(&pos_time));

    m_position_in_incomplete_frame = 0;
    m_is_right_after_continuity = XTRUE;

    if(is_playback_direction_forward == XFALSE)
    {
        /* Set seek direction accordingly */
        seek_direction = AVCU_API_SEEK_DIRECTION_PREVIOUS_KEY;
    }
    UCSRV_SetPosition(m_avcu_context, pos_time, seek_direction, UcSrvCb, (void*)this);
}


void UC_PARSER_FILTER::ConfigurePlayStrategy(UC_PLAY_STRATEGY	strategy,
						    MS_DURATION  	duration,
						    XLONG		gap,
						    XI64              	pos_time)
{
    XDEBUG_DEFINE_FUNC_INFO("ConfigurePlayStrategy");

    XDEBUG_TRACE1_5("changing strategy from "
		    "[strategy=%d duration.type=%d duration.u.time=%lu duration.u.frames=%lu gap=%lu]",
		    m_current_strategy, 
		    m_tm_info.m_requested_duration.type, 
		    m_tm_info.m_requested_duration.u.time, 
		    m_tm_info.m_requested_duration.u.frames, 
		    m_tm_info.m_requested_gap);
    XDEBUG_TRACE1_5("to "
		    "[strategy=%d duration.type=%d duration.u.time=%lu duration.u.frames=%lu gap=%lu]",
		    strategy, 
		    duration.type, 
		    duration.u.time,
		    duration.u.frames,
		    gap);
	
    m_current_strategy = strategy;
	
    switch(strategy)
    {
	case E_UC_PLAY_STRATEGY_SMOOTH:
	    /* in smooth we need all stream: video, audio and subtitles (if exists) */
	    UCSRV_SelectStreams(m_avcu_context,
				m_video_stream_id,
				m_audio_stream_id,
				m_subs_stream_id);			
	    break;
	case E_UC_PLAY_STRATEGY_JUMP_PLAY:

	    XDEBUG_ASSERT(MSUTILS::XI64Hi(&pos_time) == 0);

	    m_tm_info.m_requested_duration = duration;
	    m_tm_info.m_requested_gap = gap;
	    m_tm_info.m_requested_seek_time = MSUTILS::XI64Low(&pos_time);

	    m_tm_info.m_prev_requested_seek_time = 0;

	    m_tm_info.m_coordinated_start_time = MSUTILS::XI64Low(&pos_time);
	    m_tm_info.m_updated_duration = duration;
	    m_tm_info.m_updated_gap = gap;
	    m_tm_info.m_gaps_counter = 0;
	    m_tm_info.m_vid_prev_first_frame_time = MSUTILS::XI64Low(&pos_time);
	    m_tm_info.m_vid_prev_last_frame_time = MSUTILS::XI64Low(&pos_time);
	    m_tm_info.m_accumulated_chunk_time = 0;
	    m_tm_info.m_accumulated_chunk_frames = 0;
	    m_tm_info.m_is_skip_needed = XTRUE;

	    /* in jump play we just want to get video. No need to inject audio data.
	       This may also improve performance */
	    UCSRV_SelectStreams(m_avcu_context,
				m_video_stream_id,
				AVCU_API_STREAM_ID_ILLEGAL,
				AVCU_API_STREAM_ID_ILLEGAL);	
	    break;

	default:
	    MS_ASSERT_ZERO("unknown strategy");
    }
}

void UC_PARSER_FILTER::SetStreamSelection(AVCU_API_STREAM_ID  video_stream_id,
						 AVCU_API_STREAM_ID  audio_stream_id,
						 AVCU_API_STREAM_ID  subs_stream_id,
						 int32_t             audio_offset,
						 int32_t             subs_offset)
{
    XDEBUG_DEFINE_FUNC_INFO("SetStreamSelection");
    XBOOL stream_id_changed = XFALSE;
    XBOOL subs_offset_changed = XFALSE;
	ITEM_VARIABLE item_var;

    XDEBUG_TRACE1_5("OLD selection: video [%d] audio [%d] subtitles [%d] aud_offset [%d] subs_offset [%d]",
		    m_video_stream_id,
		    m_audio_stream_id,
		    m_subs_stream_id,
		    m_audio_offset,
		    m_subs_offset);

    XDEBUG_TRACE1_5("NEW selection: video [%d] audio [%d] subtitles [%d] aud_offset [%d] subs_offset [%d]",
		    video_stream_id,
		    audio_stream_id,
		    subs_stream_id,
		    audio_offset,
		    subs_offset);

    
    if ( (m_video_stream_id != video_stream_id) ||
	 (m_audio_stream_id != audio_stream_id) ||
	 (m_subs_stream_id != subs_stream_id) )
    {
	stream_id_changed = XTRUE;
    }
    
    if (m_subs_offset != subs_offset)
    {
	XDEBUG_ASSERT(subs_stream_id != AVCU_API_STREAM_ID_ILLEGAL);
	subs_offset_changed = XTRUE;
    }

    m_video_stream_id=video_stream_id;
    m_audio_stream_id=audio_stream_id;
    m_subs_stream_id=subs_stream_id;
    m_audio_offset=audio_offset;
    m_subs_offset=subs_offset;

    if (stream_id_changed == XTRUE)
    {
	UCSRV_SelectStreams(m_avcu_context,
			    m_video_stream_id,
			    m_audio_stream_id,
			    m_subs_stream_id);	

	/* duration may be updates as a result of user stream selection, update item for future use */
	UCSRV_GetDuration(m_avcu_context, &(item_var.u.uc_content_duration.duration));
	item_var.type = E_ITEM_VAR_TYPE_USER_CONTENT_CONTENT_DURATION;
	p_m_item->SetVariable(&item_var);
    }
    
    if (subs_offset_changed == XTRUE)
    {	
	UCSRV_SetSubtitlesOffset(m_avcu_context, 
				 m_subs_stream_id, 
				 m_subs_offset);
    }    
}

/*****************************************************************************\
\ Private Internal Functions
\*****************************************************************************/
MS_STATUS UC_PARSER_FILTER::LoadConfiguration()
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("LoadConfiguration");

    MS_STATUS status;

    status = CONFIG_MGR_GetValueUnsignedInt32("UCParserAudioOnlyFirstBurstTimeoutInMilli",
		&m_audio_only_first_burst_timeout_in_milli);

    MS_XERR_AB(status == MS_STATUS_OK);

    status = CONFIG_MGR_GetValueUnsignedInt32("UCParserAudioOnlyContinuousBurstTimeoutInMilli",
		&m_audio_only_continuous_burst_timeout_in_milli);

    MS_XERR_AB(status == MS_STATUS_OK);
    MS_XERR_AB(m_audio_only_continuous_burst_timeout_in_milli < m_audio_only_first_burst_timeout_in_milli);
		
    XDEBUG_TRACE1_2("m_audio_only_first_burst_timeout_in_milli=%d, m_audio_only_continuous_burst_timeout_in_milli=%d",
            m_audio_only_first_burst_timeout_in_milli, m_audio_only_continuous_burst_timeout_in_milli);

    XDEBUG_EXIT_POINT:

    return status;
}


void UC_PARSER_FILTER::UcSrvCb(UCSRV_NFY_DATA *p_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("UcSrvCb");

    MS_STATUS ms_status;

    UC_PARSER_FILTER *p_uc_parser = (UC_PARSER_FILTER*)p_data->p_user_data;

    switch (p_data->type)
    {
	case UCSRV_NFY_TYPE_CREATE_CONTEXT_COMPLETED:
	    MS_ASSERT(p_data->status != AVCU_API_STATUS_EOF_REACHED);

	    if(p_data->status == AVCU_API_STATUS_OK)
	    {
		XDEBUG_TRACE1_2("Context %d created for UC Parser 0x%p", p_data->data.create_context_data.ctx, p_uc_parser);
		p_uc_parser->m_avcu_context = p_data->data.create_context_data.ctx;
		p_uc_parser->p_m_streams_info = (AVCU_API_STREAM_INFO*)p_data->data.create_context_data.p_streams_info;
#ifdef SYSTEM_TYPE_FUSION
		AVCUStreamCapsToMSStreamCaps(&(p_uc_parser->p_m_streams_info->contextCaps),
					     &(p_uc_parser->m_stream_caps));
#endif
		p_uc_parser->BuildMsUserContentComponentsFromAvcuStreams(p_uc_parser->p_m_streams_info);
		ms_status = MS_STATUS_OK;
	    }
	    else
	    {
		XDEBUG_ERR2_1("Failed to create context for AVCU Reader 0x%p", p_uc_parser);
		p_uc_parser->m_avcu_context = AVCU_API_CONTEXT_HANDLE_ILLEGAL;
		p_uc_parser->p_m_streams_info = 0;
		ms_status = UCSRV_ConvertAvcuError2MsError(p_data->status);
	    }
	    p_uc_parser->p_m_item->JobDone(
		MS_JOB_ID_OPEN_AVCU_CONTEXT,
		ms_status);
	    break;

	case UCSRV_NFY_TYPE_FREE_CONTEXT_COMPLETED:
	    /* Freeing a context should always be possible and also there is nothing to do if ti fails, 
	       so assert and don't raise error. */
	    XDEBUG_ASSERT(p_data->status == AVCU_API_STATUS_OK);

	    XDEBUG_TRACE1_2("Context %d free completed for UC Parser 0x%p", 
			    p_data->data.create_context_data.ctx, p_uc_parser);
 	    p_uc_parser->p_m_item->JobUndone(MS_JOB_ID_OPEN_AVCU_CONTEXT);
	    break;

	case UCSRV_NFY_TYPE_READ_REQUEST_COMPLETED:

	    EVENT_EXTRA_DATA event_data;
	    event_data.status = MS_STATUS_OK;
	    	   
	    if (p_data->status == AVCU_API_STATUS_OPERATION_HALTED)
	    {
		XDEBUG_WARN1_0("Request Completed With Halted status");
	    }
	    else if((p_data->status != AVCU_API_STATUS_OK) && (p_data->status !=  AVCU_API_STATUS_EOF_REACHED))
	    {
		event_data.status = UCSRV_ConvertAvcuError2MsError(p_data->status);
	    }
	    
	    event_data.u.read_respone_data = &p_data->data.read_response_data;
	    p_uc_parser->EventsFsm(E_UC_PARSER_EV_READ_DONE,&event_data);

	    break;
	case  UCSRV_NFY_TYPE_SEEK_REQUEST_COMPLETED:
	    if(p_data->status == AVCU_API_STATUS_EOF_REACHED)
	    {
		XDEBUG_TRACE1_0("EOF reached in set Position .."); 
		ITEM_EVENT item_event;
		item_event.type = E_ITEM_EVENT_TYPE_EDGE_REACHED;
		item_event.u.edge_reached.is_end_of_file = XTRUE;
		p_uc_parser->p_m_item->RaiseEvent(&item_event);
	    }
	    else
	    {
		XDEBUG_TRACE1_1("set position returned with status: %d",p_data->status);
	    }		
	    break;
	case UCSRV_NFY_TYPE_UNSOLICITED_ERROR:
	    XDEBUG_ERR2_0("received unsolicited error");

	    /* the context we get from AVCU is the valid context. but if we didn't populate it yet in the uc_parser 
	     it means that we are still in the midlle of the context creation - this is our indication*/
	    if(p_uc_parser->m_avcu_context == AVCU_API_CONTEXT_HANDLE_ILLEGAL)
	    {
		UCSRV_CancelCurrentAvcuOperation(p_data->data.unsolicited_error_data.avcu_context);	    
	    }
	    else if(p_uc_parser->m_need_to_cancel_avcu)
	    {
		p_uc_parser->m_need_to_cancel_avcu = XFALSE;
		UCSRV_CancelCurrentAvcuOperation(p_data->data.unsolicited_error_data.avcu_context);	    

		ms_status = UCSRV_ConvertAvcuError2MsError(p_data->status);
		XDEBUG_ERR1_0("Unsolicited error received - raising error to item .."); 
		p_uc_parser->p_m_item->FatalError(ms_status);
	    }
	    else
	    {
		p_uc_parser->m_need_to_cancel_avcu = XTRUE;

		ms_status = UCSRV_ConvertAvcuError2MsError(p_data->status);
		XDEBUG_ERR1_0("Unsolicited error received - raising error to item .."); 
		p_uc_parser->p_m_item->FatalError(ms_status);
	    }
	    break;
	case UCSRV_NFY_TYPE_SET_STREAMING_REQUEST_COMPLETED:
	    if(p_data->status == MS_STATUS_OK)
	    {
		XDEBUG_TRACE1_0("stall call retured status ok.."); 
	    }
	    else
	    {
		XDEBUG_TRACE1_0("stall call returned error..."); 
	    }
	    break;
	case UCSRV_NFY_TYPE_GET_DURATION_REQUEST_COMPLETED:
	    XDEBUG_TRACE1_1("duration retrieved from AVCU is: %d",p_data->data.get_duration_data.duration);
	    p_uc_parser->p_m_item->NotifyDuration(p_data->data.get_duration_data.duration);
	    break;
	case UCSRV_NFY_TYPE_INVALID:
	case UCSRV_NFY_TYPE_LAST:
	    MS_ASSERT_ZERO("unexpected notification type");
	    break;
    }
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::HandleOpenContextJob(
    uint32_t        job_id,
    JOB_OPERATION   operation,
    void           *p_user_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleOpenContextJob");
    UC_PARSER_FILTER *p_this = (UC_PARSER_FILTER*)p_user_data;

    switch (operation)
    {
	case E_JOB_OPERATION_DO:
	    XDEBUG_TRACE1_2("Reader 0x%p creating context for %s", 
			    p_this, 
			    p_this->p_m_item->GetParams()->source.user_content_src.p_uri);

	    p_this->m_err_handle_user_data.cb = UcSrvCb;
	    p_this->m_err_handle_user_data.p_user_data = p_this;
	    UCSRV_CreateContext(p_this->p_m_item->GetParams()->source.user_content_src.p_uri,
				p_this->p_m_item->GetParams()->uc_params.p_dlna_content_format, 
				UcSrvCb, 
				(void*)p_this,
				&(p_this->m_err_handle_user_data));
	    break;
	case E_JOB_OPERATION_UNDO:
	    XDEBUG_TRACE1_2("Reader 0x%p freeing context %d", 
			    p_this, 
			    p_this->m_avcu_context);
	    UCSRV_FreeContext(p_this->m_avcu_context, p_this->p_m_streams_info, UcSrvCb, (void*)p_this);
	    break;
	case E_JOB_OPERATION_INVALID:
	case E_JOB_OPERATION_LAST:
	    MS_ASSERT_ZERO("Invalid type of operation");
	    break;	    	    
    }
}


/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::HandleRequestCompleted(UCSRV_READ_RESPONSE_NFY_DATA *p_response , MS_STATUS ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRequestCompleted");
    int i;

    MS_ASSERT(m_avcu_context == p_response->ctx);

    m_position_in_incomplete_frame = 0;
    if (p_response->is_frame_complete == XFALSE)
    {
	m_position_in_incomplete_frame = p_response->position_in_last_frame;
    }

    for(i=0; i < p_response->num_streams; i++)
    {
	if (p_response->responses[i].id == m_video_stream_id)
	{
	    UpdateTmInfoByResponse(&p_response->responses[i]);
	    HandleReadDone(&m_last_video_request, &p_response->responses[i], p_m_video_dest, p_response->is_eof, m_is_after_seek, "VIDEO", ms_status);
	}
	else if (p_response->responses[i].id == m_audio_stream_id)
	{
	    HandleReadDone(&m_last_audio_request, &p_response->responses[i], p_m_audio_dest, p_response->is_eof, m_is_after_seek, "AUDIO", ms_status);
	}
	else if (p_response->responses[i].id == m_subs_stream_id)
        {
            HandleReadDone(&m_last_subtitles_request, &p_response->responses[i], p_m_subtitles_dest, p_response->is_eof, m_is_after_seek, "SUBTITLES", ms_status);
        }
	else
	{
	    MS_ASSERT_ZERO("not video,audio or subtitles");
	}
    }
}

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::HandleReadDone(	SRC_PULL_READ_INFO              	*p_last_request,
					UCSRV_SINGLE_STREAM_RESPONSE  	*p_response,
					MS_DEST_PULL                    *p_dest,
					int                              is_edge_of_file,
					XBOOL                            is_discontinuous,
					const char                      	*stream_type_str,
					MS_STATUS                     		 ms_status)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleReadDone");
    DEST_PULL_READ_DONE_INFO    read_done_info;

    InitDestContentHeader(&read_done_info.header);

    read_done_info.header.p_src = p_response->p_buffer;
    read_done_info.header.num_bytes = p_response->num_bytes;
    read_done_info.header.p_src_aux = p_response->p_buffer_aux;
    read_done_info.header.num_bytes_aux = p_response->num_bytes_aux;
    read_done_info.header.packet_bytes_data = p_response->num_bytes + p_response->num_bytes_aux;
    if (is_edge_of_file == 1)
    {
	/* m_tm_info.m_requested_gap is calculated by user_content_transition_controller. 
	   The calculation is done as followed: gap_duration = (chunk_duration.u.time * speed) / decoder_speed.
	   Since chunk_duration.u.time and decoder_speed are always positive, the signedness of the calculation 
	   depends only in the speed. */
	if ((m_current_strategy == E_UC_PLAY_STRATEGY_JUMP_PLAY) && (m_tm_info.m_requested_gap < 0))
	{
	    XDEBUG_TRACE1_0("At beginning of file");
	    read_done_info.header.is_end_of_file   = XFALSE;
	    read_done_info.header.is_begin_of_file = XTRUE;
	}
	else
	{
	    XDEBUG_TRACE1_0("At end of file");
	    read_done_info.header.is_end_of_file   = XTRUE;
	    read_done_info.header.is_begin_of_file = XFALSE;
	}
    }
    read_done_info.header.pes_data_info.is_pes_header_needed = XFALSE; /* no need to generate pes */
    read_done_info.header.is_discontinuity = is_discontinuous;
    XI64SetLong(&read_done_info.header.first_packet_time_stamp, 0, p_response->first_frame_time);
    XI64SetLong(&read_done_info.header.last_packet_time_stamp, 0, p_response->last_frame_time);

    XDEBUG_TRACE2_6("Calling ReadDone for %s destination. Total bytes [%d], discontinuity [%s], edge of file [%s], first frame [%d], last frame [%d]", 
		    stream_type_str,
		    read_done_info.header.packet_bytes_data,
		    XBOOL_TO_STRING(is_discontinuous),
		    XBOOL_TO_STRING(is_edge_of_file),
		    p_response->first_frame_time,
		    p_response->last_frame_time);

    p_dest->ReadDone(this,
		     ms_status,
		     &read_done_info);

}

/*---------------------------------------------------------------------------*/
AVCU_API_ES_PARAMS *UC_PARSER_FILTER::FindAvcuStreamById(AVCU_API_STREAM_ID id)
{
    unsigned int stream;
    AVCU_API_ES_PARAMS *p_es_params = 0;

    for(stream = 0; stream < p_m_streams_info->esNumber; stream++)
    {
	if (p_m_streams_info->esArray[stream].streamId == id)
	{
	    break;
	}
    }
    if (stream < p_m_streams_info->esNumber)
    {
	p_es_params = &p_m_streams_info->esArray[stream];
    }

    return p_es_params;
}

/*---------------------------------------------------------------------------*/
#ifdef SYSTEM_TYPE_FUSION
void  UC_PARSER_FILTER::AVCUStreamCapsToMSStreamCaps(AVCU_API_CONTEXT_CAPS *p_avcu_stream_caps, 
							    uint32_t *p_ms_stream_tm_caps)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AVCUStreamCapsToMSStreamCaps");
    int i = 0x1;
    AVCU_API_CONTEXT_CAPS avcu_caps_t = *p_avcu_stream_caps;     
    *p_ms_stream_tm_caps = MS_STREAM_TM_CAPS_CONTAINER_NONE;
    while(avcu_caps_t)
    {	
	switch(i & avcu_caps_t)
	{
	    case AVCU_API_CONTEXT_CAPS_CONTAINER_SEEK:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_CONTAINER_SEEK;
		break;
	    case AVCU_API_CONTEXT_CAPS_HTTP_RANGE:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_HTTP_RANGE;
		break;
	    case AVCU_API_CONTEXT_CAPS_HTTP_TIME_RANGE:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_HTTP_TIME_RANGE;
		break;
	    case AVCU_API_CONTEXT_CAPS_HTTP_STALL:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_HTTP_STALL;
		break;
	    case AVCU_API_CONTEXT_CAPS_TM_PAUSE:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_PAUSE;
		break;
	    case AVCU_API_CONTEXT_CAPS_TM_FORWARD_SLOW:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_FORWARD_SLOW;
		break;
	    case AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X_SMOOTH:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_FORWARD_FAST_2X_SMOOTH;
		break;
	    case AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_2X:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_FORWARD_FAST_2X;
		break;
	    case AVCU_API_CONTEXT_CAPS_TM_FORWARD_FAST_UNLIMITED:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_FORWARD_FAST_UNLIMITED;
		break;
	    case AVCU_API_CONTEXT_CAPS_TM_REWIND_FAST_UNLIMITED:
		*p_ms_stream_tm_caps |= MS_STREAM_TM_CAPS_TM_REWIND_FAST_UNLIMITED;
		break;
	    default:
		/* do nothing, no need to raise assert, since it may come here if valid caps has not been set */
		break;
	}
	/* Clear the bit from the bit mask */
	avcu_caps_t -= (avcu_caps_t & i);
	i = i<<1;
    }

    XDEBUG_TRACE1_1("*p_ms_stream_tm_caps has been set to: %#x", *p_ms_stream_tm_caps);
}
#endif

/*---------------------------------------------------------------------------*/
void UC_PARSER_FILTER::BuildMsUserContentComponentsFromAvcuStreams(
    AVCU_API_STREAM_INFO        *p_avcu_streams_info)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildMsUserContentComponentsFromAvcuStreams");
    unsigned int i;
    ITEM_VARIABLE item_var;
/* this ifdef exists because the AVCU version that includes the frame_rate doesn't supported in evolution.
   it should be removed in the future, when AVCU will be match to evolution */
#ifdef SYSTEM_TYPE_FUSION
    MS_DECODER_FRAME_RATE_VALUE frame_rate = E_MS_DECODER_FRAME_RATE_VALUE_INVALID;
#endif /*SYSTEM_TYPE_FUSION*/
    m_components.num_components = 0;

    for(i=0; 
	(i < p_avcu_streams_info->esNumber) && (m_components.num_components < MAX_USER_CONTENT_COMPONENTS_IN_FILE);
	i++)
    {

	if(p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_VIDEO &&
	   p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_AUDIO &&
	   p_avcu_streams_info->esArray[i].streamType != AVCU_API_STREAM_TYPE_SUBTITLE)
	{
	    XDEBUG_WARN1_1("Received unexpected AVCU stream type %d", p_avcu_streams_info->esArray[i].streamType);
	    continue;
	}

	XDEBUG_TRACE1_2("id=%d, type=%s\n",
			p_avcu_streams_info->esArray[i].streamId, 
			(p_avcu_streams_info->esArray[i].streamType == AVCU_API_STREAM_TYPE_VIDEO) ? "AVCU_API_STREAM_TYPE_VIDEO" :
			((p_avcu_streams_info->esArray[i].streamType == AVCU_API_STREAM_TYPE_AUDIO) ? "AVCU_API_STREAM_TYPE_AUDIO" : 
			 "AVCU_API_STREAM_TYPE_SUBTITLES") );

	/* copy language */
	memcpy(m_components.components[m_components.num_components].m_language, 
	       p_avcu_streams_info->esArray[i].language, MS_ISO_639_2B_LANG_SIZE);

	/* copy stream id */
	m_components.components[m_components.num_components].m_stream_id = 
	    p_avcu_streams_info->esArray[i].streamId;

	/* copy mapped component type */	
	switch(p_avcu_streams_info->esArray[i].streamType)
	{
	    case AVCU_API_STREAM_TYPE_VIDEO:
		m_components.components[m_components.num_components].m_type = MS_COMPONENT_VIDEO;		   
		break;
	    case AVCU_API_STREAM_TYPE_AUDIO:
		m_components.components[m_components.num_components].m_type = MS_COMPONENT_AUDIO;
		break;
	    case AVCU_API_STREAM_TYPE_SUBTITLE:
		m_components.components[m_components.num_components].m_type = MS_COMPONENT_SUBTITLES;
		break;		
	    default:		
		MS_ASSERT_ZERO("Unexpected AVCU stream type");
		break;
	}

	m_components.components[m_components.num_components].m_pcm_flags = MS_PCM_FLAGS_NONE;

	if( p_avcu_streams_info->esArray[i].encodingType == AVCU_API_STREAM_ENCODING_TYPE_A_PCM )		
	{
	    switch (p_avcu_streams_info->esArray[i].sign)
	    {
		case AVCU_API_PCM_SIGN_SIGNED:
		    m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_SIGNED;
		    break;
		case AVCU_API_PCM_SIGN_UNSIGNED:
		    m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_UNSIGNED;		
		    break;
		case AVCU_API_PCM_SIGN_FLOAT:
		    m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_FLOAT;
		    break;
	    }
	    
	    p_m_item->GetVariable(
		E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA,
		&item_var);
	    
	    
	    switch (p_avcu_streams_info->esArray[i].endian)
	    {
		case AVCU_API_PCM_ENDIAN_BIG:
		    MS_ASSERT(item_var.u.uc_extra_data.is_set && item_var.u.uc_extra_data.type == E_USER_CONTENT_EXTRA_DATA_TYPE_PCM );
		    
		    if(item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_BE)
		    {   
			m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_BE;
		    }
		    else if (item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_LE)
		    {
			m_should_swap_endianes = XTRUE;
			m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_LE;
		    }
		    else
		    {
			MS_ASSERT_ZERO("not little or big endian is supported... what should we do?");
		    }
		    
		    break;
		    
		case AVCU_API_PCM_ENDIAN_LITTLE:
		    MS_ASSERT(item_var.u.uc_extra_data.is_set && item_var.u.uc_extra_data.type == E_USER_CONTENT_EXTRA_DATA_TYPE_PCM );
		    
		    if(item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_LE)
		    {   
			m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_LE;
		    }
		    else if (item_var.u.uc_extra_data.u.pcm_extra_data.supported_endiands & MS_PCM_FLAGS_BE)
		    {
			m_should_swap_endianes = XTRUE;
			m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_BE;
		    }
		    else
		    {
			MS_ASSERT_ZERO("not little or big endian is supported... what should we do?");
		    }
		    break;
		    
		case AVCU_API_PCM_ENDIAN_NEUTRAL:
		    m_components.components[m_components.num_components].m_pcm_flags |= MS_PCM_FLAGS_NE;
		    break;
	    }
	    
	}
	m_components.components[m_components.num_components].m_sample_rate = p_avcu_streams_info->esArray[i].sample_rate;
	m_components.components[m_components.num_components].m_sample_size = p_avcu_streams_info->esArray[i].sample_size;
	m_components.components[m_components.num_components].m_channels_num = p_avcu_streams_info->esArray[i].channels_num;

#ifdef SYSTEM_TYPE_FUSION
	XDEBUG_TRACE1_1("Got frame rate from AVCU: %f",p_avcu_streams_info->esArray[i].frame_rate);
	frame_rate = ConvertAvcuFrameRateToMsFrameRate(p_avcu_streams_info->esArray[i].frame_rate);
	m_components.components[m_components.num_components].m_frame_rate = (XULONG)frame_rate;
	XDEBUG_TRACE1_1("Setting frame rate in MS to %lu",(uint32_t)frame_rate);
#endif /*SYSTEM_TYPE_FUSION*/

	/* set encoding */
	m_components.components[m_components.num_components].m_encoding = AvcuEncToMsEnc(p_avcu_streams_info->esArray[i].encodingType);

	if(m_components.components[m_components.num_components].m_type == MS_COMPONENT_VIDEO)
        {
	    /* set encoding type on item */
	    ITEM_VARIABLE encoding_type_item_var;
	    
	    encoding_type_item_var.type = E_ITEM_VAR_TYPE_VIDEO_ENCODING_TYPE;
	    encoding_type_item_var.u.video_encoding.type = AvcuEncToItemEnc(p_avcu_streams_info->esArray[i].encodingType);
	    p_m_item->SetVariable(&encoding_type_item_var);
	}
	/* update wma additional params on item so the decoders can get it later*/
	else if(m_components.components[m_components.num_components].m_type == MS_COMPONENT_AUDIO)
	{
	    ITEM_VARIABLE extra_data_item_var;

	    extra_data_item_var.type = E_ITEM_VAR_TYPE_USER_CONTENT_EXTRA_DATA;
	    extra_data_item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_INVALID;
	    extra_data_item_var.u.uc_extra_data.is_set = XFALSE;

	    
	    if(m_components.components[m_components.num_components].m_encoding == MS_COMPONENT_ENC_AUDIO_WMA9 ||
		m_components.components[m_components.num_components].m_encoding == MS_COMPONENT_ENC_AUDIO_WMA_PRO)
	    {
		extra_data_item_var.u.uc_extra_data.u.wma_extra_data.p_wma_extra_data = p_avcu_streams_info->esArray[i].pExtraData;
		extra_data_item_var.u.uc_extra_data.u.wma_extra_data.wma_extra_data_size = p_avcu_streams_info->esArray[i].extraDataSize;
		extra_data_item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_WMA;
		extra_data_item_var.u.uc_extra_data.is_set = XTRUE;
	    }
	    else if(m_components.components[m_components.num_components].m_encoding == MS_COMPONENT_ENC_AUDIO_PCM)
	    {
		extra_data_item_var.u.uc_extra_data.type = E_USER_CONTENT_EXTRA_DATA_TYPE_PCM;
		extra_data_item_var.u.uc_extra_data.is_set = XTRUE;
	    }
	    
	    p_m_item->SetVariable(&extra_data_item_var);
	}

	m_components.num_components++;
    }
}

ITEM_VIDEO_ENCODING_TYPE UC_PARSER_FILTER::AvcuEncToItemEnc(AVCU_API_STREAM_ENCODING_TYPE avcu_enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AvcuEncToItemEnc");
    switch(avcu_enc_type)
    {
	case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1:	    
	    return E_ITEM_VIDEO_ENCODING_TYPE_MPEG1;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2:
	    return E_ITEM_VIDEO_ENCODING_TYPE_MPEG2;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_V_AVC:
	    return E_ITEM_VIDEO_ENCODING_TYPE_MPEG4;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_V_VC1:
	case AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP:
	    return E_ITEM_VIDEO_ENCODING_TYPE_VC1;
	    break;
 	case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2:
	    return E_ITEM_VIDEO_ENCODING_TYPE_MPEG4_P2;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_A_MP1:
	case AVCU_API_STREAM_ENCODING_TYPE_A_MP2:
	case AVCU_API_STREAM_ENCODING_TYPE_A_MP3:
	case AVCU_API_STREAM_ENCODING_TYPE_A_AAC:
	case AVCU_API_STREAM_ENCODING_TYPE_A_AC3:
	case AVCU_API_STREAM_ENCODING_TYPE_S_SRT:
	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1:
	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2:
	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO:
	case AVCU_API_STREAM_ENCODING_TYPE_A_PCM:
	    XDEBUG_WARN1_1("this function shouldn't be called for audio encoding %d", avcu_enc_type);
	    break;
	    
	default:
	    XDEBUG_WARN1_1("Unknown encoding type %d", avcu_enc_type);
	    /* we do not assert - only warn. The file may contain streams we don't know the encoding of.
	       It's up to the upper layers to decide what to do.*/
	    break;
    }
    return E_ITEM_VIDEO_ENCODING_TYPE_INVALID;    
}


/*---------------------------------------------------------------------------*/
MS_COMPONENT_ENCODING_TYPE UC_PARSER_FILTER::AvcuEncToMsEnc(AVCU_API_STREAM_ENCODING_TYPE avcu_enc_type)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("AvcuEncToMsEnc");
    switch(avcu_enc_type)
    {
	case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG1:	    
	    return MS_COMPONENT_ENC_VIDEO_MPEG1;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG2:
	    return MS_COMPONENT_ENC_VIDEO_MPEG2;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_V_AVC:
	    return MS_COMPONENT_ENC_VIDEO_MPEG4;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_V_VC1:
	    return MS_COMPONENT_ENC_VIDEO_VC1;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_V_VC1_AP:
	    return MS_COMPONENT_ENC_VIDEO_VC1;
	    break;

	case AVCU_API_STREAM_ENCODING_TYPE_V_MPEG4P2:
	    return MS_COMPONENT_ENC_VIDEO_MPEG4_P2;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_A_MP1:
	case AVCU_API_STREAM_ENCODING_TYPE_A_MP2:
	case AVCU_API_STREAM_ENCODING_TYPE_A_MP3:
	    return MS_COMPONENT_ENC_AUDIO_MPEG_ISO;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_A_AAC:
	    return MS_COMPONENT_ENC_AUDIO_AAC_ADTS;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_A_AC3:
	    return MS_COMPONENT_ENC_AUDIO_AC3;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_A_EAC3:
	    return MS_COMPONENT_ENC_AUDIO_AC3_PLUS;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_S_SRT:
	    return MS_COMPONENT_ENC_SUBS_SRT;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V1:
	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_V2:
	    return MS_COMPONENT_ENC_AUDIO_WMA9;
	    break;
	case AVCU_API_STREAM_ENCODING_TYPE_A_WMA_PRO:
	    return MS_COMPONENT_ENC_AUDIO_WMA_PRO;
	    break;

	case AVCU_API_STREAM_ENCODING_TYPE_A_PCM:
	    return MS_COMPONENT_ENC_AUDIO_PCM;
	    break;

	default:
	    XDEBUG_WARN1_1("Unknown encoding type %d", avcu_enc_type);
	    /* we do not assert - only warn. The file may contain streams we don't know the encoding of.
	       It's up to the upper layers to decide what to do.*/
	    break;
    }
    return MS_COMPONENT_ENC_TYPE_INVALID;    
}

void UC_PARSER_FILTER::InitDestContentHeader(DEST_CONTENT_HEADER *p_header)
{

    memset(p_header, 0, sizeof(DEST_CONTENT_HEADER));

    p_header->p_src = NULL;
    p_header->num_bytes = 0;
    p_header->p_src_aux = NULL;
    p_header->num_bytes_aux = 0;
    p_header->packet_bytes_data = 0;
    p_header->is_end_of_file = XFALSE;

    p_header->garbage_bytes_before = 0;
    p_header->is_begin_of_file = XFALSE;
    p_header->is_discontinuity = XFALSE;
    p_header->ssrc = 0;
    p_header->first_packet_number = ms_zero64;
    p_header->first_packet_time_stamp = ms_zero64;
    p_header->offset_into_first_packet = 0;
    p_header->last_packet_time_stamp = ms_zero64;
    p_header->is_begin_of_reverse_block = XFALSE;
    p_header->is_end_of_reverse_block = XFALSE;
    p_header->is_begin_of_key_frame = XFALSE;
    p_header->is_end_of_key_frame = XFALSE;
    p_header->is_dvb_i_frame = XFALSE;
    p_header->i_frame_id = 0;
    p_header->garbage_bytes_after = 0;

}

void UC_PARSER_FILTER::StoreReadRequest(MS_DEST_PULL *p_caller, 
					       const SRC_PULL_READ_INFO      *p_params)
{   
    XDEBUG_DEFINE_FUNC_INFO("StoreReadRequest");

    if(p_caller == p_m_video_dest)
    {
	XDEBUG_TRACE1_0("Read called for VIDEO");
	MS_ASSERT(m_video_stream_id != AVCU_API_STREAM_ID_ILLEGAL);
	MS_ASSERT(m_is_pending_video_request == XFALSE); /* don't expect two requests without a response. */
	m_last_video_request = *p_params;
	m_is_pending_video_request = XTRUE;
    }
    else if(p_caller == p_m_audio_dest)
    {
	XDEBUG_TRACE1_0("Read called for AUDIO");
	MS_ASSERT(m_audio_stream_id != AVCU_API_STREAM_ID_ILLEGAL);
	MS_ASSERT(m_is_pending_audio_request == XFALSE);  /* don't expect two requests without a response. */
	
	m_last_audio_request = *p_params;
	m_is_pending_audio_request = XTRUE;
    }
    else if(p_caller == p_m_subtitles_dest)
    {
	XDEBUG_TRACE1_0("Read called for SUBTITLES");
        MS_ASSERT(m_subs_stream_id != AVCU_API_STREAM_ID_ILLEGAL);
        MS_ASSERT(m_is_pending_subtitles_request == XFALSE);  /* don't expect two requests without a response. */

        m_last_subtitles_request = *p_params;
        m_is_pending_subtitles_request = XTRUE;
    }
    else
    {
	MS_ASSERT_ZERO("Illegal stream id");
    }    
}

XBOOL UC_PARSER_FILTER::AllActiveComponentsRequested()
{
	XBOOL ret;
	
    if((m_is_pending_audio_request || (m_audio_stream_id == AVCU_API_STREAM_ID_ILLEGAL))
       && 
       (m_is_pending_video_request || (m_video_stream_id == AVCU_API_STREAM_ID_ILLEGAL)) 
       &&
       (m_is_pending_subtitles_request || (m_subs_stream_id == AVCU_API_STREAM_ID_ILLEGAL)) )
    {
		ret = XTRUE;
    }
    else
    {
		ret = XFALSE;
    }

	return ret;
}


void UC_PARSER_FILTER::BuildVideoRequest(UCSRV_SINGLE_STREAM_REQUEST *p_request)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildVideoRequest");
    
    p_request->p_es_params = FindAvcuStreamById(m_video_stream_id);
    MS_ASSERT(p_request->p_es_params != NULL);

    p_request->id = m_video_stream_id;

    p_request->processing_flags = 0;
    p_request->p_buffer = m_last_video_request.p_dest;
    p_request->num_bytes = m_last_video_request.max_bytes;
    p_request->p_buffer_aux = m_last_video_request.p_dest_aux;
    p_request->num_bytes_aux = m_last_video_request.max_bytes_aux;
    p_request->display_offset = 0; /* video cannot have offset */

    /* processing flags */
    p_request->processing_flags = (F_PROCESSING_FLAGS_ADD_PES | F_PROCESSING_FLAGS_VIDEO);   
	    
    if(p_request->p_es_params->encodingType == AVCU_API_STREAM_ENCODING_TYPE_V_VC1)
    {
	p_request->processing_flags |= F_PROCESSING_FLAGS_HANDLE_VC1;
	if(m_is_right_after_continuity == XTRUE)
	{
	    p_request->processing_flags |= F_PROCESSING_FLAGS_ADD_VC1_SEQUENCE_HEADER;
	}
    }
}

void UC_PARSER_FILTER::BuildAudioRequest(UCSRV_SINGLE_STREAM_REQUEST *p_request)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildAudioRequest");
    p_request->processing_flags = 0;

    p_request->p_es_params = FindAvcuStreamById(m_audio_stream_id);
    MS_ASSERT(p_request->p_es_params != NULL);

    p_request->id = m_audio_stream_id;
    p_request->p_buffer = m_last_audio_request.p_dest;
    p_request->num_bytes = m_last_audio_request.max_bytes;
    p_request->p_buffer_aux = m_last_audio_request.p_dest_aux;
    p_request->num_bytes_aux = m_last_audio_request.max_bytes_aux;
    p_request->display_offset = m_audio_offset;
    p_request->processing_flags = (F_PROCESSING_FLAGS_ADD_PES | F_PROCESSING_FLAGS_AUDIO);
    p_request->should_swap_endianes = m_should_swap_endianes;    
}

void UC_PARSER_FILTER::BuildSubtitlesRequest(UCSRV_SINGLE_STREAM_REQUEST *p_request)
{
    XDEBUG_DEFINE_FUNC_INFO("BuildSubtitlesRequest");
    p_request->processing_flags = 0;

    p_request->p_es_params = FindAvcuStreamById(m_subs_stream_id);
    MS_ASSERT(p_request->p_es_params != NULL);

    p_request->id = m_subs_stream_id;
    p_request->p_buffer = m_last_subtitles_request.p_dest;
    p_request->num_bytes = m_last_subtitles_request.max_bytes;
    p_request->p_buffer_aux = m_last_subtitles_request.p_dest_aux;
    p_request->num_bytes_aux = m_last_subtitles_request.max_bytes_aux;
    p_request->display_offset = 0;

    /* processing flags */
    p_request->processing_flags = (F_PROCESSING_FLAGS_ADD_PES | F_PROCESSING_FLAGS_SUBS);

}

void UC_PARSER_FILTER::MaintainTMGapsCounter(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MaintainTMGapsCounter");
	XULONG abs_gap=0U;
	XULONG next_chunk_seek_position = 0U;
	XULONG updated_gaps_counter = 0U;

    /* increment gaps counter */
    m_tm_info.m_gaps_counter++;

    /* Identify if we need to increment it due to lag in key frame */
    next_chunk_seek_position = m_tm_info.m_coordinated_start_time + 
                               m_tm_info.m_updated_gap*m_tm_info.m_gaps_counter;

    abs_gap = (m_tm_info.m_updated_gap > 0) ? m_tm_info.m_updated_gap : (XULONG)(-1*m_tm_info.m_updated_gap);

    if(m_tm_info.m_updated_gap > 0)
    {
        /* Fast forward, check with pts of last frame read */
        if(next_chunk_seek_position <= m_tm_info.m_vid_prev_last_frame_time)
        {
            updated_gaps_counter = ((m_tm_info.m_vid_prev_last_frame_time - m_tm_info.m_coordinated_start_time) + (abs_gap - 1)) / abs_gap;
        }
    }
    else
    {
        /* Rewind, check with pts of first frame read */
        if(next_chunk_seek_position >= m_tm_info.m_vid_prev_first_frame_time)
        {
            updated_gaps_counter = ((m_tm_info.m_coordinated_start_time - m_tm_info.m_vid_prev_first_frame_time) + (abs_gap - 1)) / abs_gap;
        }
    }

    /* seek position landed out of iteration limit, ensure that m_gaps_counter will be incremented
       so pumping will be continue from better position */
    if(updated_gaps_counter > m_tm_info.m_gaps_counter)
    {
        XDEBUG_WARN1_5("Stream is lag of key frames: : updated_gap=%d, gaps_counter=%d, start_time=%d, current_time=%d, updated_gaps_counter=%d",
            m_tm_info.m_updated_gap,
            m_tm_info.m_gaps_counter,
            m_tm_info.m_coordinated_start_time,
            (m_tm_info.m_updated_gap > 0) ? m_tm_info.m_vid_prev_last_frame_time : m_tm_info.m_vid_prev_first_frame_time,
            updated_gaps_counter);
		m_tm_info.m_gaps_counter = updated_gaps_counter;
    }
}

void UC_PARSER_FILTER::UpdateTmInfoByResponse(UCSRV_SINGLE_STREAM_RESPONSE  *p_response)
{
    XDEBUG_DEFINE_FUNC_INFO("UpdateTmInfoByResponse");

    switch (m_current_strategy)
    {
	case E_UC_PLAY_STRATEGY_SMOOTH:
	    break;
	    
	case E_UC_PLAY_STRATEGY_JUMP_PLAY:	    

	    if(m_tm_info.m_accumulated_chunk_time == 0)
	    {
	        m_tm_info.m_vid_prev_first_frame_time = p_response->first_frame_time;
	    }
	    m_tm_info.m_vid_prev_last_frame_time = p_response->last_frame_time;
		
	    if (m_tm_info.m_requested_duration.type == E_MS_DURATION_TYPE_BY_TIME)
	    {
	        m_tm_info.m_accumulated_chunk_time += (p_response->last_frame_time-p_response->first_frame_time);
	        if (m_tm_info.m_accumulated_chunk_time >= m_tm_info.m_updated_duration.u.time)
	        {
	            m_tm_info.m_is_skip_needed = XTRUE;
	            m_tm_info.m_accumulated_chunk_time = 0; /* indicates that full chunk was received.  */ 
	            MaintainTMGapsCounter();
	        }
	    }
	    else
	    {
	        m_tm_info.m_accumulated_chunk_frames += p_response->num_frames;
	        if (m_tm_info.m_accumulated_chunk_frames >= m_tm_info.m_updated_duration.u.frames)
	        {
	            m_tm_info.m_is_skip_needed = XTRUE;
	            m_tm_info.m_accumulated_chunk_frames = 0; /* indicates that full chunk was received.  */ 
	            MaintainTMGapsCounter();
	        }
	    }
	    break;
	    
	default:
	    MS_ASSERT_ZERO("unknown strategy");
	    break;
    }

}

void UC_PARSER_FILTER::BuildRequestAndUpdateTmInfo(UCSRV_READ_REQUEST *p_request, XBOOL *p_is_jump_to_bof)
{

    XDEBUG_DEFINE_FUNC_INFO("BuildRequestAndUpdateTmInfo");
    
    p_request->context = m_avcu_context;

    m_is_after_seek = XFALSE;
    *p_is_jump_to_bof = XFALSE;

    p_request->set_duration_limit = XFALSE;
    p_request->do_seek = XFALSE;
    p_request->set_min_position = XFALSE;
    p_request->set_max_position = XFALSE;
    p_request->timeout = UCSRV_REQUEST_TIMEOUT_INVALID;

    /* by default direction is forward, it will be updated later in case of rewind, based on tm_info params */
    p_request->seek_direction = AVCU_API_SEEK_DIRECTION_NEXT_KEY;

    /* we set this value even if we intend to perform seek.
       The uc server will decide what to do with it. E.g., it may use it if the seek fails. */
    p_request->position_in_incomplete_frame = m_position_in_incomplete_frame;
    
    switch (m_current_strategy)
    {
    case E_UC_PLAY_STRATEGY_SMOOTH:
        if(m_video_stream_id == AVCU_API_STREAM_ID_ILLEGAL)
        {
            /* Audio only events, in smooth playback, set request timeout
            so buffering will be interrupted by the timeout, otherwise radio widgets buffering of first burst
            will be delayed few tens of seconds */
            if(m_is_right_after_continuity == XTRUE)
            {
                p_request->timeout = m_audio_only_first_burst_timeout_in_milli;
                XDEBUG_TRACE1_1("First burst of audio asset, timeout has been set to %d", p_request->timeout);
            }
            else
            {
                p_request->timeout = m_audio_only_continuous_burst_timeout_in_milli;
                XDEBUG_TRACE1_1("Continuous burst of audio asset, timeout has been set to %d", p_request->timeout);
            }
        }
        else
        {
            /* video asset, just keep reading without timeout */
        }
        break;
	case E_UC_PLAY_STRATEGY_JUMP_PLAY:
	    /* limit request to end of chunk */
	    p_request->set_duration_limit = XTRUE;	    
	    p_request->duration_limit.type = m_tm_info.m_requested_duration.type;
	    if (m_tm_info.m_requested_duration.type == E_MS_DURATION_TYPE_BY_TIME)
	    {
		p_request->duration_limit.u.time = 
		    m_tm_info.m_updated_duration.u.time - m_tm_info.m_accumulated_chunk_time;
	    }
	    else
	    {
		p_request->duration_limit.u.frames = 
		    m_tm_info.m_updated_duration.u.frames - m_tm_info.m_accumulated_chunk_frames;
	    }

	    
	    /* skip if needed */
	    if (m_tm_info.m_is_skip_needed)
	    {
		if ((((XLONG)m_tm_info.m_coordinated_start_time) + 
		     m_tm_info.m_updated_gap*((XLONG)m_tm_info.m_gaps_counter) >= 0) 
		    && ((m_tm_info.m_updated_gap>0) || (m_tm_info.m_vid_prev_first_frame_time != 0)))
		{
		    p_request->do_seek = XTRUE;
		    p_request->seek_position = 
			m_tm_info.m_coordinated_start_time + 
			m_tm_info.m_updated_gap*m_tm_info.m_gaps_counter;

		    m_tm_info.m_prev_requested_seek_time = p_request->seek_position;

		    if(m_tm_info.m_gaps_counter == 0U)
		    {
		        /* For first chunk after changing speed, seek_position is equal to maximum_position
		        This fact causes unecessary seek and read iteration from MS to AVCU.
		        Increment/decrement seek_position by 100 milli seconds resolve it, and ensures start buffering from next key frame
		        This is a normal use case, thus don't raise warning message */
		        if(m_tm_info.m_updated_gap > 0)
		        {
		            p_request->seek_position = m_tm_info.m_coordinated_start_time + 100;
		        }
		        else
		        {
		            if(p_request->seek_position > 100)
		            {
		                p_request->seek_position = m_tm_info.m_coordinated_start_time - 100;
		            }
		        }
			}
			
		    m_is_after_seek = XTRUE;
		    m_is_right_after_continuity = XTRUE;
		    
		    if (m_tm_info.m_updated_gap > 0)
		    {
		        p_request->set_min_position = XTRUE;
		        p_request->minimum_position = m_tm_info.m_vid_prev_last_frame_time;
		        p_request->set_max_position = XFALSE;
		    }
		    else
		    {
		        p_request->set_max_position = XTRUE;
		        p_request->maximum_position = m_tm_info.m_vid_prev_first_frame_time;
		        p_request->set_min_position = XFALSE;
		    }
		    m_tm_info.m_is_skip_needed = XFALSE;
		}
		else /* jump to BOF */
		{
		    *p_is_jump_to_bof = XTRUE;
		}
	    }
	    if(m_tm_info.m_updated_gap < 0)
	    {
	        p_request->seek_direction = AVCU_API_SEEK_DIRECTION_PREVIOUS_KEY;
	    }
	    break;
	    
	default:
	    MS_ASSERT_ZERO("unknown strategy");
	    break;
    }
}
void MSCPP::UC_PARSER_FILTER::SetIsStreaming(XBOOL is_streaming)
{
    if(is_streaming)
    {
	EventsFsm(E_UC_PARSER_EV_RESUME,NULL);
    }
    else
    {
	EventsFsm(E_UC_PARSER_EV_STALL,NULL);
    }
}

void MSCPP::UC_PARSER_FILTER::EventsFsm(UC_PARSER_FSM_EVENTS event,EVENT_EXTRA_DATA *extra_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm");
    MS_ASSERT(E_UC_PARSER_EV_INVALID < event && event < E_UC_PARSER_EV_LAST);
    XDEBUG_TRACE1_2("EventsFsm - received event:%s while in state:%s",EventsFsm_EventToString(event),EventsFsm_StateToString(m_current_state));
    switch(event)
    {
	case E_UC_PARSER_EV_READ:
	    EventsFsm_HandleRead(extra_data);
	    break;
	case E_UC_PARSER_EV_READ_DONE:
	    EventsFsm_HandleReadDone(extra_data);
	    break;
	case E_UC_PARSER_EV_STALL:
	    EventsFsm_HandleStall(extra_data);
	    break;
	case E_UC_PARSER_EV_RESUME:
	    EventsFsm_HandleResume(extra_data);
	    break;
	case E_UC_PARSER_EV_CANCEL:
	    EventsFsm_HandleCancel(extra_data);
	    break;
	case E_UC_PARSER_EV_INVALID:
	case E_UC_PARSER_EV_LAST:
	    MS_ASSERT_ZERO("invalid event");
	    break;
    };
}
void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleRead(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleRead");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
	case E_UC_PARSER_ST_IDLE:
	    EventsFsm_SetState(E_UC_PARSER_ST_READING);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_READ,event_data);
	    break;
	case E_UC_PARSER_ST_CANCELED:
	    EventsFsm_SetState(E_UC_PARSER_ST_READING);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT,event_data);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_READ,event_data);
	    break;
	case E_UC_PARSER_ST_CANCELED_AND_STALLED:
	    EventsFsm_SetState(E_UC_PARSER_ST_STALLING);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT,event_data);
	    break;
	case E_UC_PARSER_ST_STALLED:
	    EventsFsm_SetState(E_UC_PARSER_ST_STALLING);
	    break;
	case E_UC_PARSER_ST_READING:
	case E_UC_PARSER_ST_READING_AND_STALLED:
	case E_UC_PARSER_ST_STALLING:
	    MS_ASSERT_ZERO("this event shouldn't arrive while in this state");
	    break;
	case E_UC_PARSER_ST_LAST:
	case E_UC_PARSER_ST_INVALID:
	    MS_ASSERT_ZERO("unrecognized state");
	    break;
    }
}
void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleReadDone(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleReadDone");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
	case E_UC_PARSER_ST_READING:
	    EventsFsm_SetState(E_UC_PARSER_ST_IDLE);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE,event_data);
	    break;
	case E_UC_PARSER_ST_READING_AND_STALLED:
	    EventsFsm_SetState(E_UC_PARSER_ST_STALLED);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_STALL,event_data);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE,event_data);
	    break;
	case E_UC_PARSER_ST_CANCELED:
	case E_UC_PARSER_ST_CANCELED_AND_STALLED:
	    EventsFsm_DoAction(E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE,event_data);
	    break;
	case E_UC_PARSER_ST_STALLING:
	case E_UC_PARSER_ST_STALLED:
	case E_UC_PARSER_ST_IDLE:
	    MS_ASSERT_ZERO("this event shouldn't arrive while in this state");
	    break;
	case E_UC_PARSER_ST_LAST:
	case E_UC_PARSER_ST_INVALID:
	    MS_ASSERT_ZERO("unrecognized state");
	    break;
    }
}
void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleStall(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleStall");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
	case E_UC_PARSER_ST_IDLE:
	    EventsFsm_SetState(E_UC_PARSER_ST_STALLED);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_STALL,event_data);
	    break;
	case E_UC_PARSER_ST_READING:
	    EventsFsm_SetState(E_UC_PARSER_ST_READING_AND_STALLED);
	    break;
	case E_UC_PARSER_ST_CANCELED:	    
	    EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_STALL,event_data);
	    EventsFsm_SetState(E_UC_PARSER_ST_CANCELED_AND_STALLED);
	    break;
	case E_UC_PARSER_ST_CANCELED_AND_STALLED:    
	case E_UC_PARSER_ST_READING_AND_STALLED:
	case E_UC_PARSER_ST_STALLING:
	case E_UC_PARSER_ST_STALLED:
	    break;
	case E_UC_PARSER_ST_LAST:
	case E_UC_PARSER_ST_INVALID:
	    MS_ASSERT_ZERO("unrecognized state");
	    break;
    }
}
void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleResume(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleResume");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
	case E_UC_PARSER_ST_STALLING:	
	    EventsFsm_SetState(E_UC_PARSER_ST_READING);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_RESUME,NULL);
	    EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_READ,event_data);
	    break;
	case E_UC_PARSER_ST_STALLED:
	    EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_RESUME,NULL);
	    EventsFsm_SetState(E_UC_PARSER_ST_IDLE);
	    break;
	case E_UC_PARSER_ST_READING_AND_STALLED:
	    EventsFsm_SetState(E_UC_PARSER_ST_READING);
	    break;
	case E_UC_PARSER_ST_CANCELED_AND_STALLED:
	    EventsFsm_DoAction(E_UC_PARSER_ACT_AVCU_RESUME,NULL);
	    EventsFsm_SetState(E_UC_PARSER_ST_CANCELED);
	    break;
	case E_UC_PARSER_ST_READING:
	case E_UC_PARSER_ST_IDLE:
	case E_UC_PARSER_ST_CANCELED:
	    break;
	case E_UC_PARSER_ST_LAST:
	case E_UC_PARSER_ST_INVALID:
	    MS_ASSERT_ZERO("unrecognized state");
	    break;
    }
}
void MSCPP::UC_PARSER_FILTER::EventsFsm_HandleCancel(EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_HandleCancel");
    MS_ASSERT(E_UC_PARSER_ST_INVALID < m_current_state && m_current_state < E_UC_PARSER_ST_LAST);
    switch(m_current_state)
    {
	case E_UC_PARSER_ST_READING:
	    EventsFsm_DoAction(E_UC_PARSER_ACT_HALT_AVCU_CONTEXT,event_data);
	    EventsFsm_SetState(E_UC_PARSER_ST_CANCELED);
	    break;
	case E_UC_PARSER_ST_READING_AND_STALLED:
	    EventsFsm_DoAction(E_UC_PARSER_ACT_HALT_AVCU_CONTEXT,event_data);
	    EventsFsm_SetState(E_UC_PARSER_ST_CANCELED_AND_STALLED);
	    break;
	case E_UC_PARSER_ST_CANCELED:
	case E_UC_PARSER_ST_CANCELED_AND_STALLED:
	case E_UC_PARSER_ST_IDLE:
	case E_UC_PARSER_ST_STALLED:
	    break;
	case E_UC_PARSER_ST_STALLING:	
	    EventsFsm_SetState(E_UC_PARSER_ST_CANCELED_AND_STALLED);
	    break;

	case E_UC_PARSER_ST_LAST:
	case E_UC_PARSER_ST_INVALID:
	    MS_ASSERT_ZERO("unrecognized state");
	    break;
    }
}
void MSCPP::UC_PARSER_FILTER::EventsFsm_SetState(UC_PARSER_FSM_STATE new_state)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_SetState");
    XDEBUG_TRACE1_2("Changing state from %s to %s",
		    EventsFsm_StateToString(m_current_state),
                    EventsFsm_StateToString(new_state));
    m_current_state = new_state;
}
void MSCPP::UC_PARSER_FILTER::EventsFsm_DoAction(UC_PARSER_FSM_ACTION action,EVENT_EXTRA_DATA *event_data)
{
    XDEBUG_DEFINE_FUNC_INFO("EventsFsm_DoAction");
    XDEBUG_TRACE1_1("about to do action - %s",EventsFsm_ActionToString(action));
    switch(action)
    {
	case E_UC_PARSER_ACT_AVCU_READ:
	    HandleRead();
	    break;
	case E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE:
	    HandleRequestCompleted(event_data->u.read_respone_data, event_data->status);
	    break;
	case E_UC_PARSER_ACT_AVCU_STALL:
	    UCSRV_SetStreamingStatus(m_avcu_context,XFALSE,UcSrvCb,(void*)this);
	    break;
	case E_UC_PARSER_ACT_AVCU_RESUME:
	    UCSRV_SetStreamingStatus(m_avcu_context,XTRUE,UcSrvCb,(void*)this);
	    break;
	case E_UC_PARSER_ACT_HALT_AVCU_CONTEXT:
	    if(m_need_to_cancel_avcu)
	    {
	    UCSRV_CancelCurrentAvcuOperation(m_avcu_context);	    
		m_need_to_cancel_avcu = XFALSE;
	    }
	    else
	    {
		m_need_to_cancel_avcu = XTRUE;
	    }
	    break;
	case E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT:
	    m_need_to_cancel_avcu = XFALSE;
	    UCSRV_ResumeAvcu(m_avcu_context);
	    break;
	case E_UC_PARSER_ACT_INVALID:
	case E_UC_PARSER_ACT_LAST:
	    MS_ASSERT_ZERO("invalid action");
	    break;
    }
}
const char* MSCPP::UC_PARSER_FILTER::EventsFsm_EventToString(UC_PARSER_FSM_EVENTS event)
{
    switch(event)
    {
	case E_UC_PARSER_EV_READ:
	    return "E_UC_PARSER_EV_READ";
	case E_UC_PARSER_EV_READ_DONE:
	    return "E_UC_PARSER_EV_READ_DONE";
	case E_UC_PARSER_EV_STALL:
	    return "E_UC_PARSER_EV_STALL";
	case E_UC_PARSER_EV_RESUME:
	    return "E_UC_PARSER_EV_RESUME";
	case E_UC_PARSER_EV_CANCEL:
	    return "E_UC_PARSER_EV_CANCEL";
	case E_UC_PARSER_EV_LAST:
	    return "E_UC_PARSER_EV_LAST";
	case E_UC_PARSER_EV_INVALID:
	    return "E_UC_PARSER_EV_INVALID";
    }
    return "unknown state";
}
const char* MSCPP::UC_PARSER_FILTER::EventsFsm_StateToString(UC_PARSER_FSM_STATE state)
{
    switch(state)
    {
	case E_UC_PARSER_ST_IDLE:
	    return "E_UC_PARSER_ST_IDLE";
	case E_UC_PARSER_ST_READING:
	    return "E_UC_PARSER_ST_READING";
	case E_UC_PARSER_ST_READING_AND_STALLED:
	    return "E_UC_PARSER_ST_READING_AND_STALLED";
	case E_UC_PARSER_ST_STALLED:
	    return "E_UC_PARSER_ST_STALLED";
	case E_UC_PARSER_ST_STALLING:
	    return "E_UC_PARSER_ST_STALLING";
	case E_UC_PARSER_ST_CANCELED_AND_STALLED:
	    return "E_UC_PARSER_ST_CANCELED_AND_STALLED";
	case E_UC_PARSER_ST_LAST:
	    return "E_UC_PARSER_ST_LAST";
	case E_UC_PARSER_ST_INVALID:
	    return "E_UC_PARSER_ST_INVALID";
	case E_UC_PARSER_ST_CANCELED:
	    return "E_UC_PARSER_ST_CANCELED";
    }
    return "unknown state";
}
const char* MSCPP::UC_PARSER_FILTER::EventsFsm_ActionToString(UC_PARSER_FSM_ACTION action)
{
    switch(action)
    {
	case E_UC_PARSER_ACT_AVCU_READ:
	    return "E_UC_PARSER_ACT_AVCU_READ";
	case E_UC_PARSER_ACT_AVCU_STALL:
	    return "E_UC_PARSER_ACT_AVCU_STALL";
	case E_UC_PARSER_ACT_AVCU_RESUME:
	    return "E_UC_PARSER_ACT_AVCU_RESUME";
	case E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE:
	    return "E_UC_PARSER_ACT_BUFF_PUMP_READ_DONE";
	case E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT:
	    return "E_UC_PARSER_ACT_RESUME_AVCU_CONTEXT";
	case E_UC_PARSER_ACT_HALT_AVCU_CONTEXT:
	    return "E_UC_PARSER_ACT_HALT_AVCU_CONTEXT";
	case E_UC_PARSER_ACT_INVALID:
	    return "E_UC_PARSER_ACT_INVALID";
	case E_UC_PARSER_ACT_LAST:
	    return "E_UC_PARSER_ACT_LAST";
    }
    return "unknown action";
}

void MSCPP::UC_PARSER_FILTER::InitFrameRateMatrixEntry(MS_FRAME_RATE *p_fr_entry, float frame_rate_val, MS_DECODER_FRAME_RATE_VALUE decoder_frame_rate)
{
	p_fr_entry->frame_rate_val = frame_rate_val;
	p_fr_entry->decoder_frame_rate = decoder_frame_rate;
}

MS_DECODER_FRAME_RATE_VALUE MSCPP::UC_PARSER_FILTER::ConvertAvcuFrameRateToMsFrameRate(float frame_rate)
{
    XDEBUG_DEFINE_FUNC_INFO("ConvertAvcuFrameRateToMsFrameRate");
    
    int i=0;
    float diff_to_prev=0.0, diff_to_current=0.0;
    MS_DECODER_FRAME_RATE_VALUE ret_frame_rate = E_MS_DECODER_FRAME_RATE_VALUE_INVALID;

    if(frame_rate != 0.0)
    {
        for(i=0; i<UC_PARSER_NUM_FRAME_RATE_VALUES; i++)
        {
            if(frame_rate == m_frame_rate_matrix[i].frame_rate_val)
            {
                /* accurate frame rate handling */
                ret_frame_rate = m_frame_rate_matrix[i].decoder_frame_rate;
                XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[i].frame_rate_val);
                break;
            }
            else if(frame_rate < m_frame_rate_matrix[i].frame_rate_val)
            {
                /* non accurate frame rate */
                if(i == 0)
                {
                    /* frame rate smaller than first one, set as first and exit */
                    ret_frame_rate = m_frame_rate_matrix[0].decoder_frame_rate;
                    XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[0].frame_rate_val);
                    break;
                }
                else
                {
                    /* given frame rate in between two frame rates, choose nearset value */
                    diff_to_prev = (frame_rate - m_frame_rate_matrix[i-1].frame_rate_val);
                    diff_to_current = (m_frame_rate_matrix[i].frame_rate_val - frame_rate);
                    if(diff_to_prev > diff_to_current)
                    {
                        ret_frame_rate = m_frame_rate_matrix[i].decoder_frame_rate;
                        XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[i].frame_rate_val);
                    }
                    else
                    {
                        ret_frame_rate = m_frame_rate_matrix[i-1].decoder_frame_rate;
                        XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[i-1].frame_rate_val);
                    }
                    break;
                }
            }
            else /*if(frame_rate > m_frame_rate_matrix[i].frame_rate_val)*/
            {
                if(i == (UC_PARSER_NUM_FRAME_RATE_VALUES - 1))
                {
                    /* given frame rate is begger than bigest frame rate value, set it to bigest frame rate value */
                    ret_frame_rate = m_frame_rate_matrix[(UC_PARSER_NUM_FRAME_RATE_VALUES - 1)].decoder_frame_rate;
                    XDEBUG_TRACE1_1("frame rate choosen is %f", m_frame_rate_matrix[(UC_PARSER_NUM_FRAME_RATE_VALUES - 1)].frame_rate_val);
                    break;
                }
            }
        }
    }
    return ret_frame_rate;
}
