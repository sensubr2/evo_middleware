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
 *  Task/Module Name    : Navigator SRS Internal header file
 *  File Name           : navigator_srs_internal.h
 *  Author              : Abhijit Pal
 *  Originated          :
 *
 *  Description         : This contains the schedule recording service Internal defines, 
 *                        enums, structures and function prototype.
 *
 *                      :
 ******************************************************************************
 *  Last Modification  (Ref. PVCS for Modification History)
 *  -------------------------------------------------------
 *
 ******************************************************************************/


#ifndef NAVIGATOR_SRS_INTERNAL_H_INCLUDED

#define NAVIGATOR_SRS_INTERNAL_H_INCLUDED

#define NAV_ACTION_NAME_STR_LEN         (50)

typedef enum
{
    NAV_SRS_CREATE_RECORD_SCHEDULE,
    NAV_SRS_DELETE_RECORD_SCHEDULE,
}NAV_SRS_ACTION_REQUEST_TYPE;

typedef struct
{
    NAV_CREATE_RS_PARTS        *rs_parts;
    NAV_CreateRecordScheduleCb  callback;
}NAV_SRS_ACTION_CREATE_RS_PARAMS;

typedef struct
{
    NAV_DELETE_RS_PARAMS        *del_rs_params;
    NAV_DeleteRecordScheduleCb  callback;
}NAV_SRS_ACTION_DELETE_RS_PARAMS;

typedef struct _nav_srs_action_request_params_
{
    NAV_SRS_ACTION_REQUEST_TYPE request_type;
    union
    {
        NAV_SRS_ACTION_CREATE_RS_PARAMS create_rs_params;
        NAV_SRS_ACTION_DELETE_RS_PARAMS delete_rs_params;
    }request_data;
}NAV_SRS_ACTION_REQUEST_PARAMS;

/* Navigator internal payload action request */
typedef struct _nav_srs_action_request_details_
{
    PARAMBAG_PARAMETER_BAG          parameter_bag;
    NAV_SRS_ACTION_REQUEST_PARAMS   request_params;
    NAV_USER_COOKIE             user_ctx;
    NAV_ACTION_RESULT_FORMAT    result_type; /*ULive01723356*/
    /*This is to keep track of freeing up the memory of the RS params,
      in case the callback doesn't return after substantial amount of time*/
    NAV_ULONG                   request_time_id;
}NAV_SRS_ACTION_REQUEST_DETAILS;

typedef struct _nav_srs_action_request_handler_
{
    NAV_PARTIAL_DEVICE_INFO *pdevice_info;
    NAV_UBYTE * paccept_lang;
    NAV_SRS_ACTION_REQUEST_DETAILS *p_action_req_details;
    SYSTEMUTIL_XML_Document_t xml_action_request;
    NAV_BYTE action_name[NAV_ACTION_NAME_STR_LEN];
    NAV_INT32 action_status;
}NAV_SRS_ACTION_REQUEST_HANDLER;

typedef NAV_API_STATUS (*FrameActionXMLSRSRequest)(NAV_SRS_ACTION_REQUEST_HANDLER *phdlr_info);

typedef struct
{
    FrameActionXMLSRSRequest frame_xml_func;
    ActionResponseCb action_response_cb;
}NAV_SRS_REQUEST_RESPONSE_UTIL_FUNCS;

NAV_API_STATUS NAV_CreateRecordSchedule(PARAMBAG_PARAMETER_BAG src_param_bag,
                                        NAV_CREATE_RS_PARTS *rs_parts,
                                        NAV_CreateRecordScheduleCb CallBackFn,
                                        NAV_USER_COOKIE user_ctx);

NAV_API_STATUS NAV_DeleteRecordSchedule(PARAMBAG_PARAMETER_BAG src_param_bag,
                                        NAV_DELETE_RS_PARAMS *del_rs_params,
                                        NAV_DeleteRecordScheduleCb CallBackFn,
                                        NAV_USER_COOKIE user_ctx);


#endif  /* NAVIGATOR_SRS_INTERNAL_H_INCLUDED */

