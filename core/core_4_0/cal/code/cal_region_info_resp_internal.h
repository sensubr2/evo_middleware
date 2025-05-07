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
*  File Name        : cal_region_info_resp_internal.h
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
#include <stdlib.h>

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
#include "cmdc_api.h"
#include "cmdc_api_pb.h"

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
#include "crcommon.h"

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_common.h"


typedef STATUS (*CMDC_REGION_INFO_RESP_CHAIN)(CAL_CMDC_RESPONSE_OBJECT *current_response,
											  RELATED_SERVICE_LIST *related_serv_list);


static STATUS GetRegionObjectHandle(CAL_CMDC_RESPONSE_OBJECT *current_response);

static void ResetLinkageServiceList(void);

static void UpdateLinkageServiceList(RELATED_SERVICE_LIST *related_serv_list);

static STATUS CAL_RESPONSE_RegionInfo(CAL_CMDC_RESPONSE_OBJECT *current_response);

static STATUS RetrieveRelatedServiceList(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                         RELATED_SERVICE_LIST *related_serv_list);

static STATUS RetrieveRelatedServiceObject(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                           ULONG indx,
                                           RELATED_SERVICE_LIST *related_serv_list);

static STATUS RegionInfoResponseChain(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                       RELATED_SERVICE_LIST *related_serv_list);

static void IncreamentNumberOfServicesParsed(RELATED_SERVICE_LIST *related_serv_list,
                                             STATUS status);

static STATUS CAL_REGION_INFO_RESP_CmdcServiceId(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                 RELATED_SERVICE_LIST *related_serv_list);

static STATUS CAL_REGION_INFO_RESP_ClassificationKey(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                                     RELATED_SERVICE_LIST *related_serv_list);


static STATUS GetLinkageService(SERVICE_REF *service_ref,
								MEMORY_OBJECT *service_id_object);

static UBYTE MapClassificationKeyToLinkageType(MEMORY_OBJECT *classification_key);


