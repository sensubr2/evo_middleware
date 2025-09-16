/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PPSC
*  File Name         : ppsc_mock.c
*  Author            : Rajendrak
*  Originated        :
*
*  Description       : Mocking HTTP communication with PPS server
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
/*Includes*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "memman.h"
#include "diag_log.h"
#include "systemutil_ctx.h"
#include "systemutil_dlist.h"
#include "systemutil_json.h"
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "http_api.h"
#include "http_api_async.h"
#include "ppsc_api.h"
#include "ppsc_int.h"
#include "ppsc_task.h"
#include "ppsc_http.h"
#include "ppsc_store.h"
#include "ppsc_init.h"

extern SYSTEMUTIL_CTX_Context g_ppsc_sysutil_context;

typedef size_t (*HTTP_API_WriteNotificationCB_t) (  const char *buffer,
                                                    size_t size,
                                                    size_t nitems,
                                                    void *outstream);

/* Simulate PPSC error codes. Manually tested by booking */
SYSTEM_STATUS
MOCK_HTTP_API_ASYNC_Perform( HTTP_API_ASYNC_Handle_t *queueHandle,
                             HTTP_API_Handle_t *sessionHandle,
                             HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                             void *userData,
                             void *httpAsyncWriteCB);


SYSTEM_STATUS MOCK_HTTP_API_GetInfo(uint8_t             **body_buffer,
                                    uint32_t            *http_code_info);


/****************************** External Function *****************************/
SYSTEM_STATUS
MOCK_HTTP_API_ASYNC_Perform( HTTP_API_ASYNC_Handle_t *queueHandle,
                             HTTP_API_Handle_t *sessionHandle,
                             HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                             void *userData,
                             void *httpAsyncWriteCB)
{
    static UBYTE error_count = 0;
    char *data[] = {
                        "{\"code\":\"PPS.500.001.000\",\"message\":\"Internal Server Error\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.501.001.000\",\"message\":\"Not Implemented\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.503.001.000\",\"message\":\"Service Unavailable\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.400.001.000\",\"message\":\"Bad Request\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.001.000\",\"message\":\"Not Authorized\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.001.001\",\"message\":\"Booking Not Authorized\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.001.002\",\"message\":\"Recording Not Authorized\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.001.003\",\"message\":\"Channel Not Authorized\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.001.004\",\"message\":\"Disc Space Conflict Detected\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.001.005\",\"message\":\"Tuner Conflict Detected\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.002.001\",\"message\":\"PVR Conflicts\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.003.000\",\"message\":\"Privacy Check Failed\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.004.000\",\"message\":\"Forbidden\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.005.000\",\"message\":\"Resource Already Exist\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.403.006.000\",\"message\":\"CDS object id Does Not Exist\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.404.001.000\",\"message\":\"Resource Does Not Exist\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.406.001.000\",\"message\":\"Accept Header must contain\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.601.001.000\",\"message\":\"Transaction Timed out\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}",
                        "{\"code\":\"PPS.701.001.000\",\"message\":\"Missing Metadata\",\"flowContext\":\"557143A5E4B0B188079E8EB1\"}"
                    };

    PPSC_FN_ENTRY("MOCK_HTTP_API_ASYNC_Perform");

    /* Notify error PPSC_HttpHeaderCB, PPSC_HttpWriteCB & PPSC_HttpAsyncNotificationCB */

    /* Header Format : Not Mandatory
    * HTTP/1.1 403 Forbidden
    * Date: Fri, 05 Jun 2015 06:37:29 GMT
    * FLOW_CONTEXT: 557143A9E4B0B188079E8EB3
    * Content-Type: application/json
    * Content-Length: 102
    * Server: Jetty(9.2.4.v20141103)
    */

    /* {"code":"PPS.403.001.003","message":"Channel Not Authorized","flowContext":"557143A5E4B0B188079E8EB1"} */
    if (strlen(data[error_count]) == ((HTTP_API_WriteNotificationCB_t)httpAsyncWriteCB)(
                                        (const char *)data[error_count],
                                        (size_t)strlen(data[error_count]), 1,
                                        userData))
    {
        PPSC_DBG_INFO(("All data processed data[%s] error_count[%u]",
            data[error_count], error_count));
    }

    httpAsyncCB(sessionHandle, HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK, userData);

    error_count++;

    if ((sizeof(data)/sizeof(UBYTE *)) <= error_count)
        error_count = 0;

    PPSC_FN_EXIT(HTTP_API_E_OK);
    return HTTP_API_E_OK;
}

/* Exclude function with variable number of arguments (due to open source) from lint checking */
SYSTEM_STATUS MOCK_HTTP_API_GetInfo(uint8_t             **body_buffer,
                                    uint32_t            *http_code_info)
{
    SYSTEMUTIL_JSON_Item    error_obj = NULL;
    SYSTEMUTIL_JSON_Item    code_item = NULL;
    uint8_t                 *code_str = NULL;
    uint16_t                http_code = 500;/* MOCK - PPSC_HTTP_CODE_INTERNAL_SERVER_ERROR */
    uint16_t                error_code = 0;
    uint16_t                sub_error_code = 0;
    uint8_t                 *buffer = *body_buffer;

    PPSC_FN_ENTRY("MOCK_HTTP_API_GetInfo");

    /* Parsing the PPS Error JSON response */
    error_obj = SYSTEMUTIL_JSON_Parse((const char *)buffer, g_ppsc_sysutil_context);

    if (NULL != error_obj)
    {
        code_item = SYSTEMUTIL_JSON_Object_GetItem(error_obj, "code");

        if (NULL != code_item)
        {
            code_str = (uint8_t *)SYSTEMUTIL_JSON_Item_GetString(code_item);

            if (NULL != code_str)
            {
                sscanf((char *)code_str, "PPS.%hu.%hu.%hu",
                                                &http_code,
                                                &error_code,
                                                &sub_error_code);
                *http_code_info = (uint32_t)http_code;
                PPSC_DBG_INFO(("http code [%u] error code [%u] sub error code [%u]",
                    http_code, error_code, sub_error_code));
            }
        }
        SYSTEMUTIL_JSON_Item_Delete(error_obj);
    }

    PPSC_FN_EXIT(PPSC_INT_STATUS_OK);
    return PPSC_INT_STATUS_OK;
}

