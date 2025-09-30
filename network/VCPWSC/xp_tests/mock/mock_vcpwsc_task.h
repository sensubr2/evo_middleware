
#ifndef _MOCK_VCPWSC_TASK_H_
#define _MOCK_VCPWSC_TASK_H_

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

static SYSTEM_STATUS NPM_SYSTEMITC_API_Init(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "SYSTEMITC_API_Init",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static SYSTEM_STATUS NPM_SYSTEMITC_API_CreateEventQueue(SYSTEMITC_API_QUEUE *qhandle)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "SYSTEMITC_API_CreateEventQueue",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static SYSTEM_STATUS NPM_SYSTEMITC_API_Term(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "SYSTEMITC_API_Term",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static SYSTEM_STATUS NPM_SYSTEMITC_API_PostEvent (
                                                  SYSTEMITC_API_QUEUE *qhandle,
                                                  uint32_t event,
                                                  const void *payload,
                                                  uint32_t payloadsize )
{
    NPF_STATUS npf_status = SYSTEMITC_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEMITC_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "SYSTEMITC_API_PostEvent",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}
#endif