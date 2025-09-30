#ifndef _MOCK_VCPWSC_API_H_
#define _MOCK_VCPWSC_API_H_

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

#include "vcpwsc_init.h"
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"
UBYTE Dummymalloc[500];

static SYSTEM_STATUS NPM_VCPWSC_PostEvent(PL_VCPWSC_TASK_MSG *msg)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = OK;

    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue("VCPWSC_PostEvent",
                                                              &return_value,
                                                              sizeof(SYSTEM_STATUS))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",
            npf_status));
       }

     if (NPF_STATUS_OK != (npf_status = NPF_API_checkExpectParamValue("VCPWSC_PostEvent",
                                                                      1,
                                                                      msg,
                                                                      sizeof(PL_VCPWSC_TASK_MSG))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d", npf_status));
       }

    if (NPF_STATUS_OK != (npf_status = NPF_API_getParamValue("VCPWSC_PostEvent",
                                                            1,
                                                            msg,
                                                            sizeof(PL_VCPWSC_TASK_MSG))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getParamValue() failed with npf_status: %d",
                npf_status));
       }

       return return_value;
}

static void * NPM_VCPWSC_MemPoolAllocateMemory(uint32_t size_to_allocate)
{
    void* mallocaAddress  =NPF_STATUS_NOT_OK;
    NPF_STATUS npf_status= NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue("VCPWSC_MemPoolAllocateMemory",
                                                              &mallocaAddress,
                                                              4)))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
    return mallocaAddress;
}
#endif