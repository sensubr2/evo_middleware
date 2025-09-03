/*****************************************************************************
 *  Copyright (c) 2009  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : MH CORE
 *  Task/Module Name    : Navigator
 *  File Name           : navigator_srs_client.c
 *  Author              : Abhijit Pal
 *  Originated          :
 *  Description         : This contains the Browse manager implementations of
 *                      : the Navigator module.
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


#include "systemutil_ctx.h"
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#include "simclist.h"
#include "navigator_internal.h"
#include "navigator_dlnadevice.h"
#include "navigator_port.h"
#include "navigator_common.h"
#include "navigator_discovery_mgr.h"
#include "navigator_upnp.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "navigator_srs_internal.h"
#include "navigator_utils.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

#define VALID_RS_TYPE(RS_TYPE)          ((RS_TYPE >= 0) && (RS_TYPE < NAV_RECORD_SCHEDULE_MAX))
#define VALID_BOOKING_TYPE(BOOK_TYPE)   ((BOOK_TYPE >= 0) && (BOOK_TYPE < NAV_BOOKING_TYPE_MAX))
#define VALID_PROG_CODE_TYPE(PC_TYPE)   ((PC_TYPE >= 0) && (PC_TYPE < NAV_RS_PROG_CODE_MAX))
#define DOMStr(x)                       (DOMString)x
/** Implemented SRS classes */
#define NAV_SRS_CDSEPG_CLASS_STR         DOMStr("OBJECT.RECORDSCHEDULE.DIRECT.CDSEPG")
#define NAV_SRS_CDSNONEPG_CLASS_STR      DOMStr("OBJECT.RECORDSCHEDULE.DIRECT.CDSNONEPG")
#define NAV_SRS_CONTENTID_CLASS_STR      DOMStr("OBJECT.RECORDSCHEDULE.QUERY.CONTENTID")
#define NAV_SRS_PROGRAMCODE_CLASS_STR    DOMStr("OBJECT.RECORDSCHEDULE.DIRECT.PROGRAMCODE")

/*Schedule ID elements name. The selection of this ID depends on the SRS class value(defined above)
  selected for preparing the elements*/
#define NAV_SRS_PROGRAMCODE_SCH_ELEM_ID  DOMStr("scheduledProgramCode")
/*Hardcoding the type based on the server implementation*/
#define NAV_SRS_PROGRAMCODE_SCH_ELEM_ID_TYPE    DOMStr("nds.com_URI")



typedef NAV_API_STATUS (*ValidateRSByType)(NAV_CREATE_RS_PARTS *rs_parts);
typedef NAV_API_STATUS (*CloneRSParts)(NAV_CREATE_RS_PARTS *dst_rs_parts,NAV_CREATE_RS_PARTS *src_rs_parts);
typedef void (*FreeRSParts)(NAV_CREATE_RS_PARTS *rs_parts);
typedef NAV_API_STATUS (*FrameActionXMLRequest)(NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);

typedef struct _rs_parts_utility_func_
{
    ValidateRSByType validate_rs_parts;
    CloneRSParts     clone_rs_parts;
    FreeRSParts      free_rs_parts;
}NAV_RS_PARTS_UTILITY_FUNCS;

static NAV_API_STATUS ValidateProgCodeParts(NAV_CREATE_RS_PARTS *rs_parts);
static NAV_API_STATUS ValidateSeriesLinkParts(NAV_CREATE_RS_PARTS *rs_parts);
static NAV_API_STATUS CloneProgCodeParts(NAV_CREATE_RS_PARTS *dst_rs_parts,NAV_CREATE_RS_PARTS *src_rs_parts);
static NAV_API_STATUS CloneSeriesLinkParts(NAV_CREATE_RS_PARTS *dst_rs_parts,NAV_CREATE_RS_PARTS *src_rs_parts);
static void FreeProgCodeParts(NAV_CREATE_RS_PARTS *rs_parts);
static void FreeSeriesLinkParts(NAV_CREATE_RS_PARTS *rs_parts);

typedef NAV_API_STATUS (*SRSActionHdlrGenericInfoFP)(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);
typedef NAV_API_STATUS (*SRSRequestHandlerFP)(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);

static NAV_API_STATUS GetPartialDeviceInfo(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);
static NAV_API_STATUS GetAcceptLanguageInfo(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);
static NAV_API_STATUS GetActionHandlerGenericInfo(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);
static NAV_API_STATUS IsActionHandlingAllowed(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);
static NAV_API_STATUS FrameAndInvokeSRSAction(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);

static NAV_RS_PARTS_UTILITY_FUNCS RS_Parts_Utility_Funcs[] =
{
    {NULL,NULL,NULL},
    {NULL,NULL,NULL},
    {ValidateProgCodeParts,CloneProgCodeParts,FreeProgCodeParts},
    {ValidateSeriesLinkParts,CloneSeriesLinkParts,FreeSeriesLinkParts},
    {NULL,NULL,NULL}
};

static NAV_API_STATUS FrameCreateRSRequest(NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);
static void CreateRS_ResponseCb(NAV_OPERATION_HANDLE client_handle,NAV_OPERATION_HANDLE service_handle,
                                NAV_ULONG cookie,SYSTEM_STATUS ret_status,int32_t error_code,
                                const char* error_text,SYSTEMUTIL_XML_Document_t action_result);
static NAV_API_STATUS FrameDeleteRSRequest(NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);
static void DeleteRS_ResponseCb(NAV_OPERATION_HANDLE client_handle,NAV_OPERATION_HANDLE service_handle,
                                NAV_ULONG cookie,SYSTEM_STATUS ret_status,int32_t error_code,
                                const char* error_text,SYSTEMUTIL_XML_Document_t action_result);



static NAV_SRS_REQUEST_RESPONSE_UTIL_FUNCS Request_Response_Util_FuncPtrs[] =
{
    {FrameCreateRSRequest,CreateRS_ResponseCb},
    {FrameDeleteRSRequest,DeleteRS_ResponseCb}
};

/* Navigator Messages Event Queue */
extern OS_EVENT *NAV_EV_QUEUE;

/************************ Internal FunctionPointer Handlers ************************/

static SRSActionHdlrGenericInfoFP NAV_FP_GetActionHdlrGenericParamInfo[] =
                                                            {
                                                                GetPartialDeviceInfo,
                                                                /*GetAcceptLanguageInfo,*/
                                                                NULL
                                                            };

static SRSRequestHandlerFP NAV_FP_ActionRequestHandling[] =
                                                            {
                                                                GetActionHandlerGenericInfo,
                                                                IsActionHandlingAllowed,
                                                                FrameAndInvokeSRSAction,
                                                                NULL
                                                            };

static NAV_API_STATUS ValidateProgCodeParts(NAV_CREATE_RS_PARTS *rs_parts)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;
    NAV_RS_PROG_CODE_PARTS *prog_code_parts = &(rs_parts->rs_parts.prog_code_parts);

    if((VALID_BOOKING_TYPE(prog_code_parts->booking_type)) &&
       (VALID_PROG_CODE_TYPE(prog_code_parts->pc_type)))
    {
        status = NAV_STATUS_OK;
        if((prog_code_parts->pc_type == NAV_RS_PROG_CODE_PDL)&&
           ((prog_code_parts->pc_details.pdl_uri == NULL) ||
            (NAV_STRLEN(prog_code_parts->pc_details.pdl_uri) == 0)))
        {
            status = NAV_STATUS_INVALID_PARAMS;
        }
    }
    return status;
}

static NAV_API_STATUS ValidateSeriesLinkParts(NAV_CREATE_RS_PARTS *rs_parts)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    if(rs_parts != NULL )
    {
        if((rs_parts->rs_parts.ser_parts.series_id != 0) &&
           (rs_parts->rs_parts.ser_parts.xtv_progid != 0))
        {
           status = NAV_STATUS_OK;
        }
    }
    return status;
}
static NAV_API_STATUS Validate_RS_Parts(NAV_CREATE_RS_PARTS *rs_parts)
{
    NAV_API_STATUS status = NAV_STATUS_INVALID_PARAMS;

    if((VALID_RS_TYPE(rs_parts->rs_type)) && (RS_Parts_Utility_Funcs[rs_parts->rs_type].validate_rs_parts != NULL))
    {
        status = RS_Parts_Utility_Funcs[rs_parts->rs_type].validate_rs_parts(rs_parts);
    }
    return status;
}

static void FreeProgCodeParts(NAV_CREATE_RS_PARTS *rs_parts)
{
    NAV_RS_PROG_CODE_PARTS *pcode_parts = &(rs_parts->rs_parts.prog_code_parts);

    if((pcode_parts->pc_type == NAV_RS_PROG_CODE_PDL) && (pcode_parts->pc_details.pdl_uri != NULL))
    {
        NAV_PORT_free(pcode_parts->pc_details.pdl_uri);
    }
}

static void FreeSeriesLinkParts(NAV_CREATE_RS_PARTS *rs_parts)
{
    return;
}

static inline void DestroyRSParts(NAV_CREATE_RS_PARTS *rs_parts)
{
    RS_Parts_Utility_Funcs[rs_parts->rs_type].free_rs_parts(rs_parts);
    NAV_PORT_free(rs_parts);
}

static NAV_API_STATUS CloneProgCodeParts(NAV_CREATE_RS_PARTS *dst_rs_parts,NAV_CREATE_RS_PARTS *src_rs_parts)
{
    NAV_API_STATUS status = NAV_STATUS_OK;
    NAV_RS_PROG_CODE_PARTS *dst_pcode_parts = &(dst_rs_parts->rs_parts.prog_code_parts);
    NAV_RS_PROG_CODE_PARTS *src_pcode_parts = &(src_rs_parts->rs_parts.prog_code_parts);
    NAV_UBYTE uri_len = 0;

    if(src_pcode_parts->pc_type == NAV_RS_PROG_CODE_PDL)
    {
        uri_len = NAV_STRLEN(src_pcode_parts->pc_details.pdl_uri);
        dst_pcode_parts->pc_details.pdl_uri = (NAV_UBYTE *)NAV_PORT_malloc(uri_len + 1);
        if(dst_pcode_parts->pc_details.pdl_uri != NULL)
        {
            NAV_STRCPY(dst_pcode_parts->pc_details.pdl_uri,src_pcode_parts->pc_details.pdl_uri);
            dst_pcode_parts->pc_details.pdl_uri[uri_len] = '\0';
        }
        else
        {
            status = NAV_STATUS_NOT_OK;
        }
    }
    return status;
}

static NAV_API_STATUS CloneSeriesLinkParts(NAV_CREATE_RS_PARTS *dst_rs_parts,NAV_CREATE_RS_PARTS *src_rs_parts)
{
    NAV_API_STATUS status = NAV_STATUS_OK;

    if((dst_rs_parts != NULL) && (src_rs_parts != NULL))
    {
        src_rs_parts->rs_parts.ser_parts.xtv_progid     = dst_rs_parts->rs_parts.ser_parts.xtv_progid;
        src_rs_parts->rs_parts.ser_parts.series_id      = dst_rs_parts->rs_parts.ser_parts.series_id;
        src_rs_parts->rs_parts.ser_parts.max_recordings = dst_rs_parts->rs_parts.ser_parts.max_recordings;
    }
    else
    {
        status = NAV_STATUS_NOT_OK;
    }

    return status;
}

static NAV_CREATE_RS_PARTS *DuplicateRSParts(NAV_CREATE_RS_PARTS *rs_parts)
{
    NAV_CREATE_RS_PARTS *clone_rs_parts = NULL;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    if((VALID_RS_TYPE(rs_parts->rs_type)) && (RS_Parts_Utility_Funcs[rs_parts->rs_type].clone_rs_parts != NULL))
    {
        clone_rs_parts = (NAV_CREATE_RS_PARTS *)NAV_PORT_malloc(sizeof(NAV_CREATE_RS_PARTS));
        if(clone_rs_parts)
        {
            memcpy(clone_rs_parts,rs_parts,sizeof(NAV_CREATE_RS_PARTS));
            /*Copy the individual members of the RS parts based on the RS type*/
            status = RS_Parts_Utility_Funcs[rs_parts->rs_type].clone_rs_parts(clone_rs_parts,rs_parts);
            if(status != NAV_STATUS_OK)
            {
                DestroyRSParts(clone_rs_parts);
                clone_rs_parts = NULL;
            }
        }
    }

    return clone_rs_parts;
}

static void DestroyDeleteRSParams(NAV_DELETE_RS_PARAMS *del_rs_params)
{
    /*Free the memory for rs id*/
    if(del_rs_params)
    {
        if(del_rs_params->rs_id)
        {
            NAV_PORT_free(del_rs_params->rs_id);
        }

        /*Free the memory for the secure key buffer*/
        if((del_rs_params->secure_key_len) && (del_rs_params->secure_key))
        {
            NAV_PORT_free(del_rs_params->secure_key);
        }

        /*Free the memory for storage of delete RS params*/
        NAV_PORT_free(del_rs_params);
    }
}

static NAV_API_STATUS ValidateDeleteRSParams(NAV_DELETE_RS_PARAMS *del_rs_params)
{
    NAV_LOG_DECLARE_FUNCTION("ValidateDeleteRSParams");

    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    if((del_rs_params->rs_id != NULL) &&
       (strstr((char *)del_rs_params->rs_id,"RSS:")||
        strstr((char *)del_rs_params->rs_id,"RSE:")))
    {
        status = NAV_STATUS_OK;
        if((del_rs_params->secure_key_len != 0) && (del_rs_params->secure_key == NULL))
        {
            status = NAV_STATUS_NOT_OK;
        }
    }
    else
    {

        if(del_rs_params->rs_id != NULL)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"RecordScheduleID should contain RSE: or RSS: "));
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"RecordScheduleID is NULL "));
        }

    }

    return status;
}

static NAV_DELETE_RS_PARAMS *DuplicateDeleteRSParams(NAV_DELETE_RS_PARAMS *del_rs_params)
{
    NAV_DELETE_RS_PARAMS *clone_del_rs_params = NULL;
    NAV_API_STATUS status = NAV_STATUS_OK;

    NAV_LOG_DECLARE_FUNCTION("DuplicateDeleteRSParams");

    if(NULL != (clone_del_rs_params = (NAV_DELETE_RS_PARAMS *)NAV_PORT_malloc(sizeof(NAV_DELETE_RS_PARAMS))))
    {
        memset(clone_del_rs_params, 0, sizeof(NAV_DELETE_RS_PARAMS));

        if(NULL != (clone_del_rs_params->rs_id = (NAV_UBYTE *)NAV_PORT_malloc(strlen((char *)del_rs_params->rs_id) + 1)))
        {
            memset(clone_del_rs_params->rs_id, '\0', (strlen((char *)del_rs_params->rs_id) + 1));
            strcpy((char *)clone_del_rs_params->rs_id,(char *)del_rs_params->rs_id);

            if(del_rs_params->secure_key_len)
            {
                clone_del_rs_params->secure_key = (NAV_UBYTE *)NAV_PORT_malloc(del_rs_params->secure_key_len);

                if(clone_del_rs_params->secure_key)
                {
                    clone_del_rs_params->secure_key_len = del_rs_params->secure_key_len;
                    memcpy(clone_del_rs_params->secure_key,del_rs_params->secure_key,del_rs_params->secure_key_len);
                }
                else
                {
                    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Invalid securekey"));
                    status = NAV_STATUS_NOT_OK;
                }
            }
            else
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Invalid securekey length"));
                clone_del_rs_params->secure_key = NULL;
                clone_del_rs_params->secure_key_len = 0;
            }

        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));
            status = NAV_STATUS_NOT_OK;
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));
        status = NAV_STATUS_NOT_OK;
    }

    if((status != NAV_STATUS_OK) && (clone_del_rs_params))
    {
        DestroyDeleteRSParams(clone_del_rs_params);
        clone_del_rs_params = NULL;
    }

    return clone_del_rs_params;
}

static NAV_API_STATUS AllocateMemoryForHdlr(NAV_SRS_ACTION_REQUEST_HANDLER **paction_hdlr)
{
    NAV_BOOL loop_cond = NAV_FALSE;
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("AllocateMemoryForHdlr");

    do
    {
        *paction_hdlr = NAV_PORT_malloc(sizeof(NAV_SRS_ACTION_REQUEST_HANDLER));
        if(NULL == *paction_hdlr)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for ActioHandlerInfo"));
            break;
        }
        memset(*paction_hdlr, 0, sizeof(NAV_SRS_ACTION_REQUEST_HANDLER));

        (*paction_hdlr)->pdevice_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO));
        if(NULL == (*paction_hdlr)->pdevice_info)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for ActioHandler PartialDevInfo"));
            break;
        }

        (*paction_hdlr)->paccept_lang = NAV_PORT_malloc(NAV_MAX_STR_LEN);
        if(NULL == (*paction_hdlr)->paccept_lang)
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Memory allocation failed for ActioHandler AcceptLan"));
            break;
        }

        nav_status = NAV_STATUS_OK;
    }while(loop_cond);

    if(nav_status == NAV_STATUS_OK)
    {
        memset((*paction_hdlr)->pdevice_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));
        memset((*paction_hdlr)->paccept_lang, 0, NAV_MAX_STR_LEN);
    }
    return nav_status;
}

static NAV_API_STATUS CreateSRSDoc(SYSTEMUTIL_XML_Document_t *doc,SYSTEMUTIL_XML_Element_t *srs_el)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;

    NAV_LOG_DECLARE_FUNCTION("CreateSRSDoc");

    if(NAV_STATUS_OK == (status =  NAV_XML_CreateDocument(doc)))
    {
        if(NAV_STATUS_OK != (status = NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)(*doc),
                                         DOMStr("srs"), DOMStr("xmlns"),
                                         DOMStr(NAV_NSURI_AV_SRS),
                                         srs_el)))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the root element and set a default namespace failed. status: (0x%08x)",status));
        }
        else if(NAV_STATUS_OK != (status = NAV_XML_SetAttribute((SYSTEMUTIL_XML_Node_t)*srs_el, DOMStr("xmlns:vx"),DOMStr(NAV_VX_SCHEMA))))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Set attribute failed. status: (0x%08x)",status));
        }
        else if(NAV_STATUS_OK != (status = NAV_XML_SetAttribute((SYSTEMUTIL_XML_Node_t)*srs_el, DOMStr("xmlns:xsi"),DOMStr(NAV_NSURI_XSI_SCHEMA))))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Set attribute failed. status: (0x%08x)",status));
        }
        else if(NAV_STATUS_OK != (status = NAV_XML_SetAttribute((SYSTEMUTIL_XML_Node_t)*srs_el,DOMStr("xsi:schemaLocation"),DOMStr(NAV_SRS_SCHEMA_LOC))))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Set attribute failed. status: (0x%08x)",status));
        }

        if(status != NAV_STATUS_OK)
        {
            NAV_XML_DestroyDocument(*doc);
            *doc = NULL;
            *srs_el = NULL;
        }
    }
    else
    {
       NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_CreateDocument failed. status: (0x%08x)",status));
    }

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"CreateSRSDoc status: (0x%08x)",status));

    return status;
}

static NAV_UBYTE* FormSRSElementArgument(NAV_CREATE_RS_PARTS *create_rs_params)
{
    SYSTEMUTIL_XML_Document_t doc = NULL;
    SYSTEMUTIL_XML_Element_t el = NULL;
    SYSTEMUTIL_XML_Element_t item_el = NULL;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_UBYTE scheduledProgramCode[NAV_MAX_STR_LEN];
    NAV_UBYTE machingID[NAV_MAX_STR_LEN];
    NAV_UBYTE totalDesiredRecordTasks[NAV_MAX_STR_LEN];
    NAV_UBYTE xtv_progid[NAV_MAX_STR_LEN];
    const NAV_UBYTE *rs_class = NULL;
    const NAV_UBYTE *sched_id_element = NULL;
    NAV_UBYTE *element_fragment = NULL;
    const NAV_UBYTE *sched_id_type = NULL;

    NAV_LOG_DECLARE_FUNCTION("FormSRSElementArgument");

    if((create_rs_params->rs_type == NAV_RECORD_SCHEDULE_PROG_CODE) &&
       (create_rs_params->rs_parts.prog_code_parts.pc_type == NAV_RS_PROG_CODE_EVENT))
    {
        /*Form scheduledProgramCode and determine class*/
        snprintf((char *)scheduledProgramCode,NAV_MAX_STR_LEN,"dvb://%hX.%hX.%hX.%hX?type=%d",
                                     create_rs_params->rs_parts.prog_code_parts.pc_details.evt_locator.network_id,
                                     create_rs_params->rs_parts.prog_code_parts.pc_details.evt_locator.ts_id,
                                     create_rs_params->rs_parts.prog_code_parts.pc_details.evt_locator.service_id,
                                     create_rs_params->rs_parts.prog_code_parts.pc_details.evt_locator.event_id,
                                     (create_rs_params->rs_parts.prog_code_parts.booking_type == NAV_BOOKING_TYPE_REMIND)?0:1);

        rs_class = NAV_SRS_PROGRAMCODE_CLASS_STR;
        sched_id_element = NAV_SRS_PROGRAMCODE_SCH_ELEM_ID;
        sched_id_type = NAV_SRS_PROGRAMCODE_SCH_ELEM_ID_TYPE;

        if(NAV_STATUS_OK == (status = CreateSRSDoc(&doc,&el)))
        {

            if(NAV_STATUS_OK != (status = NAV_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)el,DOMStr("item"),&item_el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the item node failed. status: (0x%08x)",status));
            }
            else if  (NAV_STATUS_OK != (status = NAV_XML_SetAttribute((SYSTEMUTIL_XML_Node_t)item_el,DOMStr("id"),DOMStr(""))))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the item attribute failed. status: (0x%08x)",status));
            }
            else if (NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item_el,
                                                            DOMStr("class"),DOMStr(rs_class),&el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the class element failed. status: (0x%08x)",status));
            }
            else if(rs_class != NAV_SRS_PROGRAMCODE_CLASS_STR)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"rs_class != NAV_SRS_PROGRAMCODE_CLASS_STR"));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item_el,
                                                                (DOMString)sched_id_element,DOMStr(scheduledProgramCode),
                                                                &el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the scheduledProgramCode element failed. status: (0x%08x)",status));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_SetAttribute((SYSTEMUTIL_XML_Node_t)el,DOMStr("type"),sched_id_type)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the type attribute failed. status: (0x%08x)",status));
            }
            else if(NULL == (element_fragment = NAV_XML_ConvertDocToString(doc)))
            {
               NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_ConvertDocToString: failed "));
            }

            /*Destroy the document once the XML fragment for parts are created*/
            NAV_XML_DestroyDocument(doc);
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"CreateSRSDoc failed. status: (0x%08x)",status));
        }
    }
    else if(create_rs_params->rs_type == NAV_RECORD_SCHEDULE_SERIES_LINK)
    {
        rs_class = NAV_SRS_CONTENTID_CLASS_STR;
        snprintf((char *)machingID,NAV_MAX_STR_LEN,"%lu",create_rs_params->rs_parts.ser_parts.series_id);
        snprintf((char *)xtv_progid,NAV_MAX_STR_LEN,"RT:%08X",create_rs_params->rs_parts.ser_parts.xtv_progid);
        snprintf((char *)totalDesiredRecordTasks,NAV_MAX_STR_LEN,"%lu",create_rs_params->rs_parts.ser_parts.max_recordings);
        if(NAV_STATUS_OK == (status = CreateSRSDoc(&doc,&el)))
        {
            if(NAV_STATUS_OK != (status = NAV_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)el,DOMStr("item"),&item_el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the item node failed. status: (0x%08x)",status));
            }
            else if  (NAV_STATUS_OK != (status = NAV_XML_SetAttribute((SYSTEMUTIL_XML_Node_t)item_el,DOMStr("id"),DOMStr(""))))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the item attribute failed. status: (0x%08x)",status));
            }
            else if (NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item_el,
                                                            DOMStr("title"),DOMStr("Booking1"),&el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the title element failed. status: (0x%08x)",status));
            }
            else if (NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item_el,
                                                            DOMStr("class"),DOMStr(rs_class),&el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the class element failed. status: (0x%08x)",status));
            }
            else if(rs_class != NAV_SRS_CONTENTID_CLASS_STR)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"rs_class != NAV_SRS_CONTENTID_CLASS_STR"));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item_el,
                                                                DOMStr("desiredPriority"),DOMStr("L1"),
                                                                &el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the desiredPriority element failed. status: (0x%08x)",status));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_SetAttribute((SYSTEMUTIL_XML_Node_t)el,DOMStr("type"),DOMStr("PREDEF"))))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the type attribute failed. status: (0x%08x)",status));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item_el,
                                                                DOMStr("desiredRecordQuality"),DOMStr("AUTO"),
                                                                &el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the desiredRecordQuality element failed. status: (0x%08x)",status));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_SetAttribute((SYSTEMUTIL_XML_Node_t)el,DOMStr("type"),DOMStr("DEFAULT"))))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the type attribute failed. status: (0x%08x)",status));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item_el,
                                                                DOMStr("matchingID"),machingID,
                                                                &el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the matchingID element failed. status: (0x%08x)",status));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_SetAttribute((SYSTEMUTIL_XML_Node_t)el,DOMStr("type"),DOMStr("nds.com_SID"))))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the type attribute failed. status: (0x%08x)",status));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item_el,
                                                                DOMStr("vx:X_NDSRecordTaskID"),xtv_progid,
                                                                &el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the vx:X_NDSRecordTaskID element failed. status: (0x%08x)",status));
            }
            else if(NAV_STATUS_OK != (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)item_el,
                                                                DOMStr("totalDesiredRecordTasks"),totalDesiredRecordTasks,
                                                                &el)))
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Add the totalDesiredRecordTasks element failed. status: (0x%08x)",status));
            }
            else if(NULL == (element_fragment = NAV_XML_ConvertDocToString(doc)))
            {
               NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_ConvertDocToString: failed "));
            }
            /*Destroy the document once the XML fragment for parts are created*/
            NAV_XML_DestroyDocument(doc);
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"CreateSRSDoc failed. status: (0x%08x)",status));
        }
    }

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"FormSRSElementArgument  status: (0x%08x)",status));

    return element_fragment;
}

static NAV_API_STATUS FrameCreateRSRequest(NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_UBYTE *element = NULL;
    NAV_UBYTE *action_request_xml = NULL;
    SYSTEMUTIL_XML_Element_t xml_element = NULL;

    NAV_LOG_DECLARE_FUNCTION("FrameCreateRSRequest");

    /*Copy the action name*/
    NAV_STRCPY(phdlr_info->action_name,NAV_UPNP_ACTION_CREATE_RECORD_SCHEDULE);

    if(NULL == (element =  FormSRSElementArgument(phdlr_info->p_action_req_details->request_params.request_data.create_rs_params.rs_parts)))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Forming SRS escaped xml document failed. "));
    }
    else if(NAV_STATUS_OK != (status = NAV_XML_CreateDocument(&(phdlr_info->xml_action_request))))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_CreateDocument failed. status: (0x%08x)",status));
    }
    else if(NAV_STATUS_OK != (status = NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)phdlr_info->xml_action_request,
                                                 DOMStr(phdlr_info->action_name),
                                                 DOMStr(NAV_XML_ATTR_NS_NAME_STR),
                                                 DOMStr(NAV_XML_ATTR_NS_SRS_VALUE_STR),
                                                 &xml_element)))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_AppendNewChildElementNS failed. status: (0x%08x)",status));
    }
    else if(NAV_STATUS_OK == (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)xml_element,
                                                           DOMStr("Elements"),
                                                           DOMStr(element),
                                                           &xml_element)))
    {
        /*For debug*/
        action_request_xml = NAV_XML_ConvertDocToString(phdlr_info->xml_action_request);
        if(action_request_xml)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Request XML Length: %d XML: \n%s",NAV_STRLEN(action_request_xml),action_request_xml));
            NAV_XML_FreeDOMString(action_request_xml);
        }

    }
    else
    {
        /* destroy document when status is not ok*/
        NAV_XML_DestroyDocument(phdlr_info->xml_action_request);
    }


    if(element != NULL)
    {
        /*Free the element string memory*/
        NAV_XML_FreeDOMString(element);
    }

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"FrameCreateRSRequest  status: (0x%08x)",status));
    return status;
}

static void DestroyActionRequestParams(NAV_SRS_ACTION_REQUEST_DETAILS *action_req_params)
{
    if(action_req_params->parameter_bag != PARAMBAG_INVALID_HANDLE)
    {
        PARAMBAG_API_ParameterBagDestroy(action_req_params->parameter_bag);
    }

    switch(action_req_params->request_params.request_type)
    {
        case NAV_SRS_CREATE_RECORD_SCHEDULE:
            DestroyRSParts(action_req_params->request_params.request_data.create_rs_params.rs_parts);
            break;
        case NAV_SRS_DELETE_RECORD_SCHEDULE:
            DestroyDeleteRSParams(action_req_params->request_params.request_data.delete_rs_params.del_rs_params);
            break;
    }
    NAV_PORT_free(action_req_params);
}

static void FreeResponseAndRequestParams(NAV_WRAPPER_ACTION_RESPONSE *action_response)
{
    NAV_SRS_ACTION_REQUEST_DETAILS *action_req_params = (NAV_SRS_ACTION_REQUEST_DETAILS *)action_response->cookie;

    /*Destroy the action result document*/
    NAV_XML_DestroyDocument(action_response->ActionResult);

    /*Free up the pResponse payload memory*/
    NAV_PORT_free(action_response);

    /*Free the memory used for params to create the record schedule*/
    DestroyActionRequestParams(action_req_params);
}

static NAV_API_STATUS ProcessCreateRSResponse(NAV_INT_PAYLOAD_TYPE type,void* pHandler_param,void *ret_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_WRAPPER_ACTION_RESPONSE *action_response = (NAV_WRAPPER_ACTION_RESPONSE *)pHandler_param;
    NAV_SRS_ACTION_REQUEST_DETAILS *action_req_params = (NAV_SRS_ACTION_REQUEST_DETAILS *)action_response->cookie;
    NAV_UBYTE *rec_sched_id = NULL;
    NAV_CREATE_REC_SCHED_RESPONSE response;
    NAV_CREATE_REC_SCHED_RESPONSE *pResponse = NULL;

    NAV_LOG_DECLARE_FUNCTION("ProcessCreateRSResponse");

    memset(&response,0x0,sizeof(response));

    if((action_response->ret_status == SSM_UPNP_STATUS_OK)&&(action_response->error_code == NAV_EC_SUCCESS))
    {
            rec_sched_id = NAV_DlnaUtil_GetFirstDocumentItem(action_response->ActionResult,(NAV_UBYTE *)"RecordScheduleID");
            if(rec_sched_id)
            {
                NAV_STRNCPY(response.rs_id,rec_sched_id,NAV_MAX_OBJ_ID_BUFF_LEN);
                NAV_FREE(rec_sched_id);
            }
            /*TODO: To parse rest of the CreateRecordSchedule response when needed*/
            pResponse = &response;
        }
    /*Notify the client with the details*/
    action_req_params->request_params.request_data.create_rs_params.callback(pResponse,action_response->error_code,action_req_params->user_ctx);

    /*Free the response and the request params stored in the response data structure*/
    FreeResponseAndRequestParams(action_response);

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"ProcessCreateRSResponse status: (0x%08x)",status));

    return status;
}

static NAV_BOOL MatchRequestResponseDeviceInfo(NAV_SRS_ACTION_REQUEST_DETAILS *action_req_params,
                                               NAV_OPERATION_HANDLE client_handle,
                                               NAV_OPERATION_HANDLE service_handle)
{
    NAV_PARTIAL_DEVICE_INFO *device_info = NULL;
    NAV_BOOL device_response_matched = FALSE;

    NAV_LOG_DECLARE_FUNCTION("MatchRequestResponseDeviceInfo");

    if(NULL != (device_info = NAV_PORT_malloc(sizeof(NAV_PARTIAL_DEVICE_INFO))))
    {
        memset(device_info, 0, sizeof(NAV_PARTIAL_DEVICE_INFO));

        if(NAV_STATUS_OK == NAV_COMMON_GetAggParamFromParamBag(action_req_params->parameter_bag,
                                                    NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                                                    device_info))
        {
            /*Validate the client handle and the service handle and the rs_params*/
            if((device_info->srs_service_handle == service_handle) &&
               (device_info->upnp_wrap_client_handle == client_handle))
            {
                device_response_matched = TRUE;
            }
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_COMMON_GetAggParamFromParamBag Failed."));
        }

        NAV_PORT_free(device_info);
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));
    }

    return device_response_matched;
}

static void CreateRS_ResponseCb( NAV_OPERATION_HANDLE client_handle,NAV_OPERATION_HANDLE service_handle,
                                 NAV_ULONG cookie,SYSTEM_STATUS ret_status,
                                 int32_t error_code,const char* error_text,
                                 SYSTEMUTIL_XML_Document_t action_result)
{
    /*Cookie passed is the RS_Params which were passed as user tag*/
    NAV_SRS_ACTION_REQUEST_DETAILS *action_req_params = (NAV_SRS_ACTION_REQUEST_DETAILS *)cookie;
    NAV_WRAPPER_ACTION_RESPONSE *response = NULL;
    NAV_INT_PAYLOAD nav_task_payload = {0};
    OS_STATUS os_status = OS_FAILURE;

    NAV_LOG_DECLARE_FUNCTION("CreateRS_ResponseCb");


    if(action_req_params)
    {
        if(NAV_TRUE != MatchRequestResponseDeviceInfo(action_req_params,client_handle,service_handle))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Validate the client handle and the service handle has failed."));
        }
        else if(NULL != (response = NAV_PORT_malloc(sizeof(NAV_WRAPPER_ACTION_RESPONSE))))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"CreateRS_ResponseCb."));

            memset(response, 0, sizeof(NAV_WRAPPER_ACTION_RESPONSE));

            response->ActionResult = action_result;
            response->client_handle = client_handle;
            response->service_handle = service_handle;
            response->cookie = cookie;
            response->error_code = error_code;
            response->ret_status = ret_status;

            /*Post the response to Navigator Task*/
            nav_task_payload.type = NAV_CREATE_RECORD_SCHEDULE_ACTION_COMPLETE;
            nav_task_payload.pHandler_param = response;
            nav_task_payload.handler = ProcessCreateRSResponse;

            os_status = OSQEasyPost(&nav_task_payload,
                                    sizeof(NAV_INT_PAYLOAD),
                                    NAV_EV_QUEUE,
                                    OSGetTaskID(),
                                    NAV_TASK_ID,
                                    NAV_EV_NEW_WORK);

            if(os_status != OS_NO_ERR)
            {
                /*Message posting failed. Notify the action status to the client. As the message posting has failed,
                  the response details cannot be given*/
                action_req_params->request_params.request_data.create_rs_params.callback(NULL,NAV_EC_INTERNAL_ERROR,action_req_params->user_ctx);
                FreeResponseAndRequestParams(response);
            }
        }
        else
        {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));

                /* Memory allocation failed. Notify the action status to the client. As the message posting has failed,
                the response details cannot be given*/
                action_req_params->request_params.request_data.create_rs_params.callback(NULL,NAV_EC_INTERNAL_ERROR,action_req_params->user_ctx);

                /*Destroy the action result document*/
                NAV_XML_DestroyDocument(action_result);

                /*Free the memory used for params to create the record schedule*/
                DestroyActionRequestParams(action_req_params);
        }
    }

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"CreateRS_ResponseCb Exit"));

}

static NAV_API_STATUS InvokeSRSAction(NAV_SRS_ACTION_REQUEST_HANDLER * phdlr_info,ActionResponseCb resp_cb_func)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("InvokeSRSAction");

    phdlr_info->action_status = NAV_WRAPPER_InvokeAction(phdlr_info->pdevice_info->upnp_wrap_client_handle,
                                             phdlr_info->pdevice_info->srs_service_handle,
                                             (NAV_ULONG)phdlr_info->p_action_req_details,
                                             (const char *)phdlr_info->action_name,
                                             phdlr_info->xml_action_request,
                                             (SSM_UPNP_Client_Action_cb)resp_cb_func);

    if( NAV_EC_SUCCESS == phdlr_info->action_status)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Successfully initiated %s Action...",phdlr_info->action_name));
        nav_status = NAV_STATUS_OK;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"UPNP Invoke action failed [%d], Action: %s",phdlr_info->action_status,
                                                                                             phdlr_info->action_name));
    }
    return nav_status;
}

static NAV_API_STATUS FrameAndInvokeSRSAction(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,
                                              NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_LOG_DECLARE_FUNCTION("FrameAndInvokeSRSAction");
    NAV_SRS_REQUEST_RESPONSE_UTIL_FUNCS *frame_respcb_fptrs = NULL;

    frame_respcb_fptrs = &(Request_Response_Util_FuncPtrs[req_params->request_params.request_type]);

    if(frame_respcb_fptrs->frame_xml_func(phdlr_info) == NAV_STATUS_OK)
    {
        nav_status = InvokeSRSAction(phdlr_info,frame_respcb_fptrs->action_response_cb);
    }
    else
    {
        NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Failed to frame %s request",phdlr_info->action_name));
    }
    return nav_status;
}



static NAV_API_STATUS ProcessDeleteRSResponse(NAV_INT_PAYLOAD_TYPE type,void* pHandler_param,void *ret_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_WRAPPER_ACTION_RESPONSE *action_response = (NAV_WRAPPER_ACTION_RESPONSE *)pHandler_param;
    NAV_SRS_ACTION_REQUEST_DETAILS *action_req_params = (NAV_SRS_ACTION_REQUEST_DETAILS *)action_response->cookie;

    NAV_LOG_DECLARE_FUNCTION("ProcessDeleteRSResponse");

    if((action_response->ret_status == SSM_UPNP_STATUS_OK)&&(action_response->error_code == NAV_EC_SUCCESS))
    {
        status = NAV_STATUS_OK;
    }
    /*Notify the client with the details*/
    action_req_params->request_params.request_data.delete_rs_params.callback(action_response->error_code,action_req_params->user_ctx);

    /*Free the response and the request params stored in the response data structure*/
    FreeResponseAndRequestParams(action_response);

    return status;
}


static void DeleteRS_ResponseCb( NAV_OPERATION_HANDLE client_handle,
                                  NAV_OPERATION_HANDLE service_handle,
                                  NAV_ULONG cookie,
                                  SYSTEM_STATUS ret_status,
                                  int32_t error_code,
                                  const char* error_text,
                                  SYSTEMUTIL_XML_Document_t action_result)
{
    /*Cookie passed is the RS_Params which were passed as user tag*/
    NAV_SRS_ACTION_REQUEST_DETAILS *action_req_params = (NAV_SRS_ACTION_REQUEST_DETAILS *)cookie;
    NAV_WRAPPER_ACTION_RESPONSE *response = NULL;
    NAV_INT_PAYLOAD nav_task_payload = {0};
    OS_STATUS os_status = OS_FAILURE;

    NAV_LOG_DECLARE_FUNCTION("DeleteRS_ResponseCb");


    if(action_req_params)
    {
        if(NAV_TRUE != MatchRequestResponseDeviceInfo(action_req_params,client_handle,service_handle))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Validate the client handle and the service handle has failed."));
        }
        else if(NULL != (response = NAV_PORT_malloc(sizeof(NAV_WRAPPER_ACTION_RESPONSE))))
        {
            memset(response, 0, sizeof(NAV_WRAPPER_ACTION_RESPONSE));

            response->ActionResult = action_result;
            response->client_handle = client_handle;
            response->service_handle = service_handle;
            response->cookie = cookie;
            response->error_code = error_code;
            response->ret_status = ret_status;

            /*Post the response to Navigator Task*/
            nav_task_payload.type = NAV_DELETE_RECORD_SCHEDULE_ACTION_COMPLETE;
            nav_task_payload.pHandler_param = response;
            nav_task_payload.handler = ProcessDeleteRSResponse;

            os_status = OSQEasyPost(&nav_task_payload,
                                    sizeof(NAV_INT_PAYLOAD),
                                    NAV_EV_QUEUE,
                                    OSGetTaskID(),
                                    NAV_TASK_ID,
                                    NAV_EV_NEW_WORK);
            if(os_status != OS_NO_ERR)
            {
                /*Message posting failed. Notify the action status to the client. As the message posting has failed,
                  the response details cannot be given*/
                action_req_params->request_params.request_data.delete_rs_params.callback(error_code,action_req_params->user_ctx);
                FreeResponseAndRequestParams(response);
            }
        }
        else
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));

            /* Memory allocation failed. Notify the action status to the client. As the message posting has failed,
            the response details cannot be given*/
            action_req_params->request_params.request_data.create_rs_params.callback(NULL,error_code,action_req_params->user_ctx);

            /*Destroy the action result document*/
            NAV_XML_DestroyDocument(action_result);

            /*Free the memory used for params to create the record schedule*/
            DestroyActionRequestParams(action_req_params);
        }

    }
    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"DeleteRS_ResponseCb Exit"));
}

static NAV_API_STATUS FrameDeleteRSRequest(NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_UBYTE *action_request_xml = NULL;
    SYSTEMUTIL_XML_Element_t xml_element = NULL;
    NAV_DELETE_RS_PARAMS *del_rs_params = phdlr_info->p_action_req_details->request_params.request_data.delete_rs_params.del_rs_params;

    NAV_LOG_DECLARE_FUNCTION("FrameDeleteRSRequest");

    /*Copy the action name*/
    NAV_STRCPY(phdlr_info->action_name,NAV_UPNP_ACTION_DELETE_RECORD_SCHEDULE);

    if(NAV_STATUS_OK != (status = NAV_XML_CreateDocument(&(phdlr_info->xml_action_request))))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_CreateDocument failed. status: (0x%08x)",status));
    }
    else if(NAV_STATUS_OK != (status = NAV_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)phdlr_info->xml_action_request,
                                                 DOMStr(phdlr_info->action_name),
                                                 DOMStr(NAV_XML_ATTR_NS_NAME_STR),
                                                 DOMStr(NAV_XML_ATTR_NS_SRS_VALUE_STR),
                                                 &xml_element)))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_XML_AppendNewChildElementNS failed. status: (0x%08x)",status));
    }
    else if(NAV_STATUS_OK == (status = NAV_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)xml_element,
                                                           DOMStr("RecordScheduleID"),
                                                           DOMStr(del_rs_params->rs_id),
                                                           &xml_element)))
    {
        /*For debug*/
        action_request_xml = NAV_XML_ConvertDocToString(phdlr_info->xml_action_request);
        if(action_request_xml)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Request XML Length: %d XML: \n%s",NAV_STRLEN(action_request_xml),action_request_xml));
            NAV_XML_FreeDOMString(action_request_xml);
        }
    }
    else
    {
        /* destroy document when status is not ok*/
        NAV_XML_DestroyDocument(phdlr_info->xml_action_request);
    }

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"FrameDeleteRSRequest  status: (0x%08x)",status));
    return status;
}

static NAV_API_STATUS IsActionHandlingAllowed(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,
                                              NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    NAV_BOOL loop_cond = NAV_FALSE;

    NAV_LOG_DECLARE_FUNCTION("IsActionHandlingAllowed");
    do
    {
        if(NAV_IsNavigationAllowed() != NAV_TRUE)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"%s is not allowed",req_params->request_params.request_type));
            break;
        }
        if(NAV_IsClientRegistered(phdlr_info->pdevice_info) != NAV_TRUE)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Navigator Client is not registered"));
            break;
        }
        nav_status = NAV_STATUS_OK;
    }while(loop_cond);

    return nav_status;
}


static NAV_API_STATUS GetPartialDeviceInfo(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,
                                           NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    nav_status = NAV_COMMON_GetAggParamFromParamBag(req_params->parameter_bag,
                                                    NAV_PARAM_TYPE_BROWSE_SEARCH_DEVICE_INFO,
                                                    phdlr_info->pdevice_info);
    return nav_status;
}


static NAV_API_STATUS GetAcceptLanguageInfo(NAV_SRS_ACTION_REQUEST_DETAILS *req_params,
                                            NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_NOT_OK;
    PARAMBAG_API_STATUS pbag_status = PARAMBAG_STATUS_NOT_OK;
    PARAMBAG_BAG_PARAMETER param_acpt_lang;
    NAV_LOG_DECLARE_FUNCTION("NAV_BROWSEMGR_GetAcceptLanguageInfo");

    param_acpt_lang.type = (PARAMBAG_PARAM_TYPE)NAV_PARAM_TYPE_GENERIC_ACCEPT_LANUAGE;
    param_acpt_lang.data_type = PARAMBAG_PARAM_DATATYPE_STRING;
    param_acpt_lang.data.string_data.string = phdlr_info->paccept_lang;

    pbag_status = PARAMBAG_API_GetParameter(req_params->parameter_bag, &param_acpt_lang, 1);
    if((PARAMBAG_STATUS_OK == pbag_status)&&(PARAMBAG_PARAMETER_VALID == param_acpt_lang.validity))
    {
        nav_status = NAV_STATUS_OK;
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Parambag Fetching failed: %d", pbag_status));
    }
    return nav_status;
}

static NAV_API_STATUS GetActionHandlerGenericInfo(NAV_SRS_ACTION_REQUEST_DETAILS *request_params,
                                                  NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info)
{
    NAV_API_STATUS nav_status = NAV_STATUS_OK;
    NAV_UBYTE l_count = 0;
    NAV_LOG_DECLARE_FUNCTION("GetActionHandlerGenericInfo");

    while((NAV_FP_GetActionHdlrGenericParamInfo[l_count] != NULL) && (NAV_STATUS_OK == nav_status))
    {
        nav_status = NAV_FP_GetActionHdlrGenericParamInfo[l_count](request_params, phdlr_info);
        l_count++;
    }
    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status: %d [%d]", nav_status, l_count));
    return nav_status;
}


/******************************************************************************
 *
 *  Function Name :
 *
 ******************************************************************************/
/*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return
 *
 ******************************************************************************/
static void DestroySRSRequestHandlerInfo(NAV_SRS_ACTION_REQUEST_HANDLER * paction_hdlr_info)
{
    if(NULL != paction_hdlr_info)
    {
        if(NULL != paction_hdlr_info->pdevice_info)
        {
            NAV_PORT_free(paction_hdlr_info->pdevice_info);
        }

        if(NULL != paction_hdlr_info->paccept_lang)
        {
            NAV_PORT_free(paction_hdlr_info->paccept_lang);
        }
        NAV_PORT_free(paction_hdlr_info);
    }
}

static void NotifyActionHandlerStatus(NAV_SRS_ACTION_REQUEST_DETAILS *p_req_params)
{
    NAV_INT32 action_status = NAV_EC_CANCELED;

    if(p_req_params->request_params.request_type == NAV_SRS_CREATE_RECORD_SCHEDULE)
    {
        p_req_params->request_params.request_data.create_rs_params.callback(NULL,action_status,p_req_params->user_ctx);
    }
    else if(p_req_params->request_params.request_type == NAV_SRS_DELETE_RECORD_SCHEDULE)
    {
        p_req_params->request_params.request_data.delete_rs_params.callback(action_status,p_req_params->user_ctx);
    }
}

static NAV_API_STATUS CreateSRSRequestHandler(NAV_INT_PAYLOAD_TYPE type, void *pParam, void *ret_handle)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_SRS_ACTION_REQUEST_HANDLER *paction_hdlr_info = NULL;
    NAV_SRS_ACTION_REQUEST_DETAILS *req_params = (NAV_SRS_ACTION_REQUEST_DETAILS *)pParam;
    NAV_UBYTE l_index = 0;

    NAV_LOG_DECLARE_FUNCTION("CreateSRSRequestHandler");
    NAV_LOG_ENTRY();

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"CreateSRSRequestHandler called"));

    status = AllocateMemoryForHdlr(&paction_hdlr_info);
    if(status == NAV_STATUS_OK)
    {
        paction_hdlr_info->p_action_req_details = req_params;
    }

    while((NAV_FP_ActionRequestHandling[l_index] != NULL) && (NAV_STATUS_OK == status))
    {
        status = NAV_FP_ActionRequestHandling[l_index](req_params,paction_hdlr_info);
        l_index++;
    }

    if(NAV_STATUS_OK != status)
    {
        /*Error happened while processing the request. So call the client callback from here itself*/
        NotifyActionHandlerStatus(req_params);
        
        if (paction_hdlr_info->xml_action_request != NULL)
            NAV_XML_DestroyDocument(paction_hdlr_info->xml_action_request);
        
        /*Free the memory used for params to create the record schedule*/
        DestroyActionRequestParams(req_params);
    }

    DestroySRSRequestHandlerInfo(paction_hdlr_info);

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Return Status:%d",status));
    NAV_LOG_EXIT();
    return status;
}

static NAV_API_STATUS ProcessCreateRecordSchedule(PARAMBAG_PARAMETER_BAG param_bag,
                                                  NAV_CREATE_RS_PARTS *rs_parts,
                                                  NAV_CreateRecordScheduleCb CallBackFn,
                                                  NAV_USER_COOKIE user_ctx)
{
    OS_STATUS os_status = OS_FAILURE;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_SRS_ACTION_REQUEST_DETAILS *event_payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload={0};

    NAV_LOG_DECLARE_FUNCTION("ProcessCreateRecordSchedule");

    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    if(NULL != (event_payload = NAV_PORT_malloc(sizeof(NAV_SRS_ACTION_REQUEST_DETAILS))))
    {
        memset(event_payload, 0, sizeof(NAV_SRS_ACTION_REQUEST_DETAILS));

        event_payload->parameter_bag = param_bag;
        event_payload->user_ctx = user_ctx;
        event_payload->request_params.request_type = NAV_SRS_CREATE_RECORD_SCHEDULE;
        event_payload->request_params.request_data.create_rs_params.rs_parts = rs_parts;
        event_payload->request_params.request_data.create_rs_params.callback = CallBackFn;

        nav_task_payload.type = NAV_INT_PAYLOAD_TYPE_HANDLE_SRS_REQUEST;
        nav_task_payload.pHandler_param = (void *)event_payload;
        nav_task_payload.handler = CreateSRSRequestHandler;

        os_status = OSQEasyPost(&nav_task_payload, sizeof(NAV_INT_PAYLOAD),
                                NAV_EV_QUEUE, OSGetTaskID(),NAV_TASK_ID, NAV_EV_NEW_WORK);
        if(OS_NO_ERR == os_status)
        {
            status = NAV_STATUS_ASYNC;
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Message posted to NAV task For Creating RS"));
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Posting Event NAV_INT_PAYLOAD_TYPE_HANDLE_SRS_REQUEST failed (OS status: %d)",
                        os_status));
            NAV_PORT_free(event_payload);
        }

    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));
    }

    return status;
}

static NAV_API_STATUS ProcessDeleteRecordSchedule(PARAMBAG_PARAMETER_BAG param_bag,
                                                  NAV_DELETE_RS_PARAMS *del_rs_params,
                                                  NAV_DeleteRecordScheduleCb CallBackFn,
                                                  NAV_USER_COOKIE user_ctx)
{
    OS_STATUS os_status = OS_FAILURE;
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    NAV_SRS_ACTION_REQUEST_DETAILS *event_payload = NULL;
    NAV_INT_PAYLOAD nav_task_payload = {0};

    NAV_LOG_DECLARE_FUNCTION("ProcessDeleteRecordSchedule");

    memset(&nav_task_payload, 0, sizeof(NAV_INT_PAYLOAD));

    if(NULL != (event_payload = NAV_PORT_malloc(sizeof(NAV_SRS_ACTION_REQUEST_DETAILS))))
    {
        memset(event_payload, 0, sizeof(NAV_SRS_ACTION_REQUEST_DETAILS));

        event_payload->parameter_bag = param_bag;
        event_payload->user_ctx = user_ctx;
        event_payload->request_params.request_type = NAV_SRS_DELETE_RECORD_SCHEDULE;
        event_payload->request_params.request_data.delete_rs_params.del_rs_params = del_rs_params;
        event_payload->request_params.request_data.delete_rs_params.callback = CallBackFn;

        nav_task_payload.type = NAV_INT_PAYLOAD_TYPE_HANDLE_SRS_REQUEST;
        nav_task_payload.pHandler_param = (void *)event_payload;
        nav_task_payload.handler = CreateSRSRequestHandler;

        os_status = OSQEasyPost(&nav_task_payload, sizeof(NAV_INT_PAYLOAD),
                                NAV_EV_QUEUE, OSGetTaskID(),NAV_TASK_ID, NAV_EV_NEW_WORK);
        if(OS_NO_ERR == os_status)
        {
            status = NAV_STATUS_ASYNC;
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Message posted to NAV task For DeleteRS"));
        }
        else
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                        "Posting Event NAV_INT_PAYLOAD_TYPE_HANDLE_SRS_REQUEST failed (OS status: %d)",
                        os_status));
            NAV_PORT_free(event_payload);
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"memory allocation failed."));
    }

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"ProcessDeleteRecordSchedule  status: (0x%08x)",status));

    return status;
}

NAV_API_STATUS NAV_DeleteRecordSchedule(PARAMBAG_PARAMETER_BAG src_param_bag,
                                        NAV_DELETE_RS_PARAMS *del_rs_params,
                                        NAV_DeleteRecordScheduleCb CallBackFn,
                                        NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG dst_param_bag = PARAMBAG_INVALID_HANDLE;
    NAV_DELETE_RS_PARAMS *dst_del_rs_params = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_DeleteRecordSchedule");

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Entry"));

    if(ValidateDeleteRSParams(del_rs_params) == NAV_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Delete RS Params are valid"));
        /*Copy the server device info from the caller*/
        PARAMBAG_API_CopyParamBag(&dst_param_bag,src_param_bag);
        if(dst_param_bag != PARAMBAG_INVALID_HANDLE)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Destination Parambag created"));
            dst_del_rs_params = DuplicateDeleteRSParams(del_rs_params);
            if(dst_del_rs_params != NULL)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Delete RS Params duplicated"));
                status = ProcessDeleteRecordSchedule(dst_param_bag,dst_del_rs_params,CallBackFn,user_ctx);
            }
        }

        if(status != NAV_STATUS_ASYNC)
        {
            if(dst_param_bag != PARAMBAG_INVALID_HANDLE)
            {
                PARAMBAG_API_ParameterBagDestroy(dst_param_bag);
            }
            if(dst_del_rs_params)
            {
                DestroyDeleteRSParams(dst_del_rs_params);
            }
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Delete RS Params are invalid"));
    }

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_DeleteRecordSchedule  status: (0x%08x)",status));
    return status;
}


NAV_API_STATUS NAV_CreateRecordSchedule(PARAMBAG_PARAMETER_BAG src_param_bag,
                                        NAV_CREATE_RS_PARTS *rs_parts,
                                        NAV_CreateRecordScheduleCb CallBackFn,
                                        NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS status = NAV_STATUS_NOT_OK;
    PARAMBAG_PARAMETER_BAG dst_param_bag = PARAMBAG_INVALID_HANDLE;
    NAV_CREATE_RS_PARTS *dst_rs_parts = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_CreateRecordSchedule");

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Entry"));

    if(Validate_RS_Parts(rs_parts) == NAV_STATUS_OK)
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"RS Parts are valid"));
        /*Copy the server device info from the caller*/
        PARAMBAG_API_CopyParamBag(&dst_param_bag,src_param_bag);
        if(dst_param_bag != PARAMBAG_INVALID_HANDLE)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"Destination Parambag created"));
            dst_rs_parts = DuplicateRSParts(rs_parts);
            if(dst_rs_parts != NULL)
            {
                NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"RS Parts duplicated"));
                status = ProcessCreateRecordSchedule(dst_param_bag,dst_rs_parts,CallBackFn,user_ctx);
            }
        }

        if(status != NAV_STATUS_ASYNC)
        {
            if(dst_param_bag != PARAMBAG_INVALID_HANDLE)
            {
                PARAMBAG_API_ParameterBagDestroy(dst_param_bag);
            }
            if(dst_rs_parts)
            {
                DestroyRSParts(dst_rs_parts);
            }
        }
    }
    else
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"RS Parts are invalid"));
    }

    NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,"NAV_CreateRecordSchedule  status: (0x%08x)",status));
    return status;
}

