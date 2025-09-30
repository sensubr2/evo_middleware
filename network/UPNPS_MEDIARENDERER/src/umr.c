/*
    Copyright (c) NDS Limited 2011

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the functionality necessary to support
                    --------------   FILL IT IN  ----------.

 */

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */
/* General includes */
#include "string.h"
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

#include "apitype.h"
#include "api_upnp.h"
#include "apixdbg.h"
#include "apisienq.h"

#include "coredbg.h"
#include "tv_core.h"

#include "system_common.h"
#include "systemconfig_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "system_common.h"
#include "memman.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

#include "umr.h"
#include "umr_avt.h"
#include "umr_rcs.h"
#include "umr_cm.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */


#define UMR_MAX_CONFIG_LENGTH      (25)

 static SYSTEMITC_API_QUEUE      f_umr_queue_handle;
 static SYSTEMUTIL_CTX_Context   f_umr_sytemutil_ctx;
 static SYSTEMUTIL_THR_Thread_t  f_umr_thread;
 static uint32_t *               f_umr_stack_addr;

 MEMMAN_API_MemoryPoolHandle     *g_umr_pool_handle;

 /* @brief SSM UPNP XML context */
 SYSTEMUTIL_CTX_Context g_umr_xml_ctx;

 static BOOL f_Umr_Init = FALSE;
 static SYSTEM_STATUS UMR_API_Init(void);
 static SYSTEM_STATUS UMR_API_Term(void);
 static SYSTEM_STATUS UMR_Task_Destroy (void);
 static SYSTEM_STATUS UMR_MEM_POOL_Destroy (void);
 static SYSTEM_STATUS UMR_Task_Create (void);
 static SYSTEM_STATUS UMR_MEM_POOL_Create (void);

 static void* UMR_Task (void *p_payload);
 static void* UMR_MEM_POOL_CtxAllocMem(ULONG size);
 static SYSTEM_STATUS UMR_MEM_POOL_CtxFreeMem(void *ptBuffer);
 static ULONG UMR_CtxPrintLog(UBYTE *msg);
 static ULONG UMR_CtxPrintError(UBYTE *msg);

/******************************************************************************
 *  Function Name :UMR_PostEvent
 *****************************************************************************/
 /*!
 *  \brief        : Post events to UMR queue.
 *
 *  \param[in]    : void
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS UMR_PostEvent(UMR_MESSAGE *msg)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_OK;

    if(SYSTEMITC_OK != SYSTEMITC_API_PostEvent(&f_umr_queue_handle,
                                                    (ULONG)msg->event,
                                                    (void *)msg,
                                                    (ULONG)msg->umr_msg_size))
    {
        ret_status = SYSTEM_STATUS_NOT_OK;
        UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_PostEvent", \
               "SYSTEMITC_API_PostEvent() failed ! "));
    }

    return ret_status;
}


 /******************************************************************************
  *  Function Name :UMR_Initialize
  *****************************************************************************/
  /*!
  *  \brief        : Initialise UMR component
  *
  *  \param[in]    : void
  *
  *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
  *
  *****************************************************************************/
 SYSTEM_STATUS UMR_Initialize(void)
 {
     SYSTEM_STATUS ret_status = SYSTEM_STATUS_OK;
     BOOL memmanInit     = FALSE;
     BOOL sysitcInit     = FALSE;
     BOOL sysutilXMLInit = FALSE;
     BOOL sysutilThrInit = FALSE;
     BOOL sysConfigInit  = FALSE;
     BOOL sysAlarmInit   = FALSE;

     UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_Initialize", "Called by task %03lu", CORE_GET_TASK_ID));

    do
    {
        if (MEMMAN_API_STATUS_OK != (ret_status = MEMMAN_API_Init()))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Initialize", \
                "MEMMAN_API_Init() failed: status 0x%X", ret_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
            /*We wont initialize anything else because of this failure*/
            break;
        }
        else
        {
            memmanInit = TRUE;
        }

        if (SYSTEMITC_OK != (ret_status = SYSTEMITC_API_Init()))
        {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Initialize", \
                    "SYSTEMITC_API_Init() failed: status 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
        }
        else
        {
            sysitcInit = TRUE;
        }

        if (SYSTEMUTIL_STATUS_OK != (ret_status = SYSTEMUTIL_THR_Init()))
        {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Initialize", \
                    "SYSTEMUTIL_THR_Init() failed: status 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
        }
        else
        {
            sysutilThrInit = TRUE;
        }

        if (SYSTEMUTIL_STATUS_OK != (ret_status = SYSTEMUTIL_XML_Init()))
        {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Initialize", \
                    "SYSTEMUTIL_XML_Init() failed: status 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
        }
        else
        {
            sysutilXMLInit = TRUE;
        }

        if (SYSTEMCONFIG_STATUS_OK != (ret_status = SYSTEMCONFIG_Init()))
        {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Initialize", \
                    "SYSTEMCONFIG_Init() failed: status 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
        }
        else
        {
            sysConfigInit = TRUE;
        }

        if(SYSTEMALARM_STATUS_FAILED == (ret_status = SYSTEMALARM_Init()))
        {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Initialize", \
                    "SYSTEMALARM_Init() failed: status 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
        }
        else
        {
            sysAlarmInit = TRUE;
        }

        if(SYSTEM_STATUS_OK != (ret_status = UMR_API_Init())) /* Task Creation */
        {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Initialize", \
                    "UMR_API_Init() failed: status 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
        }

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Initialize", \
                        "UMR : component init done successfully !! "));
        f_Umr_Init = TRUE;
        ret_status = SYSTEM_STATUS_OK;
    } while(FALSE);


     if (SYSTEM_STATUS_OK != ret_status)
     {
         /*Some init failed. So cleanup whatever was successfully initialized*/
         if (memmanInit)
         {
             if(MEMMAN_API_STATUS_OK != MEMMAN_API_Term())
             {
                 UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_Initialize", \
                                    "MEMMAN_API_Term() failed !!! "));
             }
         }

         if (sysitcInit)
         {
             if(SYSTEMITC_OK != SYSTEMITC_API_Term())
             {
                 UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_Initialize", \
                                    "SYSTEMITC_API_Term() failed !!! "));
             }
         }

         if (sysutilXMLInit)
         {
             if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Term())
             {
                 UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_Initialize", \
                                    "SYSTEMUTIL_XML_Term() failed !!! "));
             }
         }

         if (sysutilThrInit)
         {
             if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Term())
             {
                 UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_Initialize", \
                                    "SYSTEMUTIL_THR_Term() failed !!! "));
             }
         }

         if (sysConfigInit)
         {
             if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_Term())
             {
                 UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_Initialize", \
                                    "SYSTEMCONFIG_Term() failed !!! "));
             }
         }

         if (sysAlarmInit)
         {
             if(SYSTEMALARM_STATUS_OK != SYSTEMALARM_Init())
             {
                 UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_Initialize", \
                                    "SYSTEMALARM_Init() failed !!! "));
             }
         }
         /*Error code is still to be returned as NOT_OK*/
     }

     UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Initialize", \
            "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

     return ret_status;
}


 /******************************************************************************
  *  Function Name : UMR_Terminate
  *****************************************************************************/
  /*!
  *  \brief        : Terminate components
  *
  *  \param[in]    : void
  *
  *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
  *
  *****************************************************************************/

 SYSTEM_STATUS UMR_Terminate(void)
 {
     SYSTEM_STATUS      ret_status = SYSTEM_STATUS_OK;

     UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_Terminate", "Called by task %03lu", CORE_GET_TASK_ID));

    if(f_Umr_Init)
    {
        do
        {
             if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_Term())
             {
                 ret_status = SYSTEM_STATUS_NOT_OK;
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Terminate", \
                        "SYSTEMCONFIG_Term() failed: status 0x%X", ret_status));
                 break;
             }
             if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Term())
             {
                 ret_status = SYSTEM_STATUS_NOT_OK;
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Terminate", \
                        "SYSTEMUTIL_XML_Term() failed: status 0x%X", ret_status));
                 break;
             }
             if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Term())
             {
                 ret_status = SYSTEM_STATUS_NOT_OK;
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Terminate", \
                        "SYSTEMUTIL_THR_Term() failed: status 0x%X", ret_status));
                 break;
             }
             if (SYSTEMITC_OK != SYSTEMITC_API_Term())
             {
                 ret_status = SYSTEM_STATUS_NOT_OK;
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Terminate", \
                        "SYSTEMITC_API_Term() failed: status 0x%X", ret_status));
                 break;
             }

             if (SYSTEMALARM_STATUS_OK != SYSTEMALARM_Term())
             {
                 ret_status = SYSTEM_STATUS_NOT_OK;
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Terminate", \
                        "SYSTEMALARM_Term() failed: status 0x%X", ret_status));
                 break;
             }

             /*if we reached here, everything is fine*/
             ret_status = SYSTEM_STATUS_OK;
        }while(FALSE);

        if(SYSTEM_STATUS_OK != UMR_API_Term())
        {
            ret_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Terminate", \
                   "UMR_API_Term() failed: status 0x%X", ret_status));
        }

        /* The below call results in making  a flag false, which results in failure for
        *  the further calls. This is a bug in CMCF and needs to be fixed. */
        if (MEMMAN_API_STATUS_OK != MEMMAN_API_Term())
        {
            ret_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Terminate", \
                   "MEMMAN_API_Term() failed: status 0x%X", ret_status));
        }

        f_Umr_Init = FALSE;
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Terminate", \
                            "UMR: Not initialised yet !! "));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Terminate", \
            "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return (ret_status);
 }

 /******************************************************************************
  *  Function Name : UMR_API_Init
  *****************************************************************************/
  /*!
  *  \brief        : Create task and queues and all services. Init the services.
  *
  *  \param[in]    : void
  *
  *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
  *
  *****************************************************************************/
 static SYSTEM_STATUS UMR_API_Init(void)
{
    SYSTEM_STATUS ret_status    = SYSTEM_STATUS_NOT_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_API_Init", "Called by task %03lu", CORE_GET_TASK_ID));

    if (FALSE == f_Umr_Init)
    {
        do
        {
            if (SYSTEM_STATUS_OK != UMR_Task_Create())
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_API_Init", \
                       "UMR_Task_Create() Failed to register create task : status 0x%X", ret_status));
                break;
            }

            if(!SYSTEM_STATUS_IS_OK(UMR_AVT_Initialise()))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_API_Init", \
                       "UMR_AVT_Initialise() failed: status 0x%X", ret_status));
                break;
            }

            if(!SYSTEM_STATUS_IS_OK(UMR_CM_Initialise()))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_API_Init", \
                    "UMR_CM_Initialise() failed: status 0x%X", ret_status));
                break;
            }

            if(!SYSTEM_STATUS_IS_OK(UMR_RCS_Initialise()))
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_API_Init", \
                    "UMR_RCS_Initialise() failed: status 0x%X", ret_status));
                break;
            }

            ret_status = SYSTEM_STATUS_OK;
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_API_Init", \
                            "UMR : component init done successfully"));
        } while(FALSE);
    }
    else
    {
        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_API_Init", \
                               "Umr is Already initialised  !!! "));
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_API_Init", \
        "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

    return ret_status;
}


/******************************************************************************
*  Function Name : UMR_API_Term
*****************************************************************************/
/*!
*  \brief        : Tear down everything set up during init. All UMR services
                    should be destroyed
*
*  \param[in]    : void
*
*  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
*
*****************************************************************************/
 static SYSTEM_STATUS UMR_API_Term(void)
 {
     SYSTEM_STATUS ret_status = SYSTEM_STATUS_NOT_OK;

     UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_API_Term", "Called by task %03lu", CORE_GET_TASK_ID));

     if (f_Umr_Init)
     {
        if(SYSTEM_STATUS_OK != UMR_Task_Destroy())
        {
           UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_API_Term", \
                    "UMR_Task_Destroy() failed with status = 0x%X", ret_status));
        }
        else if(SYSTEM_STATUS_OK != UMR_AVT_Terminate())
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_API_Term", \
                "UMR_AVT_Terminate() failed with status = 0x%X", ret_status));
        }
        else if(SYSTEM_STATUS_OK != UMR_CM_Terminate())
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_API_Term", \
                "UMR_CM_Terminate() failed with status = 0x%X", ret_status));
        }
        else if(SYSTEM_STATUS_OK != UMR_RCS_Terminate())
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_API_Term", \
                "UMR_RCS_Terminate() failed with status = 0x%X", ret_status));
        }
        else
        {
            ret_status = SYSTEM_STATUS_OK;
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_API_Term", \
                    "UMR_API_Term DONE -- BYE"));
        }
     }
     else
     {
         ret_status = SYSTEM_STATUS_OK;
         UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_API_Term", \
                   "UMR_API_Term already called"));
     }

     UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_API_Term", \
            "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

     return ret_status;
 }

 /******************************************************************************
  *  Function Name : UMR_Task_Destroy
  *****************************************************************************/
  /*!
  *  \brief        : Destroy resources used by UMR.
  *
  *  \param[in]    : void
  *
  *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
  *
  *****************************************************************************/
 static SYSTEM_STATUS UMR_Task_Destroy (void)
 {
     SYSTEM_STATUS  ret_status = SYSTEM_STATUS_OK;

     do
     {
         ret_status = SYSTEMUTIL_CTX_ContextDestroy(f_umr_sytemutil_ctx);
         if (ret_status != SYSTEMUTIL_STATUS_OK)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Destroy", \
                    "SYSTEMUTIL_CTX_ContextDestroy() failed with status = 0x%X",  ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         ret_status = SYSTEMUTIL_CTX_ContextDestroy(g_umr_xml_ctx);
         if (ret_status != SYSTEMUTIL_STATUS_OK)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Destroy", \
                    "SYSTEMUTIL_CTX_ContextDestroy() g_umr_xml_ctx failed status = 0x%X",  ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         ret_status = UMR_MEM_POOL_FreeMemory((void *)f_umr_stack_addr);
         if (ret_status != MEMMAN_API_STATUS_OK)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Destroy", \
                    "UMR_MEM_POOL_FreeMemory() failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         ret_status = SYSTEMITC_API_DeleteEventQueue(&f_umr_queue_handle);
         if (ret_status != SYSTEMITC_OK)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Destroy", \
                    "SYSTEMITC_API_DeleteEventQueue() failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         ret_status = UMR_MEM_POOL_Destroy();
         if (ret_status != MEMMAN_API_STATUS_OK)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Destroy", \
                    "UMR_MEM_POOL_Destroy() failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         /*If we reached here, then all above was fine*/
         ret_status = SYSTEM_STATUS_OK;
     }
     while (FALSE);

     UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Task_Destroy", \
            "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

     return ret_status;
 }

 /******************************************************************************
  *  Function Name : UMR_MEM_POOL_Destroy
  *****************************************************************************/
  /*!
  *  \brief        : Destroy mem pool
  *
  *  \param[in]    : void
  *
  *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
  *
  *****************************************************************************/
 static SYSTEM_STATUS UMR_MEM_POOL_Destroy (void)
 {
     SYSTEM_STATUS      ret_status = SYSTEM_STATUS_OK;

     ret_status = MEMMAN_API_MemoryPoolDestroyP(g_umr_pool_handle);
     if (MEMMAN_API_STATUS_OK != ret_status)
     {
         UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Destroy", \
                "MEMMAN_API_MemoryPoolDestroyP() failed with status = 0x%X", ret_status));
         ret_status = SYSTEM_STATUS_NOT_OK;
     }

     return (ret_status);
 }

 /******************************************************************************
  *  Function Name : UMR_Task_Create
  *****************************************************************************/
  /*!
  *  \brief        : Create UMR task and run it.
  *
  *  \param[in]    : void
  *
  *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
  *
  *****************************************************************************/

 static SYSTEM_STATUS UMR_Task_Create (void)
 {
     SYSTEM_STATUS              ret_status     = SYSTEM_STATUS_OK;
     SYSTEMCONFIG_HANDLE        cfg_handle     = SYSTEMCONFIG_HANDLE_INVALID;
     ULONG                      string_length  = 0;
     UBYTE                      thread_name_buffer[UMR_MAX_CONFIG_LENGTH] = {0};
     BOOL                    memPoolCreated = FALSE;
     BOOL                    queueCreated   = FALSE;
     BOOL                    memPoolAlloc   = FALSE;
     BOOL                    contextCreated = FALSE;
     BOOL                    xml_contextCreated = FALSE;

     UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_Task_Create", "Called by task %03lu", CORE_GET_TASK_ID));

     do
     {
         if(SYSTEM_STATUS_OK != UMR_MEM_POOL_Create())
         {
             ret_status = SYSTEM_STATUS_NOT_OK;
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "UMR_MEM_POOL_Create() failed with status = 0x%X", ret_status));
             break;
         }
         else
         {
             memPoolCreated = TRUE;
         }

         ret_status = SYSTEMITC_API_CreateEventQueue(&f_umr_queue_handle);
         if (SYSTEMITC_OK != ret_status)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "SYSTEMITC_API_CreateEventQueue() failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }
         else
         {
             queueCreated= TRUE;
         }

         ret_status = SYSTEMCONFIG_OpenFile(UMR_CONFIG_FILE, &cfg_handle);
         if ((SYSTEMCONFIG_STATUS_OK != ret_status) && (SYSTEMCONFIG_HANDLE_INVALID != cfg_handle))
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "SYSTEMCONFIG_OpenFile() failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         string_length = UMR_MAX_CONFIG_LENGTH;
         ret_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                               UMR_SECTION_THREAD,
                               UMR_THREAD_NAME,
                               (uint32_t *)&string_length,
                               (char *)&thread_name_buffer[0]);
         if (SYSTEMCONFIG_STATUS_OK != ret_status)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "UMR read thread name from Config File failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         ret_status = SYSTEMCONFIG_CloseFile(cfg_handle);
         if (SYSTEMCONFIG_STATUS_OK != ret_status)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "SYSTEMCONFIG_CloseFile() failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         ret_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile (
                     &f_umr_thread,
                     UMR_CONFIG_FILE,
                     (const char *)&thread_name_buffer[0]);
         if (SYSTEMUTIL_STATUS_OK != ret_status)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "SYSTEMUTIL_THR_InitThreadParamFromConfigFile() failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         ret_status = UMR_MEM_POOL_AllocateMemory (
                     f_umr_thread.stacksize,
                     (void **)&f_umr_stack_addr);
         if (SYSTEM_STATUS_OK != ret_status)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "UMR_MEM_POOL_AllocateMemory() failed with status = 0x%X", ret_status));
             break;
         }
         else
         {
             if(NULL == f_umr_stack_addr)
             {
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                        "UMR_MEM_POOL_AllocateMemory() failed f_umr_stack_addr: NULL"));
                 ret_status = SYSTEM_STATUS_NOT_OK;
                 break;
             }
             else
             {
                memPoolAlloc = TRUE;
             }
         }

         ret_status = SYSTEMUTIL_THR_SetStack(
                             &f_umr_thread,
                             f_umr_thread.stacksize,
                             f_umr_stack_addr);
         if (SYSTEMUTIL_STATUS_OK != ret_status)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "SYSTEMUTIL_THR_SetStack() failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         ret_status = SYSTEMUTIL_CTX_ContextCreate(
                      &f_umr_sytemutil_ctx,
                      (SYSTEMUTIL_CTX_AllocMemFunc) UMR_MEM_POOL_CtxAllocMem,
                      (SYSTEMUTIL_CTX_FreeMemFunc)  UMR_MEM_POOL_CtxFreeMem,
                      (SYSTEMUTIL_CTX_PrintMsgFunc) UMR_CtxPrintLog,
                      (SYSTEMUTIL_CTX_PrintErrFunc) UMR_CtxPrintError);
         if (SYSTEMUTIL_STATUS_OK != ret_status)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "SYSTEMUTIL_CTX_ContextCreate() f_umr_sytemutil_ctx failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }
         else
         {
             contextCreated = TRUE;
         }

         ret_status = SYSTEMUTIL_CTX_ContextCreate(
                     &g_umr_xml_ctx,
                     (SYSTEMUTIL_CTX_AllocMemFunc) UMR_MEM_POOL_CtxAllocMem,
                     (SYSTEMUTIL_CTX_FreeMemFunc)  UMR_MEM_POOL_CtxFreeMem,
                     (SYSTEMUTIL_CTX_PrintMsgFunc) UMR_CtxPrintLog,
                     (SYSTEMUTIL_CTX_PrintErrFunc) UMR_CtxPrintError);
         if (SYSTEMUTIL_STATUS_OK != ret_status)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "SYSTEMUTIL_CTX_ContextCreate() g_umr_xml_ctx failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }
         else
         {
             xml_contextCreated = TRUE;
         }

         ret_status = SYSTEMUTIL_THR_Create (
                     &f_umr_thread,
                     (const char *)thread_name_buffer,
                     UMR_Task,
                     NULL,
                     f_umr_sytemutil_ctx);
         if (SYSTEMUTIL_STATUS_OK != ret_status)
         {
             UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                    "SYSTEMUTIL_THR_Create() failed with status = 0x%X", ret_status));
             ret_status = SYSTEM_STATUS_NOT_OK;
             break;
         }

         /*If we came here then all above steps were success*/
         ret_status = SYSTEM_STATUS_OK;
     }
     while(FALSE);

     if (SYSTEM_STATUS_OK != ret_status)
     {
         if (contextCreated)
         {
             ret_status = SYSTEMUTIL_CTX_ContextDestroy(f_umr_sytemutil_ctx);
             if (ret_status != SYSTEMUTIL_STATUS_OK)
             {
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                        "SYSTEMUTIL_CTX_ContextDestroy() f_umr_sytemutil_ctx failed with status = 0x%X", ret_status));
                 ret_status = SYSTEM_STATUS_NOT_OK;
             }
         }

         if (xml_contextCreated)
         {
             ret_status = SYSTEMUTIL_CTX_ContextDestroy(g_umr_xml_ctx);
             if (ret_status != SYSTEMUTIL_STATUS_OK)
             {
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                        "SYSTEMUTIL_CTX_ContextDestroy() g_umr_xml_ctx failed with status = 0x%X", ret_status));
                 ret_status = SYSTEM_STATUS_NOT_OK;
             }
         }

         if (memPoolAlloc)
         {
             ret_status = UMR_MEM_POOL_FreeMemory((void *)f_umr_stack_addr);
             if (ret_status != SYSTEM_STATUS_OK)
             {
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                        "UMR_MEM_POOL_FreeMemory() failed with status = 0x%X", ret_status));
                 ret_status = SYSTEM_STATUS_NOT_OK;
             }
         }

         if (queueCreated)
         {
             ret_status = SYSTEMITC_API_DeleteEventQueue(&f_umr_queue_handle);
             if (ret_status != SYSTEMITC_OK)
             {
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                        "SYSTEMITC_API_DeleteEventQueue() failed with status = 0x%X", ret_status));
                 ret_status = SYSTEM_STATUS_NOT_OK;
             }
         }

         if (memPoolCreated)
         {
             ret_status = UMR_MEM_POOL_Destroy();
             if (ret_status != SYSTEM_STATUS_OK)
             {
                 UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task_Create", \
                        "UMR_MEM_POOL_Destroy() failed with status = 0x%X", ret_status));
                 ret_status = SYSTEM_STATUS_NOT_OK;
             }
         }

         /*This is a failure case and we cleaned up. The value of return stat may be overwritten
         by calls above. SO again set it to error*/
         ret_status = SYSTEM_STATUS_NOT_OK;
     }

     UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_Task_Create", \
            "Called by task %03lu Status = 0x%X", CORE_GET_TASK_ID, ret_status));

     return (ret_status);
 }

/******************************************************************************
 *  Function Name : UMR_CtxPrintLog
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static ULONG UMR_CtxPrintLog(UBYTE *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/******************************************************************************
 *  Function Name : UMR_CtxPrintError
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static ULONG UMR_CtxPrintError(UBYTE *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/******************************************************************************
 *  Function Name : UMR_MEM_POOL_Create
 *****************************************************************************/
 /*!
 *  \brief        : create mem pool
 *
 *  \param[in]    : void
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/

static SYSTEM_STATUS UMR_MEM_POOL_Create (void)
{
    SYSTEMCONFIG_HANDLE           cfg_handle          = SYSTEMCONFIG_HANDLE_INVALID;
    SYSTEM_STATUS                 ret_system_status   = SYSTEM_STATUS_OK;
    SYSTEM_STATUS                 ret_status          = SYSTEM_STATUS_OK;
    ULONG                         umr_pool_size;
    ULONG                         string_length;
    UBYTE                         mempool_name_buffer[UMR_MAX_CONFIG_LENGTH];

    do
    {
        ret_system_status = SYSTEMCONFIG_OpenFile(UMR_CONFIG_FILE, &cfg_handle);
        if ((SYSTEMCONFIG_STATUS_OK != ret_system_status) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "SYSTEMCONFIG_OpenFile() failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                UMR_SECTION_MEMPOOL,
                                UMR_POOL_SIZE,
                                (uint32_t *)&umr_pool_size);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "UMR config read pool size failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_MEM_POOL_Create", "UMR_POOL_SIZE return status 0x%X size %lu",ret_system_status,umr_pool_size));

        string_length = UMR_MAX_CONFIG_LENGTH;
        ret_system_status = SYSTEMCONFIG_GetStringValue(cfg_handle,
                                UMR_SECTION_MEMPOOL,
                                UMR_POOL_NAME,
                                (uint32_t *)&string_length,
                                (char *)&mempool_name_buffer[0]);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "UMR read pool name from Config File failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_MEM_POOL_Create",
                "UMR_POOL_NAME ret_status 0x%X name %s",ret_system_status,mempool_name_buffer));

        ret_system_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(
                                &g_umr_pool_handle,
                                (char *)&mempool_name_buffer[0],
                                NULL,
                                umr_pool_size);
        if ((MEMMAN_API_STATUS_OK != ret_system_status) || (NULL == g_umr_pool_handle))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "MEMMAN_API_MemoryPoolCreateFixedSizeP() failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        /*If we reached here , it means all previous steps were successful*/
        UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_MEM_POOL_Create", "Have sucessfully created mem pool"));
        ret_status = SYSTEM_STATUS_OK;

    }
    while(FALSE);

    if(SYSTEMCONFIG_HANDLE_INVALID != cfg_handle)
    {
        ret_system_status = SYSTEMCONFIG_CloseFile(cfg_handle);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_Create", \
                   "SYSTEMCONFIG_CloseFile() failed with status = 0x%X", ret_system_status));
            ret_status = SYSTEM_STATUS_NOT_OK;
        }
    }

    return (ret_status);
}

/******************************************************************************
 *  Function Name : UMR_MEM_POOL_AllocateMemory
 *****************************************************************************/
 /*!
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 *  \param[out]    : umr_alloc_ptr pointer to pool
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/

SYSTEM_STATUS UMR_MEM_POOL_AllocateMemory(
                                uint32_t  size_to_allocate,
                                void **   umr_alloc_ptr)
{
    SYSTEM_STATUS       ret_status = SYSTEM_STATUS_OK;

    do
    {
        if (NULL == g_umr_pool_handle)
        {
            ret_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_AllocateMemory", \
                   "mem pool handle failed umr_alloc_handle:NULL"));
            break;
        }

        *umr_alloc_ptr = MEMMAN_API_AllocStaticP(
                                g_umr_pool_handle,
                                size_to_allocate);

        if(NULL == *umr_alloc_ptr)
        {
            ret_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_AllocateMemory", \
                            "MEMMAN_API_AllocStaticP() failed with status = 0x%X",
                            ret_status, g_umr_pool_handle, size_to_allocate));
            break;
        }

        ret_status = SYSTEM_STATUS_OK;
    }
    while(FALSE);

    return (ret_status);
}


/******************************************************************************
 *  Function Name : UMR_MEM_POOL_FreeMemory
 *****************************************************************************/
 /*!
 *  \brief        : Free memory pool
 *
 *  \param[in]    : umr_alloc_ptr
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS UMR_MEM_POOL_FreeMemory (void * umr_alloc_ptr)
{
    SYSTEM_STATUS          ret_status = SYSTEM_STATUS_NOT_OK;

    do
    {
        if (NULL == g_umr_pool_handle)
        {
            ret_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_FreeMemory", \
                            "umr pool handle failed umr_alloc_handle:NULL"));
            break;
        }

        ret_status = MEMMAN_API_FreeStaticP(
                                g_umr_pool_handle,
                                umr_alloc_ptr);

        if(MEMMAN_API_STATUS_OK != ret_status)
        {
            ret_status = SYSTEM_STATUS_NOT_OK;
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_MEM_POOL_FreeMemory", \
                            "MEMMAN_API_FreeStaticP() failed with status = 0x%X", ret_status));
        }

    } while(FALSE);

    return (ret_status);
}

/******************************************************************************
 *  Function Name : UMR_MEM_POOL_CtxAllocMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : size
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static  void* UMR_MEM_POOL_CtxAllocMem(ULONG size)
{
    void    *umr_context_alloc = NULL;

    UMR_MEM_POOL_AllocateMemory(size, &umr_context_alloc);
    return (umr_context_alloc);
}


/******************************************************************************
 *  Function Name : UMR_MEM_POOL_CtxFreeMem
 *****************************************************************************/
 /*!
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : ptBuffer
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static  SYSTEM_STATUS UMR_MEM_POOL_CtxFreeMem(void *ptBuffer)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_OK;

    /* To Avoid PC Lint Warning */
    ptBuffer = ptBuffer;

    ret_status = UMR_MEM_POOL_FreeMemory(ptBuffer);

    return ret_status;
}

/*******************************************************************************
                         UPnP Media Renderer TASK
********************************************************************************/
/******************************************************************************
 *  Function Name : UMR_Task
 *****************************************************************************/
 /*!
 *  \brief        : Task for UMR.
 *
 *  \param[in]    : payload if any.
 *
 *  \return       : None
 *
 *****************************************************************************/
static void *UMR_Task(void *p_payload)
{
    UMR_MESSAGE       *msg = NULL;
    SYSTEM_STATUS     ret_status = SYSTEM_STATUS_NOT_OK;
    UMR_EVENT         event = UMR_EV_INVALID;
    ULONG             payload_size = UMR_SYSTEMITC_API_MAX_PAYLOAD_SIZE;

    /* To Avoid PC Lint Warning */
    p_payload = p_payload;

    for(;;)
    {
        if (NULL == (msg = MEMMAN_API_AllocStaticP(g_umr_pool_handle,
                                                sizeof(UMR_MESSAGE))))
        {
            UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task", \
                "MEMMAN_API_AllocStaticP() failed with status = 0x%X", ret_status));
        }
        else
        {
            UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_Task", \
                   "SYSTEMITC_API_PendEvent() waiting for event"));
            ret_status = SYSTEMITC_API_PendEvent(&f_umr_queue_handle,
                                                    SYSTEMITC_API_PEND_FOREVER);

            if (SYSTEMITC_OK != ret_status)
            {
                UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task", \
                   "SYSTEMITC_API_PendEvent() failed with status = 0x%X", ret_status));
            }
            else
            {
                payload_size = sizeof(UMR_MESSAGE);

                ret_status = SYSTEMITC_API_ReadEvent(&f_umr_queue_handle,
                                            (uint32_t *)&event,
                                            (void *)msg,
                                            (uint32_t *)&payload_size);

                if (SYSTEMITC_OK == ret_status)
                {
                    if((event > UMR_EV_INVALID) && (event < UMR_AVT_MAX_VAL))
                    {
                        if(NULL != msg->handler)
                        {
                            msg->handler(event, (msg->payload));
                        }
                        else
                        {
                            ret_status = SYSTEM_STATUS_NOT_OK;
                            UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_Task", \
                                        "CAUTION :: msg->handler is NULL"));
                        }
                    }
                    else
                    {
                        ret_status = SYSTEM_STATUS_NOT_OK;
                        UMR_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "UMR_Task", \
                                    "CAUTION :: INVALID EVENT !! "));
                    }
                }
                else
                {
                    UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "UMR_Task", \
                                "SYSTEMITC_API_ReadEvent() failed with status = 0x%X", ret_status));
                    ret_status = SYSTEM_STATUS_NOT_OK;
                }
            }
            (void)MEMMAN_API_FreeStaticP(g_umr_pool_handle, msg);
            msg = NULL;
        }
    }
}

/*******************************************************************************
* UMR_AddElemToQ
*  Function Name : UMR_AddElemToQ
*  Description   : To add element to queue. This queue is used to serialize
*				 requests to Engine, so that APP task does not get full.
*  Parameters    : qHead - head of Q
*			      qTail  - tail of Q
				payload - payload to be inserted into Q
				qCount - number of elements in Q
				maxQSize - max size of Q
*  Changes       :
*
*  Returns       : .
*
******************************************************************************/

SYSTEM_STATUS UMR_AddElemToQ(UMR_EVENT_QUEUE ** qHead, UMR_EVENT_QUEUE **qTail,void ** payload,int *qCount,int maxQSize)
{
	UMR_EVENT_QUEUE *newElem = NULL;
	SYSTEM_STATUS retStatus = SYSTEM_STATUS_NOT_OK;

	UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_AddElemToQ", \
					"UMR_AddElemToQ() qcount %d, maxSize %d\n", *qCount, maxQSize));

	if (*qCount < maxQSize)
	{
		newElem = (UMR_EVENT_QUEUE *)MEMMAN_API_AllocStaticP(g_umr_pool_handle,sizeof(UMR_EVENT_QUEUE));
		if (newElem != NULL)
		{
			newElem->ev_payload = *payload;
			newElem->next = NULL;
			if (*qCount == 0)
			{
				*qTail=newElem;
				*qHead = *qTail;
			}
			else
			{
				(*qTail)->next = newElem;
				*qTail=newElem;
			}
			*qCount = *qCount+1;
			retStatus = SYSTEM_STATUS_OK;
		}
		else
		{
			UMR_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE, "AddElemToQ", \
				"AddElemToQ() mem alloc failed \n"));
		}
	}
	else
	{
		UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "AddElemToQ", \
						"AddElemToQ() Q FULL\n"));
	}
	return retStatus;
}

/*******************************************************************************
* UMR_RemoveElemFromQ
*  Function Name : UMR_RemoveElemFromQ
*  Description   : To remove element from queue. This queue is used to serialize
*				 requests to Engine, so that APP task does not get full.
*  Parameters    : qHead - head of Q
*			      qTail  - tail of Q
				payload - payload to be inserted into Q
				qCount - number of elements in Q
*  Changes       :
*
*  Returns       : .
*
******************************************************************************/

SYSTEM_STATUS UMR_RemoveElemFromQ(UMR_EVENT_QUEUE ** qHead, UMR_EVENT_QUEUE **qTail,void** payload,int *qCount)
{
	UMR_EVENT_QUEUE *tempElem = NULL;
	SYSTEM_STATUS retStatus = SYSTEM_STATUS_NOT_OK;
	*payload = NULL;
	UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_RemoveElemFromQ", \
					"UMR_RemoveElemFromQ() qcount %d\n",*qCount));

	if (*qHead == NULL)
	{
		UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveElemFromQ", \
						"Q EMPTY \n"));
	}
	else
	{
		tempElem = *qHead;
		*qHead = (*qHead)->next;

		*qCount = *qCount-1;
		if (*qCount == 0)
		{
			*qTail = NULL;
		}
	}

	if (tempElem != NULL)
	{
		*payload = tempElem->ev_payload;
		if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_FreeStaticP(g_umr_pool_handle, tempElem)))
		{
			UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "RemoveElemFromQ", \
						"Failed to free memory \n"));
		}
		retStatus = SYSTEM_STATUS_OK;
	}
	return retStatus;
}

/* UMR Virtual Devices Enabling and Disabling(Controlling Services)*/

/*******************************************************************************
* UMR_Control_Services
*  Function Name : UMS_ControlServices
*  Description   : Controlling all UMR services, Enable/Disable a perticular service
*  Parameters    : UPNP_SERVICES UPnPService, Service flag which says a perticular
                    service to be Enabled or Disabled
                   BOOLEAN enable_disable_flag, Enable or Disable flag
*  Changes       :
*
*  Returns       : .SYSTEM_STATUS_OK/SYSTEM_STATUS_NOT_OK
*
******************************************************************************/

SYSTEM_STATUS UMR_ControlServices(UPNP_SERVICES UPnPService, BOOLEAN enable_disable_flag)
{
    SYSTEM_STATUS l_status = SYSTEM_STATUS_OK;

    UMR_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMR_ControlServices", "ENTRY"));

    UMR_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "UMR_ControlServices", \
        "Services Enum = 0x%x, falg = %d\n", UPnPService, enable_disable_flag));

    /* Enable/Disable RCS Service */
    if(UPnPService & UPNP_SERVICES_MEDIARENDERER_RCS)
    {
        if((BOOL)enable_disable_flag == TRUE)
        {
            /* Enable RCS Service */
            if(SYSTEM_STATUS_OK != RCS_StartService())
            {
                l_status = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            /* Disable RCS Service */
            if(SYSTEM_STATUS_OK != RCS_StopService())
            {
                l_status = SYSTEM_STATUS_NOT_OK;
            }
        }
    }

    /* Enable/Disable AVT Service */
    if(UPnPService & UPNP_SERVICES_MEDIARENDERER_AVT)
    {
        if((BOOL)enable_disable_flag == TRUE)
        {
            /* Enable AVT Service */
            if(SYSTEM_STATUS_OK != AVT_StartService())
            {
                l_status = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            /* Disable AVT Service */
            if(SYSTEM_STATUS_OK != AVT_StopService())
            {
                l_status = SYSTEM_STATUS_NOT_OK;
            }
        }
    }

    /* Enable/Disable CM Service */
    if(UPnPService & UPNP_SERVICES_MEDIARENDERER_CM)
    {
        if((BOOL)enable_disable_flag == TRUE)
        {
            /* Enable CM Service */
            if(SYSTEM_STATUS_OK != CM_StartService())
            {
                l_status = SYSTEM_STATUS_NOT_OK;
            }
        }
        else
        {
            /* Disable CM Service */
            if(SYSTEM_STATUS_OK != CM_StopService())
            {
                l_status = SYSTEM_STATUS_NOT_OK;
            }
        }
    }

    UMR_DBG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMR_ControlServices", \
           "EXIT status = 0x%x", l_status));
    return l_status;
}

/*******************************************************************************
 *
 *  Function Name : UMR_STRDUP
 *  Description   : Creates a copy of the input string and returns a pointer to the copy
 *                  Note !!!!! - The buffer for the copy is allocated from g_umr_pool_handle pool handle so
 *                  receiver is responsible for releasing the buffer after the use
 *  Parameters    : None
 *
 *
 *  Returns       : Pointer to the copy of the string on success
 *                  NULL - On failure
 *
 ******************************************************************************/

char * UMR_STRDUP(const char *str)
{
    char *copy = NULL;

    if(NULL != str)
    {
        copy = MEMMAN_API_AllocStaticP(g_umr_pool_handle,
                                       strlen(str) + 1);
        if (copy != NULL)
        {
           strcpy(copy, str);
        }
    }

    return (copy);
}


