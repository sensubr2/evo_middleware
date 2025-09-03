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
 *  Task/Module Name    : Navigator CDS Internal header file
 *  File Name           : navigator_cds_internal.h
 *  Author              : Abhijit Pal
 *  Originated          :
 *
 *  Description         : This contains the cds Internal defines, 
 *                        enums, structures and function prototype.
 *
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/


#ifndef NAVIGATOR_CDS_INTERNAL_H_INCLUDED
#define NAVIGATOR_CDS_INTERNAL_H_INCLUDED

#define NAV_ACTION_NAME_STR_LEN         (50)

typedef enum
{
    NAV_CDS_DESTROY_OBJECT,
}NAV_CDS_ACTION_REQUEST_TYPE;

typedef struct
{
    NAV_DESTROY_OBJECT_PARAMS *params;
    NAV_DestroyObjectResponseCb callback;
}NAV_CDS_ACTION_DESTROY_OBJECT_PARAMS;

typedef struct _nav_cds_action_request_params_
{
    NAV_CDS_ACTION_REQUEST_TYPE request_type;
    union
    {
        NAV_CDS_ACTION_DESTROY_OBJECT_PARAMS destroy_object_params;
    }request_data;
}NAV_CDS_ACTION_REQUEST_PARAMS;

/* Navigator internal payload action request */
typedef struct _nav_cds_action_request_details_
{
    PARAMBAG_PARAMETER_BAG          parameter_bag;
    NAV_CDS_ACTION_REQUEST_PARAMS   request_params;
    NAV_USER_COOKIE             user_ctx;
    NAV_ACTION_RESULT_FORMAT    result_type; /*ULive01723356*/
    /*This is to keep track of freeing up the memory of the RS params,
      in case the callback doesn't return after substantial amount of time*/
    NAV_ULONG                   request_time_id;
}NAV_CDS_ACTION_REQUEST_DETAILS;

typedef struct _nav_cds_action_request_handler_
{
    NAV_PARTIAL_DEVICE_INFO *pdevice_info;
    NAV_UBYTE * paccept_lang;
    NAV_CDS_ACTION_REQUEST_DETAILS *p_action_req_details;
    SYSTEMUTIL_XML_Document_t xml_action_request;
    NAV_BYTE action_name[NAV_ACTION_NAME_STR_LEN];
    NAV_INT32 action_status;
}NAV_CDS_ACTION_REQUEST_HANDLER;

typedef NAV_API_STATUS (*FrameActionXMLCDSRequest)(NAV_CDS_ACTION_REQUEST_HANDLER *phdlr_info);

typedef struct
{
    FrameActionXMLCDSRequest frame_xml_func;
    ActionResponseCb action_response_cb;
}NAV_CDS_REQUEST_RESPONSE_UTIL_FUNCS;

NAV_API_STATUS NAV_DestroyObject(PARAMBAG_PARAMETER_BAG src_param_bag,
                                 NAV_DESTROY_OBJECT_PARAMS *destroy_obj_params,
                                 NAV_DestroyObjectResponseCb CallBackFn,
                                 NAV_USER_COOKIE user_ctx);


#endif  /* NAVIGATOR_CDS_INTERNAL_H_INCLUDED */

