/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        : cal_event_property_request_internal.h
*  Author           : Rohit Ballurgi
*  Originated       : 11/2/2012
*
*  Description      : only cal_event_property_request.c source file is supposed
*                     to include this header file
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"

/* Intermodule includes */
#ifdef IP_CMDC_SI_CLIENT
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#endif /* IP_CMDC_SI_CLIENT */
#include "coretask.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "coredbg.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "dp_common.h"

#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "crcommon.h"
#include "cal_common.h"


/**************************** Static Function Declarations ************************/
static void SetEventPropertyTimer(CAL_SESSION *cal_session);

static STATUS PostEventToCal(USHORT req_id);

static void FrameRequest(CAL_INFO_REQ *cal_info_req,
						 ULONG event_prop_session_id,
						 UBYTE next_handler_indx,
						 EventPropertyHandler callback);

static ULONG SetEventPropertyTimeoutVal(void);

static STATUS PassEventPropertyRequetToCmdc(OOB_EVENT_PROP_QUERY *oob_query,
									        CAL_SESSION *cal_session);

static EVENT_PROPERTY_SESSION *GetEventPropSessionByCalReqId(USHORT cal_req_id,
															 CAL_SESSION **cal_session);

static void CopyEventPropertiesFromCache(EVENT_PROPERTY_SESSION *session,
										   OOB_EVENT_PROP_QUERY *oob_query);
#ifdef ENABLE_EVENT_PROPERTY_SUPPORT

static void NoteServiceForOobQuery(const SERVICE_REF *service_ref,
								   OOB_EVENT_PROP_QUERY *oob_query);

static STATUS CopyEventPropertyFromCache(EVENT_PROPERTY_SERVICE *service_list,
	       								 const EVENT_PROPERTY_REQUEST *req,
	       								 EV_START_AND_END_TIME_STAMP *req_time);

static void CopyEventProperties(EVENT_PROPERTY_LIST *ev_dest, CAL_EVENT_INFO *ev_source);

static void ConvertDayAndTimeToNdsTime(USHORT day, ULONG day_time, NDS_TIME *nds_time);
#endif

void GetEventPropertyReqTime(EVENT_PROPERTY_REQUEST *req,
 							 EV_START_AND_END_TIME_STAMP *req_time);
#ifdef ENABLE_CACHE_LONGSYNOPSIS

static BOOLEAN IsCacheDataEnough(const SERVICE_REF *service_ref,
								 EV_START_AND_END_TIME_STAMP *req_time);
#endif

static void PrintReqTime(EV_START_AND_END_TIME_STAMP *req_time);

static void UpdateCmdcReqClassForEventProp(CAL_CMDC_REQUEST_CLASS *req_class,
                                           USHORT req_id);

static STATUS GetRequestParams(EVENT_PROPERTY_REQUEST *req_params,
							   USHORT cal_session_id);

static STATUS CAL_EVENT_PROP_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *req_obj,
												 OOB_EVENT_PROP_QUERY *oob_query);

static STATUS CAL_EVENT_PROP_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *req_obj,
											   OOB_EVENT_PROP_QUERY *oob_query);

static STATUS CAL_EVENT_PROP_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *req_obj,
												     OOB_EVENT_PROP_QUERY *oob_query);

static STATUS CAL_EVENT_PROP_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *req_obj,
												 	  OOB_EVENT_PROP_QUERY *oob_query);

static STATUS CAL_EVENT_PROP_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *req_obj,
												 	 OOB_EVENT_PROP_QUERY *oob_query);

static STATUS CAL_EVENT_PROP_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *req_obj,
												 	OOB_EVENT_PROP_QUERY *oob_query);

static STATUS SetFiltParam_StartDateTime(CAL_CMDC_REQUEST_CLASS *req_obj,
 										 EVENT_PROPERTY_REQUEST *req_params,
 										 OOB_EVENT_PROP_QUERY *oob_query);

static STATUS SetFilterParam_EndDateTime(CAL_CMDC_REQUEST_CLASS *req_obj,
 										 EVENT_PROPERTY_REQUEST *req_params,
 										 OOB_EVENT_PROP_QUERY *oob_query);

static STATUS SetFilterParam_Language(CAL_CMDC_REQUEST_CLASS *req_obj,
 									  EVENT_PROPERTY_REQUEST *req_params,
 									  OOB_EVENT_PROP_QUERY *oob_query);

static STATUS SetFilterParam_ServiceList(CAL_CMDC_REQUEST_CLASS *req_obj,
 										 EVENT_PROPERTY_REQUEST *req_params,
 										 OOB_EVENT_PROP_QUERY *oob_query);

static STATUS SetFilterParam_RegionId(CAL_CMDC_REQUEST_CLASS *req_obj,
 									  EVENT_PROPERTY_REQUEST *req_params,
 									  OOB_EVENT_PROP_QUERY *oob_query);

static STATUS SetRequestTime(CAL_CMDC_REQUEST_CLASS *req_obj,
							 TIME_STAMP req_time,
							 CMDC_API_Filter_Params_t filter_param_id);

static STATUS CAL_REQUEST_EventProperty(CAL_CMDC_REQUEST_CLASS *req_obj,
										OOB_EVENT_PROP_QUERY *oob_query);


typedef STATUS (*CMDC_EV_PROP_REQUESTOR_CHAIN)(CAL_CMDC_REQUEST_CLASS *req_obj,
											   OOB_EVENT_PROP_QUERY *oob_query);

typedef STATUS (*CMDC_EV_PROP_FILT_REQUESTOR_CHAIN)(CAL_CMDC_REQUEST_CLASS *req_obj,
													EVENT_PROPERTY_REQUEST *req_params,
													OOB_EVENT_PROP_QUERY *oob_query);


