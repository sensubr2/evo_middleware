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
*  File Name        : cal_region_info_req_internal.h
*  Author           : Rohit Ballurgi
*  Originated       : 3/1/2013
*
*  Description      : Internal header for cal_region_info_request.c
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
//#include "coretask.h"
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
#include "crcommon.h"
#include "cal_cmdc_common_pb.h"
#include "dp_common.h"
#include "cal.h"
#include "cal_common.h"


static STATUS CAL_REGION_INFO_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS CAL_REGION_INFO_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS CAL_REGION_INFO_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS CAL_REGION_INFO_REQUEST_SetRequestParams(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS CAL_REGION_INFO_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS CAL_REGION_INFO_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS CAL_REGION_INFO_SET_FILTER_RegionId(CAL_CMDC_REQUEST_CLASS *this_request);

static void RegionInfoSetCmdcReqClass(CAL_CMDC_REQUEST_CLASS *cmdc_request_class,
								      CAL_SESSION *cal_session);

static void UpdateCalSessionWithRequestHandles(CAL_SESSION *cal_session,
											   CAL_CMDC_REQUEST_CLASS *cmdc_req_class);

static void FrameRegionInfoRequest(CAL_INFO_REQ *cal_info_req);

static STATUS PostRegionInfoRequetToCal(USHORT req_id);

static STATUS CAL_PerformRegionInfoRequest(CAL_CMDC_REQUEST_CLASS *this_request);


