#ifndef _MOCK_VCPWSC_INIT_H_
#define _MOCK_VCPWSC_INIT_H_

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
#include "vcpwsc_http.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"

static SYSTEM_STATUS NPM_SYSTEMUTIL_DLIST_Init(void)
{
    NPF_STATUS npf_status = NPF_STATUS_NOT_OK;
    SYSTEM_STATUS return_value = SYSTEMUTIL_DLIST_Init;
    /* Get the return value of the function without any condition. */
    if (NPF_STATUS_OK != (npf_status = NPF_API_getReturnValue("SYSTEMUTIL_DLIST_Init",
                                                              &return_value,
                                                              sizeof(return_value))))
       {
            NPF_ERROR_PRINT(("ERROR NPF_API_getReturnValue() failed with npf_status: %d",npf_status));
       }
       return return_value;
}
#endif