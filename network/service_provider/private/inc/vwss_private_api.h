/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
*  Project Name                 : Service Provider private interface APIs implementation for IPC specific
*  Task/Module Name             : SP REF 
*  File Name                    : vwss_private.h
*  Author                       : Senthil Madhavan
*  Originated                   : 20-Feb-2018
*
*  Description                  : This file provides the interfaces to interact with the REF IPC specific apis
*
******************************************************************************/

#ifndef __VWSS_SP_REF_PRIVATE_H__
#define __VWSS_SP_REF_PRIVATE_H__

#include "vwss_sp_common.h"

/*Common private component defines */
#define REF_REQ_PATH_PRIVATE                                   "/private"
#define REF_PRIVATE                                            "private"
#define REF_PRIVATE_TIME                                       "time"
#define REF_PRIVATE_DB_DIRECTORY_NAME                          "dbdirname"
#define JSON_REF_PRIVATE_TIME_COMPONENT                        "datetimeinfo"
#define JSON_REF_PRIVATE_TIME_MJD                              "mjd"
#define JSON_REF_PRIVATE_TIME_SECONDS                          "seconds"
#define JSON_REF_PRIVATE_TIME_LOCAL_OFFSET                     "localoffset"

#define JSON_REF_PRIVATE_DIR_NAMES_COMPONENT                  "dirnames"
#define JSON_REF_PRIVATE_DIR_DB                               "dirdb"
#define JSON_REF_PRIVATE_RMD_ENC_DIR_DB                       "rmdencdirdb"

#define VALIDATE_IN_PARAMS(request_params)    \
       (request_params == NULL || \
        request_params->response_callback == NULL || \
        request_params->path == NULL || (!request_params->path_length) || \
        strlen((const char*)request_params->method) == 0 )

#define REF_IS_PARAM_PRESENT(src_param, in_param, src_param_len, indicator) \
    (src_param_len == strlen(in_param) \
        && ERR_IS_OK(strncmp_s((const char *)in_param, strlen(in_param), (const char *)src_param, src_param_len, &indicator)) \
        && !indicator)

typedef enum _SP_REF_PRIVATE_REQUEST_TYPE_
{
    SP_REF_PRIVATE_REQ_TYPE_INVALID = 0,
    SP_REF_PRIVATE_REQ_TYPE_DATE_AND_TIME,
    SP_REF_PRIVATE_REQ_TYPE_DB_DIRECTORY_NAME,
    SP_REF_PRIVATE_REQ_TYPE_LAST_VALUE /*!< Last value, undefined value. */
} SP_REF_PRIVATE_REQUEST_TYPE;


typedef struct _SP_REF_PRIVATE_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS            *request_params;
    VWS_JSON_Context_t                json_resp;
    SP_REF_PRIVATE_REQUEST_TYPE       request_type;
    UBYTE                             device_id[MAX_DEVICE_LENGTH];
    SYSTEM_STATUS                     status;
} SP_REF_PRIVATE_CONTEXT;

SYSTEM_STATUS VWSS_SP_Ref_Private_ProcessRequest(
            VWSS_SP_REQUEST_PARAMS *request_params);
SYSTEM_STATUS VWSS_SP_Ref_Private_ProcessDateAndTimeRequest(
            SP_REF_PRIVATE_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Ref_Private_ProcessDirectoryNames(
            SP_REF_PRIVATE_CONTEXT *ctx);

#endif /* __VWSS_SP_REF_PRIVATE_H__ */
