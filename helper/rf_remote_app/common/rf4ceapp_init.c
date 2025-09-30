/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2018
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
* Project Name             : DBS
* Task/Module Name         : RF4CE OTA
* File Name                : rf4ceapp_init.c
* Author                   : Uvaraja Pandian
* Description              : Initialise UAPI Library & Creates RF4CE Threads
***********************************************************************/

#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

/* General includes */
#include "type.h"
#include "stdint.h"

/* API includes */
#include "apitype.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

#include "rf4ceapp_common.h"
#include "rf4ceapp_types.h"

#include <pthread.h>
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "SWupgradeService.h"
#include "rf4ce_event.h"

/* Intramodule includes */
#include "systemalarm.h"

static SYSTEMUTIL_THR_Thread_t g_RF4CE_proxy_thread;
static SYSTEMUTIL_THR_Thread_t g_RF4CE_internal_thread;
static SYSTEMUTIL_THR_Thread_t g_swupgrade_adaptor_thread;

typedef void* (*THREAD_START_ROUTINE) (void* arg);

/******************************************************************************************
 * Function: MWServiceProxyThreadInit
 ******************************************************************************************/
/*!
 *
 * \brief      This API will initialise the thread for MWService Proxy
 *
 * \param[in]  None
 * \param[out] None
 *
 *
 * \return     None
******************************************************************************************/
MWServiceProxyThreadInit()
{
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    RF4CEAPP_PROC_DBG(("MWServiceProxyThreadInit: Entry"));

    RF4CE_MWServiceProxyThread(NULL);

    RF4CEAPP_PROC_DBG(("MWServiceProxyThreadInit: Exit  status=0x%X", status));
}


/******************************************************************************************
 * Function: SWUpgradeServiceAdaptorThreadInit
 ******************************************************************************************/
/*!
 *
 * \brief      This API will initialise the thread for SWUpgradeServiceAdaptor
 *
 * \param[in]  None
 * \param[out] None
 *
 *
 * \return     None
******************************************************************************************/
void SWUpgradeServiceAdaptorThreadInit()
{
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    RF4CEAPP_PROC_DBG(("SWUpgradeServiceAdaptorThreadInit: Entry"));

    status = SWUpgradeServiceAdaptorInit();

    RF4CEAPP_PROC_DBG(("SWUpgradeServiceAdaptorThreadInit: Exit  status=0x%X", status));
}

static RF4CE_STATUS RF4CE_ThreadCreate(SYSTEMUTIL_THR_Thread_t * thread_p,uint32_t thr_prio,uint32_t thr_stack_size,uint8_t *thread_name,THREAD_START_ROUTINE routine)
{
    RF4CE_STATUS stat = RF4CEAPP_STATUS_FAILED;
    uint32_t thr_priority = 0u;
    RF4CEAPP_PROC_DBG(("RF4CE_ThreadCreate: Entry"));

    thr_priority = thr_prio ; /* TO DO : default values are hardcoded as of now  */
    thr_stack_size = RF4CE_THREADS_DEFAULT_STACK_SIZE; /* TO DO : default values are hardcoded as of now */

    stat = SYSTEMUTIL_THR_Init();

    /* Init & configure the thread */
    stat =  SYSTEMUTIL_THR_InitThreadParam (thread_p);

    stat =  SYSTEMUTIL_THR_SetDetachState (thread_p,SYSTEMUTIL_THR_STATE_JOINABLE);

    stat =  SYSTEMUTIL_THR_SetPriority (thread_p, thr_priority);

    /* Note: SYSTEMUTIL_THR_SetDetachState must be called before setting stack size (as some detach state don't allow setting stack size)
       Note2: There might be minimum stack size, make sure the value of PAN_MT_STR_MT_STACK is at least the minimum allowed */
    stat =  SYSTEMUTIL_THR_SetStackSize (thread_p, thr_stack_size);

    /* Create the thread */
    stat = SYSTEMUTIL_THR_Create (thread_p, thread_name, routine, NULL, NULL);

    RF4CEAPP_PROC_DBG(("RF4CE_ThreadCreate: thread_name %s routine %p",thread_name,routine));
    RF4CEAPP_PROC_DBG(("RF4CE_ThreadCreate: Exit  status=0x%X", stat));

    return stat;
}


/******************************************************************************************
 * Function: RF4CE_AppInit
 ******************************************************************************************/
/*!
 *
 * \brief      This API will initialise the UAPI library
 *             Creates the thread which supports notification of signals from mw process
 *             Creates the thread which handles invokation SWUpgrade interfaces from mw process
 *
 * \param[in]  None
 * \param[out] None
 *
 *
 * \return     RF4CE_STATUS
******************************************************************************************/
RF4CE_STATUS RF4CE_AppInit(void)
{
    SYSTEM_STATUS sys_status = SYSTEMALARM_STATUS_FAILED;
    RF4CE_STATUS status = RF4CEAPP_STATUS_FAILED;
    RF4CEAPP_PROC_DBG(("RF4CE_AppInit: Entry"));

    Uapi_Wrapper_Init();

    /* init itc */
    sys_status = SYSTEMITC_API_Init();
    RF4CEAPP_PROC_DBG(("SYSTEMITC_API_Init: status %d", sys_status));
    /* init system alarm */
    sys_status = SYSTEMALARM_Init();
    RF4CEAPP_PROC_DBG(("SYSTEMALARM_Init: status %d", sys_status));

#ifdef ENABLE_QUICKSET
    QS_Init();
#endif /* ENABLE_QUICKSET */

    status = UAPIRF4CE_RegisterCallback();
    if(status == RF4CEAPP_STATUS_SUCCESS)
    {
        status = RF4CE_ThreadCreate(&g_RF4CE_proxy_thread,THREAD_MW_SERVICE_PROXY_PRIORITY,0,"MWServiceProxyThreadInit",MWServiceProxyThreadInit);
        RF4CEAPP_PROC_DBG(("RF4CE_ThreadCreate for MWServiceProxyThreadInit -  return status %d  ", status));

        status = RF4CE_ThreadCreate(&g_swupgrade_adaptor_thread,THREAD_SWUPGRADE_ADAPTOR_PRIORITY,0,"SWUpgradeServiceAdaptorThreadInit",SWUpgradeServiceAdaptorThreadInit);
        RF4CEAPP_PROC_DBG(("RF4CE_ThreadCreate for MWServiceProxyThreadInit -  return status %d  ", status));

        status = RF4CE_ThreadCreate(&g_RF4CE_internal_thread,THREAD_RF4CE_INTERNAL_THREAD,0,"MWServiceProxyThread1",RF4CEInternalThread);
        RF4CEAPP_PROC_DBG(("RF4CE_ThreadCreate for MWServiceProxyThreadInit -  return status %d  ", status));
    }
    else
    {
        RF4CEAPP_PROC_DBG(("RF4CE_AppInit: UAPIRF4CE_RegisterCallback fails &  return status=0x%X", status));
    }
    RF4CEAPP_PROC_DBG(("RF4CE_AppInit: Exit  status=0x%X", status));
    return status;
}

