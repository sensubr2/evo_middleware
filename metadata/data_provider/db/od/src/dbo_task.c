/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_task.c
 *  \brief On Demand Database Manager module.
 *
 *  Task for the on-demand manager.
 *  \author Nagarjuna Emani
 *  \see dbo_search.c, dbo_search.h, gs_common.h, gsa_common.h
 *
 */
/**
 * include files
 */
#include "type.h"
#include "system_common.h"
#include "sqlite3.h"
#include "xtvtypes.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "content_util.h"

#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_task.h"
#include "dbo_log.h"
#include "dbo_plugin_mgr.h"
#include "dbo_cmdc_if.h"
#include "dbo_cfg.h"
#ifdef FEATURE_PPVR_SUPPORT
#include "ppvr_if.h"
#endif
#ifdef ENABLE_NPVR_SUPPORT
#include "dbo_pps_if.h"
#endif
#ifdef FEATURE_GSA_PURCHASE_HISTORY
#include "dbo_hep_if.h"
#endif


/**
 * variables exposed out-side
 */
SYSTEMITC_API_QUEUE f_dbo_queue_handle;


/**
 * function prototypes
 */
static void *DBOTask(void   *args);
static SYSTEM_STATUS CreateDBOEventQueue(void);
static SYSTEM_STATUS DestroyDBOEventQueue(void);
static SYSTEM_STATUS CreateDBOTask(void);
INLINE static SYSTEM_STATUS DBOTaskInit(void);


/*******************************************************************************
 *
 *  Function Name : DBOTask
 *  Description   : This is the function handler for DBO Task.
 *  Parameters    : [in]args - Task arguments
 *  Changes       :
 *  Returns       : NULL - always
 *  Note          : This function handler is not 64-bit compliant. This code
 *                  has to be changed when moving to 64-bit platform. Currently
 *                  while reading the event from SYSTEMITC_API_ReadEvent()
 *                  we are directly reading eventHandler instead of event
 *                  in-order to avoid event to eventHandler lookup/indexing.
 *                  event being ULONG, eventHandler being function pointer whose
 *                  size varies for 32-bit/64-bit will cause some problems.
 *                  on 32-bit platform, event and eventHandler both being ULONG
 *                  there were no side-affects even if we read eventHandler
 *                  in the place of event.
 *
 ******************************************************************************/
static void *DBOTask(void   *args)
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t            event;
    size_t            payload_size = 0U;
#else
    uint32_t			event;
    uint32_t            payload_size = 0U;
#endif

    UBYTE               payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS       itc_status = SYSTEMITC_NOT_OK;
    DBO_ThreadHandler   handler = NULL;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    DBO_UNUSED_VARIABLE(args);

    DBO_ReadConfigValues();
    DBO_RegisterPlugins();

    /*lint -save -e716 */
    while(true)
    /*lint -restore */
    {
        itc_status = SYSTEMITC_API_PendEvent(&f_dbo_queue_handle,
                                             SYSTEMITC_API_PEND_FOREVER);
        if(SYSTEMITC_OK == itc_status)
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            itc_status = SYSTEMITC_API_ReadEvent(&f_dbo_queue_handle,
                                                 &event,
                                                 (void *)payload,
                                                 &payload_size);
            if(SYSTEMITC_OK == itc_status)
            {
                handler = (DBO_ThreadHandler)event;
                (*handler)(payload);
            }
            else
            {
                DBO_LOG_FATAL(("SYSTEMITC_API_ReadEvent failed, status = 0x%X",
                                itc_status));
            }
        }
        else
        {
            DBO_LOG_FATAL(("SYSTEMITC_API_PendEvent failed, status = 0x%X",
                            itc_status));
        }
    }

    /*lint -save -e527 */
    SYSTEMUTIL_THR_Exit(0);
    /*lint -restore */

    DBO_LOG_FN_EXIT(NULL);
    return NULL;
}


/*******************************************************************************
 *
 *  Function Name : CreateDBOEventQueue
 *  Description   : This function creates ITC message queue for interactions
 *                  with DBO Task.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully create ITC message
 *                  queue for DBO Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
static SYSTEM_STATUS CreateDBOEventQueue(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   itc_status = SYSTEMITC_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    itc_status = SYSTEMITC_API_Init();
    if(SYSTEMITC_OK == itc_status)
    {
        itc_status = SYSTEMITC_API_CreateEventQueue(&f_dbo_queue_handle);
        if(SYSTEMITC_OK == itc_status)
        {
            ret_status = DP_API_STATUS_OK;
            DBO_LOG_INFO1(("DBO Queue created succefully"));
        }
        else
        {
            SYSTEMITC_API_Term();

            DBO_LOG_FATAL(("SYSTEMITC_API_CreateEventQueue failed, status = 0x%X",
                           itc_status));
        }
    }
    else
    {
        DBO_LOG_FATAL(("SYSTEMITC_API_Init failed, status = 0x%X",
                       itc_status));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DestroyDBOEventQueue
 *  Description   : This function destoys the ITC message queue created for
 *                  interactions with DBO, and terminates the ITC interface.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to succesfully delete ITC message
 *                  queue created for DBO-CMDC Task communication.
 *                  DP_API_STATUS_NOT_OK - in case of the failure.
 *
 ******************************************************************************/
static SYSTEM_STATUS DestroyDBOEventQueue(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS   itc_status = SYSTEMITC_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    itc_status = SYSTEMITC_API_DeleteEventQueue(&f_dbo_queue_handle);
    if(SYSTEMITC_OK == itc_status)
    {
        itc_status = SYSTEMITC_API_Term();
        if(SYSTEMITC_OK == itc_status)
        {
            ret_status = DP_API_STATUS_OK;
        }
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : CreateDBOTask
 *  Description   : This function initializes SYSTEMUTIL Thread module, and
 *                  creates a thread/task for DBO component. Mandatory thread
 *                  parameters like STACKSIZE, PRIORITY are read from DBO_CONFIG_FILE.
 *                  Absence of this config-file(in /NDS/config) or absence of
 *                  mandatory parameters leads to failure.
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if DBO Task is succesfully created.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
static SYSTEM_STATUS CreateDBOTask(void)
{
    SYSTEM_STATUS           ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS           sysutil_status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_THR_Thread_t dbo_thread = SYSTEMUTIL_THR_INITIALIZER;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysutil_status = SYSTEMUTIL_THR_Init();
    if(SYSTEMUTIL_STATUS_OK == sysutil_status)
    {
        sysutil_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&dbo_thread,
                                                                      DBO_CONFIG_FILE,
                                                                      DBO_TASK_NAME);
        if(SYSTEMUTIL_STATUS_OK == sysutil_status)
        {
            sysutil_status = SYSTEMUTIL_THR_Create(&dbo_thread,
                                                   DBO_TASK_NAME,
                                                   DBOTask,
                                                   NULL,
                                                   NULL);
            if(SYSTEMUTIL_STATUS_OK == sysutil_status)
            {
                ret_status = DP_API_STATUS_OK;
                DBO_LOG_INFO1(("DBO Task created succefully"));
            }
            else
            {
                SYSTEMUTIL_THR_Term();

                DBO_LOG_FATAL(("SYSTEMUTIL_THR_Create failed, status = 0x%X",
                               sysutil_status));
            }
        }
        else
        {
            SYSTEMUTIL_THR_Term();

            DBO_LOG_FATAL(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed, "
                           "status = 0x%X", sysutil_status));
        }
    }
    else
    {
        DBO_LOG_FATAL(("SYSTEMUTIL_THR_Init failed, status = 0x%X",
                       sysutil_status));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBOTaskInit
 *  Description   : This function initializes DBO Task, and ITC message queue
 *                  required for DBO Task interaction. This also registers with
 *                  DIAG component, which is required for debug message logging.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if succesfully created DBO Task and
 *                  ITC message queue.
 *                  DP_API_STATUS_NOT_OK - incase of failure
 *
 ******************************************************************************/
INLINE static SYSTEM_STATUS DBOTaskInit(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_RegisterWithDiag();

    ret_status = CreateDBOEventQueue();
    if(DP_API_STATUS_OK == ret_status)
    {
        ret_status = CreateDBOTask();
        if(DP_API_STATUS_OK != ret_status)
        {
            DestroyDBOEventQueue();
            DBO_UnregisterWithDiag();
        }
    }
    else
    {
        DBO_UnregisterWithDiag();
    }

    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : DBO_Init
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_Init(void)
{
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    do
    {
        ret_status = DBOTaskInit();
        if(DP_API_STATUS_OK != ret_status)
        {
            break;
        }

        ret_status = DBO_CMDC_Init();
        if(DP_API_STATUS_OK != ret_status)
        {
            break;
        }

#ifdef FEATURE_PPVR_SUPPORT
        ret_status = PPVR_API_Init();
        if(DP_API_STATUS_OK != ret_status)
        {
            break;
        }
#endif

#ifdef ENABLE_NPVR_SUPPORT
        ret_status = DBO_PPS_Init();
        if(DP_API_STATUS_OK != ret_status)
        {
            DBO_LOG_FATAL(("DBO_PPS_Init() failed, status = 0x%X",
                   ret_status));
            break;
        }
#endif

#ifdef FEATURE_GSA_PURCHASE_HISTORY
        ret_status = DBO_HEP_Init();
        if(DP_API_STATUS_OK != ret_status)
        {
            DBO_LOG_FATAL(("DBO_HEP_Init() failed, status = 0x%X",
                            ret_status));
            break;
        }
#endif
    /*lint -save -e717 */
    }while(false);
    /*lint -restore */

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

