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

/** @addtogroup sd_connection sd_connection
 * @{
 */
/**
 *
 * @file   sd_connection.c
 * @author Keren Tal
 * @date   Sun Dec 14 10:54:32 2008
 *
 * @brief handle one session (recieve, proceed and send signals)
 *
 *
 * <b>Module's FSM:</b>
 *
 *  \htmlonly <a href="../../low_level_design/sd_connection.mdl"> Link to FSM diagram </a> \endhtmlonly
 */
/*****************************************************************************\
 \Include files
 \*****************************************************************************/
/* system include files */

/* project include files */
#include "asmlib_sd_common.h"
#include "asmlib_sd_conn_session.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_reactor.h"
#include "asmlib_sd_shared_session.h"
#include "asmlib_sd_os_port.h"
#include "asmlib_sd_parser.h"
#include "asmlib_sd_parser_port.h"
#include "asmlib_sd_inpoint_delayer.h"
#include "asmlib_session.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define PTS_WRAP_SECONDS 95443
#define PTS_WRAP_TOLERANCE_SECS (3600)

/*****************************************************************************\
\Constants
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID


/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

SYSTEM_STATUS HandleParseSpliceEvent(
     const SD_CONN_SESSION *p_this);

SYSTEM_STATUS HandleParseRulesEvent(
     const SD_CONN_SESSION *p_this);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/
/*===========================================================================*/
SYSTEM_STATUS SD_CONN_SESSION_Init(void)
{
    return ASM_COMMON_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CONN_SESSION_Term(void)
{
    DIAG_DECLARE_FUNCTION("SD_CONN_SESSION_Term");

    return ASM_COMMON_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CONN_SESSION_Open(
     SD_CONN_SESSION *p_this,
     SD_SHARED_SESSION    *p_session,
     ASM_COMMON_SESSION_HANDLE    conn_session,
     ASM_TYPES_SESSION_TYPE   session_type)
{
    SYSTEM_STATUS                  status     = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SD_CONN_SESSION_Open");

	ASM_LOG_LOW_REPORT_1("Start.session=%d",conn_session);

    ASM_ERR_GO(conn_session != ASM_COMMON_SESSION_HANDLE_INVALID);

    status = ASM_COMMON_STATUS_OK;
    
    /* allocate the parser object */
    p_this->p_parser = (SD_PARSER *)SD_PARSER_Construct();
	if(p_this->p_parser==NULL)
	{
		ASM_LOG_ERROR_0("SD_PARSER_Construct failed!");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	}

    p_this->asm_session_handle = conn_session;
    p_this->session_type = session_type;
    p_this->p_session = p_session;

    p_this->is_active = false;

ASM_EXIT_POINT

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CONN_SESSION_Close(
     SD_CONN_SESSION *p_this)
{
    SYSTEM_STATUS    status     = ASM_COMMON_STATUS_OK;
 
	DIAG_DECLARE_FUNCTION("SD_CONN_SESSION_Close");
	
	ASM_LOG_LOW_REPORT_1("asm_session_handle:%u", p_this->asm_session_handle);
	
    if (p_this->asm_session_handle == ASM_COMMON_SESSION_HANDLE_INVALID)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
	
    if (p_this->is_active == true)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_OK);
    }

	p_this->is_active = false;
	
	SD_PARSER_Destruct(p_this->p_parser);
	p_this->p_parser = NULL;
	
	p_this->asm_session_handle = ASM_COMMON_SESSION_HANDLE_INVALID;
	
ASM_EXIT_POINT
	
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CONN_SESSION_Activate(
     SD_CONN_SESSION *p_this)
{
	SYSTEM_STATUS    status         = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_CONN_Activate");
    
    if (p_this->asm_session_handle == ASM_COMMON_SESSION_HANDLE_INVALID)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }
	p_this->is_active = true;

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CONN_SESSION_DeActivate(
     SD_CONN_SESSION *p_this)
{
	SYSTEM_STATUS    status     = ASM_COMMON_STATUS_OK;
    bool      is_valid   = true;

	DIAG_DECLARE_FUNCTION("SD_CONN_SESSION_DeActivate");

    is_valid = (p_this->asm_session_handle != ASM_COMMON_SESSION_HANDLE_INVALID);

    if (is_valid != true)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

    if (p_this->is_active != true)
    {
		ASM_LOG_ERROR_0("connection is not activated");
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_OK);
    }

    p_this->is_active = false;

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CONN_SESSION_IsActive(
      const SD_CONN_SESSION *p_this,
      bool         *p_is_valid,
      bool         *p_is_active)
{
	SYSTEM_STATUS    status     = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_CONN_SESSION_IsActive");

    *p_is_valid = (p_this->asm_session_handle != ASM_COMMON_SESSION_HANDLE_INVALID);

    if (*p_is_valid != true)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    }

    *p_is_active = p_this->is_active;

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CONN_SESSION_SetState(
     SD_CONN_SESSION *p_this,
	 ASMLIB_SD_ASM_SESSION_STATE session_state)
{
	SYSTEM_STATUS    status         = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_CONN_SESSION_SetState");
    
    if (p_this->asm_session_handle == ASM_COMMON_SESSION_HANDLE_INVALID)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    } 
	p_this->session_state = session_state;

ASM_EXIT_POINT
    return status;
}

SYSTEM_STATUS SD_CONN_SESSION_IsStateRunning(
     const SD_CONN_SESSION *p_this,
	 bool *isStateRunning)
{
	SYSTEM_STATUS    status         = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_CONN_SESSION_IsStateRunning");
    
	*isStateRunning = false;
    if (p_this->asm_session_handle == ASM_COMMON_SESSION_HANDLE_INVALID)
    {
		ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
    } 
	*isStateRunning = (p_this->session_state==E_ASMLIB_SD_ASM_SESSION_STATE_RUNNING) ? true : false;

ASM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_CONN_SESSION_GetASMSessionHandle(
												  const SD_CONN_SESSION *p_this,
												  ASM_COMMON_SESSION_HANDLE   *ph_curr_asm_session)
{
	SYSTEM_STATUS    status     = ASM_COMMON_STATUS_FAILURE;

	DIAG_DECLARE_FUNCTION("SD_CONN_SESSION_GetASMSessionHandle");

    *ph_curr_asm_session = p_this->asm_session_handle;
	
    status = ASM_COMMON_STATUS_OK;
    return status;
}

/*===========================================================================*/
bool SD_CONN_SESSION_IsValidConn(
     const SD_CONN_SESSION *p_this)
{
	bool res=false;

    DIAG_DECLARE_FUNCTION("SD_CONN_SESSION_IsValidConn");

    res = (p_this->asm_session_handle != ASM_COMMON_SESSION_HANDLE_INVALID) ? true : false;

	return res;
	
}

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

static void calculateInpoint (const SD_PARSER *p_parser, xint64_t* p_in_point)
{
	xint64_t  in_point_pts;

	DIAG_DECLARE_FUNCTION("calculateInpoint");

	ASM_LOG_LOW_REPORT_0( "Entered");           
	
	SD_PARSER_AddPts(&in_point_pts, &p_parser->parser_splice_event_info.parsed_splice_event.splice_point_pts,
		&p_parser->parser_splice_event_info.parsed_splice_event.duration_info.duration);    

	*p_in_point = in_point_pts;

	ASM_LOG_LOW_REPORT_4("Splice OUT PTS:(0x%x;0x%x) Calculated Last Splice IN PTS:(0x%x;0x%x)", SD_XI64Hi(&p_parser->parser_splice_event_info.parsed_splice_event.splice_point_pts), 
			SD_XI64Low(&p_parser->parser_splice_event_info.parsed_splice_event.splice_point_pts),
			SD_XI64Hi(&in_point_pts), SD_XI64Low(&in_point_pts));           
}

/** 
* @brief Check if the current spot overlaps the previously cached spot, taking into account
*        apparant overlap due to PTS wrap (time difference between the previous and this of max PTS == approx 26.5 hours)
*		 The spot overlaps if the current OUT point is less than the previous IN point and
*        the current IN point is greater than the previous OUT point.
*
* @pre Caller ensures pointer parameters are NOT NULL
* 
* @param p_parser The parser strucure carrying the current spot
* @param p_last_in_point The cached value of the previous spot IN point
* @param p_last_out_point The cached value of the previous spot OUT point
* @param p_last_in_point_systemtime IN - The system time of the previous spot being checked. OUT - If the spots do not overlap the current system time
* 
* @sa 
*/
static int doSlotsOverlap(const SD_PARSER *p_parser, xint64_t* p_last_in_point, xint64_t* p_last_out_point, SYSTEMTIME_TIMEDATE* p_last_in_point_systemtime)
{
	xint64_t splice_point_out_pts = p_parser->parser_splice_event_info.parsed_splice_event.splice_point_pts;
	xint64_t splice_point_in_pts;
	SYSTEMTIME_TIMEDATE systemtime;
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	int32_t secs_diff = 0;
	int res = 0;

	DIAG_DECLARE_FUNCTION("doSlotsOverlap");

	status = SYSTEMTIME_GetTime(&systemtime);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	calculateInpoint(p_parser, &splice_point_in_pts);

	if ((xint64_t_cmp( &splice_point_out_pts, p_last_in_point) < 0) &&
		(xint64_t_cmp( &splice_point_in_pts, p_last_out_point) > 0))
	{
		/* New stream point overlaps previous, i.e. prev spot has been shortened */
		
		if (systemtime > *p_last_in_point_systemtime)
		{
			status = SYSTEMTIME_GetDifference(*p_last_in_point_systemtime,
								   systemtime, 
								   &secs_diff);
			ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			
			ASM_LOG_LOW_REPORT_1("secs_diff %u", secs_diff);
			
			if (secs_diff >= (PTS_WRAP_SECONDS-PTS_WRAP_TOLERANCE_SECS))
			{
				ASM_LOG_LOW_REPORT_0("Time difference between splice points indicates PTS wrap - not overlapping splice point");
			}
			else
			{
				res = 1;
			}
		}
		else
		{
			ASM_LOG_WARNING_0("Somehow time has gone backwards so we are in an indeterminate state so play safe and discard the new spot");
			res = 1;
		}
	}
	
	if (res == 1)
	{
		ASM_LOG_WARNING_0("new stream point overlaps previous");
	}
ASM_EXIT_POINT 
	return res;
}


/** 
 * @brief 
 * @pre 
 * 
 * @param p_this 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
 SYSTEM_STATUS HandleParseSpliceEvent(
	  const SD_CONN_SESSION *p_this)
 {
	 SYSTEM_STATUS            status = ASM_COMMON_STATUS_OK;
	 SYSTEM_STATUS            release_status = ASM_COMMON_STATUS_OK;
	 ASMLIB_SD_SPLICE_EVENT_ID event_id = ASMLIB_SD_SPLICE_EVENT_ID_INVALID;
	 ASMLIB_SD_POINT_TYPE     splice_type = E_ASMLIB_SD_POINT_INVALID;
	 bool              is_event_already_raised = true;
	 bool              is_event_already_delayed = true;
	 ASMLIB_SD_EVENT          *p_sd_event = NULL;
	 uint32_t delayMilli = 0u;
	 uint32_t durationLow = 0u;
	 int32_t durationHigh = 0;
	 bool splice_out_discarded = false;
	 xint64_t p_in_point = i64minus_one;
	 xint64_t p_out_point = i64minus_one;

	 DIAG_DECLARE_FUNCTION("HandleParseSpliceEvent");
	 	 
	 status = SD_PARSER_GetSpliceEventIdAndType(p_this->p_parser,
		 &event_id,
		 &splice_type);
	 ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
	 
	 if (event_id == ASMLIB_SD_SPLICE_EVENT_ID_INVALID)
	 {
		 ASM_LOG_ERROR_2("invalid splice id: id=%lu, type=%s.",
			 event_id,
			 ASMLIB_SD_POINT_TYPE_2_STR(splice_type));
		 ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	 }
	 
	 if ((!((uint32_t)splice_type & (uint32_t)E_ASMLIB_SD_POINT_OUT_POINT)) && 
		 (!((uint32_t)splice_type & (uint32_t)E_ASMLIB_SD_POINT_IN_POINT)))
	 {
		 ASM_LOG_ERROR_2("invalid splice type: id=%lu, type=%s.",
			 event_id,
			 ASMLIB_SD_POINT_TYPE_2_STR(splice_type));
		 ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	 }
	 
	 if ((uint32_t)splice_type & (uint32_t)E_ASMLIB_SD_POINT_OUT_POINT)
	 {
		 is_event_already_raised = false;
		 status = SD_SHARED_SESSION_IsSpliceEventIdReported(
			 p_this->p_session,
			 event_id,
			 E_ASMLIB_SD_POINT_OUT_POINT,
			 &is_event_already_raised);
		 ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
		 
		 if (is_event_already_raised == false)
		 {
			 p_sd_event = NULL;
			 status = SD_SHARED_SESSION_GetEventBuffer(
				 p_this->p_session,
				 ASM_SESSION_EVENT_TYPE_SPLICE_EVENT,
				 &p_sd_event);
			 ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			 
			 if (p_sd_event == NULL)
			 {
				 ASM_LOG_ERROR_0("Failed to allocate out splice event");
				 ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
			 }
			 
			 p_sd_event->signaling_data.type_flags = ASM_SESSION_EVENT_TYPE_SPLICE_EVENT;
			 p_sd_event->signaling_data_to_raise.signaling_data_ext.region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
			 
			 /* before we create an IN event from this OUT event check that the OUT time is not before
			 the last IN time - indicates an overlapping event we should discard  - we should keep the last calculated 
			 IN point in the  SD_CONN_SESSION   which has a SD_SHARED_SESSION      *p_session @brief pointer to shared session that holds this session 
			 and a 
			 SD_PARSER       *p_parser */
			 
			 p_out_point = p_this->p_parser->parser_splice_event_info.parsed_splice_event.splice_point_pts;
			 
			 if (p_this->p_session->last_splice_in_point_pts != i64minus_one)
			 {
				 
				 /* check this splice point does not overlap last one*/
				 
				 if (doSlotsOverlap(p_this->p_parser, &p_this->p_session->last_splice_in_point_pts, &p_this->p_session->last_splice_out_point_pts,
					&p_this->p_session->last_splice_systemtime))
				 {
					 /* we must discard this splice point */
					 
					 ASM_LOG_WARNING_0("discard this overlapping splice point - and mark next Index for deletion");
					 p_this->p_session->discard_next_rasp = true;
					 splice_out_discarded = true;
				 }
			 }
			 
			 if (!splice_out_discarded)
			 {
				 SYSTEMTIME_TIMEDATE systemtime = SYSTEMTIME_TIMEDATE_INVALID;
	
				 /* A good splice point so reset the discard next Index flag */
				 if (p_this->p_session->discard_next_rasp)
				 {
					ASM_LOG_LOW_REPORT_0("Good splice OUT point reset discard_next_rasp !");
					p_this->p_session->discard_next_rasp = false;
				 }
				 p_this->p_session->last_splice_out_point_pts = p_out_point;
				 /* AND calculate and save last splice IN point */
				calculateInpoint(p_this->p_parser, &p_in_point);
				ASM_LOG_LOW_REPORT_2( "set last_splice_in_point_pts:(0x%x;0x%x)", 
					SD_XI64Hi(&p_in_point), SD_XI64Low(&p_in_point));
				p_this->p_session->last_splice_in_point_pts = p_in_point;
				/* must set the last_splice_systemtime here also */
				(void) SYSTEMTIME_GetTime(&systemtime);
				ASM_LOG_LOW_REPORT_1("set last_splice_systemtime to %u", systemtime);
				p_this->p_session->last_splice_systemtime = systemtime;
			 }			 
			 else
			 {
				 (void)SD_SHARED_SESSION_ReleaseEventBuffer(
					p_this->p_session,
					p_sd_event);
				 ASM_ERR_GO(0);
			 }
			 
			 status = SD_PARSER_ParseSpliceEvent(
				 p_this->p_parser,
				 E_ASMLIB_SD_POINT_OUT_POINT,
				 event_id,
				 p_sd_event->signaling_data.p_splice_event);
			 ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
			 ASM_LOG_MIL_DYNAMIC_SCTE_SPLICE_MSG(p_this->p_session->asm_session_data->asm_session_handle,
				 p_sd_event->signaling_data.p_splice_event->specific_id[0].id);

			 status = SD_SHARED_SESSION_RaiseSignalingData(
				 p_this->p_session,
				 p_sd_event,
				 status);
			 ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status)); 
			 /* call index module "new_splice_event" */
			 /* match_id=p_splice_event->specific_id[0].id */
			 status = SD_INDEX_NewSplice(p_this->p_session,
				 p_sd_event->signaling_data.p_splice_event,
				 p_this->p_parser->parser_splice_event_info.parsed_splice_event.specific_id[0].id);
			 ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
		 }
	 } 
	 if ((uint32_t)splice_type & (uint32_t)E_ASMLIB_SD_POINT_IN_POINT)
	 {
		 is_event_already_raised = false;
		 status = SD_SHARED_SESSION_IsSpliceEventIdReported(
			 p_this->p_session,
			 event_id,
			 E_ASMLIB_SD_POINT_IN_POINT,
			 &is_event_already_raised);
		 ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
		 
		 if (is_event_already_raised == false) {
			 
			 /* if in point for this session was delayed, filter out, since Session History doesn't */
			 is_event_already_delayed = SD_INPOINT_DELAYER_IsPending(p_this->p_session);
			 if (is_event_already_delayed == true)
			 {
				 status=SD_INPOINT_DELAYER_Cancel(p_this->p_session);
				 ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
			 }
			 p_sd_event = NULL;
			 status = SD_SHARED_SESSION_GetEventBuffer(
				 p_this->p_session,
				 ASM_SESSION_EVENT_TYPE_SPLICE_EVENT,
				 &p_sd_event);
			 ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
			 
			 if (p_sd_event == NULL)
			 {
				 ASM_LOG_ERROR_0("Failed to allocate in splice event");
				 ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
			 }
			 
			 p_sd_event->signaling_data.type_flags = ASM_SESSION_EVENT_TYPE_SPLICE_EVENT;
			 p_sd_event->signaling_data_to_raise.signaling_data_ext.region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;
			 
			 status = SD_PARSER_ParseSpliceEvent(
				 p_this->p_parser,
				 E_ASMLIB_SD_POINT_IN_POINT,
				 event_id,
				 p_sd_event->signaling_data.p_splice_event);
			 ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));
			 
			 /* if auto return, delay in point by duration */
			 if ((p_sd_event->signaling_data.p_splice_event->duration_info.duration_flag == true) &&
				 (p_sd_event->signaling_data.p_splice_event->duration_info.auto_return == true)) {
				 
				 /* duration is in 90 Khz, and can't be 33 bits */
				 durationHigh = SD_XI64Hi(&(p_sd_event->signaling_data.p_splice_event->duration_info.duration));
				 durationLow = SD_XI64Low(&(p_sd_event->signaling_data.p_splice_event->duration_info.duration));
				 ASM_ERR_CHECK_RAISE((durationHigh == 0),status,ASM_COMMON_STATUS_FAILURE);
				 delayMilli = durationLow / 90u; /* 90 Khz to Milli */
				 
				 ASM_LOG_LOW_REPORT_1( "Delaying in point by %d milli --> ", delayMilli );
				 ASMLIB_SD_PRINT_EXTERNAL_SIGNAL_DATA((&(p_sd_event->signaling_data_to_raise.signaling_data_ext)))/*lint !e946 pointer arithmetics and relations inside one buffer - is allowed */
				 
				 status = SD_INPOINT_DELAYER_Delay(p_sd_event,
					 p_this->p_session,
					 delayMilli);
				 ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status)); 
			 } 
			 else 
			 {
				 status = SD_SHARED_SESSION_RaiseSignalingData(
					 p_this->p_session,
					 p_sd_event,
					 status);
				 ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status)); 
				 
				 /* call index module "new_splice_event" */
				 /* match_id=p_splice_event->specific_id[0].id */
				 status = SD_INDEX_NewSplice(p_this->p_session,
					 p_sd_event->signaling_data.p_splice_event,
					 p_this->p_parser->parser_splice_event_info.parsed_splice_event.specific_id[0].id);
				 ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
				 
				 ASM_LOG_WARNING_2("Not auto-return SPLICE signal arrived! duration_flag=%d auto_return=%d",
					 p_sd_event->signaling_data.p_splice_event->duration_info.duration_flag,
					 p_sd_event->signaling_data.p_splice_event->duration_info.auto_return);
				 
			 }
		 }
	 }
	 
	 ASM_EXIT_POINT 
	 if ((status != ASM_COMMON_STATUS_OK) && (p_sd_event != NULL))
	 {
		 ASM_LOG_LOW_REPORT_0("Bad status - call SD_SHARED_SESSION_ReleaseEventBuffer");
		 release_status = SD_SHARED_SESSION_ReleaseEventBuffer(
			 p_this->p_session,
			 p_sd_event);
			 
		 ASM_ERR_AB(SYSTEM_STATUS_IS_OK(release_status));	
	 }
	 return status;
}

/** 
 * @brief 
 * @pre 
 * 
 * @param p_this 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
SYSTEM_STATUS HandleParseRulesEvent(
     const SD_CONN_SESSION *p_this)
{
    SYSTEM_STATUS      status = ASM_COMMON_STATUS_OK;
    SYSTEM_STATUS      release_status = ASM_COMMON_STATUS_OK;
    ASMLIB_SD_RULES_ID  event_id;
    bool        is_event_already_raised = true;
    ASMLIB_SD_EVENT    *p_sd_event = NULL;

	DIAG_DECLARE_FUNCTION("HandleParseRulesEvent");
	
    status = SD_PARSER_GetRulesEventId(p_this->p_parser,
				       &event_id);
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));

    status = SD_SHARED_SESSION_IsRulesEventIdReported(
	p_this->p_session,
	event_id,
	&is_event_already_raised);
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));

    if (is_event_already_raised == false)
    {
	p_sd_event = NULL;
	status = SD_SHARED_SESSION_GetEventBuffer(
	    p_this->p_session,
	    ASM_SESSION_EVENT_TYPE_RULES_EVENT,
	    &p_sd_event);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	if (p_sd_event == NULL)
	{
	    ASM_LOG_ERROR_0("Failed to allocate rules event");
	    ASM_ERR_RAISE(status, ASM_COMMON_STATUS_FAILURE);
	}
	
	p_sd_event->signaling_data.type_flags = ASM_SESSION_EVENT_TYPE_RULES_EVENT;
	p_sd_event->signaling_data_to_raise.signaling_data_ext.region_type=E_ASMLIB_SD_REGION_TYPE_SPOT;

	status = SD_PARSER_ParseRulesEvent(
	    p_this->p_parser,
	    p_sd_event->signaling_data.p_rules_event);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(status));

	ASM_LOG_MIL_DYNAMIC_SCTE35_RULE(p_this->p_session->asm_session_data->asm_session_handle, 
		p_sd_event->signaling_data.p_rules_event->rules_id.avail_id, 
		p_sd_event->signaling_data.p_rules_event->payload_length);
	
	status = SD_SHARED_SESSION_RaiseSignalingData(
	    p_this->p_session,
	    p_sd_event,
	    status);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));  
    }

ASM_EXIT_POINT
    if ((status != ASM_COMMON_STATUS_OK) && (p_sd_event != NULL))
    {
		ASM_LOG_LOW_REPORT_0("Discarding message - call SD_SHARED_SESSION_ReleaseEventBuffer");
	release_status = SD_SHARED_SESSION_ReleaseEventBuffer(
	    p_this->p_session,
	    p_sd_event);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(release_status));	
    }
    return status;
}

/** @} end addtogroup sd_connection
 */
