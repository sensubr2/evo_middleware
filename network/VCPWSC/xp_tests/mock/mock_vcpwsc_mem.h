#ifndef _MOCK_VCPWSC_MEM_H_
#define _MOCK_VCPWSC_MEM_H_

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

static SYSTEM_STATUS NPM_SYSTEMUTIL_CTX_ContextCreate(
                            SYSTEMUTIL_CTX_Context * context,
                            SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
                            SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
                            SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
                            SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                              "SYSTEMUTIL_CTX_ContextCreate",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}

static SYSTEM_STATUS NPM_MEMMAN_API_FreeStaticP(
                            MEMMAN_API_MemoryPoolHandle *pool,
                            void* ptr)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEM_STATUS_OK;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue(
                                                                "MEMMAN_API_FreeStaticP",
                                                                &return_value,
                                                                sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}
#endif