/*****************************************************************************
*  Copyright (c) 2015       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Target message Services
*  Task/Module Name    : SP TMS
*  File Name           : vwss_sp_tms.h
*  Author              : Senthil Nathan D
*  Originated          : 21-July-2015
*
*  Description         : This file provides the interfaces to interact
*                        with the TMS module
*
******************************************************************************/
#ifndef __VWSS_SP_TMS_H__
#define __VWSS_SP_TMS_H__

#define TMS_PATH_TMS                    "/tms"

#define TMS_INTERNAL_ERROR_MSG              "internal server error"
#define TMS_INVALID_PARAM_MSG               "invalid parameter"
#define TMS_MANDATORY_PARAM_MSG             "mandatory parameter missing"
#define TMS_DATA_UNAVAILABLE_MSG            "data unavailable"

#define TMS_HOST_ID                       "hostId"

#define JSON_STRING_ERROR                   "error"
#define JSON_STRING_CODE                    "code"
#define JSON_STRING_MESSAGE                 "message"
#define JSON_STRING_JID                		"jid"
#define JSON_STRING_PASSWORD                "password"

#define TMS_PATH_OTT_REGISTRATION           "/ott/registration"


typedef enum _SP_TMS_REQUEST_TYPE_
{
    TMS_REQ_TYPE_INVALID,
    TMS_REQ_TYPE_OTT_REGISTRATION = 0x101,
    TMS_REQ_TYPE_LAST_VALUE
} SP_TMS_REQUEST_TYPE;


typedef struct _SP_TMS_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS      *request_params;
    VWS_JSON_Context_t          json_resp;
    SP_TMS_REQUEST_TYPE         tms_req_type;
    SYSTEM_STATUS               status;
    UBYTE                       device_id[MAX_DEVICE_LENGTH];
    UBYTE                       error_param[MAX_ERR_LENGTH];
    USHORT host_ID;
} SP_TMS_CONTEXT;


/******************************************************************************
 *  Function Name : VWSS_SP_TMS_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_TMS_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : VWSS_SP_TMS_ExecReqAndFrameJSONResp
 *****************************************************************************/
 /*!
 *  \brief          An interface to process request.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *  \pre            SP should be initialized.
 *
 *  \post           The success/failure sent as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_SP_TMS_ExecReqAndFrameJSONResp(SP_TMS_CONTEXT *ctx);


#endif /* __VWSS_SP_TMS_H__ */

