#ifndef _MOCK_VCPWSC_HTTP_H_
#define _MOCK_VCPWSC_HTTP_H_

/* General includes */
#include "type.h"

/* Intermodule includes */
#include "http_api_async.h"
#include "memman.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemlocator.h"

/* Intramodule includes */
#include "vcpwsc_init.h"
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"

#define VCPWSC_DBG(params) //printf("vcpwsc_mem.c %d> ", __LINE__); printf params; printf("\n");
#define VCPWSC_MEM_POOL_NAME "VCPWSC_MEM"

VCPWSC_HTTP_RESPONSE_NODE response_node_data;
VCPWSC_HTTP_RESPONSE_CHUNK response_chunk;

static SYSTEM_STATUS NPM_HTTP_API_Init(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = HTTP_API_E_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "HTTP_API_Init",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static SYSTEM_STATUS NPM_HTTP_API_ASYNC_Init(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = HTTP_API_E_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "HTTP_API_ASYNC_Init",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static SYSTEM_STATUS NPM_HTTP_API_ASYNC_CreateQueue(uint32_t priority, uint32_t *maxDlNb)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = HTTP_API_ASYNC_DEFAULT_INACTIVE_TIMEOUT;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "HTTP_API_ASYNC_CreateQueue",
                                                                &return_value,
                                                                sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static SYSTEM_STATUS NPM_HTTP_API_ASYNC_Set_Inactivity_Timeout(HTTP_API_ASYNC_Handle_t *queueHandle, uint32_t inactivity_timer_value)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = HTTP_API_E_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "HTTP_API_ASYNC_Set_Inactivity_Timeout",
                                                                &return_value,
                                                                sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static VCPWSC_API_STATUS NPM_VCPWSC_SessionGetObjByHttpHandle(_in_ HTTP_API_Handle_t *http_handle, _out_ VCPWSC_SESSION **session_obj)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    VCPWSC_API_STATUS return_value = VCPWSC_API_STATUS_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "VCPWSC_SessionGetObjByHttpHandle",
                                                                &return_value,
                                                                sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

#endif