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

//* ANSI includes */
#include <string.h>
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "xtvtypes.h"
#include "ucos.h"

#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apievent.h"
#include "apisienq.h"
#include "apidbm.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "dp_common.h"

#include "apixdbg.h"
#include "api_cmm.h"

#include "locator.h"
#include "service_common.h"
#include "content_util.h"


/* Intermodule includes */
#ifdef IP_CMDC_SI_CLIENT
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#endif /* IP_CMDC_SI_CLIENT */
#include "enqutils.h"
#include "coredbg.h"
#include "coretask.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "cmi_cmm.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "crcommon.h"
#include "mem_obj.h"
#include "crtimes.h"

#include "dp_common.h"
#include "db_client_api.h"
#include "service_api.h"
#include "service_db_cfg.h"
#include "service_cfg.h"
#include "service_internal.h"
#include "service_db.h"
#include "event_internal.h"

/* Nvram Includes */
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
/* AppEngine includes */
#include "cfg.h"
#include "appbase.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "stream.h"
#include "corestubs.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "system.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"

#include "blocked.h"
#include "biss.h"
#include "profile.h"

#include "lpsapi_common.h"

#include "servicequery.h"
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "cal_util.h"
#include "cal_common.h"


#include "sqlite3.h"

#include "servicequery.h"
#include "memcfg.h"
#include "dbutil.h"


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


