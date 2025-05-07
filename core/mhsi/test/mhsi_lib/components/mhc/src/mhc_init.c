/*****************************************************************************
*  Copyright (c) 2001       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : MH Core
*  Task/Module Name    : MHC Initialisation
*  File Name           : mhc_init.c
*  Author              : Ramesh Babu P
*  Originated          : 05/11/2008
*
*  Description         : MHC Initialisation code
*
******************************************************************************/

/* Intramodule includes */
#include <stdint.h>
#include <string.h>
#include "stdbool.h"
#include "system_common.h"
#include "diag_log.h"
#include "memman.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"

#include "apimhc.h"
#include "diag_log.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"


#define MHC_UTIL_SECTION_GENERAL  "MHC_GENERAL"
#define MHC_COMP_NAME             "MHCP"

/* Variable to store the current run level of MHC */
MHC_RUN_LEVEL g_mhc_run_level = MHC_RUN_LEVEL_START;

/* Varible to know whether MHC's interface is initialised or not */
uint16_t g_mhc_init_cnt = 0;

/* Variable to Get the Maximum session memory size to store session*/
static uint32_t g_mhc_max_session_size = 0;

static uint32_t g_mhc_module_priority = 0;

/* MHC mutexs */
SYSTEMUTIL_THR_Mutex_t      g_mhc_mutex_if;
SYSTEMUTIL_THR_MutexAttr_t  g_mhc_mutex_attr_if;

/* Component id for debug logs */
DIAG_LOG_uiSegmentId_t g_mhc_logging_id = DIAG_LOG_INVALID_SEGMENTID;

extern SYSTEMUTIL_CTX_Context f_mhc_sytemutil_ctx;

/* Static function of the file */
static MHC_API_STATUS MHC_Init ( MHC_API_TAG data );
static MHC_API_STATUS MHC_Term ( MHC_API_TAG data );
static MHC_API_STATUS MHC_INIT_Destroy_Mutexes(void);

/******************************************************************************
 *  Function Name : MHC_INIT_Destroy_Mutexes
 *****************************************************************************/
 /*!
 *  \brief          This will destroy mutexes which MHC and it's client were
 *                  using.
 *
 *                  Note: This call will return only after client free's the
 *                  mutexes.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_INIT_Destroy_Mutexes(void)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    /* Don't expect return status of Mutex destroy call since client may hold the
        mutex and never free it some cases. So simply reset the mutex status as
        like other fusion components are doing it. When client wakes up from
        run level shutdown they will ultimately call run level prepare and activate,
        with this mutex once again will be initialized properly */
    if (MHC_API_STATUS_OK != SYSTEMUTIL_THR_MutexDestroy(&g_mhc_mutex_if))
    {
        memset(&g_mhc_mutex_if, 0, sizeof(g_mhc_mutex_if));
    }

    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_API_Init
 ****************************************************************************/
 /*!
 *  \brief          Once the MHC enters active state (run level active) it is
 *                  ready for usage. At this point client/caller has to
 *                  initialize the interface using this interface. This
 *                  interface will enable all other interface that can be
 *                  used by client/caller to access MHC functionality.
 *                  Data parameter is not used but can be used in future.
 *
 *  \param[in]      data - Reserved for future use.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre            MH carousel was at active run level.
 *
 *  \post           MH carousel interface ready for use.
 *
 *****************************************************************************/
 MHC_API_STATUS MHC_API_Init ( MHC_API_TAG data )
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_API_Init");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);
    return_status = MHC_Init (data);

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_API_Term
 *****************************************************************************/
 /*!
 *  \brief          This interface will terminate the MH carousel interface.
 *                  It would destroy all the clients, sessions and module data.
 *                  MHC would release all the dynamically requested memory to
 *                  store module data.
 *                  Data parameter is not used but can be used in future.
 *
 *  \param[in]      data - Reserved for future use.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *
 *  \pre            MH carousel was initialized and ready.
 *
 *  \post           MH carousel interface will be terminated.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_Term ( MHC_API_TAG data )
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("MHC_API_Term");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* Do-while to check parameters and break */
    do
    {
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            break;
        }

        /* Parameter validation done */
        return_status = MHC_Term (data);

    } while (false);


    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return return_status;
}

/*****************************************************************************
 *  Function Name : MHC_Init
 ****************************************************************************/
 /*!
 *  \brief          This shall be the first call to MH carousel from Client.
 *                  Each client must call this interface, before using any
 *                  other interface of MHC.
 *
 *  \param[in]      data - Reserved for future use.
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *                  MHC_API_STATUS_MHC_ALREADY_INITIALIZED,
 *                  MHC_API_STATUS_RESOURCE_CREATE_FAILED.
 *
 *  \pre            MH carousel was not initialized.
 *
 *  \post           MH carousel is initialized and ready for use.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_Init ( MHC_API_TAG data )
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;

    /* To Avoid PC Lint Warning */
    data = data;

    /* Increment per call(Per client one call is expected).
       MHC doesnot expects more than 65535 clients */
    if (g_mhc_init_cnt < MAX_VALUE_OF_USHORT)
    {
        g_mhc_init_cnt++;
    }

    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_Term
 *****************************************************************************/
 /*!
 *  \brief          This interface will terminate the MHC Interface.
 *
 *  \param[in]      data - Reserved for future use.
 *
 *  \return         MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK,
 *
 *  \pre            MH carousel was initialized and ready.
 *
 *  \post           MH carousel will be un-initialized.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_Term ( MHC_API_TAG data )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    /* To Avoid PC Lint Warning */
    data = data;

    /* Decrement per call(Per client one call is expected) */
    if (g_mhc_init_cnt > 0)
    {
        g_mhc_init_cnt--;
    }

    return return_status;
}

/*lint -e550*/ /* version_string not getting used */
/******************************************************************************
 *  Function Name : MHC_GetVersionString
 *****************************************************************************/
 /*!
 *  \brief          This interface returns the current version of the MH
 *                  carousel in NULL terminated string pointed by
 *                  version_string parameter.
 *
 *                  Notes:
 *                  The string pointed by version_string shall be used
 *                      as READ only. Client should take care not to modify
 *                      this value directly or indirectly.
 *
 *  \param[out]     version_string - Pointer to the version string.
 *
 *  \return         MHC_API_STATUS_OK - Request executed successfully.
 *
 *  \pre            None.
 *
 *  \post           None.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_GetVersionString ( uint8_t * version_string )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MHC_GetVersionString");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    version_string = (uint8_t *)MHC_GetVersion();

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);

    return (return_status);
}
/*lint +e550*/

/******************************************************************************
 *  Function Name : MHC_RunLevelRequest
 *****************************************************************************/
 /*!
 *  \brief          Request the component to enter the specified run level.
 *                  The MHC takes action based on the run level.
 *
 *  \param[in]      new_run_level - New run level in which component should
 *                  enter.
 *  \param[in]      component_handle - Unique component handle.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid state.
 *                      MHC_API_STATUS_RESOURCE_CREATION_FAILED - One of the
 *                          resource (semaphore or queue or task) creations
 *                          failed.
 *
 *  \pre            MH carousel can move the requested run level from
 *                  current run level.
 *
 *  \post           MH carousel will enter a new run level.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_RunLevelRequest (
                        MHC_RUN_LEVEL   new_run_level,
                        uint32_t        component_handle )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_REGISTER_INFO       register_info;

    DIAG_DECLARE_FUNCTION("MHC_RunLevelRequest");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    /* To Avoid PC Lint Warning */
    component_handle = component_handle;

    /* Take action based on new run level */
    switch (new_run_level)
    {
        case MHC_RUN_LEVEL_INITIALISE:
            /* This run level initializes the internal data structures
                        of the MHC component.*/
            if (MHC_RUN_LEVEL_SHUTDOWN == g_mhc_run_level ||
                MHC_RUN_LEVEL_STANDBY  == g_mhc_run_level ||
                MHC_RUN_LEVEL_START    == g_mhc_run_level )
            {
                if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Middleware Diag initliaze  failed"));
                }
                else if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                                        (const char*)MHC_COMP_NAME,
                                                        (uint32_t)strlen((const char*)MHC_COMP_NAME),
                                                        NULL,
                                                        &g_mhc_logging_id ))
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Middleware Diag Registration failed"));
                }
                else if (MHC_API_STATUS_OK != MHC_INIT_CMC_Intialise())
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("CMCF initliaze failed"));
                }
                else
                {
                    /* TODO: Needs to check previous state and take action of
                                    deleting module and session requests */

                    /* Update globals */
                    g_mhc_init_cnt = 0;
                    g_mhc_run_level = new_run_level;

                    /* Update the status */
                    return_status = MHC_API_STATUS_OK;
                }
            }
            else
            {
                return_status = MHC_API_STATUS_INVALID_STATE;
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                 ("Invalid run level. present runlevel: %d",
                 g_mhc_run_level));
            }
            break;

        case MHC_RUN_LEVEL_PREPARE:
            /* This run level will create the required resources for MHC
                             like semaphores, queues and task. */

            if (MHC_RUN_LEVEL_INITIALISE == g_mhc_run_level )
            {
                /* Create MHC task */
                if(MHC_API_STATUS_OK != MHC_MEM_POOL_Create())
                {
                    return_status = MHC_API_STATUS_RESOURCE_CREATION_FAILED;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("MEMMAN_API_BasicMemoryPoolCreateP request failed"));
                }
                else if (MHC_API_STATUS_OK != MHC_Task_Create())
                {
                    return_status = MHC_API_STATUS_RESOURCE_CREATION_FAILED;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("MHC_Task_Create() request failed"));
                }
                else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_MutexInit(
                                                    &g_mhc_mutex_if,
                                                    &g_mhc_mutex_attr_if,
                                                    f_mhc_sytemutil_ctx))
                {
                    return_status = MHC_API_STATUS_RESOURCE_CREATION_FAILED;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("SYSTEMUTIL_THR_MutexInit(g_mhc_mutex_if) request failed"));
                }
                else if (MHC_API_STATUS_OK !=  MHC_MEM_CONFIG_SetAndAllocate())
                {
                    return_status = MHC_API_STATUS_RESOURCE_CREATION_FAILED;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("MHC_MEM_CONFIG_SetAndAllocate request failed"));
                }
                else
                {
                    /* Update globals */
                    g_mhc_init_cnt = 0;
                    g_mhc_run_level = new_run_level;

                    /* Update the status */
                    return_status = MHC_API_STATUS_OK;
                }
            }
            else
            {
                return_status = MHC_API_STATUS_INVALID_STATE;
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                 ("Invalid run level. present runlevel: %d",
                 g_mhc_run_level));
            }
            break;

        case MHC_RUN_LEVEL_ACTIVE:
            /* In this run level, MHC will register the callback function
                            to get appropriate events from middleware for PMT update and
                            media connection update. This will make MHC ready for usage. */

            if (MHC_RUN_LEVEL_PREPARE == g_mhc_run_level )
            {
                /* Register callback functions with middleware */
                register_info.type = MHC_CALLBACK_TYPE_PMT_UPDATE;
                register_info.callback.pmt_update = MHCX_PmtUpdate;

                if (MHC_API_STATUS_OK !=
                        MHCP_RegisterCallback(register_info))
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("MHCP_RegisterCallback(PMT) failed"));
                }
                else
                {
                    register_info.type =
                        MHC_CALLBACK_TYPE_MEDIA_CONNECTION_UPDATE;
                    register_info.callback.media_connection_update =
                        MHCX_MediaConnectionUpdate;
                    if (MHC_API_STATUS_OK !=
                                MHCP_RegisterCallback(register_info))
                    {
                        return_status = MHC_API_STATUS_NOT_OK;
                        DIAG_LOG_ERROR(MHC_TRACE_INFO,
                            ("MHCP_RegisterCallback(Media Connection) failed"));
                    }
                    else
                    {
                        /* Update globals */
                        g_mhc_init_cnt = 0;
                        g_mhc_run_level = new_run_level;

                        /* Update the status */
                        return_status = MHC_API_STATUS_OK;

                        /* g_mhc_init_cnt is made to valid value to intilialise MHC
                           for root as at the initial MHC_API_INIT is yet not called */
                        g_mhc_init_cnt++;

                        /* Needs to create one internal client. */
                        if ( MHC_API_STATUS_OK != MHC_TRIGGER_Init())
                        {
                            return_status = MHC_API_STATUS_NOT_OK;
                            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                                ("MHC_TRIGGER_Init() failed"));
                        }
                        g_mhc_init_cnt--;
                    }
                }
            }
            else
            {
                return_status = MHC_API_STATUS_INVALID_STATE;
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                 ("Invalid run level. present runlevel: %d",
                 g_mhc_run_level));
            }
            break;

        case MHC_RUN_LEVEL_PVR:
            if (g_mhc_run_level != MHC_RUN_LEVEL_ACTIVE)
            {
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("Invalid state for activating run level %d, the existing state is %d",
                    new_run_level, g_mhc_run_level));
                return_status = MHC_API_STATUS_INVALID_STATE;
            }
            else
            {
                g_mhc_run_level = new_run_level;
                return_status = MHC_API_STATUS_OK;
            }
            break;

        case MHC_RUN_LEVEL_STANDBY:
            /* TODO needs to implement. */
            g_mhc_run_level = new_run_level;
            return_status = MHC_API_STATUS_OK;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("run level %d is not supported.", new_run_level));
            break;

        case MHC_RUN_LEVEL_SHUTDOWN:
            if (MHC_RUN_LEVEL_STANDBY != g_mhc_run_level ||
                MHC_RUN_LEVEL_SHUTDOWN != g_mhc_run_level)
            {
                if (MHC_API_STATUS_OK != MHC_Task_Delete())
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("task delete failed"));
                }
                else if (MHC_API_STATUS_OK != MHC_INIT_Destroy_Mutexes())
                {
                     return_status = MHC_API_STATUS_NOT_OK;
                     DIAG_LOG_ERROR(MHC_TRACE_INFO,
                         ("mutex destroy failed"));
                }
                else if (MHC_API_STATUS_OK != MHC_MEM_POOL_Destroy())
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("Destroy of system utils failed."));
                }
                else if (MHC_API_STATUS_OK != MHC_INIT_CMC_Terminate())
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("CMCF terminate failed."));
                }
                else if(DIAG_LOG_STATUS_SUCCESS !=
                    DIAG_LOG_UnregisterTraceSegment(g_mhc_logging_id))
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Middleware Diag Unregistration failed"));
                }
                else if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Term())
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Middleware Diag Termination failed"));
                }
                else
                {
                    return_status = MHC_API_STATUS_OK;
                    g_mhc_run_level = new_run_level;
                }
            }
            else
            {
                return_status = MHC_API_STATUS_INVALID_STATE;
                DIAG_LOG_ERROR(MHC_TRACE_INFO,
                 ("Invalid run level. present runlevel: %d",
                 g_mhc_run_level));
            }
            break;

        default:
            return_status = MHC_API_STATUS_INVALID_STATE;
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                ("Invalid run level. Current : %d New: %d",
                g_mhc_run_level, new_run_level));
            break;
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_MEM_CONFIG_SetAndAllocate
 ****************************************************************************/
 /*!
 *  \brief         This function reads the config file and gets the max client,
 *                 session,module and sesssion size. Allocates memory for
 *                 client,session & module and resets its values.
 *
 *  \return        MHC_API_STATUS_OK,
 *                 MHC_API_STATUS_NOT_OK,
 *
 *  \pre           config file to be present.
 *
 *  \post          mhc intiliazes its datastructure.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MEM_CONFIG_SetAndAllocate (void)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    SYSTEM_STATUS           ret_system_status;
    SYSTEMCONFIG_HANDLE     cfg_handle;
    uint32_t                mhc_client_value = 0;
    uint32_t                mhc_session_value = 0;
    uint32_t                mhc_module_value = 0;
    uint32_t                mhc_module_notify_node_value = 0;
    uint32_t                mhc_max_media_conn = 0;
    uint32_t                mhc_max_services = 0;
    uint32_t                mhc_max_roots = 0;
    uint32_t                mhc_max_client_notification = 0;

    DIAG_DECLARE_FUNCTION("MHC_MEM_CONFIG_SetAndAllocate");
    do
    {
        ret_system_status = SYSTEMCONFIG_OpenFile(MHC_CONFIG_FILE,&cfg_handle);

        if ((SYSTEMCONFIG_STATUS_OK != ret_system_status) && (NULL != (void *)cfg_handle))
        {
             DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC Open Config File failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                          MHC_UTIL_SECTION_GENERAL,
                                                          "MHC_MAX_CLIENT",
                                                          &mhc_client_value);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read max cleint failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }
        return_status = MHC_CLIENT_MaxClientSetAndAllocate((uint8_t)mhc_client_value);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config allocate max client failed return status %d",
                return_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                          MHC_UTIL_SECTION_GENERAL,
                                                          "MHC_MAX_SESSION",
                                                          &mhc_session_value);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read max session failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        return_status = MHC_SESSION_MaxSessionSetAndAllocate((uint8_t)mhc_session_value);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config allocate max session failed return status %d",
                return_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                          MHC_UTIL_SECTION_GENERAL,
                                                          "MHC_MAX_MODULE",
                                                          &mhc_module_value);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read max module failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        return_status  = MHC_MODULE_MaxModuleSetAndAllocate((uint8_t)mhc_module_value);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config allocate max module failed return status %d",
                return_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }


        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                          MHC_UTIL_SECTION_GENERAL,
                                                          "MHC_MAX_MODULE_NOTIFY_NODE",
                                                          &mhc_module_notify_node_value);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read max module notify node failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        return_status  = MHC_MODULE_MaxModuleNotifyNodeSetAndAllocate((uint8_t)mhc_module_notify_node_value);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config allocate max module notify node failed return status %d",
                return_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        return_status  = MHC_SFM_MaxModuleRequestSetAndAllocate(
                                                (uint16_t)mhc_module_value);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC_SFM_MaxModuleRequestSetAndAllocate failed return status %d",
                return_status));
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                          MHC_UTIL_SECTION_GENERAL,
                                                          "MHC_MAX_SESSION_SIZE",
                                                          &g_mhc_max_session_size);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read max Session Size failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                          MHC_UTIL_SECTION_GENERAL,
                                                          "MHC_MAX_MEDIA_CONNECTION",
                                                          &mhc_max_media_conn);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read max media conn failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        return_status  = MHC_TRIGGER_MaxMediaConnSetAndAllocate((uint8_t)mhc_max_media_conn);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config allocate max media conn failed return status %d",
                return_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                          MHC_UTIL_SECTION_GENERAL,
                                                          "MHC_MAX_SERVICE_PER_MEDIA_CONN",
                                                          &mhc_max_services);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read max services failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }
        mhc_max_services = (mhc_max_services * mhc_max_media_conn);

        return_status  = MHC_TRIGGER_MaxServiceSetAndAllocate((uint8_t)mhc_max_services);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config allocate max services failed return status %d",
                return_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                          MHC_UTIL_SECTION_GENERAL,
                                                          "MHC_MAX_ROOT_PER_SERVICE",
                                                          &mhc_max_roots);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read max roots failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }
        mhc_max_roots = (mhc_max_roots * mhc_max_services);

        return_status  = MHC_TRIGGER_MaxRootSetAndAllocate((uint8_t)mhc_max_roots);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config allocate max roots failed return status %d",
                return_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        mhc_max_client_notification = mhc_max_media_conn * mhc_client_value;
        return_status = MHC_CLIENT_ClientNotificationMaxSetAndAllocate(mhc_max_client_notification);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config allocate max application notification failed return status %d",
                return_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        /* CQ: 865910 */
        ret_system_status = SYSTEMCONFIG_GetIntegerValue(cfg_handle,
                                                          MHC_UTIL_SECTION_GENERAL,
                                                          "MHC_MODULE_PRIORITY",
                                                          &g_mhc_module_priority);
        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config read module priority failed return status %d",
                ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        return_status = MHC_SFM_MaxSFMSessionInfoSetAndAllocate(
                                                (uint16_t)mhc_max_media_conn);
        if (MHC_API_STATUS_OK != return_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC config allocate max sfm session info failed return status %d",
                return_status));
            break;
        }

        ret_system_status = SYSTEMCONFIG_CloseFile(cfg_handle);

        if (SYSTEMCONFIG_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_FATAL(MHC_TRACE_INFO,
                ("MHC thread config file close failed return status %d",
                ret_system_status));
             return_status = MHC_API_STATUS_NOT_OK;
            break;
        }
    }while (false);

    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_INIT_CMC_Intialise
 ****************************************************************************/
 /*!
 *  \brief
 *
 *  \return      MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK
 *
 *  \pre
 *
 *  \post
 *
 *****************************************************************************/
MHC_API_STATUS MHC_INIT_CMC_Intialise(void)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;
    SYSTEM_STATUS  ret_system_status;

    DIAG_DECLARE_FUNCTION("MHC_INIT_CMC_Intialise");

    do
    {
        ret_system_status = MEMMAN_API_Init();
        if (MEMMAN_API_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Memman Init failed:ret_status:0x%x",
                         ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status =  SYSTEMITC_API_Init();
        if (SYSTEMITC_OK != ret_system_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("ALARM Init failed:ret_status:0x%x",
                         ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status =  SYSTEMALARM_Init();
        if (SYSTEMALARM_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("ALARM Init failed:ret_status:0x%x",
                         ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        ret_system_status = SYSTEMTIME_Init();
        if (SYSTEMTIME_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("System Time Init failed:ret_status:0x%x",
                         ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

    } while(false);

    DIAG_LOG_INFO(MHC_TRACE_INFO,
                        ("INIT DONE:ret_status:%x",
                         return_status));
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHC_INIT_CMC_Terminate
 ****************************************************************************/
 /*!
 *  \brief
 *
 *  \return      MHC_API_STATUS_OK,
 *                  MHC_API_STATUS_NOT_OK
 *
 *  \pre
 *
 *  \post
 *
 *****************************************************************************/
MHC_API_STATUS MHC_INIT_CMC_Terminate(void)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;
    SYSTEM_STATUS  ret_system_status;

    DIAG_DECLARE_FUNCTION("MHC_INIT_CMC_Terminate");

    do
    {
        ret_system_status = MEMMAN_API_Term();
        if (MEMMAN_API_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("Memman Term failed:ret_status:0x%x",
                         ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
        }

        ret_system_status = SYSTEMITC_API_Term();
        if (SYSTEMITC_OK != ret_system_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("ITC term failed:ret_status:0x%x",
                         ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
        }

        ret_system_status = SYSTEMALARM_Term();
        if (SYSTEMALARM_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                    ("ALARM Term failed:ret_status:0x%x",
                    ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
        }

        ret_system_status = SYSTEMTIME_Term();
        if (SYSTEMTIME_STATUS_OK != ret_system_status)
        {
            DIAG_LOG_ERROR(MHC_TRACE_INFO,
                        ("System Time Term failed:ret_status:0x%x",
                         ret_system_status));
            return_status = MHC_API_STATUS_NOT_OK;
        }
    }while(false);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_INIT_Get_Session_Size
*****************************************************************************/
 /*!
 *  \brief         Used to get Session section size required at
 *                 session Acquisition.
 *
 *  \param[in]     section_size - pointer to the Section size,
 *
 *  \return        MHC_API_STATUS_OK,
 *                 MHC_API_STATUS_NOT_OK
 *
 *  \pre           None
 *
 *****************************************************************************/
MHC_API_STATUS MHC_INIT_Get_Session_Size(uint32_t* section_size)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MHC_INIT_Get_Session_Size");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if(NULL != section_size)
    {
        *section_size = g_mhc_max_session_size;
    }
    else
    {
        return_status = MHC_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(MHC_TRACE_INFO,
            ("section_size address is NULL"));
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

/* CQ: 865910 */
/******************************************************************************
 *  Function Name : MHC_INIT_Get_module_priority
*****************************************************************************/
 /*!
 *  \brief         Used to get module priority required at
 *                 session Acquisition.
 *
 *  \param[in]     module_priority - pointer to the module priority value
 *
 *  \return        MHC_API_STATUS_OK,
 *                 MHC_API_STATUS_NOT_OK
 *
 *  \pre           None
 *
 *****************************************************************************/
MHC_API_STATUS MHC_INIT_Get_Module_Priority(
                        uint32_t*   module_priority)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("MHC_INIT_Get_Module_Priority");
    DIAG_LOG_FN_ENTRY(MHC_TRACE_INFO);

    if(NULL != module_priority)
    {
        *module_priority = g_mhc_module_priority;
    }
    else
    {
        return_status = MHC_API_STATUS_NOT_OK;
        DIAG_LOG_FATAL(MHC_TRACE_INFO,
            ("module_priority address is NULL"));
    }

    DIAG_LOG_FN_EXIT(MHC_TRACE_INFO,return_status);
    return (return_status);
}

