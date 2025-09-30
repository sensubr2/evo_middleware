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
*  Project Name        : Service Provider test API implementation
*  Task/Module Name    : SP REF TEST
*  File Name           : vwss_sp_ref_test.h
*  Author              : Sathiyapriya
*  Originated          : 15-Sep-2017
*
*  Description         : This file provides the interfaces to interact
*                        with the REF TEST module
*
******************************************************************************/

#ifndef __VWSS_SP_REF_TEST_H__
#define __VWSS_SP_REF_TEST_H__

#include "vwss_sp_common.h"

/*Common test defines */
#define REF_REQ_PATH_TEST                               "/test"
#define REF_TEST                                        "test"
#define REF_TEST_MEMORY_PROFILE                         "memoryProfile"
#define REF_TEST_COMPONENT_NAME                         "componentname"

/*List of components under test*/
#define REF_TEST_COMPONENT_VWS                          "vws"
#define REF_TEST_COMPONENT_DP                           "dp"
#define REF_TEST_COMPONENT_CASM                         "casm"

/*Memory profile test related defines */
#define JSON_REF_TEST_MEMORY_PROFILE                    "memoryProfile"
#define JSON_REF_TEST_MEMORY_COMPONENT_VWS              "vws"
#define JSON_REF_TEST_MEMORY_COMPONENT_DP               "dp"
#define JSON_REF_TEST_MEMORY_FREE_SIZE                  "freeSize"
#define JSON_REF_TEST_MEMORY_ALLOCATED_SIZE             "allocatedSize"
#define JSON_REF_TEST_MEMORY_TOTAL_SIZE                 "totalSize"
#define JSON_REF_TEST_MEMORY_HEADER_SIZE                "headerSize"

/* Component test related defines */
#define REF_DEVICES_TEST_NAME_FIELD_NAME                "testname"
#define REF_DEVICES_DATA_FIELD_NAME                     "data"


#define VALIDATE_IN_PARAMS(request_params)    \
       (request_params == NULL || \
        request_params->response_callback == NULL || \
        request_params->path == NULL || (!request_params->path_length) || \
        strlen((const char*)request_params->method) == 0 )

#define REF_IS_PARAM_PRESENT(src_param, in_param, src_param_len, indicator) \
    (src_param_len == strlen(in_param) \
        && ERR_IS_OK(strncmp_s((const char *)in_param, strlen(in_param), (const char *)src_param, src_param_len, &indicator)) \
        && !indicator)

typedef enum _SP_REF_TEST_REQUEST_TYPE_
{
    SP_REF_TEST_REQ_TYPE_INVALID = 0,
    SP_REF_TEST_REQ_TYPE_MEMORY_PROFILE,
    SP_REF_TEST_REQ_TYPE_COMPONENT_TESTING,
    SP_REF_TEST_REQ_TYPE_LAST_VALUE /*!< Last value, undefined value. */
} SP_REF_TEST_REQUEST_TYPE;

typedef enum _SP_REF_TEST_MEMORY_PROFILE_
{
    REF_TEST_VWS_MEMORY_PROFILE                     = 0x00000001,
    REF_TEST_DP_MEMORY_PROFILE                      = 0x00000002,
    REF_TEST_ALL_MEMORY_PROFILE                     = 0x00000003,
    REF_TEST_UNKOWN_MEMORY_PROFILE
}SP_REF_TEST_MEMORY_PROFILE;

typedef struct _SP_REF_DEVICES_TEST_FW_PARAMS_
{
    UBYTE component_name [VWS_TEMP_STRING_LENGTH_32B];
    UBYTE testname       [VWS_TEMP_STRING_LENGTH_32B];
    UBYTE data           [VWS_TEMP_STRING_LENGTH_256B];
}SP_REF_TEST_FW_PARAMS;


typedef struct _SP_REF_TEST_CONTEXT_
{
    VWSS_SP_REQUEST_PARAMS      *request_params;
    VWS_JSON_Context_t          json_resp;
    SP_REF_TEST_REQUEST_TYPE    request_type;
    SP_REF_TEST_MEMORY_PROFILE  profile_type;
    SYSTEM_STATUS               status;
    union
    {
        SP_REF_TEST_FW_PARAMS   test_fw_params;
    }payload_params;
} SP_REF_TEST_CONTEXT;

SYSTEM_STATUS VWSS_SP_Ref_Test_ProcessRequest(
            VWSS_SP_REQUEST_PARAMS *request_params);
SYSTEM_STATUS VWSS_SP_Ref_Test_ProcessMemoryProfileRequest(
            SP_REF_TEST_CONTEXT *ctx);
SYSTEM_STATUS VWSS_SP_Ref_Test_ProcessCompTestRequest(
            SP_REF_TEST_CONTEXT *ctx);

#endif /* __VWSS_SP_REF_TEST_H__ */
