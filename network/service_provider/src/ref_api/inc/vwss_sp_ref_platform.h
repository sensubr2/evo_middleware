/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Referemce API implementation
*  Task/Module Name    : SP REF PLATFORM
*  File Name           : vwss_sp_ref_platform.h
*  Author              : Anusha K
*  Originated          : 11-July-2017
*
*  Description         : This file provides the interfaces to interact
*                        with the REF PLATFORM module
*
******************************************************************************/


#ifndef __VWSS_SP_REF_PLATFORM_H__
#define __VWSS_SP_REF_PLATFORM_H__


#define REF_REQ_PATH_PLATFORM                      "/platform"
#define REF_PLATFORM                               "platform"
#define REF_PLATFORM_STORAGE                       "storage"
#define REF_PLATFORM_FACTORYRESET                  "factoryDefaults"
#define REF_PLATFORM_STORAGE_FORMAT                "format"
#define REF_PLATFORM_STORAGE_INTERNAL              "internal"
#define REF_PLATFORM_STORAGE_EXTERNAL              "external"
#define JSON_REF_PLATFORM_STORAGETYPE              "storageType"

typedef enum _SP_REF_PLATFORM_REQUEST_TYPE_
{
    REF_PLATFORM_REQ_TYPE_INVALID = 0x0,
    REF_PLATFORM_REQ_TYPE_STORAGE_FORMAT = 0x101,
    REF_PLATFORM_REQ_TYPE_FACTORYRESET = 0x202,
    REF_PLATFORM_REQ_TYPE_LAST_VALUE = 0xFFFF /*change if required.*/
}SP_REF_PLATFORM_REQUEST_TYPE;


typedef enum _SP_REF_PLATFORM_RESPONSE_RETURN_TYPE_
{
    REF_PLATFORM_RESPONSE_RETURN_TYPE_INVALID,
    REF_PLATFORM_RESPONSE_RETURN_TYPE_SYNC,
    REF_PLATFORM_RESPONSE_RETURN_TYPE_ASYNC
} SP_REF_PLATFORM_RESPONSE_RETURN_TYPE;


typedef struct _SP_REF_PLATFORM_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS      *request_params;
    VWS_JSON_Context_t          json_resp;
    SP_REF_PLATFORM_REQUEST_TYPE         ref_platform_req_type;
    CONTEXT_ID                  context_id;
    SYSTEM_STATUS               status;
    SP_REF_PLATFORM_RESPONSE_RETURN_TYPE resp_ret_type;
    UBYTE                       storage_type[VWS_TEMP_STRING_LENGTH_32B];/* payload param*/
    UBYTE                       task_type[MAX_STRING_LENG];
} SP_REF_PLATFORM_CONTEXT;


/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Platform_ProcessRequest
 *****************************************************************************/
 /*!
 *  \brief          An interface to process '/platform/' pattern requests.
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

SYSTEM_STATUS VWSS_SP_Ref_Platform_ProcessRequest(VWSS_SP_REQUEST_PARAMS *request_params);


/******************************************************************************
 *  Function Name : VWSS_SP_Ref_Platform_ExecReqAndFrameJSONResp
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

SYSTEM_STATUS VWSS_SP_Ref_Platform_ExecReqAndFrameJSONResp(SP_REF_PLATFORM_CONTEXT *ctx);

#endif
