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
*  Task/Module Name : OIG
*  File Name        : oig_content_list_local.h
*  Author           : Rohit Ballurgi
*  Originated       : 30/01/2013
*
*  Description      : Internal header file to oig_content_list.c
*                     No other files are supposed to include this
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
#ifndef __OIG_CONTENT_LIST_LOCAL_HEADRE__
#define __OIG_CONTENT_LIST_LOCAL_HEADRE__

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "ca_core.h"
#include "coredbg.h"
#include "rtc.h"
#include "database.h"
#include "sienq.h"
#include "si_nq.h"
#include "mem_obj.h"
#include "content_list.h"
#include "oob.h"
#include "enqutils.h"
#include "cmi_cmm.h"

#ifdef ENABLE_OOB_SUPPORT

typedef struct
{
    MEMORY_TAG mem_tag;
    USHORT num_of_contents;
}OIG_CONTENT_LIST_RESP;

#define MAX_NUM_OF_CONTENTS (500)
#define MAX_CONTENTS_OIG_CAN_RETURN (31)
#define MAX_ITERATIONS ((MAX_NUM_OF_CONTENTS / MAX_CONTENTS_OIG_CAN_RETURN) + 1)

typedef struct
{
    CONTENT_LIST_REQUEST req;
    ULONG contents_required;
}OIG_CL_REQ_PARAMS;

typedef void (*SetClReqParam)(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);


static void GetConsolidatedContentList(ULONG num_of_contents, 
                                       MEMORY_OBJECT *mem_obj,
                                       OIG_CONTENT_LIST_RESP *cl_resp_in_iterations,
                                       USHORT num_of_iterations);

static ULONG ConsolidateContentLists(CONTENT_RESPONSE *dest_buff,
                                     ULONG num_of_contents,
                                     OIG_CONTENT_LIST_RESP *src_buff,
                                     USHORT num_of_iterations);

static void CopyContent(CONTENT_RESPONSE *dest, const OIG_SI_ONE_EVENT *src);

static OIG_SI_ONE_EVENT *GetSourcePointer(MEMORY_TAG event_list_resp_tag);

static ULONG GetContentListsFromOig(OIG_CONTENT_LIST_RESP *mem_list, 
                                    USHORT cl_session_id,
                                    USHORT *num_of_iterations);

static BOOLEAN CheckIfOigQueryRequired(USHORT iteration_no, 
                                       OIG_CL_REQ_PARAMS *req_params,
                                       ULONG total_contents_retrieved);

static void GetNextLocParams(CONTENT_LIST_REQUEST *req,
                             MEMORY_TAG event_list_resp_tag);

static void GetNextLocServiceRef(SERVICE_REF *loc_service_ref, const OIG_SI_ONE_EVENT *oig_si_one_event);

static void GetNextLocStartDateTime(NDS_TIME *loc_start_date_time, const OIG_SI_ONE_EVENT *oig_si_one_event);

static ULONG GetMaxContentsRequired(CONTENT_LIST_REQUEST *req);

static UBYTE SendOIGSIOnDemandContentListRequest(MEMORY_TAG *event_list_resp_tag,
                                                 OIG_CL_REQ_PARAMS *req_params);

static void FreeOigMemory(MEMORY_TAG *event_list_resp_tag);

static STATUS GetMemoryForOigQuery(MEMORY_TAG *event_list_resp_tag, OOB_INFO_REQ *oob_info_req);

static UBYTE GetMaxEvents(const OOB_INFO_REQ *oob_info_req);

static void GetPreferredLang(ISO639 *language);

static void SetSyncFlag(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetServerType(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetOigVersion(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetServerProtocol(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetOigApi(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetMaxEvents(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetFlags(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetLanguage(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetBouquetId(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetFilterContent(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetLocStartDateTime(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetLocServiceRef(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetLocTitleLength(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void SetPlocTitle(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static void FrameRequest(OOB_INFO_REQ *oob_info_req, OIG_CL_REQ_PARAMS *req_params);

static UBYTE GetNumContentsInResp(MEMORY_TAG resp);

static BOOLEAN IsReqStartTimeLesserThanEndTime(OIG_CL_REQ_PARAMS *req_params);

static void DiscardUnwantedContentsFromLastIteration(OIG_CONTENT_LIST_RESP *mem_list,
                                                     CONTENT_LIST_REQUEST *req);

static STATUS GetContentPointer(MEMORY_TAG mem_tag, 
                                OIG_SI_GET_EVENT_LIST_RES **si_get_event_list_resp,
                                OIG_SI_ONE_EVENT **oig_si_one_event);

static void UnlockPointers(OIG_SI_GET_EVENT_LIST_RES *si_get_event_list_resp,
                           MEMORY_TAG mem_tag);

#endif /* ENABLE_OOB_SUPPORT */

#endif /* __OIG_CONTENT_LIST_LOCAL_HEADRE__ */

