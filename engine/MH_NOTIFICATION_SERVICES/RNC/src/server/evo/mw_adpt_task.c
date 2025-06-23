/*****************************************************************************
*  Copyright (c) 2017  : CVTIPL
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CVTIPL without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Notification Service
*  Task/Module Name    :
*  File Name           :  mw_adpt_task.c
*  Description         : Task for further processing of rnc m/w adaptor events
*
******************************************************************************/

#include <stdlib.h>
#include "type.h"

#include "memman_api.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xtvtypes.h"

#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "locator.h"
#include "apicontext.h"
#include "mw_adpt_task.h"
#include "urcm_tms.h"
#include "rnc_err.h"
#include "rnc_utils.h"

#define RNC_MW_ADPT_THREAD_NAME      "RNC_MW_ADPT"

#define RNC_MW_ADPT_PRIORITY         120
#define RNC_MW_ADPT_STACK_SIZE       (2*1024)

typedef struct _RNC_MW_ADPT_CONTEXT_
{
    SYSTEMITC_API_QUEUE         msgq_hndl;
    SYSTEMUTIL_THR_Thread_t     thread;
} RNC_MW_ADPT_CONTEXT;

static RNC_MW_ADPT_CONTEXT rnc_mw_adpt_hndl = {{0}};

static void* RNC_MW_ADPTR_Thread(void *data);

SYSTEM_STATUS RNC_MW_ADPTR_Create_Task(void)
{
    SYSTEM_STATUS   ret_status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS   sys_status = SYSTEMCONFIG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_MW_ADPTR_Create_Task");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    if (SYSTEMITC_OK != SYSTEMITC_API_Init())
    {
        goto Exit;
    }
    /* Create message queue and thread context */
    if (SYSTEMITC_OK != SYSTEMITC_API_CreateEventQueue(&rnc_mw_adpt_hndl.msgq_hndl))
    {
        goto Exit;
    }
    rnc_mw_adpt_hndl.thread.stacksize = RNC_MW_ADPT_STACK_SIZE;
    rnc_mw_adpt_hndl.thread.prio      = RNC_MW_ADPT_PRIORITY;

    sys_status = SYSTEMUTIL_THR_Create(&rnc_mw_adpt_hndl.thread,
                                        RNC_MW_ADPT_THREAD_NAME,
                                        RNC_MW_ADPTR_Thread, NULL, NULL);
    if (SYSTEMUTIL_STATUS_OK != sys_status)
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Failed in SYSTEMUTIL_THR_Create"));
        goto Exit;
    }
    ret_status = SYSTEM_STATUS_OK;

Exit:
    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

SYSTEM_STATUS RNC_MW_ADPTR_Send_Event(RNC_MW_ADPT_EVENT event,
                                      const void* payload, uint32_t payload_length)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("RNC_MW_ADPTR_Send_Event");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);
    
    DIAG_LOG_INFO(g_rnc_diag_handle, ("event 0x%X, payload_length = %d, payload 0x%p",
                                                        event, payload_length, payload));

    if (NULL == payload || 0 == payload_length)
        goto Exit;

    if (SYSTEMITC_OK != SYSTEMITC_API_PostEvent(&rnc_mw_adpt_hndl.msgq_hndl,
                                                event, payload, payload_length))
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Posting event Failed"));
        goto Exit;
    }

    ret_status = SYSTEM_STATUS_OK;

Exit:
    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, ret_status);
    return ret_status;
}

static void* RNC_MW_ADPTR_Thread(void *pdata)
{
    bool is_active = true;
    SYSTEM_STATUS status = SYSTEM_STATUS_OK;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event = 0;
    size_t pl_size = 0;
#else
    uint32_t event = 0;
    uint32_t pl_size = 0;
#endif /*ENABLE_LP64_SUPPORT*/
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE]={0};
    uint32_t ret_val = 0;

    DIAG_DECLARE_FUNCTION("RNC_MW_ADPTR_Thread");
    DIAG_LOG_FN_ENTRY(g_rnc_diag_handle);

    while (is_active)
    {
        status = SYSTEMITC_API_PendEvent(&rnc_mw_adpt_hndl.msgq_hndl, SYSTEMITC_API_PEND_FOREVER);

        if (status != SYSTEMITC_OK)
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle,
                ("SYSTEMITC_API_PendEvent return error : %d", status));
            continue;
        }
        pl_size = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
        status = SYSTEMITC_API_ReadEvent(&rnc_mw_adpt_hndl.msgq_hndl, &event,
                                         (uint8_t *)pl, &pl_size);
        if (status != SYSTEMITC_OK)
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle,
                ("SYSTEMITC_API_ReadEvent return error : %d", status));
            continue;
        }
        switch(event)
        {
        case CONFLICT_IMMINENT_DISK:
        case CONFLICT_IMMINENT_TUNER:
        case CONFLICT_NOTIFY:
#ifdef ENABLE_UNIFIED_CONFLICT_HANDLING
            URCM_TMS_Handle_Conflict_Event(event, (void *)pl, pl_size);
#endif
            break;
        default:
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("Unknown event in RNC_MW_ADPTR_Thread"));
            break;
        }
    }

    SYSTEMUTIL_THR_Exit((void *)&ret_val);
    DIAG_LOG_FN_EXIT(g_rnc_diag_handle, 0);
    return 0;
}

