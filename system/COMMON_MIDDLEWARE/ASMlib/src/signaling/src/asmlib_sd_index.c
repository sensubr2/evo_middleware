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

/* ~~~~~~~~ A MODULE'S TALE ~~~~~~~~~~
 *
 * sd_index purpose is to procude the Index events. Since the Index events info,
 * i.e the time offset of the splice out and splice in events, are in the stream
 * with no id in case of MPEG splice points, this module implements a state-machine
 * that matches the splice point to its time offset value.
 * There are 2 modes that need to be supported, splice out and splice in in the
 * stream seperatly, and auto-return, which meens that first we'll get the splice
 * out and in, and then index out and only then index in.
 * 21 Dec: now only one mode is supported, since we have the inpoint simulation
 * every splice point is to its own.
 * sd_index uses sd_index_port in order to register with RASP Proxy (MDI) to get
 * the time offset information.
 * sd_index data sturcture is part of the Session object. every Session has up to
 * 1 index object since it has up to 1 recording connection.
 * 
 */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
#include <string.h>
#include "asm_debug.h"
#include "asmlib_sd_index.h"
#include "asmlib_sd_shared_session.h"
#include "asmlib_sd_client_nfy.h"
#include "asmlib_sd_inpoint_delayer.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

typedef enum _SD_INDEX_FSM_EVENT {
	SD_INDEX_FSM_EVENT_INVALID = 0,
	SD_INDEX_FSM_EVENT_SPLICE,
	SD_INDEX_FSM_EVENT_NEW_INDEX,
	SD_INDEX_FSM_EVENT_TERM,
	SD_INDEX_FSM_EVENT_LAST
} SD_INDEX_FSM_EVENT;

#define SD_INDEX_FSM_EVENT_2_STR(type) (((type) == SD_INDEX_FSM_EVENT_SPLICE) ? "SD_INDEX_FSM_EVENT_SPLICE" :\
								 (((type) == SD_INDEX_FSM_EVENT_NEW_INDEX) ? "SD_INDEX_FSM_EVENT_NEW_INDEX" :\
								 (((type) == SD_INDEX_FSM_EVENT_TERM) ? "SD_INDEX_FSM_EVENT_TERM" :\
								 "! Invalid type !")))

#define SD_INDEX_STATE_2_STR(type) (((type) == SD_INDEX_STATE_IDLE) ? "SD_INDEX_STATE_IDLE" :\
								 (((type) == SD_INDEX_STATE_WAIT_INDEX) ? "SD_INDEX_STATE_WAIT_INDEX" :\
								 "! Invalid type !"))
	
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Private functions definitions 
\*****************************************************************************/
static void SdIndexFsm(const SD_INDEX *p_this_index,SD_INDEX_POINT *p_this, SD_INDEX_FSM_EVENT event);
static void SdIndexChangeState(const SD_INDEX *p_this_index,SD_INDEX_POINT *p_this, SD_INDEX_STATE new_state);
static void SdIndexFsmHandleSplice(const SD_INDEX *p_this_index,SD_INDEX_POINT *p_this);
static void SdIndexFsmHandleTerm(const SD_INDEX *p_this_index,SD_INDEX_POINT *p_this);
static void SdIndexFsmHandleNewIndex(const SD_INDEX *p_this_index,SD_INDEX_POINT *p_this);
static void SdIndexRaiseIndex(const SD_INDEX *p_this_index,const SD_INDEX_POINT *p_this);
static void SdIndexCleanIndexPoint(SD_INDEX_POINT *index_point);

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions implementations 
\*****************************************************************************/

/*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/

/* called in reactor thread */
SYSTEM_STATUS SD_INDEX_NewAppendEvent(SD_SHARED_SESSION *p_session,
									 ASM_COMMON_SESSION_HANDLE recordSession, 
									 xint64_t index_time,
									 xint64_t index_packet_number)
{
	SD_INDEX *p_this = NULL;
	ASMLIB_SD_EVENT          *p_sd_event = NULL;
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_INDEX_NewAppendEvent");

	ASM_ERR_CHECK_RAISE((p_session!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	p_this = &(p_session->index_generator);
	ASM_ERR_CHECK_RAISE((p_this!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	
	ASM_LOG_LOW_REPORT_4("New append point: sharedSession:%u recordSession:%u, time:(%s), packet_number:(%s)", 
		p_session->shared_session_handle,
		recordSession, 
		SD_XI64ToChar(&index_time),
		SD_XI64ToChar(&index_packet_number));

	p_this->append_packet_number=index_packet_number;
	p_this->append_time_offset=index_time;
	p_this->is_append_point_recieved=true;

	/* get a new event buffer */
	stat = SD_SHARED_SESSION_GetEventBuffer(
		p_session,
		ASM_SESSION_EVENT_TYPE_INDEX_EVENT,
		&p_sd_event);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	ASM_ERR_CHECK_RAISE((p_sd_event!=NULL), stat, ASM_COMMON_STATUS_FAILURE);
	
	/* fill in the index event params */
	p_sd_event->signaling_data_to_raise.signaling_data_ext.region_type=E_ASMLIB_SD_REGION_TYPE_APPEND;
	p_sd_event->signaling_data.match_id = ASMLIB_SD_MATCH_ID_INVALID;
	p_sd_event->signaling_data.type_flags = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	p_sd_event->signaling_data.p_index_event->point_type = E_ASMLIB_SD_POINT_APPEND_POINT;
	p_sd_event->signaling_data.p_index_event->related_splice_id = ASMLIB_SD_SPLICE_EVENT_ID_INVALID;
	p_sd_event->signaling_data.p_index_event->rap_before_splice.time_offset = index_time;
	p_sd_event->signaling_data.p_index_event->rap_before_splice.packet_number = index_packet_number;
	p_sd_event->signaling_data.p_index_event->rap_before_splice.pts = i64zero;
	
	ASM_LOG_LOW_REPORT_5("Raising append index event. type:%s, time_offset:(%d,%u) packet_number:(%d,%u)", 
		ASMLIB_SD_POINT_TYPE_2_STR(p_sd_event->signaling_data.p_index_event->point_type),
		SD_XI64Hi(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.time_offset)),
		SD_XI64Low(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.time_offset)),
		SD_XI64Hi(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.packet_number)),
		SD_XI64Low(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.packet_number)));
	
	/* raise the index event */
	stat = SD_SHARED_SESSION_RaiseSignalingData(
		p_session,
		p_sd_event,
		ASM_COMMON_STATUS_OK);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));   

    /*
    if(p_this->index_out.index_state==SD_INDEX_STATE_WAIT_INDEX) 
    {
        ASM_LOG_LOW_REPORT_0("Changing OUT point FSM to idle state (probably after recovered exception).");
        SdIndexChangeState(p_this,&p_this->index_out, SD_INDEX_STATE_IDLE);
    }
    if(p_this->index_in.index_state==SD_INDEX_STATE_WAIT_INDEX) 
    {
        ASM_LOG_LOW_REPORT_0("Changing IN point FSM to idle state (probably after recovered exception).");
        SdIndexChangeState(p_this,&p_this->index_in, SD_INDEX_STATE_IDLE);
    }*/

	ASM_EXIT_POINT
	
		if((p_sd_event!=NULL) && !SYSTEM_STATUS_IS_OK(stat))
		{
			(void)ASMLIB_SD_FreeEvent(&p_sd_event->signaling_data_to_raise);
		}
	return stat;

}

/* called in reactor thread */
SYSTEM_STATUS SD_INDEX_NewIndexEvent(SD_SHARED_SESSION *p_session,
									 ASM_COMMON_SESSION_HANDLE recordSession, 
									 xint64_t index_time,
									 xint64_t index_packet_number)
{
	SD_INDEX *p_this = NULL;
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_INDEX_NewIndexEvent");

	ASM_ERR_CHECK_RAISE((p_session!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	p_this = &(p_session->index_generator);
	ASM_ERR_CHECK_RAISE((p_this!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	
	ASM_LOG_LOW_REPORT_4("New index: sharedSessn=%u recordSession:%u, time:(%s), packet_number:(%s)", 
		p_session->shared_session_handle,
		recordSession, 
		SD_XI64ToChar(&index_time),
		SD_XI64ToChar(&index_packet_number));
  
	p_this->time_offset = index_time;
	p_this->packet_number = index_packet_number;

	ASM_LOG_LOW_REPORT_3("Start record(append) point: isSet%d, time:(%s), packet_number:(%s)", 
		p_this->is_append_point_recieved, 
		SD_XI64ToChar(&p_this->append_time_offset),
		SD_XI64ToChar(&p_this->append_packet_number));

	ASM_ERR_CHECK_RAISE((p_this->is_append_point_recieved==true),stat,ASM_COMMON_SESSION_STATUS_NOT_READY);
	if (p_this->is_append_point_recieved)
	{
		p_this->time_offset = xint64_t_add(&index_time,&p_this->append_time_offset);
		p_this->packet_number = xint64_t_add(&index_packet_number,&p_this->append_packet_number);
	}
	ASM_LOG_LOW_REPORT_2("New index after append point: time:(%s), packet_number:(%s)", 
		SD_XI64ToChar(&p_this->time_offset),
		SD_XI64ToChar(&p_this->packet_number));
	
	SdIndexFsm(p_this,&p_this->index_in, SD_INDEX_FSM_EVENT_NEW_INDEX);
	SdIndexFsm(p_this,&p_this->index_out, SD_INDEX_FSM_EVENT_NEW_INDEX);

	if (recordSession!=ASM_COMMON_SESSION_HANDLE_INVALID) 
	{
		stat = SD_CLIENT_NFY_RaiseRaspEvent((void*)recordSession); /*lint !e923 expose general data type to make user_data generic */
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	}
	else
	{
		ASM_LOG_LOW_REPORT_0("No active record session!");
	}
	
	
	ASM_EXIT_POINT
		
	return stat;

}
/*===========================================================================*/
/* called in reactor thread */
SYSTEM_STATUS SD_INDEX_NewSplice(SD_SHARED_SESSION *p_session,
								   const ASMLIB_SD_SPLICE_EVENT *p_splice,
								   ASMLIB_SD_MATCH_ID match_id)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	SD_INDEX_POINT* p_index_point=NULL;
	SD_INDEX *p_this = NULL;
	
	DIAG_DECLARE_FUNCTION("SD_INDEX_NewSplice");
	
	ASM_ERR_CHECK_RAISE((p_session!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	p_this = &(p_session->index_generator);
	ASM_ERR_CHECK_RAISE((p_this!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE((p_splice!=NULL),stat,ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	ASM_LOG_LOW_REPORT_4("sharedSessn=%u recordSession:%u, match:%u, type:%s", 
		p_session->shared_session_handle,
		p_this->recordSession, 
		match_id, 
		ASMLIB_SD_POINT_TYPE_2_STR(p_splice->point_type));
	
	ASM_ERR_AB((p_splice->point_type==E_ASMLIB_SD_POINT_OUT_POINT) ||
		(p_splice->point_type==E_ASMLIB_SD_POINT_IN_POINT));

	if (p_splice->point_type==E_ASMLIB_SD_POINT_OUT_POINT) 
	{
		p_index_point = &(p_this->index_out);
	}
	else
	{
		p_index_point = &(p_this->index_in);
	}
	memcpy(&(p_index_point->last_splice),p_splice,sizeof(ASMLIB_SD_SPLICE_EVENT));
	p_index_point->match_id = match_id;
	SdIndexFsm(p_this,p_index_point, SD_INDEX_FSM_EVENT_SPLICE); 

	if (p_splice->point_type==E_ASMLIB_SD_POINT_IN_POINT)
	{
		/* check if out_point is in wait_for_index state with same match_id as in_point, if yes - reset it because it 
		already missed its RASP event */
		if ((p_this->index_out.match_id==p_this->index_in.match_id) && (p_this->index_out.index_state==SD_INDEX_STATE_WAIT_INDEX))
		{
            ASM_LOG_WARNING_1("Index for Out point of match_id=%d was missed!",p_this->index_out.match_id);
			SdIndexChangeState(p_this, &(p_this->index_out), SD_INDEX_STATE_IDLE);
		}
	}
	
ASM_EXIT_POINT
	return stat;

}

/*===========================================================================*/
/* called in reactor thread */
SYSTEM_STATUS SD_INDEX_Init(SD_INDEX *p_this,
							SD_SHARED_SESSION *p_session)
{
	DIAG_DECLARE_FUNCTION("SD_INDEX_Init");

	ASM_ERR_AB(p_this);
	ASM_ERR_AB(p_session);

	p_this->recordSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	p_this->p_session = p_session;

	ASM_LOG_LOW_REPORT_1("Start. SharedSession:%u", 
		p_session->shared_session_handle);

	SdIndexCleanIndexPoint(&p_this->index_out);
	p_this->index_out.point_type = E_ASMLIB_SD_POINT_OUT_POINT;
	SdIndexCleanIndexPoint(&p_this->index_in);
	p_this->index_in.point_type = E_ASMLIB_SD_POINT_IN_POINT;

	p_this->is_append_point_recieved=false;
	p_this->append_packet_number=i64zero;
	p_this->append_time_offset=i64zero;

	ASM_EXIT_POINT

	return ASM_COMMON_STATUS_OK;
}


/* called in reactor thread */
SYSTEM_STATUS SD_INDEX_Term(SD_INDEX *p_this,
							const SD_SHARED_SESSION *p_session)
{
		SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_INDEX_Term");

	ASM_LOG_LOW_REPORT_1("SharedSession:%u", p_this->p_session->shared_session_handle);

	ASM_ERR_AB(p_this);

	SdIndexFsm(p_this,&p_this->index_in, SD_INDEX_FSM_EVENT_TERM);
	SdIndexFsm(p_this,&p_this->index_out, SD_INDEX_FSM_EVENT_TERM);

	ASM_EXIT_POINT
		
	return stat;
}

/* called in reactor thread */
SYSTEM_STATUS SD_INDEX_RecordStart(SD_INDEX *p_this,
								   const SD_SHARED_SESSION *p_session,
								   ASM_COMMON_SESSION_HANDLE recordSession)
{
	DIAG_DECLARE_FUNCTION("SD_INDEX_RecordStart");

	ASM_ERR_AB(p_this);
	ASM_ERR_AB(p_session);

	
	ASM_LOG_LOW_REPORT_2("Start. SharedSession:%u recordSession:%u", 
		p_session->shared_session_handle, recordSession);

	p_this->recordSession = recordSession;


	ASM_EXIT_POINT

	return ASM_COMMON_STATUS_OK;
}

/*===========================================================================*/
/* called in reactor thread */
SYSTEM_STATUS SD_INDEX_RecordEnd(SD_INDEX *p_this)
{

	DIAG_DECLARE_FUNCTION("SD_INDEX_RecordEnd");

	ASM_ERR_AB(p_this);

	
	ASM_LOG_LOW_REPORT_2("Start. SharedSession:%u recordSession:%u", 
		p_this->p_session->shared_session_handle, p_this->recordSession);

	p_this->recordSession = ASM_COMMON_SESSION_HANDLE_INVALID;


	ASM_EXIT_POINT

	return ASM_COMMON_STATUS_OK;
}
/*===========================================================================*/
static void SdIndexFsm(const SD_INDEX *p_this_index,SD_INDEX_POINT *p_this, SD_INDEX_FSM_EVENT event)
{
	DIAG_DECLARE_FUNCTION("SdIndexFsm");

	ASM_ERR_AB(p_this_index);
	ASM_ERR_AB(p_this);

	ASM_LOG_LOW_REPORT_3("sharedSessn=%u recordSession:%u [%s]", 
		p_this_index->p_session->shared_session_handle,
		p_this_index->recordSession, 
		SD_INDEX_FSM_EVENT_2_STR(event));

	switch (event) {
		
		case SD_INDEX_FSM_EVENT_SPLICE:
			SdIndexFsmHandleSplice(p_this_index,p_this);
			break;

		case SD_INDEX_FSM_EVENT_NEW_INDEX:
			SdIndexFsmHandleNewIndex(p_this_index,p_this);
			break;

		case SD_INDEX_FSM_EVENT_TERM:
			SdIndexFsmHandleTerm(p_this_index,p_this);
			break;
	
		case SD_INDEX_FSM_EVENT_LAST:
		case SD_INDEX_FSM_EVENT_INVALID:
			ASM_ERR_GO(event!=SD_INDEX_FSM_EVENT_LAST);
			ASM_ERR_GO(event!=SD_INDEX_FSM_EVENT_INVALID);
			break;
	}

	ASM_EXIT_POINT
		
	return;

}
/*===========================================================================*/
static void SdIndexChangeState(const SD_INDEX *p_this_index,SD_INDEX_POINT *p_this, SD_INDEX_STATE new_state)
{
	DIAG_DECLARE_FUNCTION("SdIndexChangeState");

	ASM_LOG_LOW_REPORT_5("sharedSessn=%u recordSession:%u point_type[%s] [%s] -> [%s]", 
		p_this_index->p_session->shared_session_handle,
		p_this_index->recordSession, 
		ASMLIB_SD_POINT_TYPE_2_STR(p_this->point_type),
		SD_INDEX_STATE_2_STR(p_this->index_state), 
		SD_INDEX_STATE_2_STR(new_state));
    p_this->index_state = new_state;

}

/*===========================================================================*/
static void SdIndexFsmHandleTerm(const SD_INDEX *p_this_index,SD_INDEX_POINT *p_this)
{
	DIAG_DECLARE_FUNCTION("SdIndexFsmHandleTerm");

	switch (p_this->index_state) {
	
		case SD_INDEX_STATE_WAIT_INDEX:
			break;
		
		case SD_INDEX_STATE_IDLE:
			break;

		case SD_INDEX_STATE_INVALID:
		case SD_INDEX_STATE_LAST:
			ASM_ERR_GO(p_this->index_state!=SD_INDEX_STATE_INVALID);
			ASM_ERR_GO(p_this->index_state!=SD_INDEX_STATE_LAST);
			break;
		
		default:
			break;
	}

ASM_EXIT_POINT
	SdIndexChangeState(p_this_index, p_this, SD_INDEX_STATE_IDLE);	

}
/*===========================================================================*/
static void SdIndexFsmHandleSplice(const SD_INDEX *p_this_index, SD_INDEX_POINT *p_this)
{
	DIAG_DECLARE_FUNCTION("SdIndexFsmHandleSplice");

	ASM_ERR_GO(p_this_index!=NULL);
	ASM_ERR_GO(p_this!=NULL);

	ASM_LOG_LOW_REPORT_2("sharedSessn=%u recordSession:%u", 
		p_this_index->p_session->shared_session_handle,
		p_this_index->recordSession);

	switch (p_this->index_state) {
		
		case SD_INDEX_STATE_WAIT_INDEX:
            ASM_LOG_WARNING_1("Index for previous splice of type=%d was missed!",p_this->point_type);
			break;
		case SD_INDEX_STATE_IDLE:			
			SdIndexChangeState(p_this_index,p_this, SD_INDEX_STATE_WAIT_INDEX);
			break;

		case SD_INDEX_STATE_INVALID:
		case SD_INDEX_STATE_LAST:
			ASM_ERR_GO(p_this->index_state!=SD_INDEX_STATE_INVALID);
			ASM_ERR_GO(p_this->index_state!=SD_INDEX_STATE_LAST);
			break;
	}

ASM_EXIT_POINT
	;
}
/*===========================================================================*/
static void SdIndexFsmHandleNewIndex(const SD_INDEX *p_this_index,SD_INDEX_POINT *p_this)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SdIndexFsmHandleNewIndex");

	ASM_ERR_GO(p_this_index!=NULL);
	ASM_ERR_GO(p_this!=NULL);

	switch (p_this->index_state) {
		
		case SD_INDEX_STATE_WAIT_INDEX:
            SdIndexChangeState(p_this_index,p_this, SD_INDEX_STATE_IDLE);
			SdIndexRaiseIndex(p_this_index,p_this);
            /* if out FSM, trigger splice_in */
            if (p_this->point_type==E_ASMLIB_SD_POINT_OUT_POINT)
            {
                ASM_LOG_LOW_REPORT_3("Triggering SPLICE_IN: sharedSessn=%u recordSession:%u match_id=%d", 
                    p_this_index->p_session->shared_session_handle,
                    p_this_index->recordSession,
                    p_this->match_id);
                stat = SD_INPOINT_DELAYER_TriggerPendingDelay(p_this_index->p_session);
                ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
            }
            
			break;

		case SD_INDEX_STATE_IDLE:
		case SD_INDEX_STATE_INVALID:
		case SD_INDEX_STATE_LAST:
			/* if no splice was recieved before, not error - do nothing */
			break;
	}
	
	ASM_EXIT_POINT
		
	return;

}
/*===========================================================================*/
static void SdIndexRaiseIndex(const SD_INDEX *p_this_index,const SD_INDEX_POINT *p_this)
{
	ASMLIB_SD_EVENT          *p_sd_event = NULL;
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SdIndexRaiseIndex");
	
	/* get a new event buffer */
	stat = SD_SHARED_SESSION_GetEventBuffer(
		p_this_index->p_session,
		ASM_SESSION_EVENT_TYPE_INDEX_EVENT,
		&p_sd_event);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	ASM_ERR_CHECK_RAISE((p_sd_event!=NULL), stat, ASM_COMMON_STATUS_FAILURE);
	
	/* fill in the index event params */
	p_sd_event->signaling_data_to_raise.signaling_data_ext.region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
	p_sd_event->signaling_data.match_id = p_this->match_id;
	p_sd_event->signaling_data.type_flags = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	p_sd_event->signaling_data.p_index_event->point_type = p_this->point_type;
	p_sd_event->signaling_data.p_index_event->related_splice_id = p_this->last_splice.splice_event_id;
	p_sd_event->signaling_data.p_index_event->rap_before_splice.time_offset = p_this_index->time_offset;
	p_sd_event->signaling_data.p_index_event->rap_before_splice.packet_number = p_this_index->packet_number;
	p_sd_event->signaling_data.p_index_event->rap_before_splice.pts = p_this->last_splice.splice_point_pts;

	
	ASM_LOG_LOW_REPORT_4("Raising index event. match:%u, type:%s, time_offset:(%d,%u)", 
		p_sd_event->signaling_data.match_id, 
		ASMLIB_SD_POINT_TYPE_2_STR(p_sd_event->signaling_data.p_index_event->point_type),
		SD_XI64Hi(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.time_offset)),
		SD_XI64Low(&(p_sd_event->signaling_data.p_index_event->rap_before_splice.time_offset)));
	
	ASM_LOG_MIL_DYNAMIC_SPLICE_INDEX(p_this_index->p_session->shared_session_handle,
		p_sd_event->signaling_data.p_index_event->rap_before_splice.packet_number,
		p_sd_event->signaling_data.p_index_event->rap_before_splice.time_offset);
	/* raise the index event */
	stat = SD_SHARED_SESSION_RaiseSignalingData(
		p_this_index->p_session,
		p_sd_event,
		ASM_COMMON_STATUS_OK);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));    
	
	ASM_EXIT_POINT
		if((p_sd_event!=NULL) && !SYSTEM_STATUS_IS_OK(stat))
		{
			(void)ASMLIB_SD_FreeEvent(&p_sd_event->signaling_data_to_raise);
		}

		
	
}
static void SdIndexCleanIndexPoint(SD_INDEX_POINT *index_point)
{
	index_point->index_state = SD_INDEX_STATE_IDLE;
	memset(&(index_point->last_splice),0,sizeof(ASMLIB_SD_SPLICE_EVENT));
	index_point->match_id = ASMLIB_SD_MATCH_ID_INVALID;
}

/*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/
/*===========================================================================*/
