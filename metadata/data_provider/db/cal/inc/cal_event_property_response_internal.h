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
*  File Name        : cal_event_property_response_internal.h
*  Author           : Rohit Ballurgi
*  Originated       : 11/2/2012
*
*  Description      : only cal_event_property_response.c source file is supposed
*                     to include this header file,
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

/* Intramodule includes */
#include "cal_cmdc_common_pb.h"
#include "cal.h"
#include "crcommon.h"
#include "cal_common.h"

typedef struct
{
    USHORT event_id;
    NDS_TIME start_date_time;
    ULONG duration;
    UBYTE long_synopsis[MAX_LONG_SYNOPSIS_LEN];
    ULONG long_synopsis_length;
}ONE_EVENT_PROPERTY;

/**************************** Static Function Declarations ************************/
static BOOLEAN FindServiceInDestBuffer(const SERVICE_REF *service_ref,
                                       EVENT_PROPERTY_RESPONSE *resp,
                                       ULONG *dest_indx);

static STATUS CAL_EV_PROP_EventId(ONE_EVENT_PROPERTY *one_ev_prop,
                                  CAL_CMDC_RESPONSE_OBJECT *current_response);

static STATUS CAL_EV_PROP_EventDuration(ONE_EVENT_PROPERTY *one_ev_prop,
                                        CAL_CMDC_RESPONSE_OBJECT *current_response);

static STATUS CAL_EV_PROP_EventStartDateTime(ONE_EVENT_PROPERTY *one_ev_prop,
                                             CAL_CMDC_RESPONSE_OBJECT *current_response);

static STATUS CAL_EV_PROP_LongSynopsis(ONE_EVENT_PROPERTY *one_ev_prop,
                                         CAL_CMDC_RESPONSE_OBJECT *current_response);

static void CAL_RESPONSE_EventProperty(CAL_CMDC_RESPONSE_OBJECT *current_response,
                                       CAL_SESSION *cal_session);

static ULONG ExtractEventList(EVENT_PROPERTY_SERVICE *dest,
                              CAL_CMDC_RESPONSE_OBJECT *current_response,
                              EVENT_PROPERTY_REQUEST *req);

static void ExtractResponse(CAL_CMDC_RESPONSE_OBJECT *current_response,
                            CAL_SESSION *cal_session);

static STATUS CopyPropertiesToAppBuff(EVENT_PROPERTY_LIST *dest,
                                      ONE_EVENT_PROPERTY *one_ev_prop,
                                      EVENT_PROPERTY_REQUEST *req);

static void CopyAllProperties(EVENT_PROPERTY_LIST *dest,
                              ONE_EVENT_PROPERTY *one_ev_prop);

static STATUS GetEvPropDataForOneEvent(ONE_EVENT_PROPERTY *one_ev_prop,
                                         CAL_CMDC_RESPONSE_OBJECT *current_response);


/**************************** Extern Function Declarations ************************/
extern BOOLEAN ValidateCmdcGridWindowResp(CMDC_API_Request_Handle request_handle,
                                          CMDC_API_UserTag user_tag,
                                          SYSTEM_STATUS system_status,
                                          CMDC_API_Response_t *response);

extern void GetEventPropertyReqTime(EVENT_PROPERTY_REQUEST *req,
                                     EV_START_AND_END_TIME_STAMP *req_time);

void ExtractServiceRef(CAL_CMDC_RESPONSE_OBJECT *current_response, SERVICE_REF *service_ref);


/****************************************************************************/
typedef STATUS (*CMDC_EV_PROP_RESPONSE_CHAIN)(ONE_EVENT_PROPERTY *one_ev_prop,
                                       CAL_CMDC_RESPONSE_OBJECT *current_response);


