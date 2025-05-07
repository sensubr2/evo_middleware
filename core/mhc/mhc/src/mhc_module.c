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
*  Task/Module Name    : MHC Module file
*  File Name           : mhc_module.c
*  Author              : Deepa M
*  Originated          : 18/12/2008
*
*  Description         : All module interfaces are defined here
*
*
******************************************************************************/

/* ANSI includes */
#include <string.h>
#include <stdint.h>

/* CMCF/system includes */
#include <stdbool.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "xstd.h"
#include "memman_api.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_port_internal.h"
#include "mhc_utils.h"

#define MHC_DIAG_ID                     (g_mhc_logging_id)
#define MHC_MODULE_SECTION_8_ACQUIRED   (0xFF)
#define MHC_MODULE_SECTION_256_ACQUIRED (0xFFFFFFFF)
#define MHC_MODULE_BITS_IN_WORD         (32)
#define MHC_MODULE_BITS_IN_BYTE         (8)

/* MHC Internal buffer to hold all module info */
static MHC_INT_MODULE_INFO *                f_int_module_info;
static MHC_INT_MODULE_MONITOR_NOTIFY_INFO * f_int_module_monitor_notify_info;
static uint16_t                             f_mhc_max_module;
static uint16_t                             f_mhc_max_module_notify;

/* This dirty variable is needed to avoid accessing f_mhc_max_module_notify
 * in API call MHC_API_MODULE_MonitorModuleVersion on notify mode to return
 * feature not supported
 */
static bool                                 f_is_notify_monitor_supported;

/* Static functions */

static MHC_API_STATUS MHC_MODULE_ActionCloseModule(
                          const MHC_PL_MODULE_CLOSE_MODULE *      payload );

static MHC_API_STATUS MHC_MODULE_ActionDeleteModule(
                          const MHC_PL_MODULE_DELETE_MODULE *     payload );

static MHC_API_STATUS MHC_MODULE_ActionEnableMonitoring(
                          MHC_PL_MODULE_MONITOR_MODULE *    payload );

static MHC_API_STATUS MHC_MODULE_ActionDisableMonitoring(
                          MHC_PL_MODULE_MONITOR_MODULE *    payload );

static MHC_API_STATUS MHC_MODULE_ActionEnableNotifyMonitoring(
                        MHC_PL_MODULE_NOTIFY_MONITORING *   payload );

static MHC_API_STATUS MHC_MODULE_ActionDisableNotifyMonitoring(
                        MHC_PL_MODULE_NOTIFY_MONITORING *   payload );

static MHC_API_STATUS MHC_MODULE_ActionSectionTimedOut(
                          const MHC_PL_MODULE_SECTION_TIMED_OUT * payload );

static MHC_API_STATUS MHC_MODULE_ActionRequestModuleSections (
                          const MHC_PL_REQUEST_MODULE_SECTIONS *  payload );

static MHC_API_STATUS MHC_MODULE_ActionModuleSectionsAcquired (
                          MHC_PL_MODULE_SECTION_ACQUIRED*   payload );

static MHC_API_STATUS MHC_MODULE_ActionRequestAcquiredModule(
                          const MHC_PL_MODULE_REQUEST_ACQUIRED_MODULE * payload );

static MHC_API_STATUS MHC_MODULE_IsValidHandleOrAlreadyOpened(
                          const MHC_API_MODULE_INFO *module_info,
                          MHC_API_HANDLE *          module_handle,
                          MHC_API_HANDLE            session_handle);

static MHC_API_STATUS MHC_MODULE_AllocateStorage (
                          MHC_INT_MODULE_INFO          *module_info,
                          MHC_INT_SESSION_INFO         *session_info,
                          const MHC_INT_SECTION_HEADER *section_info );

static MHC_API_STATUS MHC_MODULE_CheckAndSetModuleParams (
                          MHC_INT_MODULE_INFO           *module_info,
                          const MHC_INT_SECTION_HEADER  *section_info);

static MHC_API_STATUS MHC_MODULE_StoreSection (
                          MHC_INT_MODULE_INFO *    module_info,
                          MHC_INT_SECTION_HEADER * section_info,
                          const uint16_t  *        bits_processed,
                          uint8_t *                section);

static MHC_API_STATUS MHC_MODULE_ProcessPendingFileRequests(
                          MHC_INT_SESSION_INFO *   session_info,
                          uint16_t                   session_array_index);

static MHC_API_STATUS MHC_MODULE_HandleVersionUpdate(
                          MHC_INT_MODULE_INFO *    module_info,
                          MHC_INT_SESSION_INFO *   session_info,
                          uint8_t *                  section_version);

static MHC_API_STATUS MHC_MODULE_GetReturnStatus(
                          MHC_MODULE_STATE         module_state);

static MHC_API_STATUS MHC_MODULE_ProcessSection (
                          MHC_INT_MODULE_INFO *    module_info,
                          MHC_INT_SECTION_HEADER * section_info,
                          MHC_INT_SESSION_INFO*    session_info,
                          MHC_PL_MODULE_SECTION_ACQUIRED * payload,
                          uint16_t                   session_array_index,
                          const uint16_t *           bits_processed,
                          bool     *                 is_module_acquired);

static MHC_API_STATUS MHC_MODULE_Acquired(
                          MHC_INT_MODULE_INFO *    module_info,
                          MHC_INT_SECTION_HEADER * section_info,
                          MHC_INT_SESSION_INFO *   session_info,
                          uint16_t                   session_array_index);

static MHC_API_STATUS MHC_MODULE_SectionCancelAquisition (
                          MHC_INT_MODULE_INFO *    module_info,
                          MHC_INT_SESSION_INFO *   session_info );

static MHC_API_STATUS MHC_MODULE_DeallocateStorage(
                        MHC_INT_MODULE_INFO *   module_info,
                        bool                    name_flag);

static void MHC_MODULE_Reset_Module_Info(
                        MHC_INT_MODULE_INFO *   module_info);

static void MHC_MODULE_Reset_Cache_Module_Info (MHC_INT_MODULE_INFO * module_info);

static MHC_API_STATUS MHC_MODULE_MonitorModule (
                        MHC_INT_MODULE_INFO *       module_info,
                        MHC_API_MODULE_MONITOR_MODE monitor_mode,
                        uint8_t *                   monitor_storage_location,
                        bool                        using_app_container);

static MHC_API_STATUS MHC_MODULE_SuspendModule (
                          MHC_INT_MODULE_INFO *   module_info );

static MHC_API_STATUS MHC_MODULE_ResumeModule (
                          MHC_INT_MODULE_INFO *   module_info );

static MHC_API_STATUS MHC_MODULE_DeleteModule (
                          MHC_API_HANDLE    module_handle,
                          bool              is_sync,
                          bool              notify_client);

static MHC_API_STATUS MHC_MODULE_ResetModule (
                        uint16_t module_array_index);

static MHC_API_STATUS MHC_MODULE_ReRequestModule (
                      MHC_INT_SESSION_INFO *    session_info,
                      MHC_INT_MODULE_INFO  *    module_info);

static MHC_API_STATUS MHC_MODULE_ProcessSectionTimedOut(
                        MHC_INT_MODULE_INFO *               module_info);

static MHC_API_STATUS MHC_MODULE_MonitorAcquireUsingACVersionChanges(
                            MHC_API_HANDLE          session_handle,
                            MHC_INT_MODULE_INFO *   module_info);

static MHC_API_STATUS MHC_MODULE_AllocateModuleSlot(
                            MHC_INT_MODULE_INFO **  module_info,
                            uint16_t *              array_index);

static MHC_API_HANDLE MHC_MODULE_CreateHandle(
                            MHC_API_HANDLE  session_handle,
                            uint16_t        module_array_index);

static MHC_API_STATUS MHC_MODULE_MonitorModuleNotifyEnable (
                            MHC_API_HANDLE      session_handle,
                            const uint8_t *     module_name );

static MHC_API_STATUS MHC_MODULE_AllocateModuleNotifySlot (
                            MHC_INT_MODULE_MONITOR_NOTIFY_INFO ** notify_info);

static MHC_API_STATUS MHC_MODULE_MonitorModuleNotifyDisable (
                            MHC_API_HANDLE      session_handle,
                            const uint8_t *     module_name );

static MHC_API_STATUS MHC_MODULE_GetUpdatedModuleInfoFromAC(
                            const MHC_INT_SESSION_INFO *session_info,
                            MHC_INT_MODULE_INFO        *module_info,
                            MHC_INT_MODULE_INFO        *ac_module_info,
                            bool                       get_ac_info_flag,
                            uint8_t                    new_version);

static MHC_API_STATUS MHC_MODULE_GetModuleInfoFromAC(
                            const MHC_INT_SESSION_INFO *session_info,
                            MHC_INT_MODULE_INFO        *module_info,
                            MHC_API_NM_MODULE_INFO     *nm_module_info);

static MHC_API_STATUS MHC_MODULE_Resume_VersionUpdateModule(
                      uint16_t                session_array_index,
                      MHC_INT_SESSION_INFO *  session_info);

/* CQ 1005497 */
static MHC_API_STATUS  MHC_MODULE_ActionSectionReqCancelSuccess(
                        MHC_PL_SECTION_REQ_CANCEL_SUCCESS*  payload);

/* CQ 1302723 */
static MHC_API_STATUS MHC_MODULE_DeleteAndNotify(
                        const MHC_INT_MODULE_INFO *module_info,
                        uint32_t                  notify_event,
                        MHC_API_TAG               payload);

static MHC_API_STATUS MHC_MODULE_PrepareForOpenModule (
                        MHC_API_HANDLE          session_handle,
                        MHC_API_HANDLE *        module_handle,
                        MHC_API_MODULE_INFO *   module_info,
                        uint32_t                initial_flag,
                        uint8_t                 ac_version,
                        bool *                  is_module_exist);

/*****************************************************************************
 *  Function Name : MHC_MODULE_MaxModuleSetAndAllocate
 ****************************************************************************/
 /*!
 *  \brief          Sets and Allocates the memory for max module .
 *
 *  \param[in]      max_module - value read from config file
 *
 *  \return         MHC_API_STATUS_OK,
 *                      MHC_API_STATUS_NOT_OK
 *
 *  \pre            config file has read the value
 *
 *  \post           mhc intiliazes maximum module
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_MaxModuleSetAndAllocate (uint16_t max_module )
{
    MHC_API_STATUS      return_status= MHC_API_STATUS_OK;
    uint32_t            memory_size = 0;
    uint16_t            module_index = 0u;

    MHC_LOG_FN_ENTRY("MHC_MODULE_MaxModuleSetAndAllocate");

    MHC_LOG_PARAMS(("max_module: %u", max_module));

    memory_size = max_module * sizeof(MHC_INT_MODULE_INFO);
    return_status = MHC_MEM_POOL_AllocateMemory(
                        memory_size,
                        (void **)&f_int_module_info);

    if (MHC_API_STATUS_OK != return_status)
    {
        /* Reset the global value to default. */
        f_mhc_max_module = 0;
        f_int_module_info = NULL;
        return_status = MHC_API_STATUS_NOT_OK;
        MHC_LOG_FATAL(("allocation for module array failed NULL"));
    }
    else
    {
        /* Set the max module value */
        f_mhc_max_module = max_module;
        memset((void *)f_int_module_info, 0, memory_size);

        for( module_index = 0u; module_index < max_module; module_index++)
        {
            MHC_MODULE_ResetModule(module_index);
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/*****************************************************************************
 *  Function Name : MHC_MODULE_MaxModuleNotifyNodeSetAndAllocate
 ****************************************************************************/
 /*!
 *  \brief          Sets and Allocates the memory for max module notify node.
 *
 *  \param[in]      max_module - value read from config file
 *
 *  \return         MHC_API_STATUS_OK,
 *                      MHC_API_STATUS_NOT_OK
 *
 *  \pre            config file has read the value
 *
 *  \post           mhc intiliazes maximum module
 *
 *****************************************************************************/
/* ULive00877918 */
MHC_API_STATUS MHC_MODULE_MaxModuleNotifyNodeSetAndAllocate(
                    uint16_t max_module_notify_node)
{
    MHC_API_STATUS      return_status= MHC_API_STATUS_OK;
    uint32_t            memory_size = 0;
    uint16_t            mod_notify_index;

    MHC_LOG_FN_ENTRY("MHC_MODULE_MaxModuleNotifyNodeSetAndAllocate");

    MHC_LOG_PARAMS(("max_module_notify_node : %u", max_module_notify_node));

    if (max_module_notify_node > 0)
    {
        memory_size = max_module_notify_node * sizeof(MHC_INT_MODULE_MONITOR_NOTIFY_INFO);
        return_status = MHC_MEM_POOL_AllocateMemory(
                            memory_size,
                            (void **)&f_int_module_monitor_notify_info);

        if (MHC_API_STATUS_OK != return_status)
        {
            f_mhc_max_module_notify = 0;
            f_int_module_monitor_notify_info = NULL;
            return_status = MHC_API_STATUS_NOT_OK;
            MHC_LOG_FATAL(("allocation for module array failed NULL"));
        }
        else
        {
            f_mhc_max_module_notify = max_module_notify_node;
            memset((void *)f_int_module_monitor_notify_info, 0, memory_size);
            for( mod_notify_index = 0; mod_notify_index < max_module_notify_node; mod_notify_index++)
            {
                f_int_module_monitor_notify_info[mod_notify_index].module_nmsc_version = 0xFFFF;
            }
        }
        f_is_notify_monitor_supported = true;
    }
    else
    {
        f_mhc_max_module_notify = 0;
        f_int_module_monitor_notify_info = NULL;
        f_is_notify_monitor_supported = false;
    }

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/*****************************************************************************
 *  Function Name : MHC_MODULE_MaxModuleGet
 ****************************************************************************/
 /*!
 *  \brief          This function gives the max module read from config file.
 *
 *  \return         value of max module
 *
 *  \pre
 *
 *  \post
 *
 *****************************************************************************/
uint16_t MHC_MODULE_MaxModuleGet (void)
{
    return (f_mhc_max_module);
}

/*****************************************************************************/
/*                             MODULE INTERFACES                          */
/*****************************************************************************/

/******************************************************************************
 *  Function Name : MHC_API_MODULE_OpenModule
 *****************************************************************************/
 /*!
 *  \brief          This interface shall be used to acquire a new module or
 *                  open an existing module.
 *                  For acquiring a new module, client has to provide a module
 *                  handle value set to null and all other information set as per
 *                  module details. Upon success, MHC shall set module handle to
 *                  a valid value and places a request to acquire module data
 *                  from stream.
 *
 *                  For opening an acquired module using handle, client has to
 *                  provide a valid module handle and other module information
 *                  is ignored by the MHC. Upon success, MHC would post an event
 *                  with current module data.
 *                  For opening an acquired module using module information,
 *                  client has to provide all the relevant details and module
 *                  handle value set to null. Upon success, MHC will set module
 *                  handle to a valid value (same as actual module handle) and
 *                  would post an event with current module data.
 *
 *                  This is asynchronous call.
 *
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  information for the module. The module will be in open
 *                  state once acquired.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to
 *                  client via listener.
 *
 *                  It will post
 *                  "MHC_API_EVENT_MODULE_OPENED" or
 *                  "MHC_API_EVENT_MODULE_TIMEOUT" or
 *                  "MHC_API_EVENT_MODULE_ACQUISITION_FAILED" events to the
 *                  client via listener.
 *
 *                  If the module is timed out, module information shall be
 *                  deleted from MHC and a notification shall be sent to client
 *                  via listener.
 *
 *                  Once the open module request is successfully and client
 *                  receives "MHC_API_EVENT_MODULE_OPENED" event from MHC,
 *                  it can open the module any number of time with the valid
 *                  handle. All the open request should be followed by a closed
 *                  request once the data read is complete.
 *
 *                  For a module whose data is acquired by MHC, every open
 *                  request will post a "MHC_API_EVENT_MODULE_OPENED" event to
 *                  the client with valid data information.
 *
 *                  Notes:
 *                  If module to file was requested then client shall read the
 *                      file only after receiving
 *                      "MHC_API_EVENT_MODULE_OPENED" events.
 *                  If module to file was requested then upon
 *                      "MHC_API_EVENT_MODULE_TIMEOUT" event client shall
 *                      delete the file, MHC will only close it.
 *                  Even on STB reset, it is the responsibility of client
 *                      to delete all the previously collected file (partially
 *                      /fully) as MHC does not have any persistence storage
 *                      about the module / file state.
 *                  It is expected that the client shall registered a valid
 *                      listener before this call. Otherwise no notification
 *                      will be sent to client.
 *                  Module handle parameter cannot be null, but the value
 *                      pointed by it can be null i.e., *module_handle can
 *                      be null.
 *
 *  \param[in]      session_handle - Handle to a session on which
 *                  module is required.
 *  \param[in/out]  module_handle - This is in/out parameter. If it points to
 *                  null value (*module_handle is equal to null) then MHC will
 *                  return a valid handle completing the open request. If it
 *                  is a non-zero value then MHC will try to open the module
 *                  (again) with given handle.
 *  \param[in]      module_info - Pointer to the module information.
 *                  This information will be used by the MHC to acquire
 *                  the section data belonging to the module.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_MODULE_MAX_MODULES_CREATED - Maximum
 *                          modules supported by the MHC are already created.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The given session is created successfully.
 *                  3. If the session is service-dependent then it must be in
 *                      created state.
 *                  4. If the session is TS-dependent then it must in created
 *                     or suspended state.
 *                  5. Maximum number of modules supported by MHC is not created.
 *
 *  \post           New / an existing module request will be added.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_OpenModule (
                      MHC_API_HANDLE        session_handle,
                      MHC_API_HANDLE *      module_handle,
                      MHC_API_MODULE_INFO * module_info)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *  session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_API_MODULE_OpenModule");

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* 1.Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Check for null parameter */
        if ( (NULL == module_handle) || (NULL == module_info) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("INVALID PARAM: module hdl: 0x%08X Info: 0x%08X",
                           module_handle,
                           module_info));
            break;
        }

        /* Check for session handle */
        if (MHC_API_INVALID_HANDLE == session_handle)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        if ((module_info->storage_type == MHC_API_MODULE_STORAGE_TYPE_HDD) &&
                g_mhc_run_level != MHC_RUN_LEVEL_PVR)
        {
            return_status = MHC_API_STATUS_INVALID_STATE;
            MHC_LOG_ERROR(("HDD storage type is not supported for non pvr run level"));
            break;
        }

        MHC_LOG_INFO(("Input Params: session hdl:0x%08X module_id:0x%08X module_size: %u.%u block_size: %u timeout:%u section_timeout: %u storage_type:%u",
                      session_handle,module_info->module_id,
                      module_info->size.msb,
                      module_info->size.lsb,
                      module_info->block_size,
                      module_info->total_timeout_in_ms,
                      module_info->section_timeout_in_ms,
                      module_info->storage_type));

        /* 2.Check if the given session is created successfully */
        session_info = MHC_SESSION_GetSessionInfo(
                                session_handle,
                                MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }

        /* Request for a new module*/
        return_status = MHC_MODULE_OpenModule(
                                session_handle,
                                module_handle,
                                module_info,
                                0,
                                MHC_MODULE_INVALID_AC_VERSION);
    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_INFO(("Output: module hdl : 0x%08X", *module_handle));
    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_MODULE_CloseModule
 *****************************************************************************/
 /*!
 *  \brief          This interface will close the opened module. The module
 *                  shall be closed by the client once the module data is
 *                  read by client as soon as possible.
 *
 *                  On close request, MHC will change the state of the module
 *                  to CLOSED.
 *
 *                  If the module was enabled for monitoring, then MHC will
 *                  schedule the module to get the new version data of the
 *                  module.
 *
 *                  This is an asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS" event along
 *                  with status.
 *
 *                  Notes:
 *                  Every open module request must be followed by close
 *                      request.
 *                  Module monitoring will be suspended till the module is
 *                      in opened state. On close request only module
 *                      monitoring will be enabled.
 *                  Close request will not delete module from MHC.
 *                  Modules which are opened successfully can only be closed.
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The module was requested / opened successfully.
 *
 *  \post           Module moves to close state.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_CloseModule ( MHC_API_HANDLE     module_handle )
{
    MHC_API_STATUS        return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO * module_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_API_MODULE_CloseModule");

    MHC_LOG_PARAMS(("module hdl: 0x%08X", module_handle));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* 1. Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* 2. Check if the module is opened successfully */
        module_info = MHC_MODULE_GetModuleInfo( module_handle );
        if (NULL == module_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("MODULE HANDLE IS INVALID"));
            break;
        }

        /* 3. Check if the module is in open / (suspend & already acquired) state */
        if (!( (MHC_MODULE_STATE_OPENED == module_info->state) ||
             (  (MHC_MODULE_STATE_SUSPENDED == module_info->state) &&
                (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED))) ))
        {
            return_status = MHC_MODULE_GetReturnStatus(module_info->state);
            MHC_LOG_ERROR(("MODULE INVALID STATE"));
            break;
        }

        /* Close the requested module */
        return_status = MHC_MODULE_CloseModule( module_info );

    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);

    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_MODULE_DeleteModule
 *****************************************************************************/
 /*!
 *  \brief          This interface will delete the module. This request will
 *                  free all the memory allocated to the module and close all
 *                  the opened files associated with the module.
 *
 *                  After this request module handle is no longer be valid
 *                  and should not be used by the client. The data pointer
 *                  given to the client for this module should not be
 *                  accessed after this call.
 *
 *                  This is an asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS" event along
 *                  with status.
 *
 *                  Notes:
 *                  Delete will only free the memory allocated by MHC for
 *                      the module and its data storage.
 *                  This call will only close the opened file for module; it
 *                      is the responsibility of client to delete the file
 *                      from HDD (if required).
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *
 *  \pre            1. MHC is initialized.
 *                  2. The module was requested successfully
 *
 *  \post           Module information will be deleted from MHC.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_DeleteModule(
                      MHC_API_HANDLE     module_handle )
{
    MHC_API_STATUS        return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_API_MODULE_DeleteModule");

    MHC_LOG_PARAMS(("module hdl: 0x%08X",module_handle));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Delete the requested module */
        return_status = MHC_MODULE_DeleteModule(
                            module_handle,
                            (bool)false,
                            (bool)true);
    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

MHC_API_STATUS MHC_API_MODULE_DeleteModuleSync(MHC_API_HANDLE   module_handle)
{
    MHC_API_STATUS        return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_API_MODULE_DeleteModuleSync");

    MHC_LOG_PARAMS(("module hdl: 0x%08X",module_handle));

    MHC_IF_LOCK();

    /* Validate parameters */
    do
    {
        /* Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Delete the requested module */
        return_status = MHC_MODULE_DeleteModule(
                            module_handle,
                            (bool)true,
                            (bool)false);
    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_MODULE_MonitorModuleVersion
 *****************************************************************************/
 /*!
 *  \brief          MHC provides the option to monitor as specified in
 *                  MHC_API_MODULE_MONITOR_MODE enumeration.
 *
 *                  MHC_API_MODULE_MONITOR_MODE_ACQUIRE option is to be enabled
 *                  when monitoring and acquiring of version changes are required
 *                  for  more than once i.e on each version change MHC will notify
 *                  the client with MHC_API_EVENT_MODULE_VERSION_CHANGED  event
 *                  and MHC will continue to  monitor again for the next version
 *                  change. Monitoring is continued until monitor disable is performed.
 *
 *                  MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE option would monitor
 *                  and acquire only for one version change.
 *
 *                  MHC_API_MODULE_MONITOR_DISABLE is to disable the monitoring.
 *                  For any of the monitoring option, once monitoring is done
 *                  client should call disable explicitly.
 *
 *                  MHC_API_MODULE_MONITOR_MODE_NOTIFY option would monitor and
 *                  notify for version changes.
 *
 *                  To know if the monitor enable and disable request succeeded,
 *                  two different asynchronous events are posted to the client
 *                  via listener.
 *
 *                  On enabling monitoring MHC will process the request and return
 *                  the status of monitoring request. It would post an event based
 *                  on the request type, MHC_API_EVENT_MODULE_MONITOR_MODE_ACQUIRE_STATUS
 *                  or MHC_API_EVENT_MODULE_MONITOR_MODE_ONCE_ACQUIRE_STATUS or
 *                  MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS to know whether the
 *                  request to monitor the module was successful or not.  The
 *                  payload of this event would give further information on the
 *                  exact status and for notify mode monitoring alone the payload
 *                  will be MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO. If monitoring
 *                  request is successful the return status in payload would contain
 *                  MHC_API_STATUS_OK and in unsuccessful case the return status
 *                  would be status other than MHC_API_STATUS_OK.
 *
 *                  On disabling non-notify mode monitoring MHC will process the
 *                  request and return the status of disable monitoring request.
 *                  It would post an event. MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_STATUS
 *                  or  which would state whether disable was successful or not.
 *                  The payload of this event would give further information on
 *                  the exact status. If disabling request is successful, the
 *                  return status in the payload would contain MHC_API_STATUS_OK
 *                  and if disable request fails, the return status in payload
 *                  will contain status other than MHC_API_STATUS_OK.
 *
 *                  On disabling notify mode monitoring MHC will process the request
 *                  and return the status of disable monitoring request. It would
 *                  post an event MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS
 *                  which would state whether disable was successful or not. The
 *                  payload of this event MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO
 *                  would give further information on the exact status and module
 *                  name for which monitoring was disabled. If disabling request
 *                  is successful, the return status in the payload would contain
 *                  MHC_API_STATUS_OK and if disable request fails, the return
 *                  status in payload will contain status other than MHC_API_STATUS_OK.
 *
 *                  Notes:
 *                  If module monitoring acquisition is enabled and MHC is
 *                      updating the new version data then client cannot open the
 *                      module during this period.
 *                  If Monitoring requested with option
 *                      MHC_API_MODULE_MONITOR_MODE_ACQUIRE, will continue till
 *                      client explicitly disables it.
 *                  For permanent (MHC_API_MODULE_MONITOR_MODE_ACQUIRE) monitoring
 *                      acquisition option, monitoring will be suspended once the
 *                      module is opened. It will resume on close module request
 *                      (automatically).  For (MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE)
 *                      one time monitoring, only if the next new version is yet
 *                      not acquired, monitoring will be suspended on open and
 *                      will resume on close module request automatically.
 *                  Client shall not open or read file (monitor_storage_location)
 *                      provided in monitoring call (in the case of module to
 *                      file request) until notified by MHC.
 *                  Upon event MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC client
 *                      can try acquiring the module through open module call if
 *                      that is an unopened module yet or through monitoring calls
 *                      if that is an opened module.
 *
 *  \param[in]      session_handle - Handle to a valid session.
 *  \param[in]      module_handle - Handle to a valid module.
 *  \param[in]      monitor_type - Monitor_type as defined by
 *                      "MHC_API_MODULE_MONITOR_MODE" enumeration.
 *                      values are
 *                      MHC_API_MODULE_MONITOR_MODE_ACQUIRE - Enables monitoring
 *                              and acquire version changes until monitor disable
 *                              is called
 *                      MHC_API_MODULE_MONITOR_MODE_DISABLE -  This option is to
 *                              disable the monitoring
 *                      MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE -  Enables
 *                              monitoring and acquire only one version update.
 *                              The first version change alone will be acquired
 *                              and then monitoring will be disabled automatically
 *                      MHC_API_MODULE_MONITOR_MODE_NOTIFY - Enables monitoring
 *                              and notifies (acquisition will not be done here)
 *                              the version changes until monitor disable is called
 *                              but this will not acquire the version changes
 *
 *  \param[in]      using_AppContainer - To decide monitoring should happen using
 *                      application container or directly monitoring the module
 *                      itself by using a dedicated filter
 *
 *  \param[in]      monitor_storage_location - Pointer to the null-terminated
 *                      string pointing to the file path, if storage type of the
 *                      module is file (HDD / BFS / POSIX) or pointer to a client
 *                      memory (RAM memory). This storage location shall be used
 *                      to store the updated module data by MHC. This parameter
 *                      is valid only if the module is stored in the file
 *                      (HDD / BFS/ POSIX) or in client memory. Length of this
 *                      string (if it is file path) cannot be greater than
 *                      "MHC_API_MAX_FILE_PATH_LENGTH" including null character.
 *                      MHC will take a copy of this string hence client shall
 *                      free this memory after this function returns.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *                      MHC_API_STATUS_MODULE_ALREADY_MONITORED - If module is
 *                          already being monitored.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Associated session is in active/created/suspended state.
 *                  3. The module is requested & acquired successfully.
 *
 *  \post           Module will enabled/disabled for version update.
 *
 *****************************************************************************/
/* ULive00877918 */
MHC_API_STATUS MHC_API_MODULE_MonitorModuleVersion (
                    MHC_API_HANDLE              session_handle,
                    MHC_API_HANDLE              module_handle,
                    uint8_t *                   module_name,
                    MHC_API_MODULE_MONITOR_MODE monitor_mode,
                    bool                        using_app_container,
                    uint8_t *                   monitor_storage_location )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_INFO *   module_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_API_MODULE_MonitorModuleVersion");

    MHC_LOG_PARAMS(("Input Params: session hdl 0x%08X module hdl 0x%08X module_name %s monitor_mode %d using_app_container %u",
                    session_handle,
                    module_handle,
                    module_name,
                    monitor_mode,
                    using_app_container));

    do
    {
        /* 1.Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        if (session_handle == MHC_API_INVALID_HANDLE)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR( ("Invalid session hdl 0x%08X", session_handle));
            break;
        }
        /* 1.check if disable monitoring is not for notify mode and module handle
         * is invalid.
         * 2.check if non notify mode monitoring has invalid module handle
         */
        if ((monitor_mode != MHC_API_MODULE_MONITOR_MODE_NOTIFY) &&
            (monitor_mode != MHC_API_MODULE_MONITOR_MODE_DISABLE_NOTIFY) &&
            (module_handle == MHC_API_INVALID_HANDLE))
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("Invalid module hdl 0x%08X", module_handle));
            break;
        }

        /* check if notify mode monitoring has invalid module name */
        if (((monitor_mode == MHC_API_MODULE_MONITOR_MODE_NOTIFY) ||
            (monitor_mode == MHC_API_MODULE_MONITOR_MODE_DISABLE_NOTIFY)) &&
            (module_name == NULL))
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("Invalid param session hdl 0x%08X module hdl 0x%08X module_name %s monitor_mode %u monitor_storage_location: 0x%08X",
                           session_handle,
                           module_handle,
                           module_name,
                           monitor_mode,
                           monitor_storage_location));
            break;
        }

        switch (monitor_mode)
        {
            case MHC_API_MODULE_MONITOR_MODE_ACQUIRE:
            case MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE:
            case MHC_API_MODULE_MONITOR_MODE_DISABLE:
            {
                module_info = MHC_MODULE_GetModuleInfo( module_handle );
                if (NULL == module_info)
                {
                    return_status = MHC_API_STATUS_INVALID_HANDLE;
                     MHC_LOG_ERROR(("MODULE HANDLE IS INVALID"));
                    break;
                }

                return_status = MHC_MODULE_MonitorModule(
                                    module_info,
                                    monitor_mode,
                                    monitor_storage_location,
                                    using_app_container);
                break;
            }

            case MHC_API_MODULE_MONITOR_MODE_NOTIFY:
            {
                return_status = MHC_MODULE_MonitorModuleNotifyEnable(
                                                        session_handle,
                                                        module_name );
                break;
            }

            case MHC_API_MODULE_MONITOR_MODE_DISABLE_NOTIFY:
            {
                return_status = MHC_MODULE_MonitorModuleNotifyDisable(
                                                session_handle,
                                                module_name );
                break;
            }

            default:
                break;
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_MODULE_MonitorModuleEx
 *****************************************************************************/
 /*!
 *  \brief          An interface to start and stop module monitoring. This
 *                  call will monitor module for version change(if enabled).
 *
 *                  MHC_API_MODULE_MonitorModuleVersion() will be used for monitoring
 *                  with AC monitoring for version changes disabled.
 *
 *                  Once there is new version information found, MHC will
 *                  post "MHC_API_EVENT_MODULE_VERSION_CHANGED" event to the
 *                  client along with new version number via listener.
 *
 *                  Upon the receipt of this event client can open the
 *                  module to read the new version data from MHC.
 *
 *                  If the module is stored in RAM (memory) then the MHC will
 *                  allocate memory for new data and stores the new module
 *                  data. In this case update_file_path parameter is not used
 *                  by MHC.
 *
 *                  If the module is stored in file (HDD/BFS) then client shall
 *                  provide another file (specified by update_file_path) which
 *                  shall be used by the MHC to store the updated module data.
 *                  It is assumed that client shall not opened or read this
 *                  file data till MHC notifies the client about version change
 *                  through an event.
 *
 *                  Notes:
 *                  If module monitoring is enabled and MHC is updating the
 *                      new version data then client cannot open the module
 *                      during this period.
 *                  Monitoring request once will continue till client
 *                      explicitly disables it.
 *                  Monitoring will be suspended once the module is opened.
 *                      It will resume on close module request.
 *                  Client shall not open or read file provided in monitoring
 *                      call (update_file_path) in the case of module to file
 *                      request.
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *  \param[in]      monitor_type -  MHC provides the option to monitor as specified in
                                    MHC_API_MODULE_MONITOR enumeration. The possible
                                    values are
                        MHC_API_MODULE_MONITOR_ENABLE  -
                                option is to be enabled when monitoring
                                of version change is required for  more
                                than once i.e on each version change
                                MHC will notify the client with
                                MHC_API_EVENT_MODULE_VERSION_CHANGED
                                event and MHC will continue to  monitor again
                                for the next version change.
                                Monitoring is continued until monitor
                                disable is performed.
                        MHC_API_MODULE_MONITOR_ONCE   -
                                option would monitor only for one version change.
                        MHC_API_MODULE_MONITOR_DISABLE -
                                THis option is to disable the monitoring

 *  \param[in]      p_update_file_path - Pointer to the null terminating string
 *                  pointing the file path. This file shall be used to store
 *                  the updated module data by MHC. This parameter is valid
 *                  only if the module is stored in the file (HDD / BFS).This
 *                  value cannot be greater than "MHC_API_MAX_FILE_PATH_LENGTH"
 *                  including null character.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Associated session is in active/created/suspended state.
 *                  3. The module is requested & acquired successfully.
 *
 *  \post           Module will enabled/disabled for version update.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_MonitorModuleEx(
                      MHC_API_HANDLE             module_handle,
                      MHC_API_MODULE_MONITOR     monitor_type,
                      uint8_t                   *p_update_file_path)
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO        *p_session_info = NULL;
    MHC_API_MODULE_MONITOR_MODE monitor_mode = MHC_API_MODULE_MONITOR_MODE_START;

    MHC_LOG_FN_ENTRY("MHC_API_MODULE_MonitorModuleEx");

    MHC_LOG_PARAMS(("module hdl: 0x%08X monitor_type:%u",
                    module_handle,
                    monitor_type));

    MHC_IF_LOCK();

    do
    {
        /* 1.Check if MHC is initialized */
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            MHC_LOG_ERROR(("MHC IS NOT INITIALIZED"));
            break;
        }

        /* Validate module handle. Rest of the parameters will be validated
           within MHC_API_MODULE_MonitorModuleVersion(). */
        if (MHC_API_INVALID_HANDLE == module_handle )
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("MHC module handle is INVALID"));
            break;

        }

        p_session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(module_handle);
        if (p_session_info == NULL)
        {
            MHC_LOG_ERROR(("MHC_SESSION_GetSessionInfoFromModuleHandle() FAILED"));
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            break;
        }

        /* Convert monitor mode from MHC_API_MODULE_MONITOR to
           MHC_API_MODULE_MONITOR_MODE enumeration. */
        switch (monitor_type)
        {
            case MHC_API_MODULE_MONITOR_ENABLE:
                monitor_mode = MHC_API_MODULE_MONITOR_MODE_ACQUIRE;
                break;
            case MHC_API_MODULE_MONITOR_ONCE:
                monitor_mode = MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE;
                break;
            case MHC_API_MODULE_MONITOR_DISABLE:
                monitor_mode = MHC_API_MODULE_MONITOR_MODE_DISABLE;
                break;
            default:
                break;
        }

        return_status = MHC_API_MODULE_MonitorModuleVersion(p_session_info->handle,
                                                            module_handle,
                                                            NULL,
                                                            monitor_mode,
                                                            false,              /* Don't use AC for monitoring */
                                                            p_update_file_path);
        if (return_status != MHC_API_STATUS_OK)
        {
            MHC_LOG_ERROR(("MHC_API_MODULE_MonitorModuleVersion()=0x%08X", return_status));
        }
    } while (false);

    MHC_IF_UNLOCK();

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_MODULE_MonitorModule
 *****************************************************************************/
 /*!
 *  \brief          An interface to start and stop module monitoring. This
 *                  call will monitor module for version change(if enabled).
 *
 *                  MHC_API_MODULE_MonitorModuleVersion() will be used for monitoring
 *                  with AC monitoring for version changes disabled.
 *
 *                  Once there is new version information found, MHC will
 *                  post "MHC_API_EVENT_MODULE_VERSION_CHANGED" event to the
 *                  client along with new version number via listener.
 *
 *                  Upon the receipt of this event client can open the
 *                  module to read the new version data from MHC.
 *
 *                  If the module is stored in RAM (memory) then the MHC will
 *                  allocate memory for new data and stores the new module
 *                  data. In this case update_file_path parameter is not used
 *                  by MHC.
 *
 *                  If the module is stored in file (HDD/BFS) then client shall
 *                  provide another file (specified by update_file_path) which
 *                  shall be used by the MHC to store the updated module data.
 *                  It is assumed that client shall not opened or read this
 *                  file data till MHC notifies the client about version change
 *                  through an event.
 *
 *                  Notes:
 *                  If module monitoring is enabled and MHC is updating the
 *                      new version data then client cannot open the module
 *                      during this period.
 *                  Monitoring request once will continue till client
 *                      explicitly disables it.
 *                  Monitoring will be suspended once the module is opened.
 *                      It will resume on close module request.
 *                  Client shall not open or read file provided in monitoring
 *                      call (update_file_path) in the case of module to file
 *                      request.
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *  \param[in]      monitor_module - true/false flag to enable and
 *                  disable module monitoring.
 *  \param[in]      p_update_file_path - Pointer to the null terminating string
 *                  pointing the file path. This file shall be used to store
 *                  the updated module data by MHC. This parameter is valid
 *                  only if the module is stored in the file (HDD / BFS).This
 *                  value cannot be greater than "MHC_API_MAX_FILE_PATH_LENGTH"
 *                  including null character.
 *
 *  \return         Returns the status of the request as MHC_API_STATUS.
 *                  Possible values are
 *                      MHC_API_STATUS_OK - Request executed successfully.
 *                      MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                      MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not
 *                          initialized.
 *                      MHC_API_STATUS_INVALID_PARAMETER - One of the parameter
 *                          is invalid.
 *                      MHC_API_STATUS_INVALID_HANDLE - Invalid session handle.
 *                      MHC_API_STATUS_INVALID_STATE - Invalid session or
 *                          module state.
 *
 *  \pre            1. MHC is initialized.
 *                  2. Associated session is in active/created/suspended state.
 *                  3. The module is requested & acquired successfully.
 *
 *  \post           Module will enabled/disabled for version update.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_MonitorModule (
                      MHC_API_HANDLE     module_handle,
                      bool               monitor_module,
                      uint8_t           *p_update_file_path )
{
    MHC_INT_SESSION_INFO        *p_session_info = NULL;
    MHC_API_STATUS               return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_MODULE_MONITOR_MODE  monitor_mode;

    MHC_LOG_FN_ENTRY("MHC_API_MODULE_MonitorModule");

    MHC_LOG_PARAMS(("module hdl: 0x%08X monitor_module: %u",
                    module_handle,
                    monitor_module));

    do
    {
        /* Validate module handle. Rest of the parameters will be validated
           within MHC_API_MODULE_MonitorModuleVersion(). */
        if (module_handle == MHC_API_INVALID_HANDLE)
        {
            MHC_LOG_ERROR(("Invalid module handle: 0x%X", module_handle));
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            break;
        }

        /* Get session information from module handle */
        p_session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(module_handle);
        if (p_session_info == NULL)
        {
            MHC_LOG_ERROR(("MHC_SESSION_GetSessionInfoFromModuleHandle() FAILED"));
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            break;
        }

        if (monitor_module == true)
        {
            /* Monitor module until disable is called */
            monitor_mode = MHC_API_MODULE_MONITOR_MODE_ACQUIRE;
        }
        else
        {
            monitor_mode = MHC_API_MODULE_MONITOR_MODE_DISABLE;
        }

        return_status = MHC_API_MODULE_MonitorModuleVersion(p_session_info->handle,
                                                            module_handle,
                                                            NULL,
                                                            monitor_mode,
                                                            false,              /* Don't use AC for monitoring */
                                                            p_update_file_path);
        if (return_status != MHC_API_STATUS_OK)
        {
            MHC_LOG_ERROR(("MHC_API_MODULE_MonitorModuleVersion()=0x%08X FAILED", return_status));
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_API_MODULE_GetDownloadProgressInfo
 *****************************************************************************/
 /*!
 *  \brief          API that can be used by client to find total sections and total downloaded sections
 *
 *  \param[in]      module_handle - module handle
 *  \param[out]    module_progress_info - structure which gets updated
 *
 *  \return         bool
 *                  true - if all sections for this module acquired
 *                  false - otherwise.
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_GetDownloadProgressInfo( MHC_API_HANDLE  module_handle,
                                                       MHC_API_MODULE_DOWNLOAD_PROGRESS_INFO * module_progress_info)
{
    MHC_API_STATUS status = MHC_API_STATUS_OK;
    MHC_INT_MODULE_INFO * module_info;

    MHC_LOG_FN_ENTRY(("MHC_API_MODULE_GetDownloadProgressInfo"));
    do
    {
        if (module_handle == MHC_API_INVALID_HANDLE)
        {
            MHC_LOG_ERROR(("Invalid module handle: 0x%X", module_handle));
            status = MHC_API_STATUS_INVALID_HANDLE;
            break;
        }

        if (NULL == module_progress_info)
        {
            MHC_LOG_ERROR(("Incorrect input. module_progress_info is NULL"));
            status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

        module_info = MHC_MODULE_GetModuleInfo(module_handle);
        if (NULL == module_info)
        {
            MHC_LOG_ERROR(("Failed to get module_info for module handle: 0x%08X", module_handle));
            status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }
        else
        {
            module_progress_info->downloaded_sections = module_info->num_of_downloaded_sections;
            module_progress_info->total_sections = module_info->num_of_sections;

            MHC_LOG_INFO((" acq_cnt[%d] no_of_sec[%d] Blk_size[%ld] mod_size[%ld] ",
                module_info->num_of_downloaded_sections, module_info->num_of_sections,
                module_info->actual_block_size, module_info->module_size ));
        }
    } while (false);

    MHC_LOG_FN_EXITX(status);
    return status;

}

/******************************************************************************
 *  Function Name : MHC_MODULE_GetModuleInfo
 *****************************************************************************/
 /*!
 *  \brief          This function returns a pointer to a module structure.
 *
 *  \param[in]      module_handle - Handle to a valid module.
 *  \param[in]      module_state - State of the module.
 *  \return         a pointer to a module structure
 *
 *****************************************************************************/
MHC_INT_MODULE_INFO * MHC_MODULE_GetModuleInfo ( MHC_API_HANDLE module_handle)
{
    MHC_INT_MODULE_INFO *  return_module_info = NULL;
    uint8_t                module_index       = 0;

    MHC_LOG_FN_ENTRY("MHC_MODULE_GetModuleInfo");

    do
    {
        /* Validate parameter */
        if (MHC_API_INVALID_HANDLE == module_handle)
        {
            break;
        }

        /* Get module array index */
        module_index = MHC_MODULE_GET_ARRAY_INDEX(module_handle);

        /* Validate module array index range */
        if (module_index >= f_mhc_max_module)
        {
            break;
        }

        /* Check for module handle value */
        if (f_int_module_info[module_index].handle != module_handle)
        {
            break;
        }

        /* If comes here, it means its a valid module handle */
        return_module_info = &f_int_module_info[module_index];
    } while(false);

    MHC_LOG_FN_EXITV();
    return (return_module_info);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_PrepareForOpenModule
 *****************************************************************************/
 /*!
 *  \brief          This interface shall check whether same module is already exists
 *                  after validating the given parameters.
 *                  If the module is not exists, it will create and return
 *                  a valid module handle on success.
 *
 *  \param[in]      module_info - Pointer to a structure containing module
 *                  information through API.
 *  \param[in]      session_handle - Handle to a session given by MHC
 *  \param[in/out]  module_handle - Handle to a module given by MHC
 *                  on success.
 *  \param[in]      initial_flag - Initial flag to set MHC_MODULE_FLAG_INTERNAL for
 *                                  AC & RC.
 *  \param[in]      ac_version -  AC version which need to be stored in the module
 *                                structure(For other than RC & AC).
 *  \param[out]     is_module_exist - pointer to store whether module is already exists
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_PrepareForOpenModule (
                        MHC_API_HANDLE          session_handle,
                        MHC_API_HANDLE *        module_handle,
                        MHC_API_MODULE_INFO *   module_info,
                        uint32_t                initial_flag,
                        uint8_t                 ac_version,
                        bool *                  is_module_exist)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_INT_MODULE_INFO *           new_module_info = NULL;
    MHC_INT_SESSION_INFO *          session_info = NULL;
    uint32_t                        temp_strlen = 0;
    uint16_t                        new_module_array_index = 0;

    MHC_LOG_FN_ENTRY("MHC_MODULE_PrepareForOpenModule");

    MHC_LOG_PARAMS(("session hdl: 0x%08X", session_handle));

    do
    {
        /* Check if parameters are not NULL */
        if ( (NULL == module_handle ) || (NULL == module_info) )
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("INVALID PARAMETERS"));
            break;
        }

        /* Check for run level */
        if ( (module_info->storage_type == MHC_API_MODULE_STORAGE_TYPE_HDD) &&
             (g_mhc_run_level != MHC_RUN_LEVEL_PVR) )
        {
            return_status = MHC_API_STATUS_INVALID_STATE;
            MHC_LOG_ERROR(("HDD storage type is not supported for non pvr run level"));
            break;
        }

        /* Check for storage type */
        if ( (module_info->storage_type <= MHC_API_MODULE_STORAGE_TYPE_START) ||
             (module_info->storage_type >= MHC_API_MODULE_STORAGE_TYPE_END))
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("Invalid Parameters"));
            break;
        }

        if (( (MHC_API_MODULE_STORAGE_TYPE_HDD == module_info->storage_type) ||
              (MHC_API_MODULE_STORAGE_TYPE_POSIX == module_info->storage_type) ) &&
            (NULL == module_info->storage.file_path))
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("Storage data is NULL"));
            break;
        }

        if ((MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == module_info->storage_type) &&
                   (NULL == module_info->storage.client_memory))
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("Client Storage memory is NULL"));
            break;
        }

        /* As its internal function, null check of is_module_exist is not required */
        *is_module_exist = false;

        /* To check if the client's request is to open an existing module */
        return_status = MHC_MODULE_IsValidHandleOrAlreadyOpened(
                               module_info,
                               module_handle,
                               session_handle);

        if(MHC_API_STATUS_NOT_OK != return_status )
        {
            MHC_LOG_INFO(("Module is already exists with open request"));
            *is_module_exist = true;
            break;
        }
        else /* !MHC_API_STATUS_NOT_OK means module not exists */
        {
            /* MHC_MODULE_IsValidHandleOrAlreadyOpened returns anything apart
             * from NOT_OK then set return status to OK
             */
            return_status = MHC_API_STATUS_OK;
        }

        /* ULive00877918 - New module request find empty slot */
        (void) MHC_MODULE_AllocateModuleSlot(&new_module_info, &new_module_array_index);
        if (NULL == new_module_info)
        {
            return_status = MHC_API_STATUS_MODULE_MAX_MODULES_CREATED;
            MHC_LOG_ERROR(("MAXIMUM MODULES CREATED"));
            break;
        }

        /* CQ 855001 - The user data of module time is modified here
         * and the delta time is added immaterial of timeout value
         */
        if (0 != module_info->total_timeout_in_ms)
        {
             module_info->total_timeout_in_ms +=  MHC_DELTA_TIME;
        }

        /*The user data of section time is modified here
         * and the delta time is added immaterial of timeout value
         */
        if (0 != module_info->section_timeout_in_ms )
        {
            module_info->section_timeout_in_ms += MHC_DELTA_TIME;
        }

        /* Set the new module info with the module info received via API */
        new_module_info->info = *module_info;
        new_module_info->flag = initial_flag;
        new_module_info->enable_cache = false;

        /* Store AC version into the new module structure */
        if(MHC_MODULE_INVALID_AC_VERSION != ac_version)
        {
            new_module_info->ac_version = ac_version;
        }

        MHC_LOG_PARAMS(("session_handle:0x%08X module_id: 0x%08X module_size: %u.%u block_size: %u timeout: %u section_timeout: %u storage_type: %u",
                        session_handle,new_module_info->info.module_id,
                        new_module_info->info.size.msb,
                        new_module_info->info.size.lsb,
                        new_module_info->info.block_size,
                        new_module_info->info.total_timeout_in_ms,
                        new_module_info->info.section_timeout_in_ms,
                        new_module_info->info.storage_type));

        if (MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == module_info->storage_type)
        {
            return_status = MHC_MEM_POOL_AllocateMemory(
                                sizeof(MHC_API_CLIENT_MEMORY),
                                (void** )&new_module_info->info.storage.client_memory);
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_FATAL(("allocating memory failed for client memory field"));
                break;
            }

            memcpy(new_module_info->info.storage.client_memory,
                    module_info->storage.client_memory,
                    sizeof(MHC_API_CLIENT_MEMORY));
        }
        else
        {
            if (MHC_API_MODULE_STORAGE_TYPE_RAM != module_info->storage_type)
            {
                MHC_LOG_INFO(("filename : %s", module_info->storage.file_path));

                /* +1 for NULL */
                temp_strlen = strlen((const char *)module_info->storage.file_path) + 1;
                if (MHC_API_MAX_FILE_PATH_LENGTH > temp_strlen)
                {
                    return_status = MHC_MEM_POOL_AllocateMemory(
                                        temp_strlen,
                                        (void **)&new_module_info->info.storage.file_path);
                    if (MHC_API_STATUS_OK != return_status)
                    {
                        MHC_LOG_FATAL(("allocating memory failed for filename"));
                        break;
                    }
                    else
                    {
                        strncpy((char *)new_module_info->info.storage.file_path,
                                (char *)module_info->storage.file_path,
                                (size_t)temp_strlen);
                    }
                }
                else
                {
                    return_status = MHC_API_STATUS_INVALID_PARAMETER;
                    MHC_LOG_ERROR(("Length of the filename %s exceeds MHC_API_MAX_FILE_PATH_LENGTH:%u & filelength:%u",
                                  module_info->storage.file_path,
                                  MHC_API_MAX_FILE_PATH_LENGTH,
                                  temp_strlen));
                    break;
                }
            }
        }

        /* ULive00877918 */
        new_module_info->handle = MHC_MODULE_CreateHandle(session_handle, new_module_array_index);
        *module_handle = new_module_info->handle;
        MHC_UPDATE_STATE (new_module_info->state,
                            MHC_MODULE_STATE_REQUESTED,
                            MHC_API_HANDLE_TYPE_MODULE,
                            *module_handle);

        /* CQ 865910
         * For parallel acquisition of modules, need to put modules in pending state
         * if num_open_file_requests is greater than max_open_files
         */
        session_info = MHC_SESSION_GetSessionInfo(
                                        session_handle,
                                        MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            MHC_LOG_ERROR(("Could not find session info"));
            break;
        }

        /* Default Currently Cache is enable only for AC
         * To disable the cache for AC client has to set MHC_API_SESSION_FLAG_DISABLE_AC_CACHING to true
         */
        if ((MHC_MODULE_IS_APPLICATION_CONTAINER(
                session_info->info.app_id,
                module_info->module_id)) &&
                (!MHC_IS_FLAG_SET(
                session_info->info.flags, (uint32_t)MHC_API_SESSION_FLAG_DISABLE_AC_CACHING)))
        {
            new_module_info->enable_cache = true;
        }

        if( (MHC_API_MODULE_STORAGE_TYPE_HDD == new_module_info->info.storage_type) ||
            (MHC_API_MODULE_STORAGE_TYPE_BFS == new_module_info->info.storage_type) ||
            (MHC_API_MODULE_STORAGE_TYPE_POSIX == new_module_info->info.storage_type))
        {
            if (session_info->num_open_file_requests >= session_info->info.max_open_files)
            {
                MHC_UPDATE_STATE (
                    new_module_info->state,
                    MHC_MODULE_STATE_PENDING,
                    MHC_API_HANDLE_TYPE_MODULE,
                    new_module_info->handle);

                new_module_info->version = MHC_SECTION_INVALID_VERSION;
                return_status = MHC_API_STATUS_OK;
                break;
            }
        }

    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_OpenModule
 *****************************************************************************/
 /*!
 *  \brief          This interface shall place a request to acquire and open
 *                  a module with the given parameters. It will return
 *                  a valid module handle on success.
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  pointer for the memory module. The module will be in
 *                  open state once acquired.
 *                  If the module is timed out, module information shall
 *                  be deleted from MHC and a notification shall be sent
 *                  to client via listener.
 *                  This is asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_ACQUIRED" or
 *                  "MHC_API_EVENT_MODULE_TIMED_OUT" events to the client
 *                  via listener.
 *
 *                  Note: Client should have a valid listener assigned before
 *                  making this call.
 *
 *  \param[in]      module_info - Pointer to a structure containing module
 *                  information through API.
 *  \param[in]      session_handle - Handle to a session given by MHC
 *  \param[in/out]  module_handle - Handle to a module given by MHC
 *                  on success.
 *  \param[in]      initial_flag - Initial flag to set MHC_MODULE_FLAG_INTERNAL for
 *                                  AC & RC.
 *  \param[in]      ac_version -  AC version which need to be stored in the module
 *                                structure(For other than RC & AC).
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_OpenModule (
                        MHC_API_HANDLE          session_handle,
                        MHC_API_HANDLE *        module_handle,
                        MHC_API_MODULE_INFO *   module_info,
                        uint32_t                initial_flag,
                        uint8_t                 ac_version)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_PL_REQUEST_MODULE_SECTIONS  event_payload;
    bool                            is_module_exist = false;

    MHC_LOG_FN_ENTRY("MHC_MODULE_OpenModule");

    return_status = MHC_MODULE_PrepareForOpenModule(
                                    session_handle,
                                    module_handle,
                                    module_info,
                                    initial_flag,
                                    ac_version,
                                    &is_module_exist);
    if((false == is_module_exist) &&         /* Module is not already exist */
       (MHC_API_STATUS_OK == return_status)) /* everything is ok till now */
    {
        event_payload.module_handle = *module_handle;
        MHC_PostEventToMHC (
                            MHC_INT_EV_MODULE_REQUEST_SECTIONS,
                            &event_payload,
                            sizeof(MHC_PL_REQUEST_MODULE_SECTIONS) );
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_OpenModuleByName
 *****************************************************************************/
 /*!
 *  \brief          This interface shall place a request to acquire and open
 *                  a module with the given parameters. It will return
 *                  a valid module handle on success.
 *                  It shall notify client via listener once the module is
 *                  collected/timed out along with module handle and data
 *                  pointer for the memory module. The module will be in
 *                  open state once acquired.
 *                  If the module is timed out, module information shall
 *                  be deleted from MHC and a notification shall be sent
 *                  to client via listener.
 *                  This is asynchronous call and will post
 *                  "MHC_API_EVENT_MODULE_ACQUIRED" or
 *                  "MHC_API_EVENT_MODULE_TIMED_OUT" events to the client
 *                  via listener.
 *
 *                  Note: Client should have a valid listener assigned before
 *                  making this call.
 *
 *  \param[in]      module_info - Pointer to a structure containing module
 *                  information through API.
 *  \param[in]      session_handle - Handle to a session given by MHC
 *  \param[in/out]  module_handle - Handle to a module given by MHC
 *                  on success.
 *  \param[in]      module_name - name of the module which is requested
 *  \param[in]      initial_flag - Initial flag to set MHC_MODULE_FLAG_INTERNAL for
 *                                  AC & RC.
 *  \param[in]      ac_version -  AC version which need to be stored in the module
 *                                structure(For other than RC & AC).
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_OpenModuleByName (
                        MHC_API_HANDLE          session_handle,
                        MHC_API_HANDLE *        module_handle,
                        const uint8_t *         module_name,
                        MHC_API_MODULE_INFO *   module_info,
                        uint32_t                initial_flag,
                        uint8_t                 ac_version)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_PL_REQUEST_MODULE_SECTIONS  event_payload;
    bool                            is_module_exist = false;
    uint16_t                        module_name_length = 0;
    MHC_INT_MODULE_INFO *           new_module_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_OpenModuleByName");

    do
    {
        return_status = MHC_MODULE_PrepareForOpenModule(
                           session_handle,
                           module_handle,
                           module_info,
                           initial_flag,
                           ac_version,
                           &is_module_exist);
        if(true == is_module_exist)
        {
            /* Module is already exist */
            MHC_LOG_INFO(("Module is already exists"));
            break;
        }

        if(MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_INFO(("MHC_MODULE_PrepareForOpenModule is failed"));
            break;
        }

        new_module_info = MHC_MODULE_GetModuleInfo(*module_handle);
        if (NULL == new_module_info)
        {
            MHC_LOG_ERROR(("Module_info is NULL"));
            break;
        }

        /* Client calls this interface for two purpose-
         1. To open fresh new module (which doesn't exist in MHC list)
         2. To get module info after acquiring the module.
         So need to Free module name memory */
        if (new_module_info->module_name != NULL)
        {
            MHC_MEM_POOL_FreeMemory((void *)new_module_info->module_name);
            new_module_info->module_name = NULL;
        }

        /* Store module name */
        module_name_length = (uint16_t)strlen((const char *)module_name);
        if (module_name_length != 0u)
        {
            if (MHC_API_STATUS_OK == MHC_MEM_POOL_AllocateMemory((module_name_length + 1),
                                                              (void **)&new_module_info->module_name))
            {
                strncpy((char *)new_module_info->module_name, (char *)module_name, (size_t)module_name_length);
                new_module_info->module_name[module_name_length] = '\0';
            }
            else
            {
                MHC_LOG_ERROR(("Failed to allocate memory for module name"));
            }
        }

        event_payload.module_handle = *module_handle;
        MHC_PostEventToMHC (
                            MHC_INT_EV_MODULE_REQUEST_SECTIONS,
                            &event_payload,
                            sizeof(MHC_PL_REQUEST_MODULE_SECTIONS) );
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_CloseModule
 *****************************************************************************/
 /*!
 *  \brief          This interface will close the opened module.
 *                  The module shall be closed by the client once the module
 *                  data processing is completed.
 *                  On close request, MHC will change the state of the module
 *                  from opened to close and will post an
 *                  "MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS" event along
 *                  with the status.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module to be
 *                  closed.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_CloseModule (
                      const MHC_INT_MODULE_INFO * module_info )
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    MHC_PL_MODULE_CLOSE_MODULE      event_payload;

    MHC_LOG_FN_ENTRY("MHC_MODULE_CloseModule");

    event_payload.module_handle = module_info->handle;

    return_status = MHC_PostEventToMHC (
                        MHC_INT_EV_MODULE_CLOSE_MODULE,
                        (void *)&event_payload,
                        sizeof(event_payload));

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}
/******************************************************************************
 *  Function Name : MHC_MODULE_DeleteModule
 *****************************************************************************/
 /*!
 *  \brief          This interface will delete the module from MHC.
 *                  The module can be deleted by the client once the module
 *                  data is no longer needed.
 *                  On delete request, MHC will cancel section acquire request
 *                  (if there were any) and delete all the stored data for the
 *                  module or close a file associated with the module.
 *                  This is a synchronous call and will post
 *                  "MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS" event along
 *                  with the status.
 *
 *                  Note: This call would only close the file associated with
 *                  the module, it is the responsibility of the client to
 *                  delete the file after this request in case of module to
 *                  file request.
 *                  After this call, Client is expected not to access the
 *                  data pointer associated with the module.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module to be
 *                  deleted.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_DeleteModule (
                          MHC_API_HANDLE    module_handle,
                          bool              is_sync,
                          bool              notify_client )
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    MHC_PL_MODULE_DELETE_MODULE     event_payload;
    MHC_INT_MODULE_INFO *           module_info= NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_DeleteModule");

    do
    {
        /* Get module info */
        module_info = MHC_MODULE_GetModuleInfo( module_handle );
        if (NULL == module_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("MODULE HANDLE IS INVALID"));
            break;
        }

        /* Check for invalid state */
        if (MHC_MODULE_STATE_INVALID == module_info->state)
        {
            return_status = MHC_API_STATUS_INVALID_STATE;
            MHC_LOG_ERROR(("MODULE DELETION IN PROGRESS or INVALID STATE"));
            break;
        }

        /* Check if the module is in deleting state */
        if (MHC_MODULE_STATE_DELETE_REQUEST_IN_PROGRESS == module_info->state)
        {
            return_status = MHC_API_STATUS_MODULE_DELETE_REQUEST_IN_PROGRESS;
            MHC_LOG_ERROR(("MODULE STATE DELETE IN PROGRESS"));
            break;
        }

        /* Set the state to Deleting */
        MHC_UPDATE_STATE (module_info->state,
            MHC_MODULE_STATE_DELETE_REQUEST_IN_PROGRESS,
            MHC_API_HANDLE_TYPE_MODULE,
            module_info->handle);

        event_payload.module_handle = module_info->handle;
        event_payload.notify_client = notify_client;

        if (true == is_sync)
        {
            return_status = MHC_MODULE_ActionDeleteModule(&event_payload);
        }
        else
        {
            return_status = MHC_PostEventToMHC(
                                MHC_INT_EV_MODULE_DELETE_MODULE,
                                (void *)&event_payload,
                                sizeof(event_payload));
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_SectionRequestAquisition
 *****************************************************************************/
 /*!
 *  \brief          To request the aquistion of sections on the request handle.
 *
 *  \param[out]     request_handle
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure which holds the information of the module request
 *                        handle to be deleted
 *  \param[in]      session_info  Pointer to the MHC internal session structure
 *  \param[in]      version_number
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_SectionRequestAquisition (
                          MHC_API_TAG *                request_handle,
                          MHC_INT_MODULE_INFO  *       module_info,
                          MHC_INT_SESSION_INFO *       session_info,
                          uint8_t                      version_number )
{
    MHC_API_STATUS         return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_MODULE_SectionRequestAquisition");

    MHC_LOG_PARAMS(("module hdl: 0x%08X module_state: %u module_id: 0x%08X  hMC=0x%08X module_name: %s",
                    module_info->handle,
                    module_info->state,
                    module_info->info.module_id,
                    session_info->info.media_connection,
                    ((module_info->module_name!=NULL)? (void*)module_info->module_name : "NULL")));
    do
    {
        /* Check for session state */
        if ((MHC_SESSION_STATE_SUSPENDED != session_info->state) &&
            (MHC_SESSION_STATE_SUSPEND_REQUEST_IN_PROGRESS != session_info->state) &&
            (MHC_SESSION_STATE_SUSPEND_ON_RESUME != session_info->state) &&
            (MHC_MODULE_STATE_SCHEDULED != module_info->state))
        {
            /*
             * If this acquistion was suspended in the middle of collecting the
             * sections and the same version given would not reacquire, so set
             * the version to invalid.
             */
            if (!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED))
            {
                version_number = MHC_SECTION_INVALID_VERSION;
            }

            if((session_info->num_open_file_requests < session_info->info.max_open_files) &&
                ((MHC_API_MODULE_STORAGE_TYPE_HDD == module_info->info.storage_type)
                || (MHC_API_MODULE_STORAGE_TYPE_BFS == module_info->info.storage_type)
                || (MHC_API_MODULE_STORAGE_TYPE_POSIX == module_info->info.storage_type)))
            {
               session_info->num_open_file_requests++;
               MHC_LOG_INFO(("Current num_open_file_requests: %u", session_info->num_open_file_requests));
            }

            return_status = MHC_SFM_Section_RequestAcquisition (
                                    request_handle,
                                    session_info,
                                    module_info,
                                    version_number);
            if (MHC_API_STATUS_OK == return_status)
            {
                MHC_UPDATE_STATE(
                    module_info->state,
                    MHC_MODULE_STATE_SCHEDULED,
                    MHC_API_HANDLE_TYPE_MODULE,
                    module_info->handle);

                return_status = MHCP_SetModuleTimer (
                                    module_info,
                                    session_info->info.flags);

                if (MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_ERROR(("Set timer for module request failed 0x%08X", return_status));
                }
            }
        }
        else
        {
            if(MHC_MODULE_STATE_REQUESTED == module_info->state)
            {
                 /* If the module is in Requested state,
                  * Set the module state to MHC_MODULE_STATE_SUSPENDED
                  */
                 MHC_UPDATE_STATE (module_info->state,
                     MHC_MODULE_STATE_SUSPENDED,
                     MHC_API_HANDLE_TYPE_MODULE,
                     module_info->handle);
            }
            return_status = MHC_API_STATUS_OK;
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_MODULE_SectionCancelAquisition
 *****************************************************************************/
 /*!
 *  \brief          To Cancel the aquistion of sections on the request handle
 *                  and to cancel the relevant alarm handle.
 *                  This will also invalidate the request handle.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module request
 *                  handle to be deleted
 *
 *  \param[in]      the respective media connections
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_SectionCancelAquisition (
                    MHC_INT_MODULE_INFO *      module_info,
                    MHC_INT_SESSION_INFO *     session_info)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_MODULE_SectionCancelAquisition");

    MHC_LOG_PARAMS(("Input Params: module_hdl: 0x%08X module_state: %u hMC=0x%08X",
                    module_info->handle,
                    module_info->state,
                    session_info->info.media_connection));

    if (MHC_API_INVALID_HANDLE != module_info->request_handle)
    {
        return_status = MHC_SFM_Section_CancelAquisition (
                              module_info,
                              session_info->info.media_connection);

        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_FATAL(("Cancel Aquisition failed for handle: 0x%08X module hdl 0x%08X",
                           module_info->request_handle,
                           module_info->handle));
        }
        module_info->request_handle = MHC_API_INVALID_HANDLE;
    }

    /* Reset the AWAITING_AC Flag */
    MHC_RESET_FLAG(module_info->flag,MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC);

    if ( MHC_API_STATUS_OK != MHC_SFM_AlarmCancel(module_info))
    {
        MHC_LOG_ERROR(("Alarm Cancel failed for handle: 0x%08X module hdl: 0x%08X alaram hdl: 0x%08X",
                       module_info->request_handle,
                       module_info->handle,
                       module_info->alarm_handle));
    }


    if  ((MHC_API_MODULE_STORAGE_TYPE_RAM != module_info->info.storage_type ) &&
        (MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY != module_info->info.storage_type ))
    {
        /* Close the file if its opened. Ths file is  opened if either
         * module info contains valid storage pointer or if the module
         * state is in MHC_MODULE_STATE_UPDATING
         */
        if  (NULL != module_info->module_storage_ptr)
        {
            return_status = MHCP_File_Close(
                                module_info->info.storage_type,
                                module_info->module_storage_ptr);
            if(MHC_API_STATUS_OK == return_status)
            {
                module_info->module_storage_ptr = NULL;
            }
            else
            {
                MHCP_Assert(
                        "File_Close fails for storage_type:%d module hdl:0x%X",
                        module_info->info.storage_type,
                        module_info->handle);
            }
        }
        /* decrement on every cancel section request */
        if (session_info->num_open_file_requests > 0)
        {
            session_info->num_open_file_requests--;
            MHC_LOG_INFO(("Current num_open_file_requests: %u", session_info->num_open_file_requests));

        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_MODULE_MonitorModule
 *****************************************************************************/
 /*!
 *  \brief          An interface to start/stop monitor a module for
 *                  version update. The module shall be in acquired
 *                  state for monitoring.
 *                  Once there is a new version information found, MHC
 *                  will post "MHC_API_EVENT_MODULE_VERSION_CHANGED" event to
 *                  the client along with new version number via listener.
 *                  Upon the receipt of this event client can open the module
 *                  to get the new data.
 *                  If required client can disable monitoring through the
 *                  same interface.
 *
 *                  Note: Once the module is opened, MHC will suspend the
 *                  monitoring of the module. It is recommended, that client
 *                  read the new data and close the module, so that
 *                  monitoring resumes for the module.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module to be
 *                  monitored.
 *  \param[in]      monitor_type - tells the type of monitoring
 *  \param[in]      monitor_storage_location - Pointer to the null terminating string
 *                  pointing the file path. This file shall be used to store
 *                  the updated module data by MHC. This parameter is valid
 *                  only if the module is stored in the file (HDD / BFS).This
 *                  value cannot be greater than "MHC_API_MAX_FILE_PATH_LENGTH"
 *                  including null character. On client memory storage type this
 *                  this would be a pointer to the cliene memory
 *  \param[in]      using_app_container - Monitoring and acquiring using a dedicated
 *                  filter or using application container for monitoring and later
 *                  acquisition using a dedicated filter.
 *
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_MonitorModule (
                        MHC_INT_MODULE_INFO *       module_info,
                        MHC_API_MODULE_MONITOR_MODE monitor_mode,
                        uint8_t *                   monitor_storage_location,
                        bool                        using_app_container)
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_PL_MODULE_MONITOR_MODULE    event_payload;
    uint32_t                        temp_strlen;

    MHC_LOG_FN_ENTRY("MHC_MODULE_MonitorModule");

    do
    {
        if((MHC_API_MODULE_MONITOR_MODE_ACQUIRE == monitor_mode)||
           (MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE == monitor_mode))
        {
             /* Check the prerequest */
            if((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC)))
            {
                return_status = MHC_API_STATUS_MODULE_ALREADY_MONITORED;

                MHC_LOG_ERROR(("MODULE is already in scheduled for monitoring"));
                break;
            }

            if(module_info->num_of_sections > MHC_MAX_CONTAINER_LIMIT)
            {
                /* WATCHOUT - TODO - need to have an appropriate return status
                 * Monitoring is not possible for modules with > 256 sections
                 */
                break;
            }

            if (MHC_MODULE_STATE_DELETE_REQUEST_IN_PROGRESS == module_info->state)
            {
                return_status = MHC_API_STATUS_MODULE_DELETE_REQUEST_IN_PROGRESS;
                MHC_LOG_ERROR(("MODULE is in delete_in_progress state; Current state %u", module_info->state));
                break;
            }

            /* ULive00773654 - client memory support */
            if (MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == module_info->info.storage_type)
            {
                if (NULL == monitor_storage_location)
                {
                    MHC_LOG_ERROR(("monitor client memory pointer is NULL"));
                    return_status = MHC_API_STATUS_INVALID_PARAMETER;
                    break;
                }

                return_status = MHC_MEM_POOL_AllocateMemory(
                                    sizeof(MHC_API_CLIENT_MEMORY),
                                    (void** )&module_info->info.storage.client_memory);
                if (MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_FATAL(("allocating memory failed for client memory field"));
                    break;
                }

                if (NULL != module_info->monitor_info.monitor_client_memory)
                {
                    module_info->monitor_info.monitor_client_memory->memory = monitor_storage_location;
                    module_info->monitor_info.monitor_client_memory->memory_size =
                        module_info->info.storage.client_memory->memory_size;
                }
                else
                {
                    MHC_LOG_FATAL(("Mem lock failed for storage client memory"));
                    break;
                }
            }
            else
            {
                if (MHC_API_MODULE_STORAGE_TYPE_RAM != module_info->info.storage_type)
                {
                    if (NULL == monitor_storage_location)
                    {
                        MHC_LOG_ERROR(("monitor filename/path is NULL"));
                        return_status = MHC_API_STATUS_INVALID_PARAMETER;
                        break;
                    }

                    MHC_LOG_INFO(("monitor filename/path : %s", monitor_storage_location));
                    /* +1 for NULL */
                    temp_strlen = strlen((const char *)monitor_storage_location)+1;
                    if (MHC_API_MAX_FILE_PATH_LENGTH > temp_strlen)
                    {
                        /* Free the memory which was allocated for previous monitor */
                        if (module_info->monitor_info.monitor_file_path != NULL)
                        {
                            MHC_MEM_POOL_FreeMemory((void *)module_info->monitor_info.monitor_file_path);
                            module_info->monitor_info.monitor_file_path = NULL;
                        }

                        return_status = MHC_MEM_POOL_AllocateMemory(
                                         temp_strlen,
                                         (void**)&module_info->monitor_info.monitor_file_path);
                        if (MHC_API_STATUS_OK != return_status )
                        {
                            MHC_LOG_FATAL(("allocating memory failed for filename"));
                            break;
                        }
                        else
                        {
                            strncpy((char *)module_info->monitor_info.monitor_file_path,
                                    (char *)monitor_storage_location,
                                    (size_t)temp_strlen);
                        }
                    }
                    else
                    {
                        return_status = MHC_API_STATUS_INVALID_PARAMETER;
                        MHC_LOG_ERROR(("Length of the filename %s exceeds MHC_API_MAX_FILE_PATH_LENGTH: %u & filelength: %u",
                                       monitor_storage_location,
                                       MHC_API_MAX_FILE_PATH_LENGTH,
                                       temp_strlen));
                        break;
                    }
                }
            }

            event_payload.module_info = module_info;
            event_payload.monitor_mode = monitor_mode;
            event_payload.using_app_container = using_app_container;
                        MHC_PostEventToMHC(
                        MHC_INT_EV_MODULE_ENABLE_MONITORING,
                        (void *)&event_payload,
                        sizeof(event_payload));
        }
        else if (MHC_API_MODULE_MONITOR_MODE_DISABLE == monitor_mode)
        {
            /* If monitoring was enabled checking for the monitor type. */
            if(!((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC))))
            {
                return_status = MHC_API_STATUS_MODULE_NOT_MONITORED;
                MHC_LOG_WARN(("MODULE monitoring is not at all enabled"));
                break;
            }

            /* Proceed disabling only if state is in schedule or opened
             * If its updating state, it can be in process of acquiring
             * sections.
             */
            if ((MHC_API_MODULE_STORAGE_TYPE_RAM == module_info->info.storage_type) &&
                (MHC_MODULE_STATE_UPDATING == module_info->state))
            {
                return_status = MHC_API_STATUS_MODULE_IN_UPDATING_STATE;
                MHC_LOG_ERROR(("MODULE is not in required state; Current state %u", module_info->state));
                break;
            }
            else if(MHC_MODULE_STATE_DELETE_REQUEST_IN_PROGRESS == module_info->state)
            {
                return_status = MHC_API_STATUS_SESSION_PURGING_IN_PROGRESS;
                MHC_LOG_ERROR(("MODULE is not in required state; current state %u", module_info->state));
                break;
            }
            else
            {
                if(MHC_MODULE_STATE_INVALID == module_info->state)
                {
                    return_status = MHC_API_STATUS_INVALID_STATE;
                    MHC_LOG_ERROR(("MODULE is not in required state; Current state %u", module_info->state));
                    break;
                }
            }

            event_payload.module_info = module_info;
            event_payload.monitor_mode = monitor_mode;

            MHC_PostEventToMHC(
                        MHC_INT_EV_MODULE_DISABLE_MONITORING,
                        (void *)&event_payload,
                        sizeof(event_payload));
        }
        else
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            break;
        }

    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_IsValidHandleOrAlreadyOpened
 *****************************************************************************/
 /*!
 *  \brief          To check if the interface MHC_API_OPEN_MODULE is to open an
 *                  existing module. If it is already an opened one no need to
 *                  go for a section request - just pass the data ptr if acquired
 *                  flag is set,else pass the return status depends on the current
 *                  state ie updating/schedueled. If it is not an already opened
 *                  module, do the processing as it is a new open request
 *
 *  \param[in]      module_info - Pointer to a structure containing module
 *                  information through API.
 *  \param[in]      module_handle - module handle given thru API
 *  \param[in]      session_handle - Handle to a session on which
 *                  module is required.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_IsValidHandleOrAlreadyOpened(
                        const MHC_API_MODULE_INFO *module_info,
                        MHC_API_HANDLE *          module_handle,
                        MHC_API_HANDLE            session_handle)
{
    MHC_API_STATUS                         return_status = MHC_API_STATUS_NOT_OK;
    MHC_PL_MODULE_REQUEST_ACQUIRED_MODULE  event_payload;
    MHC_INT_SESSION_INFO *                 session_info = NULL;
    MHC_INT_SESSION_INFO *                 session_info_loop = NULL;
    uint16_t                               module_index;

    MHC_LOG_FN_ENTRY("MHC_MODULE_IsValidHandleOrAlreadyOpened");

    do
    {
        session_info = MHC_SESSION_GetSessionInfo(
                                        session_handle,
                                        MHC_SESSION_STATE_INVALID);
        if (NULL == session_info)
        {
            MHC_LOG_INFO(("Could not be session info"));
            break;
        }

        /* Loop through the list to check for module handle */
        for (module_index = 0; module_index < f_mhc_max_module; module_index++)
        {
            /* Module Handle or module-id already exists */
           if (((f_int_module_info[module_index].handle ==
                 *module_handle) &&  *module_handle > MHC_API_INVALID_HANDLE) ||
               ((f_int_module_info[module_index].info.module_id == module_info->module_id) &&
               (f_int_module_info[module_index].state != MHC_MODULE_STATE_IDLE)))
            {
                MHC_LOG_INFO(("Module Hdl or module-id already exists"));

                /* Get session details */
                session_info_loop = MHC_SESSION_GetSessionInfoFromModuleHandle(
                                        f_int_module_info[module_index].handle);
                if(NULL != session_info_loop)
                {
                    MHC_LOG_INFO(("Session Handles(0x%08X,0x%08X) media_connections(%u,%u) ",
                                  session_handle,
                                  session_info_loop->handle,
                                  session_info->info.media_connection,
                                  session_info_loop->info.media_connection));

                    /* The module found belongs to the same session with same
                     *  media connection or not */
                    if(session_handle == session_info_loop->handle)
                    {
                        MHC_LOG_INFO(("module belongs to the same session with same media connection"));

                        /* The existing module already acquired or not */
                        if(MHC_IS_FLAG_SET(
                                f_int_module_info[module_index].flag,
                                MHC_MODULE_FLAG_ACQUIRED))
                        {
                            MHC_LOG_INFO(("Already Acquired module hdl: 0x%08X for the same session 0x%08X ",
                                          *module_handle,
                                          session_handle));

                            event_payload.module_info =
                                &f_int_module_info[module_index];

                            /* Post an internal event to handle the request for an
                             * acquired module*/
                            MHC_PostEventToMHC (
                                MHC_INT_EV_MODULE_REQUEST_ACQUIRED_MODULE,
                                &event_payload,
                                sizeof(MHC_PL_MODULE_REQUEST_ACQUIRED_MODULE) );
                            return_status = MHC_API_STATUS_OK;
                        }
                        else
                        {
                            /* Return the current status of the existing module as
                             * it is not acquired */
                            return_status = MHC_MODULE_GetReturnStatus(
                                                f_int_module_info[module_index].state);

                            MHC_LOG_INFO(("Already existing module hdl: 0x%08X with the state %u for the same session 0x%08X",
                                          *module_handle,
                                          f_int_module_info[module_index].state,
                                          session_handle));
                        }

                        /* Returns the existing module handle */
                        *module_handle = f_int_module_info[module_index].handle;

                        break;
                    }
                }
            }
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_SuspendModule
 *****************************************************************************/
 /*!
 *  \brief          This suspends the given module.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module to be
 *                  suspended.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_SuspendModule (
                          MHC_INT_MODULE_INFO *    module_info )
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *          session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_SuspendModule");

    MHC_LOG_PARAMS(("suspending module hdl: 0x%08X", module_info->handle));

    do
    {
        if(MHC_API_INVALID_HANDLE != module_info->request_handle)
        {
            session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                                            module_info->handle);
            if (NULL == session_info)
            {
                 MHC_LOG_ERROR(("Failed to get media_connection for module hdl: 0x%08X", module_info->handle));
                break;
            }

            return_status = MHC_MODULE_SectionCancelAquisition (
                                module_info,
                                session_info);
            if(MHC_API_STATUS_OK != return_status)
            {
                 MHC_LOG_ERROR(("Failed to cancel module section acquisition "));
                break;
            }
        }
        else
        {
            return_status = MHC_API_STATUS_OK;
        }
    } while (false);

    if(return_status == MHC_API_STATUS_OK)
    {
        /* Modify the module state to suspended and set the suspended flag when request_handle is invalid/section cancel is success */
        MHC_UPDATE_STATE(
                module_info->state,
                MHC_MODULE_STATE_SUSPENDED,
                MHC_API_HANDLE_TYPE_MODULE,
                module_info->handle);
        MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_SUSPENDED);
    }
    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ResumeModule
 *****************************************************************************/
 /*!
 *  \brief          This resumes the given module.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module to be
 *                  resumed.
 *  \return         .
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ResumeModule (
                          MHC_INT_MODULE_INFO *    module_info )
{
        MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
        MHC_INT_SESSION_INFO *  session_info;
        MHC_API_TAG             request_handle;

        MHC_LOG_FN_ENTRY("MHC_MODULE_ResumeModule");

        do
        {
            session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                              module_info->handle);
            if (NULL == session_info)
            {
                 MHC_LOG_ERROR(("Failed to get session_info for module hdl: 0x%08X", module_info->handle));
                 return_status = MHC_API_STATUS_NOT_OK;
                break;
            }

            /* Check if session has app id and pid set */
            if (!MHC_SESSION_IS_APP_ID_AND_PID_SET(session_info))
            {
                /* Put module in suspend state */
                MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_SUSPENDED);
                MHC_UPDATE_STATE(
                            module_info->state,
                            MHC_MODULE_STATE_SUSPENDED,
                            MHC_API_HANDLE_TYPE_MODULE,
                            module_info->handle);
                break;
            }

            if (!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED) ||
                 ((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE)) &&
                 (!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC))))
            {
                return_status = MHC_MODULE_SectionRequestAquisition (
                                    &request_handle,
                                    module_info,
                                    session_info,
                                    module_info->version);

                if(MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_ERROR(("Section Request got failed"));
                    break;
                }
            }
            else
            {
                if (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_OPENED))
                {
                    MHC_UPDATE_STATE(
                        module_info->state,
                        MHC_MODULE_STATE_OPENED,
                        MHC_API_HANDLE_TYPE_MODULE,
                        module_info->handle);
                }
                else
                {
                    MHC_UPDATE_STATE(
                        module_info->state,
                        MHC_MODULE_STATE_CLOSED,
                        MHC_API_HANDLE_TYPE_MODULE,
                        module_info->handle);
                }
            }

            MHC_RESET_FLAG(module_info->flag, MHC_MODULE_FLAG_SUSPENDED);
        } while (false);

        MHC_LOG_FN_EXITX(return_status);
        return (return_status);
}


/******************************************************************************
 *  Function Name : MHC_MODULE_SuspendAllModules
 *****************************************************************************/
 /*!
 *  \brief          Suspends all the modules of a given session.if there is no
 *                  module for the session then return status would be
 *                  MHC_API_STATUS_OK
 *
 *
 *  \param[in]      session_handle - Handle to a session whose modules are to
 *                  be suspended
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_SuspendAllModules (
                        MHC_API_HANDLE session_handle )
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_OK;
    MHC_API_STATUS      temp_return_status = MHC_API_STATUS_NOT_OK;
    uint16_t            module_index;
    uint16_t            session_array_index =
                            MHC_SESSION_GET_ARRAY_INDEX(session_handle);

    MHC_LOG_FN_ENTRY("MHC_MODULE_SuspendAllModules");

    MHC_LOG_PARAMS(("suspending all modules for session hdl: 0x%08X", session_handle));

    /* Loop through the module list and suspend them. */
    for (module_index = 0; module_index < f_mhc_max_module; module_index++)
    {
        if (( MHC_MODULE_GET_SESSION_ARRAY_INDEX (
                f_int_module_info[module_index].handle) == session_array_index)&&
             (MHC_MODULE_STATE_IDLE != f_int_module_info[module_index].state) &&
             (MHC_API_INVALID_HANDLE != f_int_module_info[module_index].handle) )
        {
            temp_return_status = MHC_MODULE_SuspendModule (
                                &f_int_module_info[module_index] );
            if ( (MHC_API_STATUS_OK != temp_return_status ) &&
                 (MHC_API_STATUS_INVALID_STATE != temp_return_status) )
            {
                return_status = temp_return_status;
                MHC_LOG_FATAL(("MHC_MODULE_SuspendAllModules() failed - status: 0x%08X", temp_return_status));
            }
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ResumeAllModules
 *****************************************************************************/
 /*!
 *  \brief          Resumes all the modules of a given session.If no module is
 *                  found for the given session return MHC_API_STATUS_OK
 *
 *
 *  \param[in]      session_handle - Handle to a session whose modules are to
 *                  be resumed
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_ResumeAllModules (
                        MHC_API_HANDLE session_handle )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    MHC_API_STATUS          temp_return_status = MHC_API_STATUS_NOT_OK;
    uint16_t                module_index;
    MHC_INT_SESSION_INFO *  session_info = NULL;
    uint16_t                session_array_index =
                                MHC_SESSION_GET_ARRAY_INDEX(session_handle);

    MHC_LOG_FN_ENTRY("MHC_MODULE_ResumeAllModules");

    do
    {
        /* Get the session details */
        session_info = MHC_SESSION_GetSessionInfo( session_handle,
                                                 MHC_SESSION_STATE_INVALID);
        if  (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
            break;
        }
        /* Loop through the module list and suspend them. */
        for (module_index = 0; module_index < f_mhc_max_module; module_index++)
        {
            /*CQ:875465*/
            if  (MHC_SESSION_STATE_SUSPEND_ON_RESUME ==  session_info->state)
            {
                MHC_LOG_INFO(("Immediate Suspend on resume done session_handle: 0x%08X,module hdl: 0x%08X index: %u",
                              session_handle,
                              f_int_module_info[module_index].handle,
                              module_index));
                break;
            }

            if (( MHC_MODULE_GET_SESSION_ARRAY_INDEX (
                  f_int_module_info[module_index].handle) == session_array_index ) &&
                 (MHC_MODULE_STATE_IDLE != f_int_module_info[module_index].state) &&
                 (MHC_MODULE_STATE_REQUESTED != f_int_module_info[module_index].state) &&
                 (MHC_API_INVALID_HANDLE != f_int_module_info[module_index].handle) )
            {
                temp_return_status = MHC_MODULE_ResumeModule (
                                    &f_int_module_info[module_index] );
                if ( (MHC_API_STATUS_OK != temp_return_status) &&
                     (MHC_API_STATUS_INVALID_STATE != temp_return_status) )
                {
                    return_status = temp_return_status;
                    MHC_LOG_ERROR(("MHC_MODULE_ResumeAllModules() with status: 0x%08X", temp_return_status));
                }
            }
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_DeleteAllModules
 *****************************************************************************/
 /*!
 *  \brief          Delete all the modules belonging to the session which is
 *                  getting destroyed
 *
 *
 *  \param[in]      session_handle - Handle to a session whose modules are to
 *                  be purged
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_DeleteAllModules (
                        MHC_API_HANDLE  session_handle,
                        bool            is_sync,
                        bool            notify_client )
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_OK;
    MHC_API_STATUS      temp_return_status = MHC_API_STATUS_NOT_OK;
    uint16_t            module_index;
    uint16_t            session_array_index;

    MHC_LOG_FN_ENTRY("MHC_MODULE_DeleteAllModules");

    session_array_index = MHC_SESSION_GET_ARRAY_INDEX(session_handle);

    /* Loop through the module list and suspend them. */
    for (module_index = 0; module_index < f_mhc_max_module; module_index++)
    {
        if ( (MHC_MODULE_GET_SESSION_ARRAY_INDEX(f_int_module_info[module_index].handle) ==
                    session_array_index) &&
              (MHC_API_INVALID_HANDLE != f_int_module_info[module_index].handle) )
        {
            temp_return_status = MHC_MODULE_DeleteModule (
                                        f_int_module_info[module_index].handle,
                                        is_sync,
                                        notify_client);
            if (temp_return_status != MHC_API_STATUS_OK)
            {
                return_status = temp_return_status;
                MHC_LOG_WARN(("failed to delete module hdl: 0x%08X status: 0x%08X",
                              f_int_module_info[module_index].handle,
                              temp_return_status));
            }
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionHandler
 *****************************************************************************/
 /*!
 *  \brief          Action handler for module related events.
 *
 *  \param[in]      event - event value.
 *  \param[in]      * event_payload - event payload.
 *
 *  \return         Returns the status of the operation.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_ActionHandler (
                    uint32_t    event,
                    void *      event_payload,
                    uint32_t    payload_size )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionHandler");

    do
    {
        if((NULL == event_payload) && (0 < (uint32_t)payload_size))
        {
            MHC_LOG_FATAL(("event_payload is NULL event: 0x%08X payload_size: %u",
                           event,
                           payload_size));
            break;
        }

        switch(event)
        {
            case MHC_INT_EV_SECTION_ACQUIRE:
            {
                return_status = MHCP_MODULE_ActionSectionAcquired (
                                (MHC_PL_SECTION_ACQUIRE*) event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_REQUEST_SECTIONS:
            {
                return_status = MHC_MODULE_ActionRequestModuleSections (
                                (MHC_PL_REQUEST_MODULE_SECTIONS*) event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_SECTION_ACQUIRED:
            {
                return_status = MHC_MODULE_ActionModuleSectionsAcquired(
                                (MHC_PL_MODULE_SECTION_ACQUIRED*) event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_DELETE_MODULE:
            {
                 return_status =
                     MHC_MODULE_ActionDeleteModule(
                        (MHC_PL_MODULE_DELETE_MODULE*) event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_CLOSE_MODULE:
            {
                 return_status =
                     MHC_MODULE_ActionCloseModule(
                        (MHC_PL_MODULE_CLOSE_MODULE*) event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_ENABLE_MONITORING:
            {
                return_status =
                     MHC_MODULE_ActionEnableMonitoring(
                         (MHC_PL_MODULE_MONITOR_MODULE *)event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_DISABLE_MONITORING:
            {
                return_status =
                     MHC_MODULE_ActionDisableMonitoring(
                        (MHC_PL_MODULE_MONITOR_MODULE *) event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_ENABLE_NOTIFY_MONITORING:
            {
                return_status =
                     MHC_MODULE_ActionEnableNotifyMonitoring(
                        (MHC_PL_MODULE_NOTIFY_MONITORING *) event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_DISABLE_NOTIFY_MONITORING:
            {
                return_status =
                     MHC_MODULE_ActionDisableNotifyMonitoring(
                        (MHC_PL_MODULE_NOTIFY_MONITORING *) event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_REQUEST_ACQUIRED_MODULE:
            {
                return_status =
                     MHC_MODULE_ActionRequestAcquiredModule(
                        (MHC_PL_MODULE_REQUEST_ACQUIRED_MODULE*) event_payload);
            }
            break;
            case MHC_INT_EV_MODULE_SECTION_TIMED_OUT:
            {
                return_status =
                    MHC_MODULE_ActionSectionTimedOut(
                        (MHC_PL_MODULE_SECTION_TIMED_OUT *)event_payload);
            }
            break;

            /* CQ 1005497 */
            case MHC_INT_EV_SECTION_REQ_CANCEL_SUCCESS:
            {
                return_status =
                    MHC_MODULE_ActionSectionReqCancelSuccess(
                        (MHC_PL_SECTION_REQ_CANCEL_SUCCESS *)event_payload);
            }
            break;

            case MHC_INT_EV_MODULE_REQUEST_ALL_MODULES:
            {
                return_status =
                    MHC_MODULE_ActionOpenAllModules( (MHC_PL_REQUEST_ALL_MODULES *) event_payload);
            }
            break;

            default:
                MHCP_Assert(
                    "MHC_MODULE_ActionHandler() --> Unexpected event: [0x%X]",
                    event);
                return_status = MHC_API_STATUS_NOT_OK;
                break;
        }
     } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionRequestModuleSections
 *****************************************************************************/
 /*!
 *  \brief          Place a request to collect the required module
 *                  If it is success,store the request handle returned by DBE
 *                  in module_info.
 *
 *
 *  \param[in]      MHC_PL_REQUEST_MODULE_SECTIONS payload with module_handle
 *                  and mediaconnection
 *
 *  \return         MHC_API_STATUS_OK if the section request is success
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ActionRequestModuleSections (
                        const MHC_PL_REQUEST_MODULE_SECTIONS * payload )
{
    MHC_INT_MODULE_INFO   *module_info;
    MHC_INT_SESSION_INFO  *session_info;
    MHC_API_STATUS         return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_TAG            request_handle;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionRequestModuleSections");

    do
    {
        if(NULL == payload)
        {
            MHC_LOG_FATAL(("payload is NULL"));
            break;
        }

        module_info = MHC_MODULE_GetModuleInfo(payload->module_handle);
        if (module_info == NULL)
        {
            MHC_LOG_ERROR(("Failed to get module_info for module hdl: 0x%08X", payload->module_handle));
            break;
        }

        session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                            payload->module_handle);
        if (NULL == session_info)
        {
            MHC_LOG_ERROR(("Failed to get session_info for module hdl: 0x%08X", payload->module_handle));
            break;
        }

        /* Check if session has app id and pid set */
        if (!MHC_SESSION_IS_APP_ID_AND_PID_SET(session_info))
        {
            /* Put module in suspend state */
            MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_SUSPENDED);
            MHC_UPDATE_STATE(
                        module_info->state,
                        MHC_MODULE_STATE_SUSPENDED,
                        MHC_API_HANDLE_TYPE_MODULE,
                        module_info->handle);
            return_status = MHC_API_STATUS_OK;

            break;
        }

        return_status = MHC_MODULE_SectionRequestAquisition(
                            &request_handle,
                            module_info,
                            session_info,
                            MHC_SECTION_INVALID_VERSION);

        if(MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_ERROR(("Section Request got failed Module hdl: 0x%08X", payload->module_handle));
            break;
        }

        MHC_LOG_INFO(("Received request_handle: 0x%08X for module hdl: 0x%08X",
                      request_handle,
                      payload->module_handle));

    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/* ULive00960780 */
/******************************************************************************
 *  Function Name : MHC_MODULE_GetUpdatedModuleInfoFromAC
 *****************************************************************************/
 /*!
 *  \brief        : This function will fill the new module information from AC
 *                   to the module structure.
 *
 *  \param[in]    : session_info - Pointer to the mhc internal session structure
 *                  which holds the session information
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure which holds the  module information
 *  \param[in]    : ac_module_info  - Pointer to the MHC Internal AC module
 *                        structure which holds the module information
 *  \param[in]    : get_ac_info_flag  - flag to know that, ac_module_info need to
 *                                       acquire
 *  \param[in]    : new_version - New module version.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_GetUpdatedModuleInfoFromAC(
                            const MHC_INT_SESSION_INFO *session_info,
                            MHC_INT_MODULE_INFO        *module_info,
                            MHC_INT_MODULE_INFO        *ac_module_info,
                            bool                       get_ac_info_flag,
                            uint8_t                    new_version)
{
    MHC_API_APPLICATION_INFO  app_info;
    MHC_API_NM_MODULE_INFO    nm_module_info;
    MHC_INT_MODULE_INFO       *ac_module_info_temp = NULL;
    MHC_API_STATUS            return_status = MHC_API_STATUS_OK;
    MHC_INT_CLIENT_INFO       *return_client_info = NULL;
    uint16_t                  loop_info = 0u;
    uint8_t                   app_info_total = 0u;

    MHC_LOG_FN_ENTRY("MHC_MODULE_GetUpdatedModuleInfoFromAC");

    do
    {
        if(get_ac_info_flag)
        {
            ac_module_info_temp = MHC_MODULE_GetModuleInfo (session_info->appln_container_handle);
            if (NULL == ac_module_info_temp)
            {
                return_status = MHC_API_STATUS_NOT_OK;
                MHC_LOG_ERROR(("Failed to get AC module info"));
                break;
            }
        }
        else
        {
            ac_module_info_temp = ac_module_info;
        }

        if(NULL == module_info->module_name)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            MHC_LOG_ERROR(("module_name is NULL"));
            break;
        }

        /* Initialise local structure objects */
        memset(&nm_module_info, 0, sizeof(MHC_API_NM_MODULE_INFO));
        memset(&app_info, 0, sizeof(MHC_API_APPLICATION_INFO));

        /* Fill new ac version into the module info */
        module_info->ac_version = ac_module_info_temp->version;

        return_status = MHC_ACNM_GetModuleInfoByName(
                                    (uint8_t *)ac_module_info_temp->module_storage_ptr,
                                    module_info->module_name,
                                    &nm_module_info);

        if(return_status == MHC_API_STATUS_OK)
        {
            MHC_LOG_INFO(("nm_module_info.name:[%s], nm_module_info.module_id:[%d] NM version: [%u] cached module version: [%u]",
							nm_module_info.name,
							nm_module_info.module_id,
                          nm_module_info.version,
                          new_version));

            /* Verify the module version in the AC */
            if(nm_module_info.version == new_version)
            {
                module_info->info.size = nm_module_info.size;
                module_info->info.total_timeout_in_ms =
                            nm_module_info.total_timeout_in_ms;
                module_info->info.section_timeout_in_ms =
                           nm_module_info.section_period_in_ms;

                return_client_info = MHC_CLIENT_GetClientInfoByIndex(
                                                  MHC_SESSION_GET_CLIENT_ARRAY_INDEX(
                                                  session_info->handle));
                if (NULL == return_client_info)
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    MHC_LOG_ERROR(("return_client_info is NULL"));
                    break;
                }

                /* Get application information for session media connection information */
                return_status = MHC_TRIGGER_GetApplicationInfo(return_client_info->handle,
                                                               loop_info,
                                                               &app_info,
                                                               1u,
                                                               &app_info_total,
                                                               false,
                                                               session_info->info.media_connection);
                if ((app_info_total > 0) &&
                    (app_info.app_id == session_info->info.app_id))
                {
                    module_info->info.block_size = app_info.app_block_size;
                }
            }
            else
            {
                /* Waiting for Proper version of Module In AC, Scenario as follows
                * 1.  AC acquired (Having MODULE_X Version as=2)
                * 2.  MODULE_X arrives to MHC(Having Version as=3)
                * 3.  AC acquired (Having MODULE_X Version as=3)
                * So need to wait till next AC version comes to MHC
                * So Block section acquisition
                */
                MHC_SET_FLAG(module_info->flag,MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC);
                MHC_LOG_WARN(("Module Version Change before AC"));
                MHC_LOG_WARN(("nm_module_info.name:[%s], nm_module_info.module_id:[%d] NM version: [%u] cached module version: [%u]",
							nm_module_info.name,
							nm_module_info.module_id,
							nm_module_info.version,
							new_version));				
                break;
            }
        }

        MHC_LOG_INFO(("NEW Module Info for Module hdl: 0x%08X is module_lsb: %u module_msb: %u AC Block Size: %u",
                      module_info->handle,
                      module_info->info.size.lsb,
                      module_info->info.size.msb,
                      module_info->info.block_size));

    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/* CQ:584817 */
/******************************************************************************
 *  Function Name : MHC_MODULE_GetModuleInfoFromAC
 *****************************************************************************/
 /*!
 *  \brief        : This function reads the new module information from AC to the
 *                  module structure.
 *
 *  \param[in]    : session_info - Pointer to the mhc internal session structure
 *                  which holds the session information
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                        structure which holds the  module information
 *  \param[out]   : nm_module_info  - Pointer to the MHC Internal named module
 *                        structure which gets filled with module info read from AC
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_GetModuleInfoFromAC(
                            const MHC_INT_SESSION_INFO *session_info,
                            MHC_INT_MODULE_INFO        *module_info,
                            MHC_API_NM_MODULE_INFO     *nm_module_info)
{
    MHC_INT_MODULE_INFO *     ac_module_info = NULL;
    MHC_API_STATUS            return_status = MHC_API_STATUS_OK;
    BOOLEAN use_mod_name_to_get_mod_info = FALSE;

    MHC_LOG_FN_ENTRY("MHC_MODULE_GetModuleInfoFromAC");

    do
    {
        if(module_info->module_name != NULL)
        {
            use_mod_name_to_get_mod_info = TRUE;
        }
        else
        {
            use_mod_name_to_get_mod_info = FALSE;
        }

        ac_module_info = MHC_MODULE_GetModuleInfo (
                         session_info->appln_container_handle );

        if (NULL == ac_module_info)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            MHC_LOG_ERROR(("Failed to get AC module info"));
            break;
        }

        if(use_mod_name_to_get_mod_info == TRUE)
        {
            return_status = MHC_ACNM_GetModuleInfoByName(
                                    (uint8_t *)ac_module_info->module_storage_ptr,
                                    module_info->module_name,
                                    nm_module_info);
        }
        else
        {
            return_status = MHC_ACNM_GetModuleInfoById(
                                        (uint8_t *)ac_module_info->module_storage_ptr,
                                        module_info->info.module_id,
                                        nm_module_info);
        }

        if(return_status != MHC_API_STATUS_OK || NULL == nm_module_info)
        {
            return_status = MHC_API_STATUS_NOT_OK;
            MHC_LOG_ERROR(("MHC_ACNM_GetModuleInfoByName() Failed for Module ID: 0x%08X Module Name: %s",
                           module_info->info.module_id,
                           module_info->module_name));
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionModuleSectionsAcquired
 *****************************************************************************/
 /*!
 *   \brief         Process the section acquired
 *                  1. Get module_info & session_info which this module belongs to.
 *                  2. Extract Section Details
 *                  3. skip the section, if it is from already acquired version
 *                  4. Check the version updates do the needful
 *                  5. Allocate the required storage
 *                  6. Store the section data in the exact storagey segment.
 *                  7. Check for the arrival of all the sections belonging to the
 *                     requested module
 *                  8. Root container signalling if the module acquired is root.
 *                  9. Free the section allcoated by the memory after processing
 *
 *  \param[in]      MHC_PL_MODULE_SECTION_ACQUIRED payload
 *  \param[out]
 *
 *  \return
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ActionModuleSectionsAcquired (
                            MHC_PL_MODULE_SECTION_ACQUIRED * payload )
{
    MHC_API_NM_MODULE_INFO     nm_module_info;
    MHC_INT_SECTION_HEADER     section_info;
    MHC_INT_SESSION_INFO *     session_info;
    MHC_INT_MODULE_INFO *      module_info = NULL;
    MHC_INT_MODULE_INFO *      ac_module_info = NULL;
    MHC_API_STATUS             return_status = MHC_API_STATUS_NOT_OK;
    bool                       is_module_acquired = false; /* CQ 797274 */
    uint16_t                   bits_processed = 0;
    uint16_t                   session_array_index;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionModuleSectionsAcquired");

    do
    {
        if (NULL == payload)
        {
            MHC_LOG_FATAL(("Payload is NULL"));
            break;
        }

        MHC_LOG_PARAMS(("module hdl: 0x%08X", payload->module_handle));

        module_info = MHC_MODULE_GetModuleInfo ( payload->module_handle );

        if (module_info == NULL)
        {
             MHC_LOG_WARN(("MHC_MODULE_GetModuleInfo() failed for hdl: 0x%08X",
                           payload->module_handle));
             break;
        }

        session_array_index =
           MHC_MODULE_GET_SESSION_ARRAY_INDEX(module_info->handle);

        /* Get session_info which this module belongs to */
        session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                            module_info->handle);

        if (NULL == session_info)
        {
            MHC_LOG_ERROR(("Failed to get session_info for module hdl: 0x%08X", module_info->handle));
            break;
        }

        /* Extract Section Details */
        MHC_UTILS_ExtractSectionInfo(payload->section_data,
                                     &bits_processed,
                                     &section_info);

        /* skip section for module having same version in acquired state */
        if ( MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED)
                && (module_info->version == section_info.section_version) )
        {
            MHC_LOG_WARN(("skip section for module having same version in acquired state, section_number: %u, \
                          version: %u, name: %s, section_length: %u, app_id: %u, module_id: %u module_handle: 0x%08X",
                          section_info.section_num,
                          section_info.section_version,
                          module_info->module_name,
                          section_info.section_length,
                          section_info.app_id,
                          section_info.module_id,
                          module_info->handle));
            return_status = MHC_API_STATUS_OK;
            break;
        }

        /* skip section, if module is not in expected state */
        if ( (module_info->state != MHC_MODULE_STATE_SCHEDULED) &&
             (module_info->state != MHC_MODULE_STATE_UPDATING) )
        {
            MHC_LOG_INFO(("Module state is invalid. Current state %u", module_info->state));
            break;
        }

        /* ULive00960780
         * If module(other than AC & RC) update comes before AC MHC
         * blocks parsing of sections. So, need to check whether module
         * is waiting for AC
         */
        if( MHC_IS_FLAG_SET(module_info->flag,MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC))
        {

            /* CQ 1162330
             * The scenario is if the junk section comes as Module version change
             * then MHC will check the version present in the ac with the incoming
             * section version,if both are not matching MHC state will goes to the
             * MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC and later MHC rejecting even
             * if proper section comes Scenario as follows
             * 1.  AC acquired (Having MODULE_X Version as=2)
             * 2.  MODULE_X arrives to MHC(Having Version as=5)
             * 3.  Module acquired (Having MODULE_X Version as=2)
             * So need to check the version once again here to process the correct module
            */
            if(MHC_API_STATUS_OK == MHC_MODULE_GetUpdatedModuleInfoFromAC(
                                                            session_info,
                                                            module_info,
                                                            NULL,
                                                            true,
                                                            section_info.section_version))
            {
                /*Reset the flag to proceed section acquisition */
                MHC_RESET_FLAG(module_info->flag, MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC);
            }
            else
            {
                return_status = MHC_API_STATUS_OK;
                MHC_LOG_WARN(("Waiting for AC"));
                break;
            }
        }

        if ( MHC_IS_FLAG_SET(module_info->flag,MHC_MODULE_FLAG_TIMED_OUT ))
        {
            MHC_RESET_FLAG(module_info->flag, MHC_MODULE_FLAG_TIMED_OUT);
        }

         /* Version updates */
        if(MHC_SECTION_INVALID_VERSION == module_info->cache_mod_info.version)
        {
            /* CQ:584817 */
            /* Sometimes old module version comes after requesting the Filter.
             * e.g., AC1 M1 AC2 M1 M2
             * For that, Checking the module version got from the section with
             * the version mentioned in the AC for that particular module.
             * If mismatch happens, needed to descard the section.
             * This is application for the module those are request with version 0xFF.
             */
            if(0 != module_info->info.module_id)
            {
                memset(&nm_module_info, 0, sizeof(MHC_API_NM_MODULE_INFO));

                /* Gets the Named Module Info from the AC */
                return_status = MHC_MODULE_GetModuleInfoFromAC(
                                                    session_info,
                                                    module_info,
                                                    &nm_module_info);
                if(MHC_API_STATUS_OK == return_status)
                {
                    if(nm_module_info.version != section_info.section_version)
                    {
                        MHC_LOG_WARN(("AC mod ver: %u sec. mod version: %u \
                                      Discarding the section for module hdl: 0x%08X due to mis-match \
                                      in version between the acquired module section & version present in AC",
                                      nm_module_info.version,
                                      section_info.section_version,
                                      module_info->handle));

                        MHC_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC);
                        break;
                    }
                }
                else
                {
                    return_status = MHC_API_STATUS_NOT_OK;
                    MHC_LOG_ERROR(("MHC_MODULE_GetModuleInfoFromAC() Failed - module hdl: 0x%08X", module_info->handle));
                    break;
                }
            }
            module_info->cache_mod_info.version = section_info.section_version;
        }
        /* Check for module version change */
        else
        {
            if(module_info->cache_mod_info.version != section_info.section_version)
            {
                MHC_LOG_INFO(("Updated version %u", section_info.section_version));

                /* Cleanup cached module information before adding new sections. */
                MHC_MODULE_Reset_Cache_Module_Info(module_info);

                /* ULive00960780
                 * If module(other than AC & RC) update comes before AC Need to Block
                 * section acqusition or else get new updated module info from AC
                 */
                if(0 != module_info->info.module_id)
                {
                    /* Get AC module infomation */
                    ac_module_info = MHC_MODULE_GetModuleInfo (
                                      session_info->appln_container_handle );
                    if (NULL == ac_module_info)
                    {
                        return_status = MHC_API_STATUS_NOT_OK;
                        MHC_LOG_ERROR(("Failed to get AC module info"));
                        break;
                    }

                    /* Check if we are waiting for AC update before processing the module version change */
                    if (MHC_IS_FLAG_SET(module_info->flag,MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC))
                    {
                        /*
                         * Check version present in module & AC version & we are waiting for
                         * If matches means need to block section acquisition or else
                         * Get updated information for new AC
                         */
                        if (module_info->ac_version == ac_module_info->version)
                        {
                            /* Block section acquisition */
                            MHC_LOG_WARN(("Module Version Change before AC: 0x%08X", module_info->info.module_id));
                            return_status = MHC_API_STATUS_OK;

                            /* Request Reset Module Info  */
                            MHC_MODULE_Reset_Module_Info(module_info);
                            break;
                        }
                    }

                    /* Get updated information for new AC */
                    return_status = MHC_MODULE_GetUpdatedModuleInfoFromAC(
                                                                session_info,
                                                                module_info,
                                                                ac_module_info,
                                                                false,
                                                                section_info.section_version);
                    if (MHC_API_STATUS_OK != return_status)
                    {
                        MHC_LOG_ERROR(("MHC_MODULE_GetUpdatedModuleInfoFromAC failed for module hdl: 0x%08X  session hdl: 0x%08X",
                                       module_info->handle,
                                       session_info->handle));

                        /* Delete module & notify the Client */
                        MHC_MODULE_DeleteAndNotify(
                                 module_info,
                                 MHC_API_EVENT_MODULE_ACQUISITION_FAILED,
                                 (MHC_API_TAG) return_status);
                        break;
                    }
                    else
                    {
                        if(MHC_IS_FLAG_SET(module_info->flag,MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC))
                        {
                            /* Waiting for Proper version of Module In AC */
                            break;
                        }
                    }
                }
                module_info->cache_mod_info.version = section_info.section_version;

                /* Request Reset Module Info  */
                MHC_MODULE_Reset_Module_Info(module_info);
            }
        }
        return_status = MHC_MODULE_ProcessSection (
                                module_info,
                                &section_info,
                                session_info,
                                payload,
                                session_array_index,
                                &bits_processed,
                                &is_module_acquired);
        if (MHC_API_STATUS_INVALID_PARAMETER == return_status)
        {
            MHC_LOG_INFO(("Duplicate section arrived for module hdl: 0x%08X status: 0x%08X", module_info->handle,return_status));
        }
        else
        {
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_WARN(("Acqusition failed module hdl: 0x%08X status: 0x%08X",
                              module_info->handle,
                              return_status));
            }
        }

    } while(false);

    /* CQ 797274
     * Should not call SFM to delete a section when SFM API is clear that
     * the section is already deleted.
     */
    if ((NULL != payload) && (false == is_module_acquired))
    {
        /* Free the section allcoated by the memory after processing */
        MHC_SFM_FreeSectionMemory(payload);
    }

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_AllocateStorage
 *****************************************************************************/
 /*!
 *  \brief          This function will take care storage allocation. In detail,
 *                  1. identify & update module size, block size & total sections
 *                  2. allocate storage for collection_status_ptr buffer, if need
 *                  3. allocate storage when it is RAM storage.
 *                  4. open file if it is HDD/BFS/POSIX storage.
 *                  5. delete the module and notify the client on certain failures
 *
 *  \param[in]      module_info  -    module info received via API,
 *                                   module handle,state etc
 *  \param[in]      session_info - Info of the session which the module belongs to
 *  \param[in]      section_info -   section number,extension,
 *                                   last section number,
 *                                   section length
 *
 *  \changes        module_info->module_storage_ptr
 *                               -     Ptr to the memory allocated
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_AllocateStorage (
                           MHC_INT_MODULE_INFO          *module_info,
                           MHC_INT_SESSION_INFO         *session_info,
                           const MHC_INT_SECTION_HEADER *section_info )

{
    MHC_API_MODULE_CLIENT_MEMORY_INADEQUATE  notify_payload;
    MHC_API_STATUS                           return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_TAG                              file_handle = NULL;
    MHC_API_TAG                              payload;
    uint32_t                                 total_collection_status_size;
    uint32_t                                 notify_event;
    bool                                     delete_and_notify = false;
    bool                                     client_memory_inadequate = false;

    MHC_LOG_FN_ENTRY("MHC_MODULE_AllocateStorage");

    /* To avoid Pclint Warning */
    session_info = session_info;

    do
    {
        /* Get the block size */
        return_status = MHC_MODULE_CheckAndSetModuleParams (
                                    module_info,
                                    section_info );

        if (MHC_API_STATUS_OK != return_status)
        {
            /* Check for valid failure reasons, which needs notifications */
            if ( MHC_API_STATUS_MODULE_BLOCK_SIZE_INVALID == return_status)
            {
                delete_and_notify = true;
                MHC_LOG_FATAL(("MHC_MODULE_CheckAndSetModuleParams failed"));
            }
            break;
        }

        /* validate first before proceeding any allocations */
        if((MHC_API_MODULE_STORAGE_TYPE_RAM == module_info->info.storage_type) ||
           (MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == module_info->info.storage_type))
        {
            if (module_info->cache_mod_info.module_size.msb != 0)
            {
                delete_and_notify = true;
                MHC_LOG_FATAL(("THIS SHOULD NEVER HAPPEN, RAM MODULE CANNOT BE MORE THAN ULONG %u.%u",
                               module_info->cache_mod_info.module_size.msb,
                               module_info->cache_mod_info.module_size.lsb));
                break;
            }
        }

        /* collection status buffer is common to any storage type. So, allocate it first */
        if(module_info->num_of_sections > MHC_MAX_CONTAINER_LIMIT)
        {
            /* Allocate memory to check for section acquisition (bit mask) */
            total_collection_status_size = (module_info->num_of_sections - MHC_MAX_CONTAINER_LIMIT);
            total_collection_status_size = (total_collection_status_size / MHC_MODULE_BITS_IN_BYTE) +
                ((total_collection_status_size % MHC_MODULE_BITS_IN_BYTE) > 0 ? 1 : 0);
            return_status = MHC_MEM_POOL_AllocateMemory (
                                total_collection_status_size,
                                (void **)&(module_info->collection_status_ptr));
            if (MHC_API_STATUS_OK != return_status)
            {
                delete_and_notify = true;
                MHC_LOG_FATAL(("Memory allocation failed for size %u", total_collection_status_size));
                break;
            }

            /* Reset the complete memory */
            memset(module_info->collection_status_ptr,0,total_collection_status_size);
        }

        if(MHC_API_MODULE_STORAGE_TYPE_RAM == module_info->info.storage_type)
        {
            return_status = MHC_MEM_POOL_AllocateMemory(
                                module_info->cache_mod_info.module_size.lsb,
                                (void **)&module_info->cache_mod_info.module_storage_ptr);
            if (MHC_API_STATUS_OK != return_status)
            {
                delete_and_notify = true;
                MHC_LOG_FATAL(("Memory allocation failed for size %u", module_info->module_size.lsb));
                break;
            }
            /* Reset the complete memory */
            memset(
                    module_info->cache_mod_info.module_storage_ptr,
                    0,
                    module_info->cache_mod_info.module_size.lsb);
        }
        else if(MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == module_info->info.storage_type)
        {
            /* ULive00773654 - client memory support */
            /* If the memory required is bigger than allocated then return NOT OK */
            /* ULive01302723 - Need to add proper memory Check */
            /* Always need to compare the Client Allocated memory size with the Actual
             * module size stored in the AC */
            if ((module_info->info.size.lsb <=  module_info->info.storage.client_memory->memory_size) &&
                (module_info->info.size.msb == 0))
            {
                module_info->cache_mod_info.module_storage_ptr = (void *)module_info->info.storage.client_memory->memory;
            }
            else
            {
                delete_and_notify = true;
                client_memory_inadequate = true;
                return_status = MHC_API_STATUS_NOT_OK;
            }
            /* WATCHOUT - does reset not required for client memory?! */
        }
        else
        {
            if( (MHC_API_MODULE_STORAGE_TYPE_HDD == module_info->info.storage_type) ||
                 (MHC_API_MODULE_STORAGE_TYPE_BFS == module_info->info.storage_type) ||
                 (MHC_API_MODULE_STORAGE_TYPE_POSIX == module_info->info.storage_type))
            {
                if(!(MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE)))
                {
                    return_status = MHCP_File_Open(
                                        module_info->info.storage_type,
                                        module_info->info.storage.file_path,
                                        module_info->cache_mod_info.module_size,
                                        &file_handle,
                                        NULL);
                    if (MHC_API_STATUS_OK != return_status)
                    {
                        delete_and_notify = true;
                        MHC_LOG_FATAL(("File open failed"));
                        break;
                    }
                }
                else /* monitoring case */
                {
                    return_status = MHCP_File_Open(
                                        module_info->info.storage_type,
                                        module_info->monitor_info.monitor_file_path,
                                        module_info->cache_mod_info.module_size,
                                        &file_handle,
                                        NULL);
                    if (MHC_API_STATUS_OK != return_status)
                    {
                        /*
                         * WATCHOUT - module wouldn't be deleted on monitoring case
                         * when file open fails.
                         */
                        MHC_LOG_FATAL(("Monitoring File open failed"));
                        break;
                    }
                }
                /* on successful file open case */
                module_info->cache_mod_info.module_storage_ptr = (void *)file_handle;
            }
        }
    } while (false);


    if (delete_and_notify)
    {
        /* notify the client through listener with proper notification & status */
        if(client_memory_inadequate)
        {
            notify_payload.module_handle = module_info->handle;
            notify_payload.module_size   = module_info->info.size;
            memcpy(&notify_payload.client_memory,
                    module_info->info.storage.client_memory,
                    sizeof(MHC_API_CLIENT_MEMORY));

            notify_event = MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS;
            payload = (MHC_API_TAG)&notify_payload;
        }
        else
        {
            notify_event = MHC_API_EVENT_MODULE_ACQUISITION_FAILED;
            payload = (MHC_API_TAG)return_status;
        }

        /* Delete module & notify the Client */
        (void)MHC_MODULE_DeleteAndNotify(module_info, notify_event,payload);
    }

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_CheckAndSetModuleParams
 *****************************************************************************/
 /*!
 *  \brief          This function calculates block size, section number, and
 *                  module size. It notifies client about block size and module
 *                  size errors.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module
 *  \param[in]      section_info - Pointer to the section header which
 *                  holds the information such as section_num,length etc.
 *
 *  \param[out]     Modified module info.
 *
 *  \return         MHC_API_STATUS
 *                    MHC_API_STATUS_OK - on successful case
 *                    MHC_API_STATUS_INVALID_STATE - while skipping last section
 *                             which comes first for that module
 *                    MHC_API_STATUS_MODULE_BLOCK_SIZE_INVALID - while
 *                             invalud block size found
 *                    MHC_API_STATUS_NOT_OK - on invalid section length
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_CheckAndSetModuleParams (
                            MHC_INT_MODULE_INFO *        module_info,
                            const MHC_INT_SECTION_HEADER *section_info )
{
    MHC_API_STATUS    return_status = MHC_API_STATUS_OK;
    xuint64_t                 mod_section_count;
    xuint64_t                 mod_block_size;
    xuint64_t                 mod_given_size;
    xuint64_t                 mod_calc_size;
    xuint64_t                 max_container_size;    /* for comparing MHC_MAX_CONTAINER_LIMIT */
    xuint64_t                 temp_64_incr_value;    /* variable for increment 64-bit value */
    xuint64_t                 temp_64_section_cnt;   /* To store 64-bit section count */
    uint32_t                  section_number;
    uint32_t                  block_size_from_section;

    MHC_LOG_FN_ENTRY("MHC_MODULE_CheckAndSetModuleParams");

    /* CQ: 975955 */
    /* Intialise 64 variables */
    mod_section_count  = u32_to_xuint64_t(0, 0);
    max_container_size = u32_to_xuint64_t(0, MHC_MAX_CONTAINER_LIMIT);
    temp_64_incr_value = u32_to_xuint64_t(0, 1);
    mod_calc_size      = u32_to_xuint64_t(0, 0);

    do
    {
        MHC_LOG_PARAMS(("Module Info ==> ModHndl: 0x%08X ModID: 0x%08X MSize: 0x%08X.0x%08X BSize: 0x%08X Tout: 0x%08X STout: 0x%08X SType: 0x%08X",
                        module_info->handle,
                        module_info->info.module_id,
                        module_info->info.size.msb,
                        module_info->info.size.lsb,
                        module_info->info.block_size,
                        module_info->info.total_timeout_in_ms,
                        module_info->info.section_timeout_in_ms,
                        module_info->info.storage_type));

        if (section_info->section_length <= (MHC_LEN_CRC + MHC_MODULE_DETAILS_LENGTH))
        {
            MHC_LOG_ERROR(("Invalid section length %u Sec Num: %u.%u",
                           section_info->section_length,
                           section_info->section_num_ext,
                           section_info->section_num));

            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }

        block_size_from_section = ((section_info->section_length
                                                      - MHC_LEN_CRC)
                                                      - MHC_MODULE_DETAILS_LENGTH);
        MHC_LOG_INFO(("Section Info ==> MHndl: 0x%X SecModID: 0x%X SecNum: 0x%X.0x%X SecLength: 0x%X LSecNum: 0x%X SecVer: 0x%X BSize4msection: 0x%X",
                      module_info->handle,
                      section_info->module_id,
                      section_info->section_num_ext,
                      section_info->section_num,
                      section_info->section_length,
                      section_info->last_section_num,
                      section_info->section_version,
                      block_size_from_section));

        mod_given_size = u32_to_xuint64_t(module_info->info.size.msb, module_info->info.size.lsb);

#ifdef MHC_CALC_BLOCKSIZE_WITHOUT_ROOT
        if(module_info->info.block_size == 0)
        {
            MHC_LOG_INFO(("Copy blk size 1st Time org %d to copy %d", module_info->info.block_size, block_size_from_section));
            module_info->info.block_size = block_size_from_section;

            /* Return Intentionally to find out the block size, the second section will find the proper block size and store it. */
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }
        else
        {
            if(module_info->info.block_size < block_size_from_section)
            {
                MHC_LOG_INFO(("Copy blk size Last Time org %d to copy %d", module_info->info.block_size, block_size_from_section));
                module_info->info.block_size = block_size_from_section;
            }
        }
#endif /* MHC_CALC_BLOCKSIZE_WITHOUT_ROOT */

        mod_block_size = u32_to_xuint64_t(0,module_info->info.block_size);

        /*Block size should never be zero if  sections are greater than 255*/
        if ((!(IS_ZERO(&mod_block_size))) && (!(IS_ZERO(&mod_given_size))))
        {
            mod_section_count = xuint64_t_div(&mod_given_size, &mod_block_size);
            mod_calc_size = xuint64_t_mult(&mod_section_count,&mod_block_size);

            if (0 != (xuint64_t_cmp(&mod_calc_size, &mod_given_size) ))
            {
                /* Increment section count by 1 */
                mod_section_count = xuint64_t_add(&mod_section_count, &temp_64_incr_value);
            }
        }

        /* Compare module section count with max count limit(256)
          If module section count is less than 256, cmp function returns -1 */
        if (( -1 == xuint64_t_cmp(&mod_section_count, &max_container_size)))
        {
            /* it is here if its less than 256,
              * 1) validate section number,if its last section first then reject it
              * 2) update the size either with calulated size if valid else with
              * last section number from stream.
              * 3)last section number in section header is always valid if its less than 255.*/
            if ( (section_info->section_num != 0) &&
                 (section_info->section_num == section_info->last_section_num))
            {
                return_status = MHC_API_STATUS_INVALID_STATE;
                break;
            }

            /* CQ 957737 */
            /* Compare the block size got from RC for Appl &
              Block size received from Section */
            if((module_info->info.block_size != 0) &&
               (section_info->section_num != section_info->last_section_num))
            {
                if(module_info->info.block_size != block_size_from_section)
                {
                    return_status = MHC_API_STATUS_MODULE_BLOCK_SIZE_INVALID;
                    MHC_LOG_ERROR(("BLOCK_SIZE_INVALID For module Hdl: 0x%08X status: 0x%08X Actual Block Size %u Given Block Size: %u",
                                   module_info->handle,
                                   return_status,
                                   block_size_from_section,
                                   module_info->info.block_size));
                    break;
                }
            }

            if  ((!(IS_ZERO(&mod_block_size))) && (!(IS_ZERO(&mod_given_size))))
            {
                module_info->num_of_sections = xuint64_t_low(&mod_section_count);/*section count doesnt exceed 2^32 so typecasting*/
                module_info->cache_mod_info.module_size.lsb= module_info->info.size.lsb;
                module_info->cache_mod_info.module_size.msb = 0;
            }
            else
            {
                /* Update section number and module size */
                module_info->num_of_sections = section_info->last_section_num + 1;
                module_info->cache_mod_info.module_size.lsb =  (section_info->last_section_num + 1) *
                                                                         block_size_from_section;
                module_info->cache_mod_info.module_size.msb = 0;
            }
        }
        else
        {
            /* it is here if its more than 256,
              * 1) validate section number,if its last section first then reject it
              * 2) update the size.
              * 3)block and module size should never be zero if its >256*/
            section_number = ( (section_info->section_num_ext << 8) |
                                                section_info->section_num);

            temp_64_section_cnt = xuint64_t_sub(&mod_section_count, &temp_64_incr_value);

            if (section_number == xuint64_t_low(&temp_64_section_cnt))
            {
                return_status = MHC_API_STATUS_INVALID_STATE;
                break;
            }

            /* CQ 957737 */
            /* Compare the block size got from RC for Appl &
              Block size received from Section */
            if((module_info->info.block_size != 0) &&
               (section_number != (xuint64_t_low(&temp_64_section_cnt))))
            {
                if(module_info->info.block_size != block_size_from_section)
                {
                    return_status = MHC_API_STATUS_MODULE_BLOCK_SIZE_INVALID;
                    MHC_LOG_ERROR(("BLOCK_SIZE_INVALID For module Hdl: 0x%08X status: 0x%08X Actual Block Size %u Given Block Size: %u",
                                   module_info->handle,
                                   return_status,
                                   block_size_from_section,
                                   module_info->info.block_size));
                    break;
                }
            }

            module_info->cache_mod_info.module_size.lsb = module_info->info.size.lsb;
            module_info->cache_mod_info.module_size.msb = module_info->info.size.msb;
            /*section count doesnt exceed 2^32 (for 64GB data)so typecasting*/
            module_info->num_of_sections = xuint64_t_low(&mod_section_count);

        }

        if (0 == module_info->actual_block_size)
        {
            module_info->actual_block_size = (uint16_t)block_size_from_section;
        }

        MHC_LOG_INFO(("ModHndl: 0x%08X GivenSize: %u GivenbSize: %u ModCalSize: %u ModSecCnt: %u",
                      module_info->handle,
                      mod_given_size,
                      mod_block_size,
                      mod_calc_size,
                      mod_section_count));
    } while (false);

    MHC_LOG_INFO(("ModuleHandle: 0x%08X FinalBSize: %u FinalModSize: %u.%u TotalSecs: %u",
                  module_info->handle,
                  module_info->actual_block_size,
                  module_info->module_size.msb, module_info->module_size.lsb,
                  module_info->num_of_sections));

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_StoreSection
 *****************************************************************************/
 /*!
 *  \brief          Store the section data in the specified storage media.
 *
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module
 *  \param[in]      section_info - Pointer to the section header which
 *                  holds the information such as section_num,length etc.
 *  \param[in]      bits_processed - Bits processed to get the section header
 *  \param[in]      section - Pointer to the section acquired
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_StoreSection (
                                MHC_INT_MODULE_INFO *       module_info,
                                MHC_INT_SECTION_HEADER *    section_info,
                                const uint16_t  *           bits_processed,
                                uint8_t *                   section )
{
    MHC_API_STATUS      return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_MODULE_SIZE offset;
    uint32_t            storage_offset = 0;
    uint16_t            block_size = 0;
    void *              storage_ptr;

    MHC_LOG_FN_ENTRY("MHC_MODULE_StoreSection");


    /* check if the total sections are below 256 */
    if (section_info->section_num_ext == 0)
    {
        /* The last section can have less data/length . The block size
         * should be correctly specified else junk values would be written
         * into the allocated place and update module_size which is used for
         * reading the data */
        if (section_info->section_num  == section_info->last_section_num)
        {
            block_size = ((section_info->section_length
                              - MHC_LEN_CRC)
                              - MHC_MODULE_DETAILS_LENGTH);
            if (module_info->actual_block_size !=  block_size)
            {
                /* CQ 957737 */
                /* Currently MHC getting proper size of the modules from AC.
                 So, Module size need to be updated only for AC, RC & Modules which are not
                 able to get block size from Root Container */
                if((0 == module_info->info.module_id) ||
                   (0 == module_info->info.block_size))
                {
                   module_info->cache_mod_info.module_size.lsb =
                    ((module_info->cache_mod_info.module_size.lsb) -
                    (module_info->actual_block_size - block_size));
                }
            }
        }
        else
        {
            block_size = module_info->actual_block_size;
        }
    }
    else
    {
        /*
         * For more than 256 section case we cant find out the last section
         * number, so we need to extract section length as block size and use
         * it for copying the data.
         * Note: The module size will be set to exact size in this case. So no
         *       need to update it here.
         */
        block_size = ((section_info->section_length
                          - MHC_LEN_CRC)
                          - MHC_MODULE_DETAILS_LENGTH);
    }

    MHC_LOG_INFO(("final module_size:lsb %u msb %u blocksize:%u for module Handle 0x%08X",
                  module_info->cache_mod_info.module_size.lsb,
                  module_info->cache_mod_info.module_size.msb,
                  block_size,
                  module_info->handle));

    /* Module stored in memory (RAM). */
    if(MHC_API_MODULE_STORAGE_TYPE_RAM == module_info->info.storage_type)
    {
        memcpy(
            ( ((char *)module_info->cache_mod_info.module_storage_ptr) +
               ( ((section_info->section_num_ext << 8) | section_info->section_num) *
               module_info->actual_block_size ) ),
            &section[*bits_processed >> MHC_BITS_TO_BYTES],
            block_size);
        return_status =  MHC_API_STATUS_OK;
    }
    else if(MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == module_info->info.storage_type)
    {
        /* ULive00773654 - client memory support */
        storage_ptr = (void *)((char *)(module_info->cache_mod_info.module_storage_ptr) +
                            (section_info->section_num *
                            module_info->actual_block_size));
        memcpy( storage_ptr,
                &section[*bits_processed >> MHC_BITS_TO_BYTES],
                block_size);

        return_status =  MHC_API_STATUS_OK;
    }
    else
    {
        if((MHC_API_MODULE_STORAGE_TYPE_HDD == module_info->info.storage_type) ||
           (MHC_API_MODULE_STORAGE_TYPE_BFS == module_info->info.storage_type) ||
           (MHC_API_MODULE_STORAGE_TYPE_POSIX == module_info->info.storage_type))
        {
            storage_offset = section_info->section_num *  module_info->actual_block_size;
            offset.lsb = storage_offset;
            offset.msb = 0;

            return_status = MHCP_File_Seek (
                                module_info->info.storage_type,
                                module_info->cache_mod_info.module_storage_ptr,
                                offset );
            if(return_status == MHC_API_STATUS_OK)
            {
                return_status = MHCP_File_Write(
                                    module_info->info.storage_type,
                                    module_info->cache_mod_info.module_storage_ptr,
                                    &section[*bits_processed >> MHC_BITS_TO_BYTES],
                                    block_size,
                                    NULL);
            }
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_IsThisSectionNotAcquired
 *****************************************************************************/
 /*!
 *  \brief          Checks the given section number is acquired.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module
 *  \param[in]      section_number - Section number, this can have value upto
 *                      2^24.
 *  \param[in]      collection_status_memory - Pointer to collection memory.
 *                      This is used in case of section_number > 256, otherwise
 *                      it is not accessed.
 *
 *  \return         bool
 *                  true - if this section not stored already
 *                  false - if this section stroed already
 *
 *****************************************************************************/
static bool MHC_MODULE_IsThisSectionNotAcquired (
                            const MHC_INT_MODULE_INFO *module_info,
                            uint32_t                  section_number)
{
    bool return_status = false;
    uint8_t * collection_status_memory = NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_IsThisSectionNotAcquired");

    MHC_LOG_PARAMS(("section_number: %u", section_number));

    if (section_number >= MHC_MAX_CONTAINER_LIMIT)
    {
        collection_status_memory = (uint8_t*)module_info->collection_status_ptr;
        if (NULL != collection_status_memory)
        {
            section_number -= MHC_MAX_CONTAINER_LIMIT;
            if ( (collection_status_memory[(section_number / MHC_MODULE_BITS_IN_BYTE)] &
                                (0x80 >> (section_number % MHC_MODULE_BITS_IN_BYTE)) ) == 0)
            {
                return_status = true;
            }
        }
        else
        {
            MHC_LOG_ERROR(("module_info->collection_status_ptr is NULL, Sec_No: %u",section_number));
        }
    }
    else
    {
        if ( (module_info->acquire_bits[(uint32_t)(section_number / MHC_MODULE_BITS_IN_WORD)] &
                            (0x80000000 >> (section_number % MHC_MODULE_BITS_IN_WORD)) ) == 0)
        {
            return_status = true;
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_SetSectionBit
 *****************************************************************************/
 /*!
 *  \brief          Sets the section bit for the given section number.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module
 *  \param[in]      section_number - Section number, this can have value upto
 *                      2^24.
 *  \param[in]      collection_status_memory - Pointer to collection memory.
 *                      This is used in case of section_number > 256, otherwise
 *                      it is not accessed.
 *
 *  \return         none
 *
 *****************************************************************************/
static void MHC_MODULE_SetSectionBit (
                            MHC_INT_MODULE_INFO *   module_info,
                            uint32_t                section_number )
{
    uint8_t * collection_status_memory = NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_SetSectionBit");

    if (section_number >= MHC_MAX_CONTAINER_LIMIT)
    {
        if(NULL != module_info->collection_status_ptr)
        {
            collection_status_memory = (uint8_t*)(module_info->collection_status_ptr);
            section_number -= MHC_MAX_CONTAINER_LIMIT;
            collection_status_memory[(section_number / MHC_MODULE_BITS_IN_BYTE)] |=
                                (0x80 >> (section_number % MHC_MODULE_BITS_IN_BYTE));
        }
    }
    else
    {
        module_info->acquire_bits[(section_number / MHC_MODULE_BITS_IN_WORD)] |=
                            (0x80000000 >> (section_number % MHC_MODULE_BITS_IN_WORD));
    }

    module_info->num_of_downloaded_sections++;
    MHC_LOG_FN_EXITV();
}

/******************************************************************************
 *  Function Name : MHC_MODULE_IsAllSectionsAcquired
 *****************************************************************************/
 /*!
 *  \brief          Checks if all the section are acquired for the given
 *                      module.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module
 *
 *  \return         bool
 *                  true - if all sections for this module acquired
 *                  false - otherwise.
 *****************************************************************************/
static bool MHC_MODULE_IsAllSectionsAcquired (const MHC_INT_MODULE_INFO * module_info)
{
    bool        return_status = true;
    uint32_t    total_collection_status_size = 0;
    uint32_t    array_index = 0;
    uint8_t *   collection_status_memory = NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_IsAllSectionsAcquired");

    /* validating first 256sections */
    for (array_index = 0u; array_index < MHC_SECTION_BIT_ARRAY_INDEX; array_index++)
    {
        if (module_info->acquire_bits[array_index] != MHC_MODULE_SECTION_256_ACQUIRED)
        {
            return_status = false;
            break;
        }
    }
    /* validating remaining sections */
    if ( (return_status) && (module_info->num_of_sections > MHC_MAX_CONTAINER_LIMIT) )
    {
        collection_status_memory = (uint8_t*)(module_info->collection_status_ptr);
        total_collection_status_size = (module_info->num_of_sections - MHC_MAX_CONTAINER_LIMIT);
        total_collection_status_size = (total_collection_status_size / MHC_MODULE_BITS_IN_BYTE) +
            ((total_collection_status_size % MHC_MODULE_BITS_IN_BYTE) > 0 ? 1 : 0);

        MHC_LOG_INFO(("CollStatusArrayIndex: %u RemainingSections : %u",
                      total_collection_status_size / MHC_MODULE_BITS_IN_BYTE,
                      total_collection_status_size));
        for (array_index = 0u; array_index < total_collection_status_size; array_index++ )
        {
            MHC_LOG_INFO(("AllCheck: %u LoopIndex: %u NumSec: %u total_collection_status_size: 0x%X",
                          collection_status_memory[array_index],
                          array_index,
                          module_info->num_of_sections,
                          total_collection_status_size));
            if (collection_status_memory[array_index] != MHC_MODULE_SECTION_8_ACQUIRED)
            {
                return_status = false;
                break;
            }
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_SetAcquireBits
 *****************************************************************************/
 /*!
 *  \brief          Sets the acquisition mask for the given module. It will set
 *                  all the bits which are not relevent to '1'.
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module
 *
 *  \return         void
 *
 *****************************************************************************/
static void MHC_MODULE_SetAcquireBits (MHC_INT_MODULE_INFO *   module_info )
{
    uint32_t    start_index = 0;
    uint32_t    loop_index = 0;
    uint32_t    max_section_number = module_info->num_of_sections;
    uint8_t *   collection_status_memory = NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_SetAcquireBits");

    MHC_LOG_PARAMS(("Handle: 0x%08X Collection Memory: 0x%08X Num: %u",
                    module_info->handle,
                    collection_status_memory,
                    module_info->num_of_sections));

    /* modules above 256 sections */
    if (module_info->num_of_sections > MHC_MAX_CONTAINER_LIMIT)
    {
        collection_status_memory = (uint8_t*) module_info->collection_status_ptr;
        max_section_number -= MHC_MAX_CONTAINER_LIMIT;
        start_index = (uint32_t)((max_section_number - 1) / MHC_MODULE_BITS_IN_BYTE);
        max_section_number = (uint32_t)(max_section_number % MHC_MODULE_BITS_IN_BYTE);
        if (max_section_number != 0)
        {
            collection_status_memory[start_index] = (MHC_MODULE_SECTION_8_ACQUIRED >> max_section_number);
        }
        MHC_LOG_INFO(("max_section_number: %u start_index: %u Value: 0x%X",
                      max_section_number,
                      start_index,
                      collection_status_memory[start_index]));
    }
    else /* modules upto 256 section */
    {
        start_index = (uint32_t)(max_section_number / MHC_MODULE_BITS_IN_WORD);
        max_section_number = (uint32_t)(max_section_number % MHC_MODULE_BITS_IN_WORD);
        for (loop_index = start_index; loop_index < MHC_SECTION_BIT_ARRAY_INDEX; loop_index++)
        {
            if (loop_index > start_index)
            {
                module_info->acquire_bits[loop_index] = MHC_MODULE_SECTION_256_ACQUIRED;
            }
            else
            {
                module_info->acquire_bits[loop_index] = (MHC_MODULE_SECTION_256_ACQUIRED >> max_section_number);
            }
        }
    }
    MHC_LOG_FN_EXITV();
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionCloseModule
 *****************************************************************************/
 /*!
 *  \brief          This will close the module and update the state depending
 *                  on the flag values.
 *
 *  \param[in]      payload - Payload containing module information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ActionCloseModule(
                        const MHC_PL_MODULE_CLOSE_MODULE * payload )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    MHC_INT_MODULE_INFO *   module_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionCloseModule");

    do
    {
        if(NULL == payload)
        {
            MHC_LOG_FATAL(("payload is NULL"));
            break;
        }

        MHC_LOG_PARAMS(("Input Parameter module hdl: 0x%08X", payload->module_handle));

        /* Get the module info */
        module_info = MHC_MODULE_GetModuleInfo(payload->module_handle);
        if (NULL == module_info)
        {
            MHC_LOG_WARN(("Invalid module hdl: 0x%08X", payload->module_handle));
            break;
        }

        /* CQ 797274 */
        /* Added proper check to avoid Fatal logs. Because in Cancel Acquistion
         module_storage_ptr already made NULL for HDD, BFS & POSIX storage type */
        if ((NULL == module_info->module_storage_ptr) &&
            (MHC_API_MODULE_STORAGE_TYPE_HDD != module_info->info.storage_type) &&
            (MHC_API_MODULE_STORAGE_TYPE_BFS != module_info->info.storage_type) &&
            (MHC_API_MODULE_STORAGE_TYPE_POSIX != module_info->info.storage_type))
        {
             MHC_LOG_FATAL(("STORAGE POINTER module_storage_ptr: NULL"));
        }

        if (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_SUSPENDED))
        {
            MHC_UPDATE_STATE(
                module_info->state,
                MHC_MODULE_STATE_SUSPENDED,
                MHC_API_HANDLE_TYPE_MODULE,
                module_info->handle);

            if (MHC_IS_FLAG_SET
                    (module_info->flag,
                    MHC_MODULE_FLAG_MONITOR_ALWAYS))
            {
                return_status = MHC_MODULE_ResumeModule(module_info);
                if (MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_ERROR(("Resume failed for module hdl=0x%08X", module_info->handle));
                }
            }
        }
        else
        {
            MHC_UPDATE_STATE (
                module_info->state,
                MHC_MODULE_STATE_CLOSED,
                MHC_API_HANDLE_TYPE_MODULE,
                module_info->handle);
        }

        MHC_RESET_FLAG(module_info->flag, MHC_MODULE_FLAG_OPENED);

        if (!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_INTERNAL))
        {
            MHC_CLIENT_NotifyListener(
                MHC_API_HANDLE_TYPE_MODULE,
                module_info->handle,
                MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS,
                (MHC_API_TAG)return_status);
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}
/******************************************************************************
 *  Function Name : MHC_MODULE_ActionDeleteModule
 *****************************************************************************/
 /*!
 *  \brief          This will delete the module and thereby cancels the section
 *                  request and free the storage allocated
 *
 *  \param[in]      payload - Payload containing module information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ActionDeleteModule(
                        const MHC_PL_MODULE_DELETE_MODULE * payload )
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_OK;
    MHC_INT_MODULE_INFO *       module_info = NULL;
    MHC_INT_SESSION_INFO *      session_info = NULL;
    MHC_INT_CLIENT_INFO *       client_info = NULL;
    uint16_t                    module_array_index;
    MHC_API_HANDLE              temp_module_handle;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionDeleteModule");

    do
    {
        if(NULL == payload)
        {
            MHC_LOG_FATAL(("payload is NULL"));
            break;
        }
        MHC_LOG_PARAMS(("Input Param: module hdl: 0x%08X", payload->module_handle));

        /* Get the module info */
        module_info = MHC_MODULE_GetModuleInfo(payload->module_handle);
        if (NULL == module_info)
        {
            MHC_LOG_WARN(("Invalid module hdl: 0x%08X", payload->module_handle));
            break;
        }

        /* store the value to notify after resetting*/
        temp_module_handle = payload->module_handle;

        /* Get notification details before module is reseted */
        if (payload->notify_client)
        {
            client_info = MHC_SESSION_GetClientInfoByIndex(
                                MHC_MODULE_GET_SESSION_ARRAY_INDEX(temp_module_handle));
            if (NULL == client_info)
            {
                return_status = MHC_API_STATUS_INVALID_PARAMETER;
                MHC_LOG_ERROR(("Failed to get client info for module hdl: 0x%08X", temp_module_handle));
                break;
            }
        }

        session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                                 module_info->handle);
        if (NULL == session_info)
        {
            return_status  = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("Failed to get media_connection for module hdl: 0x%08X", module_info->handle));
            break;
        }

        if(MHC_API_INVALID_HANDLE != module_info->request_handle)
        {
            return_status = MHC_MODULE_SectionCancelAquisition (
                                    module_info,
                                    session_info);
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("Failed to cancel section acquisition"));
                break;
            }
        }

        return_status = MHC_MODULE_DeallocateStorage(module_info, true);
        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_ERROR(("DeallocateStorage failed - module hdl: 0x%08X status: 0x%08X",
                           module_info->handle,
                           return_status));
            break;
        }

        /* delete the cache module storage pointer */
        MHC_MODULE_Reset_Cache_Module_Info(module_info);

        module_array_index = MHC_MODULE_GET_ARRAY_INDEX(module_info->handle);
        return_status = MHC_MODULE_ResetModule(module_array_index);
        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_ERROR(("Failed to reset module :module hdl:0x%08X, index:%u",
                           module_info->handle,
                           module_array_index));
            break;
        }

        if (payload->notify_client)
        {
            MHC_CLIENT_NotifyListenerEx(
                client_info,
                MHC_API_HANDLE_TYPE_MODULE,
                temp_module_handle,
                MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS,
                (MHC_API_TAG)return_status);
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status );
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionEnableMonitoring
 *****************************************************************************/
 /*!
 *  \brief          This will enable the monitoring of a module by making a
 *                  section request with a valid version stored in module info.
 *                  Any updates on this version will get notified from DBman.
 *
 *  \param[in]      payload - Payload containing module information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ActionEnableMonitoring(
                        MHC_PL_MODULE_MONITOR_MODULE* payload )
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_OK;
    MHC_INT_SESSION_INFO *      session_info;
    MHC_API_TAG                 request_handle;
    MHC_API_EVENT               monitor_event = MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_STATUS;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionEnableMonitoring");

    do
    {
        if(NULL == payload)
        {
            MHC_LOG_FATAL(("payload is NULL"));
            break;
        }
        MHC_LOG_PARAMS(("Input Param: module hdl: 0x%08X monitor_mode: %u",
                        payload->module_info->handle,
                        payload->monitor_mode));

        session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                                payload->module_info->handle);
        if (NULL == session_info)
        {
            MHC_LOG_ERROR(("Failed to get session_info for module hdl: 0x%08X", payload->module_info->handle));
            break;
        }

        /* ULive00877918 */
        if (false == payload->using_app_container)
        {
            if ((MHC_SESSION_STATE_SUSPENDED != session_info->state) &&
                (MHC_SESSION_STATE_SUSPEND_REQUEST_IN_PROGRESS != session_info->state))
            {
                return_status = MHC_MODULE_SectionRequestAquisition(
                                    &request_handle,
                                    payload->module_info,
                                    session_info,
                                    payload->module_info->version);

                if(MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_ERROR(("Section Request got failed"));
                    break;
                }
            }
            MHC_SET_FLAG(payload->module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE);
        }
        else
        {
            MHC_SET_FLAG(payload->module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC);
            return_status = MHC_API_STATUS_OK;
        }

        if(MHC_API_MODULE_MONITOR_MODE_ACQUIRE == payload->monitor_mode)
        {
             MHC_SET_FLAG(payload->module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS);
             monitor_event = MHC_API_EVENT_MODULE_MONITOR_MODE_ACQUIRE_STATUS;
        }
        else
        {
            if(MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE == payload->monitor_mode)
            {
                MHC_SET_FLAG(payload->module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE);
                monitor_event = MHC_API_EVENT_MODULE_MONITOR_MODE_ONCE_ACQUIRE_STATUS;
            }
        }

        if (!MHC_IS_FLAG_SET(
                    payload->module_info->flag,
                    MHC_MODULE_FLAG_INTERNAL))
        {
            MHC_CLIENT_NotifyListener(
                  MHC_API_HANDLE_TYPE_MODULE,
                  payload->module_info->handle,
                  monitor_event,
                  (MHC_API_TAG)return_status);
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionDisableMonitoring
 *****************************************************************************/
 /*!
 *  \brief          This will disable the monitoring of a module by cancelling
 *                  section request
 *
 *  \param[in]      payload - Payload containing module information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ActionDisableMonitoring(
                        MHC_PL_MODULE_MONITOR_MODULE* payload )
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_OK;
    MHC_INT_SESSION_INFO *      session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionDisableMonitoring");

    do
    {
        if(NULL == payload)
        {
            MHC_LOG_FATAL(("payload is NULL"));
            break;
        }
        MHC_LOG_PARAMS(("Input Parameter module hdl: 0x%08X", payload->module_info->handle));

        if(MHC_API_INVALID_HANDLE != payload->module_info->request_handle)
        {
            session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                                payload->module_info->handle);
            if (NULL == session_info)
            {
                 MHC_LOG_ERROR(("Failed to get media_connection for module hdl: 0x%08X", payload->module_info->handle));
                break;
            }

            /* ULive00877918 */
            if ((payload->module_info->state == MHC_MODULE_STATE_SCHEDULED) ||
                (payload->module_info->state == MHC_MODULE_STATE_UPDATING))
            {
                return_status =
                    MHC_MODULE_SectionCancelAquisition (
                        payload->module_info,
                        session_info);

                if (MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_ERROR(("Failed to cancel module section acquisition"));
                    break;
                }
            }
            else
            {
                if (MHC_IS_FLAG_SET(payload->module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC))
                {
                    return_status = MHC_API_STATUS_OK;
                }
            }
        }

        /* ULive00773654 - client memory support */
        /* free the allocated memory for filepath*/
        if ((MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY ==
                    payload->module_info->info.storage_type) &&
            (NULL != payload->module_info->monitor_info.monitor_client_memory))
        {
            return_status =
                MHC_MEM_POOL_FreeMemory((void *)payload->module_info->monitor_info.monitor_client_memory);

            /*Set NULL to freed memory*/
            payload->module_info->monitor_info.monitor_client_memory = NULL;
        }
        /* free the allocated memory for filepath*/
        else
        {
            if ((NULL != payload->module_info->monitor_info.monitor_file_path) &&
                 (MHC_API_MODULE_STORAGE_TYPE_RAM != payload->module_info->info.storage_type))
            {
                return_status = MHC_MEM_POOL_FreeMemory(
                                    (void *)payload->module_info->monitor_info.monitor_file_path);

                /* Set NULL to freed memory */
                payload->module_info->monitor_info.monitor_file_path = NULL;
            }
        }

        MHC_UPDATE_STATE(
            payload->module_info->state,
            MHC_MODULE_STATE_CLOSED,
            MHC_API_HANDLE_TYPE_MODULE,
            payload->module_info->handle);

        if (MHC_IS_FLAG_SET(payload->module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC))
        {
            MHC_RESET_FLAG(
                    payload->module_info->flag,
                    MHC_MODULE_FLAG_MONITOR_BY_AC);
        }

        if (MHC_IS_FLAG_SET(payload->module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE))
        {
            MHC_RESET_FLAG(
                    payload->module_info->flag,
                    MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE);
        }

        if (MHC_IS_FLAG_SET(payload->module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS))
        {
            MHC_RESET_FLAG(
                    payload->module_info->flag,
                    MHC_MODULE_FLAG_MONITOR_ALWAYS);
        }
        else if(MHC_IS_FLAG_SET(payload->module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE))
        {
            MHC_RESET_FLAG(
                    payload->module_info->flag,
                    MHC_MODULE_FLAG_MONITOR_ONCE);
        }
        else
        {
            MHC_LOG_FATAL(("Invalid Monitor type"));
            break;
        }

        if (!MHC_IS_FLAG_SET(
                    payload->module_info->flag,
                    MHC_MODULE_FLAG_INTERNAL))
        {
            MHC_CLIENT_NotifyListener(
                  MHC_API_HANDLE_TYPE_MODULE,
                  payload->module_info->handle,
                  MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_STATUS,
                  (MHC_API_TAG)return_status);
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionEnableNotifyMonitoring
 *****************************************************************************/
 /*!
 *  \brief          This will disable the notify monitor monitoring mode
 *                  of a module by cancelling section request
 *
 *  \param[in]      payload - Payload containing module name and session handle.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
/* ULive00877918 */
static MHC_API_STATUS MHC_MODULE_ActionEnableNotifyMonitoring(
                        MHC_PL_MODULE_NOTIFY_MONITORING *   payload )
{
    MHC_API_STATUS                          return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_MODULE_MONITOR_NOTIFY_INFO *    notify_info = NULL;
    MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO payload_info;
    MHC_INT_MODULE_INFO *                   ac_module_info = NULL;
    MHC_API_NM_MODULE_INFO                  module_info;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionEnableNotifyMonitoring");

    do
    {
        if(NULL == payload)
        {
            MHC_LOG_FATAL(("payload is NULL"));
            break;
        }

        return_status = MHC_MODULE_AllocateModuleNotifySlot(&notify_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            return_status = MHC_API_STATUS_NOT_OK;
        }

        if (NULL == notify_info)
        {
            MHC_LOG_ERROR(("No free module notify slot"));
        }
        else
        {
            return_status = MHC_SESSION_GetAppContainerModuleInfo(
                                payload->session_handle,
                                &ac_module_info);
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("MHC_SESSION_GetAppContainerModuleInfo() failed with status: 0x%08X for session hdl: 0x%08X",
                               return_status,
                               payload->session_handle));
                break;
            }

            return_status = MHC_ACNM_GetModuleInfoByName(
                                (uint8_t *)ac_module_info->module_storage_ptr,
                                payload->module_name,
                                &module_info);
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("MHC_ACNM_GetModuleInfoByName() failed - status: 0x%08X module_name %s",
                               return_status,
                               payload->module_name));
                break;
            }

            notify_info->module_nmsc_version = module_info.version;
            notify_info->session_handle = payload->session_handle;
            notify_info->module_name = payload->module_name;
        }

        payload_info.status = return_status;
        payload_info.module_name = payload->module_name;
        MHC_CLIENT_NotifyListener(
                  MHC_API_HANDLE_TYPE_SESSION,
                  payload->session_handle,
                  MHC_API_EVENT_MODULE_MONITOR_MODE_NOTIFY_STATUS,
                  (MHC_API_TAG)&payload_info);
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionDisableNotifyMonitoring
 *****************************************************************************/
 /*!
 *  \brief          This will disable the notify monitor monitoring mode
 *                  of a module by cancelling section request
 *
 *  \param[in]      payload - Payload containing module name and session handle.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
/* ULive00877918 */
static MHC_API_STATUS MHC_MODULE_ActionDisableNotifyMonitoring(
                        MHC_PL_MODULE_NOTIFY_MONITORING *   payload )
{
    MHC_API_STATUS                          return_status = MHC_API_STATUS_OK;
    MHC_API_MODULE_MONITOR_NOTIFY_MODE_INFO payload_info;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionDisableMonitoring");

    do
    {
        if(NULL == payload)
        {
            MHC_LOG_FATAL(("payload is NULL"));
            break;
        }

        MHC_LOG_PARAMS(("Input Parameter module_name : %s session hdl : 0x%08X",
                        payload->module_name,
                        payload->session_handle));

        return_status = MHC_MODULE_FreeModuleNotifySlot(payload->session_handle,
                                                        payload->module_name,
                                                        false);
        payload_info.status = return_status;
        payload_info.module_name = payload->module_name;
        MHC_CLIENT_NotifyListener(
              MHC_API_HANDLE_TYPE_SESSION,
              payload->session_handle,
              MHC_API_EVENT_MODULE_MONITOR_MODE_DISABLE_NOTIFY_STATUS,
              (MHC_API_TAG)&payload_info);
        (void) MHC_MEM_POOL_FreeMemory(payload_info.module_name);
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionRequestAcquiredModule
 *****************************************************************************/
 /*!
 *  \brief          Request for an acquired module will pass the data ptr and
 *                  stop the monitoring if it is enabled
 *
 *  \param[in]      payload - Payload containing module information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ActionRequestAcquiredModule(
                        const MHC_PL_MODULE_REQUEST_ACQUIRED_MODULE * payload )
{
    MHC_API_MODULE_DATA         new_module_data;
    MHC_API_STATUS              return_status = MHC_API_STATUS_OK;
    MHC_INT_MODULE_INFO         *module_info;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionRequestAcquiredModule");

    do
    {
        if(NULL == payload)
        {
            MHC_LOG_FATAL(("payload is NULL"));
            return_status = MHC_API_STATUS_NOT_OK;
            break;
        }
        module_info = payload->module_info;
        MHC_LOG_PARAMS(("Input params module hdl=0x%08X", module_info->handle));


        /* check the flag once again before notify to the client in the mhc cotext
         *1. if the module is Acquired send the OPENED notification
         *2. if the module state is updating/scheduled send the UPDATE_IN_PROGRESS
         *3. return the error if above two conditions not satisfies
         */
        if(MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED))
        {
            /* suspend the module if Monitor is ON */
            if(((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC))) &&
                    (!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_SUSPENDED)))
            {
                return_status = MHC_MODULE_SuspendModule(module_info);
                if (MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_ERROR(("Monitoring suspend failed for module hdl=0x%08X", module_info->handle));
                    return_status = MHC_API_STATUS_NOT_OK;
                    break;
                }
            }

            MHC_UPDATE_STATE(
                module_info->state,
                MHC_MODULE_STATE_OPENED,
                MHC_API_HANDLE_TYPE_MODULE,
                module_info->handle);

            MHC_SET_FLAG(
                module_info->flag,
                MHC_MODULE_FLAG_OPENED);

            new_module_data.data = (uint8_t *)module_info->module_storage_ptr;
            new_module_data.data_length = module_info->module_size;

            MHC_CLIENT_NotifyListener(
                    MHC_API_HANDLE_TYPE_MODULE,
                    module_info->handle,
                    MHC_API_EVENT_MODULE_OPENED,
                    (MHC_API_TAG) &new_module_data);
        }
        else if((MHC_MODULE_STATE_UPDATING == module_info->state) ||
               (MHC_MODULE_STATE_SCHEDULED == module_info->state))
        {
            MHC_CLIENT_NotifyListener(
                    MHC_API_HANDLE_TYPE_MODULE,
                    module_info->handle,
                    MHC_API_EVENT_MODULE_UPDATE_IN_PROGRESS,
                    (MHC_API_TAG) MHC_API_STATUS_OK);

        }
        else
        {
            MHC_LOG_ERROR(("Module state is %u", module_info->state));
            return_status = MHC_API_STATUS_NOT_OK;
        }

    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/* CQ: 855001 */
/******************************************************************************
 *  Function Name : MHC_MODULE_ProcessSectionTimedOut
 *****************************************************************************/
 /*!
 *  \brief          This fn handles section timeout
                     This will resume the module by making the same
 *                  section request again for internal modules & for others
                    it deletes the module & notifying to client
 *
 *  \param[in]      module_info  - Pointer to the MHC Internal module
 *                        structure
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ProcessSectionTimedOut(
                        MHC_INT_MODULE_INFO *               module_info)
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_APPLICATION_INFO    app_info;
    MHC_INT_SESSION_INFO *      session_info;
    MHC_INT_CLIENT_INFO *       client_info = NULL;
    MHC_API_HANDLE              temp_module_handle;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ProcessSectionTimedOut");

   do
    {
        session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                           module_info->handle);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;
            MHC_LOG_ERROR(("Failed to get session_info for module hdl: 0x%08X", module_info->handle));
            break;
        }

        /*
         * Notify timed out only if its first time acquisition. During version changes,
         * timeouts should be ignored.
         */
        if (MHC_SECTION_INVALID_VERSION != module_info->version)
        {
            return_status = MHC_API_STATUS_OK;
            break;
        }

        if(!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_INTERNAL))
        {
            MHC_LOG_INFO(("Module Timed out handle: 0x%08X", module_info->handle));

            /* Store handle for notification */
            temp_module_handle = module_info->handle;

            /* Get client infor for notification */
            client_info = MHC_SESSION_GetClientInfoByIndex(
                                MHC_SESSION_GET_ARRAY_INDEX(session_info->handle));
            if (NULL == client_info)
            {
                return_status = MHC_API_STATUS_INVALID_PARAMETER;
                MHC_LOG_ERROR(("Failed to get client info for module hdl: 0x%08X", temp_module_handle));
                break;
            }

            /* Delete the module without notification */
            return_status = MHC_MODULE_DeleteModule(
                                module_info->handle,
                                (bool)true,
                                (bool)false);
            if(MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_FATAL(("MHC_MODULE_DeleteModule() failed - module hdl: 0x%08X status: 0x%08X",
                               temp_module_handle,
                               return_status));
                break;
            }

            /* ULive01137285  - handle pending modules, if any */
            return_status = MHC_MODULE_ProcessPendingFileRequests(
                                session_info,
                                MHC_SESSION_GET_ARRAY_INDEX(session_info->handle));

            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("ProcessfilePendingReq failed for module_hdl: 0x%08X status: 0x%08X",
                               module_info->handle,
                               return_status));
            }

            MHC_CLIENT_NotifyListenerEx(
                    client_info,
                    MHC_API_HANDLE_TYPE_MODULE,
                    temp_module_handle,
                    MHC_API_EVENT_MODULE_TIMED_OUT,
                    NULL);

                /* After Timeout notification to client, need to send delete
                 * notification to handle re-request for the Timeout module
                 */
            MHC_CLIENT_NotifyListenerEx(
                    client_info,
                    MHC_API_HANDLE_TYPE_MODULE,
                    temp_module_handle,
                    MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS,
                    (MHC_API_TAG)return_status);
        }
        else
        {
            /* If timeout happens for the root
             * 1)then update the flag
             * 2)dont delete the module and the request would previously made
             *   would be still valid.
             * If Application container timeout's (during first acquisition), then
             * 1) Inform client MHC_API_EVENT_SESSION_AC_TIMED_OUT for
             *    AC timeout.
             * 2) Request is not canceled so it would acquire.
             */
            if (MHC_MODULE_IS_APPLICATION_CONTAINER(
                    session_info->info.app_id,
                    module_info->info.module_id))
            {
                MHC_CLIENT_NotifyListener(
                        MHC_API_HANDLE_TYPE_SESSION,
                        session_info->handle,
                        MHC_API_EVENT_SESSION_AC_TIMED_OUT,
                        NULL);
            }
            else
            {
                if ((MHC_ROOT_APPL_MODULE_ID == module_info->info.module_id)&&
                    (MHC_ROOT_APPLICATION_ID == session_info->info.app_id))
                {
                    /* Since ROOT timedout, send application not found
                        to the clients when none of the PMTs of this media connection
                        has the application and the app not found was not sent recently */
                    app_info.media_connection = session_info->info.media_connection;
                    MHC_CLIENT_NotifyAppFoundNotFoundForAllClients (
                                            MHC_API_HANDLE_TYPE_CLIENT,
                                            MHC_CLIENT_NOTIFICATION_STATE_NOT_FOUND,
                                            &app_info,
                                            (bool)true);
                }
            }

            /* Set timeout flag */
            MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_TIMED_OUT);

            /* if (payload->alarm_handle != MHC_API_INVALID_HANDLE) is avoided
             * to do this operation since in FUSION section request went on
             * non-one shot mode, hence filter will be available eventhough
             * timeout value expired. So explicitly this filter has to be freed
             * and re-requested. This is to bring unique flow across duplicate
             * module requests and internal/external modules
             *
             * TODO : If CMCF starts supporting SFM, then this has to be the same
             * behavior in evolution also, currently in evolution once timeout
             * reaches filter will get cancelled. So it has to avoided in evolution
             * or taken care here
             */

            return_status = MHC_MODULE_SectionCancelAquisition (
                                module_info,
                                session_info);

            MHC_UPDATE_STATE(
                    module_info->state,
                    MHC_MODULE_STATE_REQUESTED,
                    MHC_API_HANDLE_TYPE_MODULE,
                    module_info->handle);

            /* This call will set only the alarm and will not do re-request*/
            return_status = MHC_MODULE_SectionRequestAquisition(
                                &module_info->request_handle,
                                module_info,
                                session_info,
                                module_info->version);
            /* CQ 783495*/
            /* For Module Timeout request time & elapse time need to be initalised
             along with reseting MHC_FLAG_MODULE_TIMED_OUT flag */
            if(MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("Section Request got failed Module_handle:0x%08X", module_info->handle));
                break;
            }

            MHC_RESET_FLAG(module_info->flag,
                                MHC_MODULE_FLAG_TIMED_OUT);
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionSectionTimedOut
 *****************************************************************************/
 /*!
 *  \brief          This fn will resume the module by making the same
 *                  section request again
 *
 *
 *  \param[in]      payload - Payload containing module information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ActionSectionTimedOut(
                        const MHC_PL_MODULE_SECTION_TIMED_OUT * payload )
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_NOT_OK;
    MHC_SFM_MODULE_HANDLE_LIST *    module_handle_list = NULL;
    MHC_SFM_MODULE_HANDLE_LIST *    temp_module_handle_list = NULL;
    MHC_INT_MODULE_INFO *           module_info = NULL;
    uint16_t                        module_index = 0;
    uint8_t                         duplicate_mod_count = 0;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionSectionTimedout");

    do
    {
        if(NULL == payload)
        {
            MHC_LOG_FATAL(("payload is NULL"));
            break;
        }

        MHC_LOG_PARAMS(("Input params alarm_handle: 0x%08X mhc_sfm_req_handle: 0x%08X",
                        payload->alarm_handle,
                        payload->mhc_sfm_req_handle));

        if (payload->alarm_handle == MHC_API_INVALID_HANDLE)
        {
            return_status = MHC_SFM_GetReqModuleInfobyRequestHandle(
                                        payload->mhc_sfm_req_handle,
                                        &duplicate_mod_count,
                                        &module_handle_list);

            /* Loop through the list of module handles including duplicate requests */
            /* CQ: 979602 */
            while ((0 != duplicate_mod_count--) && (NULL != module_handle_list))
            {
                module_info = MHC_MODULE_GetModuleInfo(module_handle_list->module_handle);
                if (NULL == module_info)
                {
                    MHC_LOG_ERROR(("Failed to get module_info for module handle: 0x%08X", module_handle_list->module_handle));
                    continue; /* Continue for notification for other module's client */
                }

                /* For duplicate module handling, if module gets acquired no need to
                 send Timeout Notification to client */
                if(MHC_IS_FLAG_SET(module_info->flag,MHC_MODULE_FLAG_ACQUIRED))
                {
                    module_handle_list = module_handle_list->next;
                    return_status = MHC_API_STATUS_OK;
                    continue;
                }
                /* Need to copy the module_handle_list temp_module_handle_list to avoid
                deference of the pointer afer deleting the node in cancel acquision */
                temp_module_handle_list = module_handle_list->next;

                return_status = MHC_MODULE_ProcessSectionTimedOut(
                        &f_int_module_info[MHC_MODULE_GET_ARRAY_INDEX(module_handle_list->module_handle)]);
                if(MHC_API_STATUS_OK != return_status)
                {
                    MHC_LOG_ERROR(("MHC_MODULE_ProcessSectionTimedOut() failed for module handle: 0x%08X", module_handle_list->module_handle));
                }

                module_handle_list = temp_module_handle_list;
            }
        }
        else
        {
            /* Loop through the list to check for module handle */
            for (module_index = 0; module_index < f_mhc_max_module; module_index++)
            {
                if (f_int_module_info[module_index].alarm_handle == payload->alarm_handle)
                {
                    /* timer expired; so, invalidate module info alarm handle field */
                    f_int_module_info[module_index].alarm_handle = MHC_API_INVALID_HANDLE;
                    return_status = MHC_MODULE_ProcessSectionTimedOut(
                                            &f_int_module_info[module_index]);
                    break;
                }
            }
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ActionSectionReqCancelSuccess
 *****************************************************************************/
 /*!
 *  \brief          This function will call port layer specific function to release the memory buffer pointed by
 *              the given input param, if it is already allocated in respective port layer. Note that
 *              the function MHCP_Section_SectionReqCancelSuccess() is written in both port layer
 *              with layer specific implementation for above told activity
 *
 *  \param[in]      payload - pointer to structure which carries void pointer which need to be casted
 *              to (port layer specific) structure data type
 *
 *  \return         MHC_API_STATUS
 *                     MHC_API_STATUS_NOT_OK, on failure case
 *                     MHC_API_STATUS_OK, on successful case
 *
 *****************************************************************************/
static MHC_API_STATUS  MHC_MODULE_ActionSectionReqCancelSuccess(MHC_PL_SECTION_REQ_CANCEL_SUCCESS*  payload)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ActionSectionReqCancelSuccess");

    if ( (NULL != payload) && (NULL != payload->sfm_req))
    {
        /* NOTE:
         * In fusion context, below call will free the memory buffer
         * In Evolution context, it is dummy since memory is released in sync.
         */
        return_status = MHCP_Section_RequestCancelSuccess(payload->sfm_req);
    }
    else
    {
        MHC_LOG_ERROR(("Input pointer payload->sfm_req is NULL"));
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ProcessPendingFileRequests
 *****************************************************************************/
 /*!
 *  \brief          This function processes the pending file requests if any.
 *
 *  \param[in]      session_info - Pointer to the mhc internal session structure
 *                  which holds the session information
 *  \param[in]      session_array_index - session index of the particular
 *                  session
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS  MHC_MODULE_ProcessPendingFileRequests(
                         MHC_INT_SESSION_INFO *  session_info,
                         uint16_t                session_array_index)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    MHC_API_TAG             request_handle;
    uint16_t                module_index;
    uint16_t                new_session_index;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ProcessPendingFileRequests");

    do
    {
        /* Validate parameter */
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("Null session info"));
            break;
        }

        MHC_LOG_PARAMS(("Session_array_index: 0x%08X session_handle: 0x%08X",
                        session_array_index,
                        session_info->handle));

        /* Loop through the list to check for module handle */
        for (module_index = 0; module_index < f_mhc_max_module; module_index++)
        {
            if (MHC_MODULE_STATE_PENDING == f_int_module_info[module_index].state)
            {
                /* CQ 865910 */
                if (session_info->num_open_file_requests < session_info->info.max_open_files)
                {
                    new_session_index = MHC_MODULE_GET_SESSION_ARRAY_INDEX(
                                            f_int_module_info[module_index].handle);
                    if (session_array_index == new_session_index)
                    {
                        return_status = MHC_MODULE_SectionRequestAquisition(
                                            &request_handle,
                                            &f_int_module_info[module_index],
                                            session_info,
                                            f_int_module_info[module_index].version);
                        break;
                    }
                }
                else
                {
                    break;
                }
            }
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/*******************************************************************************
*  Function Name : MHC_MODULE_MonitorNotifyUsingACVersionChanges
*******************************************************************************/
 /*!
 *  \brief          Checks modules for module version changes and notifies the
 *                  client about the new version.
 *
 *  \param[in]      container_data - Pointer to container data.
 *  \param[in]      module_info - module information.
 *
 *  \return         MHC_API_STATUS.
 ******************************************************************************/
/* ULive00877918 */
static void MHC_MODULE_MonitorNotifyUsingACVersionChanges(
                            uint8_t *       container_data,
                            MHC_API_HANDLE  session_handle)
{
    MHC_API_NM_MODULE_INFO                  nm_module_info;
    MHC_API_MODULE_MONITOR_NOTIFY_INFO      monitor_pl;
    MHC_API_MODULE_MONITORED_NOT_FOUND_INFO module_not_found_pl;
    MHC_API_STATUS                          status = MHC_API_STATUS_OK;
    uint16_t                                loop_idx = 0;

    MHC_LOG_FN_ENTRY("MHC_MODULE_MonitorNotifyUsingACVersionChanges");

    MHC_LOG_PARAMS(("container_data: 0x%08X session_hdl: 0x%08X f_mhc_max_module_notify: %u",
                    container_data,
                    session_handle,
                    f_mhc_max_module_notify));
    do
    {
        memset(&nm_module_info, 0, sizeof(MHC_API_NM_MODULE_INFO));

        for (loop_idx = 0; loop_idx < f_mhc_max_module_notify; loop_idx++)
        {
            if ((f_int_module_monitor_notify_info[loop_idx].session_handle !=
                                                                session_handle))
            {
                continue;
            }

            status = MHC_ACNM_GetModuleInfoByName(
                                    container_data,
                                    f_int_module_monitor_notify_info[loop_idx].module_name,
                                    &nm_module_info);
            if (status != MHC_API_STATUS_OK)
            {
                MHC_LOG_WARN(("Failed to get module info for module_name : %s",
                              f_int_module_monitor_notify_info[loop_idx].module_name));

                module_not_found_pl.module_handle = MHC_API_INVALID_HANDLE;
                module_not_found_pl.module_name = f_int_module_monitor_notify_info[loop_idx].module_name;
                MHC_CLIENT_NotifyListener(
                          MHC_API_HANDLE_TYPE_SESSION,
                          session_handle,
                          MHC_API_EVENT_MONITORED_MODULE_NOT_FOUND,
                          (MHC_API_TAG)&module_not_found_pl);
                continue;
            }

            if (f_int_module_monitor_notify_info[loop_idx].module_nmsc_version !=
                                                                    nm_module_info.version)
            {
                f_int_module_monitor_notify_info[loop_idx].module_nmsc_version =
                                                                    nm_module_info.version;
                monitor_pl.module_name = f_int_module_monitor_notify_info[loop_idx].module_name;
                monitor_pl.module_version = (uint8_t)f_int_module_monitor_notify_info[loop_idx].module_nmsc_version;
                MHC_CLIENT_NotifyListener(
                          MHC_API_HANDLE_TYPE_SESSION,
                          session_handle,
                          MHC_API_EVENT_MODULE_VERSION_CHANGED_IN_AC,
                          (MHC_API_TAG)&monitor_pl);
            }
        }
    } while (false);

    MHC_LOG_FN_EXITV();
}

/*******************************************************************************
*  Function Name : MHC_MODULE_MonitorAcquireUsingACVersionChanges
*******************************************************************************/
 /*!
 *  \brief          Checks modules for module version changes and acquires the
 *                  new version.
 *
 *  \param[in]      session_handle - session handle.
 *  \param[in]      module_info - module information.
 *
 *  \return         MHC_API_STATUS.
 ******************************************************************************/
/* ULive00877918 */
static MHC_API_STATUS MHC_MODULE_MonitorAcquireUsingACVersionChanges(
                            MHC_API_HANDLE          session_handle,
                            MHC_INT_MODULE_INFO *   module_info)
{
    MHC_API_STATUS                          return_status = MHC_API_STATUS_OK;
    MHC_PL_MODULE_MONITOR_MODULE            event_payload;
    MHC_INT_SESSION_INFO *                  session_info = NULL;

    MHC_LOG_FN_ENTRY("MHC_MODULE_MonitorAcquireUsingACVersionChanges");

    MHC_LOG_PARAMS(("session_handle: 0x%08X module_info: 0x%08X",
                    session_handle,
                    module_info));
    do
    {

        /*check the module state,if the state is SCHEDULED or UPDATING
         *then cancel and enable the acqusition otherwise just enable the acqusition
        */
        MHC_LOG_INFO(("Module state: %u",module_info->state));

        if ((module_info->state == MHC_MODULE_STATE_SCHEDULED) ||
            (module_info->state == MHC_MODULE_STATE_UPDATING))
        {
            session_info = MHC_SESSION_GetSessionInfo(
                                    session_handle,
                                    MHC_SESSION_STATE_INVALID);

            if (NULL == session_info)
            {
                return_status = MHC_API_STATUS_INVALID_HANDLE;
                MHC_LOG_ERROR(("SESSION HANDLE IS INVALID"));
                break;
            }
            else
            {

                (void) MHC_MODULE_ReRequestModule(
                                session_info,
                                module_info);
            }
        }
        else if(module_info->state != MHC_MODULE_STATE_OPENED)
        {
            event_payload.module_info = module_info;

            if (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS))
            {
                event_payload.monitor_mode = MHC_API_MODULE_MONITOR_MODE_ACQUIRE;
            }
            else
            {
                event_payload.monitor_mode = MHC_API_MODULE_MONITOR_MODE_ONCE_ACQUIRE;
            }

            event_payload.using_app_container = false;
            MHC_PostEventToMHC(
                        MHC_INT_EV_MODULE_ENABLE_MONITORING,
                        (void *)&event_payload,
                        sizeof(event_payload));
        }
        else
        {
            MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE);
        }

    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/*******************************************************************************
*  Function Name : MHC_MODULE_CheckModuleIdChanges
*******************************************************************************/
 /*!
 *  \brief          Checks named modules for module id changes.
 *
 *  \param[in]      module_info - Module information.
 *  \param[in]      session_info - Session information.
 *
 *  \return         MHC_API_STATUS.
 ******************************************************************************/
static MHC_API_STATUS MHC_MODULE_ValidateModuleIdChanges(
                            MHC_INT_SESSION_INFO       *session_info,
                            const MHC_INT_MODULE_INFO  *ac_module_info)
{
    MHC_API_STATUS                          return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_NM_MODULE_INFO                  nm_module_info;
    MHC_API_MODULE_MONITORED_NOT_FOUND_INFO module_not_found_pl;
    MHC_INT_MODULE_INFO *                   requested_module_info = NULL;
    uint8_t *                               container_data = NULL;
    uint16_t                                loopvar = 0U;
    uint8_t                                 session_id;
    uint8_t                                 module_session_id;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ValidateModuleIdChanges");

    MHC_LOG_PARAMS(("session_info: ptr:0x%08X hdl:0x%08X module_info: ptr:0x%08X 0x%08X",
                    session_info,
                    session_info->handle,
                    ac_module_info,
                    ac_module_info->handle));

    container_data = ac_module_info->module_storage_ptr;

    /* Extract session id from the updated module info structure */
    session_id     = MHC_MODULE_GET_SESSION_ARRAY_INDEX(ac_module_info->handle);

    /* ULive00877918 */
    MHC_MODULE_MonitorNotifyUsingACVersionChanges(container_data, session_info->handle);

    /*
     * Check the modules requested for current session and check
     * for module id changes
     */
    requested_module_info = f_int_module_info;
    for (loopvar = 0u; loopvar < f_mhc_max_module; loopvar++)
    {
        module_session_id = MHC_MODULE_GET_SESSION_ARRAY_INDEX(
                                                            requested_module_info[loopvar].handle);

        /* Check if the module id belongs to current session */
        if (session_id == module_session_id)
        {
            switch (requested_module_info[loopvar].state)
            {
                case MHC_MODULE_STATE_INVALID:
                case MHC_MODULE_STATE_IDLE:
                case MHC_MODULE_STATE_DELETE_REQUEST_IN_PROGRESS:
                    break;

                case MHC_MODULE_STATE_REQUESTED:
                case MHC_MODULE_STATE_PENDING:
                case MHC_MODULE_STATE_SCHEDULED:
                case MHC_MODULE_STATE_UPDATING:
                case MHC_MODULE_STATE_OPENED:
                case MHC_MODULE_STATE_CLOSED:
                case MHC_MODULE_STATE_SUSPENDED:
                {
                    if (requested_module_info[loopvar].module_name != NULL)
                    {
                        memset(&nm_module_info, 0, sizeof(MHC_API_NM_MODULE_INFO));

                        /* Get module ID for the module name */
                        return_status = MHC_ACNM_GetModuleInfoByName(
                                                container_data,
                                                requested_module_info[loopvar].module_name,
                                                &nm_module_info);
                        if (return_status != MHC_API_STATUS_OK)
                        {
                            MHC_LOG_WARN(("Failed to get module info for [%s] loopvar =%u hdl:0x%08X",
                                          requested_module_info[loopvar].module_name,
                                          loopvar,
                                          requested_module_info[loopvar].handle));

                            module_not_found_pl.module_handle = requested_module_info[loopvar].handle;
                            module_not_found_pl.module_name = requested_module_info[loopvar].module_name;
                            MHC_CLIENT_NotifyListener(
                                      MHC_API_HANDLE_TYPE_SESSION,
                                      session_info->handle,
                                      MHC_API_EVENT_MONITORED_MODULE_NOT_FOUND,
                                      (MHC_API_TAG)&module_not_found_pl);
                            return_status = MHC_API_STATUS_OK;
                            break;
                        }

                        /* ULive00877918
                         * 1.if the module id is same then check the module version changes
                         * 2. if module_id's are different then re request the module
                         */
                        MHC_LOG_INFO(("[Module: %s] [handle: 0x%08X] [state: 0x%08X] [handle: 0x%08X] New Module_id = %u,old module_id = %u, new size: [lsb: %u msb: %u], old size: [lsb: %u msb: %u], cached: [lsb: %u msb: %u]",
                                       nm_module_info.name,
                                       requested_module_info[loopvar].handle,
                                       requested_module_info[loopvar].state,
                                       nm_module_info.module_id,
                                       requested_module_info[loopvar].info.module_id,
                                       nm_module_info.size.lsb,
                                       nm_module_info.size.msb,
                                       requested_module_info[loopvar].info.size.lsb,
                                       requested_module_info[loopvar].info.size.msb,
                                       requested_module_info[loopvar].cache_mod_info.module_size.lsb,
                                       requested_module_info[loopvar].cache_mod_info.module_size.msb));

                        if (nm_module_info.module_id == requested_module_info[loopvar].info.module_id)
                        {
                            if (((MHC_IS_FLAG_SET(requested_module_info[loopvar].flag, MHC_MODULE_FLAG_MONITOR_ALWAYS)) ||
                                (MHC_IS_FLAG_SET(requested_module_info[loopvar].flag, MHC_MODULE_FLAG_MONITOR_ONCE))) &&
                                (MHC_IS_FLAG_SET(requested_module_info[loopvar].flag, MHC_MODULE_FLAG_MONITOR_BY_AC)))
                            {
                                MHC_LOG_INFO(("Module_version [New = %u, old = %u]",
                                              nm_module_info.version,
                                              requested_module_info[loopvar].version));

                                if (nm_module_info.version != requested_module_info[loopvar].version)
                                {
                                    (void) MHC_MODULE_MonitorAcquireUsingACVersionChanges(
                                                session_info->handle,
                                                &requested_module_info[loopvar]);
                                }
                            }
                            else
                            {
                                if ((requested_module_info[loopvar].state == MHC_MODULE_STATE_SCHEDULED) ||
                                    (requested_module_info[loopvar].state == MHC_MODULE_STATE_UPDATING)  ||
                                    (requested_module_info[loopvar].state == MHC_MODULE_STATE_PENDING))
                                {
                                    if (ac_module_info->version != requested_module_info[loopvar].ac_version)
                                    {
                                        MHC_LOG_INFO(("AC version changed. old: %u, new: %u",
                                                       requested_module_info[loopvar].ac_version,
                                                       ac_module_info->version));

                                        MHC_SET_FLAG(requested_module_info[loopvar].flag, MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC);
                                    }
                                }
                            }
                        }
                        else /* module id got changed; in turn version change; */
                        {
                            requested_module_info[loopvar].info.module_id = nm_module_info.module_id;

                            /*CQ:861422*/
                            if ((requested_module_info[loopvar].state == MHC_MODULE_STATE_SCHEDULED) ||
                                (requested_module_info[loopvar].state == MHC_MODULE_STATE_UPDATING))
                            {
                                requested_module_info[loopvar].version = MHC_SECTION_INVALID_VERSION;
                                (void) MHC_MODULE_ReRequestModule(
                                                    session_info,
                                                    &requested_module_info[loopvar]);

                            }
                            else
                            {
                                if((requested_module_info[loopvar].state == MHC_MODULE_STATE_SUSPENDED)&&
                                   (!MHC_IS_FLAG_SET(requested_module_info[loopvar].flag, MHC_MODULE_FLAG_ACQUIRED)))
                                {
                                    MHC_MODULE_Reset_Module_Info(&requested_module_info[loopvar]);
                                }
                            }
                        }
                    }
                    break;
                }

                default:
                    MHC_LOG_ERROR(("Invalid module state: %d", requested_module_info[loopvar].state));
                    break;
            }
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return return_status;
}

/*CQ:861422*/
/******************************************************************************
 *  Function Name : MHC_MODULE_ReRequestModule
 *****************************************************************************/
 /*!
 *  \brief          This will cancel the acquisition of a module and re-request
 *                  the modules with the updated module info.
 *
 *  \param[in]      session_info - Pointer to Internal session structure
 *  \param[in]      module_info - Pointer to Internal module structure which
 *                  needs to be re-requested
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ReRequestModule (
                      MHC_INT_SESSION_INFO *    session_info,
                      MHC_INT_MODULE_INFO *     module_info)
{
    MHC_API_STATUS   return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_TAG      request_handle;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ReRequestModule");

    MHC_MODULE_Reset_Module_Info(module_info);

    return_status = MHC_MODULE_SectionCancelAquisition (
                                    module_info,
                                    session_info);
    if (return_status == MHC_API_STATUS_OK)
    {
        MHC_UPDATE_STATE(
                module_info->state,
                MHC_MODULE_STATE_REQUESTED,
                MHC_API_HANDLE_TYPE_MODULE,
                module_info->handle);

        /* Request with new module info */
        return_status = MHC_MODULE_SectionRequestAquisition (
                                  &request_handle,
                                  module_info,
                                  session_info,
                                  module_info->version);
        if (return_status != MHC_API_STATUS_OK)
        {
             MHC_LOG_ERROR(("Section request for module failed"));
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/*CQ:861422*/
/******************************************************************************
 *  Function Name : MHC_MODULE_ReRequestAllModules
 *****************************************************************************/
 /*!
 *  \brief          This will cancel the acquisition of any modules being acquired
 *                  and re-request the modules with the updated module info.
 *
 *  \param[in]      session_info - Pointer to Internal session structure which modules
 *                  needs to be re-requested
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_ReRequestAllModules (
                      MHC_INT_SESSION_INFO *    session_info )
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_OK;
    uint16_t                 module_index = 0;
    uint16_t                 session_array_index = MHC_SESSION_GET_ARRAY_INDEX(session_info->handle);

    MHC_LOG_FN_ENTRY("MHC_MODULE_ReRequestAllModules");

    for (module_index = 0; module_index < f_mhc_max_module; module_index++)
    {
        if (( MHC_MODULE_GET_SESSION_ARRAY_INDEX (
                f_int_module_info[module_index].handle) == session_array_index ) &&
                ((f_int_module_info[module_index].state == MHC_MODULE_STATE_SCHEDULED) ||
                (f_int_module_info[module_index].state == MHC_MODULE_STATE_UPDATING)))
        {
            f_int_module_info[module_index].version = MHC_SECTION_INVALID_VERSION;
            (void) MHC_MODULE_ReRequestModule(
                                            session_info,
                                            &f_int_module_info[module_index]);
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
*  Function Name : MHC_MODULE_HandleVersionUpdate
*****************************************************************************/
 /*!
 *  \brief          Returns the MHC_API_STATUS based on internal module state
 *
 *  \param[in]      module_state - current module state
 *
 *  \return         MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_HandleVersionUpdate(
                            MHC_INT_MODULE_INFO *   module_info,
                            MHC_INT_SESSION_INFO *  session_info,
                            uint8_t *               section_version)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_TAG     request_handle;

    MHC_LOG_FN_ENTRY("MHC_MODULE_HandleVersionUpdate");

    MHC_LOG_PARAMS(("module_hdl: 0x%08X session_hdl: 0x%08X",
                    module_info->handle,
                    session_info->handle));

    do
    {
        /* Cancle the sfm request */
        return_status = MHC_MODULE_SectionCancelAquisition (
                            module_info,
                            session_info);
        if (MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_FATAL(("MHC_MODULE_SectionCancelAquisition() failed for module handle: 0x%08X",
                           module_info->handle));
            break;
        }

        /* Check if module to be monitored continuosly */
        if ((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS) &&
            (!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC))))
        {
            return_status = MHC_MODULE_SectionRequestAquisition (
                                &request_handle,
                                module_info,
                                session_info,
                                module_info->version);
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_FATAL(("MHC_MODULE_SectionRequestAquisition() failed for module handle: 0x%08X", module_info->handle));
                break;
            }
        }
        else
        {
            if (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE))
            {
                /* Reset the monitor flag and close the module */
                MHC_RESET_FLAG(module_info->flag,MHC_MODULE_FLAG_MONITOR_ONCE);
                MHC_UPDATE_STATE(
                            module_info->state,
                            MHC_MODULE_STATE_CLOSED,
                            MHC_API_HANDLE_TYPE_MODULE,
                            module_info->handle);
            }
        }

        /* Finally notify clients */
        if (!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_INTERNAL))
        {
            MHC_CLIENT_NotifyListener(
                    MHC_API_HANDLE_TYPE_MODULE,
                    module_info->handle,
                    MHC_API_EVENT_MODULE_VERSION_CHANGED,
                    (MHC_API_TAG)section_version);
        }
        else if (MHC_MODULE_IS_ROOT_CONTAINER(
                        session_info->info.app_id,
                        module_info->info.module_id) )
        {
            /*
             * Reparse the root container and inform all clients about
             * app found / not found
             */
             return_status = MHC_CLIENT_RootContainerAcquired(
                                module_info,
                                session_info);
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_FATAL(("MHC_CLIENT_RootContainerAcquired() failed for module handle: 0x%08X", module_info->handle));
                break;
            }
        }
        else
        {
            if (MHC_MODULE_IS_APPLICATION_CONTAINER(session_info->info.app_id,
                                                    module_info->info.module_id))
            {
                MHC_CLIENT_NotifyListener(
                        MHC_API_HANDLE_TYPE_SESSION,
                        session_info->handle,
                        MHC_API_EVENT_SESSION_AC_VERSION_CHANGED,
                        (MHC_API_TAG)section_version);
            }
        }
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}
/******************************************************************************
 *  Function Name : MHC_MODULE_GetReturnStatus
 *****************************************************************************/
 /*!
 *  \brief          Returns the MHC_API_STATUS based on internal module state
 *
 *  \param[in]      module_state - current module state
 *
 *  \return         MHC_API_STATUS.
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_GetReturnStatus(
                            MHC_MODULE_STATE module_state)
{
    MHC_API_STATUS return_status;

    switch(module_state)
    {
        case MHC_MODULE_STATE_REQUESTED:
            return_status = MHC_API_STATUS_MODULE_OPEN_REQUEST_IN_PROGRESS;
            break;

        case MHC_MODULE_STATE_SCHEDULED:
            return_status = MHC_API_STATUS_MODULE_IN_SCHEDULED_STATE;
            break;

        case MHC_MODULE_STATE_UPDATING:
            return_status = MHC_API_STATUS_MODULE_IN_UPDATING_STATE;
            break;

        case MHC_MODULE_STATE_OPENED:
            return_status = MHC_API_STATUS_MODULE_IN_OPENED_STATE;
            break;

        case MHC_MODULE_STATE_CLOSED:
            return_status = MHC_API_STATUS_MODULE_IN_CLOSED_STATE;
            break;

        case MHC_MODULE_STATE_DELETE_REQUEST_IN_PROGRESS:
            return_status = MHC_API_STATUS_MODULE_DELETE_REQUEST_IN_PROGRESS;
            break;

        case MHC_MODULE_STATE_SUSPENDED:
            return_status = MHC_API_STATUS_MODULE_IN_SUSPENDED_STATE;
            break;

        default:
            return_status = MHC_API_STATUS_INVALID_STATE;
            break;
    }

    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_DeallocateStorage
 *****************************************************************************/
 /*!
 *  \brief          Free the allocated storage
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module
 *  \param[in]      name_flag - flag to deallocate the module name
 *
 *  \return         OK always or system ASSERT
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_DeallocateStorage(
                        MHC_INT_MODULE_INFO *   module_info,
                        bool                    name_flag)
{
    MHC_API_STATUS return_status = MHC_API_STATUS_OK;

    MHC_LOG_FN_ENTRY("MHC_MODULE_DeallocateStorage");

    MHC_LOG_PARAMS(("module_handle: 0x%08X storage type: %u",
                    module_info->handle,
                    module_info->info.storage_type));

    /* do deallocate which is common across storage types */
    if ((module_info->num_of_sections > MHC_MAX_CONTAINER_LIMIT) &&
       (module_info->collection_status_ptr != NULL))
    {
        (void)MHC_MEM_POOL_FreeMemory((void *)module_info->collection_status_ptr);
        module_info->collection_status_ptr = NULL;
    }

    if(module_info->info.storage_type == MHC_API_MODULE_STORAGE_TYPE_RAM)
    {
        if (module_info->module_storage_ptr != NULL)
        {
            (void)MHC_MEM_POOL_FreeMemory((void *)module_info->module_storage_ptr);
            module_info->module_storage_ptr = NULL;
        }
    }
    else if (module_info->info.storage_type == MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY)
    {
        /* nothing to deallocate here */
    }
    else
    {
        if((MHC_API_MODULE_STORAGE_TYPE_HDD == module_info->info.storage_type) ||
           (MHC_API_MODULE_STORAGE_TYPE_BFS == module_info->info.storage_type) ||
           (MHC_API_MODULE_STORAGE_TYPE_POSIX == module_info->info.storage_type))
        {
            if (NULL != module_info->module_storage_ptr)
            {
                return_status = MHCP_File_Close(
                                    module_info->info.storage_type,
                                    module_info->module_storage_ptr);
                if(MHC_API_STATUS_OK == return_status)
                {
                    module_info->module_storage_ptr = NULL;
                }
                else
                {
                    MHCP_Assert(
                        "File_Close fails for storage_type: %d module_hdl: 0x%X",
                         module_info->info.storage_type,
                         module_info->handle);
                }
            }
        }
    }

    if((name_flag) && (module_info->module_name != NULL))
    {
        MHC_MEM_POOL_FreeMemory((void *)module_info->module_name);
        module_info->module_name = NULL;
    }

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_Reset_Cache_Module_Info
 *****************************************************************************/
 /*!
 *  \brief          Free the allocated storage for cache module buffer, if exists
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module
 *
 *  \return         none
 *
 *****************************************************************************/
static void MHC_MODULE_Reset_Cache_Module_Info (MHC_INT_MODULE_INFO * module_info)
{
    MHC_LOG_FN_ENTRY("MHC_MODULE_Reset_Cache_Module_Info");

    if(module_info->cache_mod_info.module_storage_ptr != NULL)
    {
        MHC_LOG_INFO(("Deleting the cache storage pointer"));

        if ( MHC_API_MODULE_STORAGE_TYPE_RAM == module_info->info.storage_type)
        {
           (void)MHC_MEM_POOL_FreeMemory((void *)module_info->cache_mod_info.module_storage_ptr);
        }
        else
        {
            if ((MHC_API_MODULE_STORAGE_TYPE_BFS == module_info->info.storage_type)||
                (MHC_API_MODULE_STORAGE_TYPE_HDD == module_info->info.storage_type) ||
                (MHC_API_MODULE_STORAGE_TYPE_POSIX == module_info->info.storage_type))
            {
                MHCP_File_Close(
                        module_info->info.storage_type,
                        module_info->cache_mod_info.module_storage_ptr);
            }
        }
        /* reset common for any storage type */
        module_info->cache_mod_info.module_storage_ptr = NULL;

        /* Reset collected information */
        memset(module_info->acquire_bits,0,sizeof(module_info->acquire_bits));
    }
    MHC_LOG_FN_EXITV();
}

/******************************************************************************
 *  Function Name : MHC_MODULE_Reset_Module_Info
 *****************************************************************************/
 /*!
 *  \brief          Free the allocated storage
 *
 *  \param[in]      module_info - Pointer to the MHC Internal module
 *                  structure which holds the information of the module
 *
 *  \return         none
 *
 *****************************************************************************/
static void MHC_MODULE_Reset_Module_Info(MHC_INT_MODULE_INFO *   module_info)
{
    MHC_LOG_FN_ENTRY("MHC_MODULE_Reset_Module_Info");

    /* scenario is MHC Got the version-11 and it acquisition is under progress
     * in between MHC received the version-12,and this time MHC has to free the
     * cache module storage pointer */
    MHC_MODULE_Reset_Cache_Module_Info(module_info);

    if(module_info->enable_cache)
    {
        if ((module_info->num_of_sections > MHC_MAX_CONTAINER_LIMIT) &&
           (module_info->collection_status_ptr != NULL))
        {
            (void)MHC_MEM_POOL_FreeMemory((void *)module_info->collection_status_ptr);
        }
    }
    else
    {
        /* ULive 1086407 */
        /* deallocating the storage pointer only after AC acquires,
         * if Module version update comes before AC then deallocation
         * wont take place*/
        MHC_MODULE_DeallocateStorage(module_info,false);
    }

    module_info->collection_status_ptr  = NULL;
    module_info->actual_block_size      = 0;
    module_info->module_size.lsb        = 0;
    module_info->module_size.msb        = 0;
    module_info->num_of_sections        = 0;
    module_info->num_of_downloaded_sections = 0;
    memset(module_info->acquire_bits,0,sizeof(module_info->acquire_bits) );

    MHC_LOG_FN_EXITV();
}

/******************************************************************************
 *  Function Name : MHC_MODULE_ResetModule
 *****************************************************************************/
 /*!
 *  \brief          Resets the given module information.
 *
 *
 *  \param[in]      module_index - array index of the module that need to be reset.
 *
 *  \return         MHC_API_STATUS_OK, MHC_API_STATUS_NOT_OK
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ResetModule (uint16_t module_index )
{
    MHC_API_STATUS return_status = MHC_API_STATUS_NOT_OK;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ResetModule");

    if (module_index < f_mhc_max_module)
    {
        if (MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == f_int_module_info[module_index].info.storage_type)
        {
            /* ULive00773654 - client memory support */
            if (NULL != f_int_module_info[module_index].info.storage.client_memory)
            {
                return_status =
                    MHC_MEM_POOL_FreeMemory(
                                    (void *)f_int_module_info[module_index].info.storage.client_memory);
                f_int_module_info[module_index].info.storage.client_memory = NULL;
            }

            if (NULL != f_int_module_info[module_index].monitor_info.monitor_client_memory)
            {
                return_status =
                    MHC_MEM_POOL_FreeMemory(
                                (void *)f_int_module_info[module_index].monitor_info.monitor_client_memory);
                f_int_module_info[module_index].monitor_info.monitor_client_memory = NULL;
            }
        }
        else
        {
            if ((MHC_API_MODULE_STORAGE_TYPE_RAM != f_int_module_info[module_index].info.storage_type))
            {
                if (NULL != f_int_module_info[module_index].info.storage.file_path )
                {
                   return_status = MHC_MEM_POOL_FreeMemory(
                                        (void *)f_int_module_info[module_index].info.storage.file_path);
                }

                if (NULL != f_int_module_info[module_index].monitor_info.monitor_file_path)
                {
                    return_status = MHC_MEM_POOL_FreeMemory(
                                        (void *)f_int_module_info[module_index].monitor_info.monitor_file_path);
                }
            }
        }

        memset(&f_int_module_info[module_index],0, sizeof(MHC_INT_MODULE_INFO) );

        f_int_module_info[module_index].state = MHC_MODULE_STATE_IDLE;
        f_int_module_info[module_index].version = MHC_SECTION_INVALID_VERSION;
        f_int_module_info[module_index].handle = MHC_API_INVALID_HANDLE;
        f_int_module_info[module_index].cache_mod_info.version = MHC_SECTION_INVALID_VERSION;
        f_int_module_info[module_index].cache_mod_info.module_storage_ptr = NULL;
        f_int_module_info[module_index].module_storage_ptr = NULL;

        return_status = MHC_API_STATUS_OK;
    }
    else
    {
        MHC_LOG_WARN(("Invalid module array module_index : %u", module_index));
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}


/******************************************************************************
 *  Function Name : MHC_MODULE_ProcessSection
 *****************************************************************************/
 /*!
 *  \brief        : This function would
 *                   1) process the section acquired and
 *                   2) allocate the required storage
 *                   3) store the section acquired.
 *
 *  \param[in]    : module_info  - module info received via API,module handle.
 *  \param[in]    : section_info - Module handle to identify the module.
 *  \param[in]    : session_info - Pointer to the mhc internal session structure
 *                  which holds the session information
 *  \param[in]    : payload      - data received on acquisition.
 *  \param[in]    : session_array_index - session index of the particular
 *                  session
 *  \param[in]    : bits_processed - Section data length.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_ProcessSection (
                            MHC_INT_MODULE_INFO *            module_info,
                            MHC_INT_SECTION_HEADER *         section_info,
                            MHC_INT_SESSION_INFO *           session_info,
                            MHC_PL_MODULE_SECTION_ACQUIRED * payload,
                            uint16_t                         session_array_index,
                            const uint16_t *                 bits_processed,
                            bool     *                       is_module_acquired)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    uint32_t        actual_section_number;

    MHC_LOG_FN_ENTRY("MHC_MODULE_ProcessSection");

    do
    {
        actual_section_number = ((section_info->section_num_ext << 8) |
                                    section_info->section_num);

        /* storage allocation happen while receiving the first section of that module */
        if( NULL == module_info->cache_mod_info.module_storage_ptr )
        {
            /* 4.Allocate the required Storage */
            return_status = MHC_MODULE_AllocateStorage (
                                        module_info,
                                        session_info,
                                        section_info );

            /* Check for status and set acquire bits */
            if (return_status == MHC_API_STATUS_OK)
            {
                MHC_MODULE_SetAcquireBits ( module_info );
            }
        }

        /* validate if storage is not allocated */
        if (NULL == module_info->cache_mod_info.module_storage_ptr)
        {
            if (return_status != MHC_API_STATUS_INVALID_STATE)
            {
                MHC_LOG_ERROR(("Failed to allocate the storage"));
            }
            else /* MHC_API_STATUS_INVALID_STATE */
            {
                MHC_LOG_WARN(("skipped last section(coming first) for module hdl: 0x%08X", module_info->handle));

                /* This is case of last section coming first */
                /* it is not an error and nothing to proceed in this case */
                return_status = MHC_API_STATUS_OK;
            }
            break;
        }

        /* Check if given section (of same version) is acquired already */
        if ( false == ( MHC_MODULE_IsThisSectionNotAcquired(
                    module_info,
                    section_info->section_num)))
        {
            MHC_LOG_INFO(("Duplicate section for module_hdl: 0x%08X status: 0x%08X",
                          module_info->handle,
                          return_status));

            /* section skiped; its not an error */
            return_status =  MHC_API_STATUS_OK;
            break;
        }

        /* ----- all validation done now proceed storing section ---- */
        MHC_LOG_INFO(("Before Acquire_bits: 0x%08X %08X %08X %08X %08X %08X %08X %08X",
                     module_info->acquire_bits[0],
                     module_info->acquire_bits[1],
                     module_info->acquire_bits[2],
                     module_info->acquire_bits[3],
                     module_info->acquire_bits[4],
                     module_info->acquire_bits[5],
                     module_info->acquire_bits[6],
                     module_info->acquire_bits[7]));

        /* 5.Store the section data */
        return_status = MHC_MODULE_StoreSection (
                            module_info,
                            section_info,
                            bits_processed,
                            payload->section_data);

        if(MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_ERROR(("Store section failed for module hdl: 0x%08X status: 0x%08X",
                           module_info->handle,
                           return_status));

            /* Delete module & notify the Client */
            MHC_MODULE_DeleteAndNotify(
                            module_info,
                            MHC_API_EVENT_MODULE_ACQUISITION_FAILED,
                            (MHC_API_TAG) return_status);
            break;
        }

        /* while storing section first time this state change happens */
        if (MHC_MODULE_STATE_SCHEDULED == module_info->state)
        {
            if(MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_ACQUIRED))
            {
                /* Version Update happens while monitoring So need to
                 * acquire again
                 */
                MHC_RESET_FLAG(module_info->flag, MHC_MODULE_FLAG_ACQUIRED);
            }
            MHC_UPDATE_STATE (
                   module_info->state,
                   MHC_MODULE_STATE_UPDATING,
                   MHC_API_HANDLE_TYPE_MODULE,
                   module_info->handle);

            /* This flag is presently used for proceeding with
             * acquisition when suspend and resume is done . If this flag is
             * set then change the version to invalid to continue acquiring of
             * section for version it was suspended.
             */
            MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_UPDATING);
        }

        MHC_MODULE_SetSectionBit(module_info, actual_section_number);

        MHC_LOG_INFO(("After Acquire_bits: 0x%08X %08X %08X %08X %08X %08X %08X %08X",
                      module_info->acquire_bits[0],
                      module_info->acquire_bits[1],
                      module_info->acquire_bits[2],
                      module_info->acquire_bits[3],
                      module_info->acquire_bits[4],
                      module_info->acquire_bits[5],
                      module_info->acquire_bits[6],
                      module_info->acquire_bits[7]));

        /* 6. Check if all the sections belonging to the module is acquired */
        if (MHC_MODULE_IsAllSectionsAcquired(module_info))
        {
            /* Free the section here itself since in MHC_MODULE_Acquired
             * SFM session will get destroyed (while destroying session
             * fusion will free the associated sections of that SFM session
             * as well). Later caller of this function will also try
             * freeing it which is not correct
             */
            MHC_SFM_FreeSectionMemory(payload);

            MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_ACQUIRED);

            /* Reset the updating flag when whole sections are acquired */
            MHC_RESET_FLAG(module_info->flag, MHC_MODULE_FLAG_UPDATING);

            /* 1. Now we have to deallocate the cached copy of the old modules
             * 2. and Assign the new data to the Module storage pointer
             * 3. make cache module storage pointer to the NULL
             */
            if(module_info->enable_cache)
            {
                MHC_MODULE_DeallocateStorage(module_info, false);
            }

            MHC_LOG_INFO(("Acquired module moved to cache - cache_ptr: 0x%08X  main_ptr: 0x%08X",
                          module_info->cache_mod_info.module_storage_ptr,
                          module_info->module_storage_ptr));

            /* Assign the data from the cache(new module data) to the module info structure
             * use the MHC API lock to protect the data
             */
            MHC_IF_LOCK();
            module_info->module_storage_ptr = module_info->cache_mod_info.module_storage_ptr;
            module_info->module_size.lsb    = module_info->cache_mod_info.module_size.lsb;
            module_info->module_size.msb    = module_info->cache_mod_info.module_size.msb;
            module_info->version            = module_info->cache_mod_info.version;
            module_info->cache_mod_info.module_storage_ptr = NULL;
            MHC_IF_UNLOCK();

            /* monitor the actual module size acquired vs found in AC for smaller modules */
            if (( module_info->module_size.lsb != module_info->info.size.lsb)
               && (0 == module_info->module_size.msb))
            {
                 MHC_LOG_WARN(("module size :: Acquired: %u Found_n_AC: %u",
                               module_info->module_size.lsb,
                               module_info->info.size.lsb));
            }

            if (( MHC_MODULE_Acquired ( module_info,
                                        section_info,
                                        session_info,
                                        session_array_index ))
                                        == MHC_API_STATUS_OK)
            {
                *is_module_acquired = true;
            }
        }
    } while(false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/* ULive00960780 */
/******************************************************************************
 *  Function Name : MHC_MODULE_Resume_VersionUpdateModule
 *****************************************************************************/
 /*!
 *  \brief        : This function resumes the modules which got version update
 *                  prior to AC. In this MHC reset MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC
 *                  flag & request fill the new module information from AC to the
 *                  module structure.
 *                  In failure case MHC delete the module & notifies to client
 *                  with MHC_API_EVENT_MODULE_ACQUISITION_FAILED.s
 *
 *  \param[in]    : session_array_index  - Session Array index of Application
 *                                          Container.
 *  \param[in]    : session_info - Pointer to the mhc internal session structure
 *                  which holds the session information
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_Resume_VersionUpdateModule(
                              uint16_t                session_array_index,
                              MHC_INT_SESSION_INFO *  session_info)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_OK;
    uint16_t                module_index;

    MHC_LOG_FN_ENTRY("MHC_MODULE_Resume_VersionUpdateModule");

    /* resume those module having stoped/waiting for AC*/
    for (module_index = 0; module_index < f_mhc_max_module; module_index++)
    {
        if (( MHC_MODULE_GET_SESSION_ARRAY_INDEX (
              f_int_module_info[module_index].handle) == session_array_index ) &&
             (MHC_MODULE_STATE_IDLE != f_int_module_info[module_index].state) &&
             ((MHC_MODULE_STATE_SCHEDULED == f_int_module_info[module_index].state) ||
              (MHC_MODULE_STATE_UPDATING == f_int_module_info[module_index].state)) &&
             (MHC_API_INVALID_HANDLE != f_int_module_info[module_index].handle) &&
             (MHC_IS_FLAG_SET(f_int_module_info[module_index].flag, MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC)))
        {
            MHC_RESET_FLAG(f_int_module_info[module_index].flag,
                                    MHC_MODULE_FLAG_VER_CHANGE_AWATING_AC);

            return_status = MHC_MODULE_GetUpdatedModuleInfoFromAC(
                                session_info,
                                &f_int_module_info[module_index],
                                NULL,
                                true,
                                f_int_module_info[module_index].cache_mod_info.version);
            if (MHC_API_STATUS_OK != return_status)
            {
                MHC_LOG_ERROR(("MHC_MODULE_GetUpdatedModuleInfoFromAC failed for module handle: 0x%08X session_handle: 0x%08X",
                               f_int_module_info[module_index].handle,
                               session_info->handle));

                /* Delete module & notify the Client */
                MHC_MODULE_DeleteAndNotify(
                                &f_int_module_info[module_index],
                                MHC_API_EVENT_MODULE_ACQUISITION_FAILED,
                        (MHC_API_TAG) return_status);
                break;
            }
            else
            {
                MHC_MODULE_Reset_Module_Info(&f_int_module_info[module_index]);
            }
        }
    }

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_Acquired
 *****************************************************************************/
 /*!
 *  \brief        : When all the sections are acquired for the required module
 *                  this function is called to handle the version update if
 *                  its set for monitoring and cancels the aquisition for the
 *                  request made.
 *
 *  \param[in]    : module_info  - module info received via API, module handle.
 *  \param[in]    : session_info - Pointer to the mhc internal session structure
 *                  which holds the session information.
 *  \param[in]    : section_info - Pointer to the section header which
 *                  holds the information such as section_num,length etc.
 *  \param[in]    : section_array_index - session index of the particular
 *                  session.
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
static MHC_API_STATUS MHC_MODULE_Acquired (
                        MHC_INT_MODULE_INFO *    module_info,
                        MHC_INT_SECTION_HEADER * section_info,
                        MHC_INT_SESSION_INFO *   session_info,
                        uint16_t                 session_array_index)
{
    MHC_API_MODULE_DATA     new_module_data;
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    MHC_API_STATUS          print_status;
    MHC_API_TAG             request_handle;

    MHC_LOG_FN_ENTRY("MHC_MODULE_Acquired");

    MHC_LOG_INFO(("Version :%u module hdl: 0x%08X module_id: 0x%08X size: %u.%u",
                  section_info->section_version,
                  module_info->handle, module_info->info.module_id,
                  module_info->module_size.msb,module_info->module_size.lsb));

    do
    {
        memset(&new_module_data, 0, sizeof(MHC_API_MODULE_DATA));

        switch(module_info->info.storage_type)
        {
            case MHC_API_MODULE_STORAGE_TYPE_RAM:
            case MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY: /* ULive00773654 - client memory support */
            {
                /* If the module is of type AC, verify module id changes */
                if ((section_info->app_id != 0u) &&
                    (section_info->module_id == 0u))
                {
                    /* Verify module id changes for modules already requested */
                    MHC_MODULE_ValidateModuleIdChanges(session_info,
                                                       module_info);
                    /* Resume those module which got blocked due do module
                      update comes first than AC */
                    MHC_MODULE_Resume_VersionUpdateModule(
                                                session_array_index,
                                                session_info);
                }

                /* Any modules(i.e., inc. RC, AC) already in monitoring */
                if((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC)))
                {
                    return_status = MHC_MODULE_HandleVersionUpdate(
                                        module_info,
                                        session_info,
                                        &section_info->section_version);
                }
                else /* Any modules acquired first time */
                {
                    MHC_UPDATE_STATE (module_info->state,
                        MHC_MODULE_STATE_OPENED,
                        MHC_API_HANDLE_TYPE_MODULE,
                        module_info->handle);

                    MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_OPENED);

                    new_module_data.data = (uint8_t *)module_info->module_storage_ptr;
                    new_module_data.data_length = module_info->module_size;
                    new_module_data.version = module_info->version;

                    return_status = MHC_MODULE_SectionCancelAquisition (
                                        module_info,
                                        session_info);
                    if(MHC_API_STATUS_OK != return_status)
                    {
                        MHC_LOG_FATAL(("MHC_MODULE_SectionCancelAquisition() failed for module handle: 0x%08X", module_info->handle));
                        break;
                    }

                    if (!MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_INTERNAL))
                    {
                        MHC_CLIENT_NotifyListener (
                                MHC_API_HANDLE_TYPE_MODULE,
                                module_info->handle,
                                MHC_API_EVENT_MODULE_OPENED,
                                (MHC_API_TAG) &new_module_data);
                    }
                    /* For Root container do following:
                     *  1. Close the module
                     *  2. Monitor the module
                     *  3. Infor all clients about app found / not found.
                     *
                     * For Application container do following:
                     *  1. Close the AC module.
                     *  2. Monitor AC.
                     *  3. Notify client about AC acquired.
                     */
                    else
                    {
                        if (MHC_MODULE_IS_ROOT_CONTAINER(section_info->app_id, section_info->module_id) ||
                            MHC_MODULE_IS_APPLICATION_CONTAINER(section_info->app_id, section_info->module_id))
                        {
                            MHC_RESET_FLAG(module_info->flag, MHC_MODULE_FLAG_OPENED);
                            MHC_UPDATE_STATE (
                                module_info->state,
                                MHC_MODULE_STATE_CLOSED,
                                MHC_API_HANDLE_TYPE_MODULE,
                                module_info->handle);

                            return_status = MHC_MODULE_SectionRequestAquisition(
                                                &request_handle,
                                                module_info,
                                                session_info,
                                                module_info->version);
                            if(MHC_API_STATUS_OK != return_status)
                            {
                                MHC_LOG_FATAL(("MHC_MODULE_SectionRequestAquisition() failed for module handle: 0x%08X", module_info->handle));
                                break;
                            }

                            /* Set monitoring flag */
                            MHC_SET_FLAG(module_info->flag,MHC_MODULE_FLAG_MONITOR_ALWAYS);
                            MHC_SET_FLAG(module_info->flag,MHC_MODULE_FLAG_MONITOR_BY_ACQUIRE);

                            if (MHC_MODULE_IS_ROOT_CONTAINER(
                                    section_info->app_id,
                                    section_info->module_id) )
                            {
                                /* Check and inform all clients */
                                return_status = MHC_CLIENT_RootContainerAcquired(
                                                    module_info,
                                                    session_info);
                                if(MHC_API_STATUS_OK != return_status)
                                {
                                    MHC_LOG_FATAL(("MHC_CLIENT_RootContainerAcquired() failed for module handle: 0x%08X", module_info->handle));
                                    break;
                                }
                            }
                            else
                            {
                                /* Notify about ac acquired */
                                MHC_CLIENT_NotifyListener(
                                           MHC_API_HANDLE_TYPE_SESSION,
                                           session_info->handle,
                                           MHC_API_EVENT_SESSION_AC_ACQUIRED,
                                           (MHC_API_TAG)&module_info->version);
                            }
                        }
                    }
                }
            }
            break;

            case MHC_API_MODULE_STORAGE_TYPE_HDD:
            case MHC_API_MODULE_STORAGE_TYPE_BFS:
            case MHC_API_MODULE_STORAGE_TYPE_POSIX:
            {
                if ((MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ALWAYS)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_ONCE)) ||
                    (MHC_IS_FLAG_SET(module_info->flag, MHC_MODULE_FLAG_MONITOR_BY_AC)))
                {
                    return_status = MHC_MODULE_HandleVersionUpdate(
                                        module_info,
                                        session_info,
                                        &section_info->section_version);
                }
                else /* modules not under monitoring */
                {
                    MHC_UPDATE_STATE (module_info->state,
                        MHC_MODULE_STATE_OPENED,
                        MHC_API_HANDLE_TYPE_MODULE,
                        module_info->handle);

                    MHC_SET_FLAG(module_info->flag, MHC_MODULE_FLAG_OPENED);

                    new_module_data.data = (uint8_t *)module_info->info.storage.file_path;
                    new_module_data.data_length = module_info->module_size;
                    new_module_data.version = module_info->version;

                    print_status = MHC_MODULE_SectionCancelAquisition (
                                        module_info,
                                        session_info);
                    if (MHC_API_STATUS_OK != print_status)
                    {
                        MHC_LOG_ERROR(("CancelAquisition failed for module_handle=0x%08X request_handle=0x%08X status=0x%08X",
                                       module_info->handle,
                                       module_info->request_handle,
                                       print_status));
                    }

                    return_status = MHC_MODULE_DeallocateStorage(module_info, false);
                    if (MHC_API_STATUS_OK != return_status)
                    {
                        MHC_LOG_ERROR(("DeallocateStorage failed for module_handle: 0x%08X status: 0x%08X",
                                       module_info->handle,
                                       return_status));
                    }
                    else
                    {
                        print_status = MHC_MODULE_ProcessPendingFileRequests (
                                            session_info,
                                            session_array_index);
                        if (MHC_API_STATUS_OK != print_status)
                        {
                            MHC_LOG_ERROR(("ProcessfilePendingReq failed for module_handle=0x%08X status=0x%08X",
                                           module_info->handle,
                                           print_status));
                        }
                    }

                    MHC_CLIENT_NotifyListener (
                            MHC_API_HANDLE_TYPE_MODULE,
                            module_info->handle,
                            MHC_API_EVENT_MODULE_OPENED,
                            (MHC_API_TAG) &new_module_data);
                }
            }
            break;
            default: break;
        }
    }while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_SectionTimedOut
 *****************************************************************************/
 /*!
 *  \brief          This is interface function between port & module
 *
 *
 *  \param[in]      payload - Payload containing module information.
 *
 *  \return         MHC_API_STATUS
 *
 *****************************************************************************/
MHC_API_STATUS MHC_MODULE_SectionTimedOut(
                        const MHC_PL_MODULE_SECTION_TIMED_OUT * payload )
{
    (void) MHC_MODULE_ActionSectionTimedOut(payload);

    return MHC_API_STATUS_OK;
}

/******************************************************************************
 *  Function Name : MHC_MODULE_AllocateModuleSlot
 *****************************************************************************/
 /*!
 *  \brief        : Allocates a slot for module information
 *
 *  \param[out]    : module_info  - module information
 *  \param[out]    : array_index - array index of the module information
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
/* ULive00877918 */
static MHC_API_STATUS MHC_MODULE_AllocateModuleSlot (
                            MHC_INT_MODULE_INFO **  module_info,
                            uint16_t *              array_index)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    uint16_t        loop_idx = 0;

    for (loop_idx = 0; loop_idx < f_mhc_max_module; loop_idx++)
    {
        if (f_int_module_info[loop_idx].state == MHC_MODULE_STATE_IDLE)
        {
            *module_info = &f_int_module_info[loop_idx];
            *array_index = loop_idx;
            return_status = MHC_API_STATUS_OK;
            break;
        }
    }

    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_MODULE_CreateHandle
 *****************************************************************************/
 /*!
 *  \brief        : Creates unique module handle
 *
 *  \param[in]    : session_handle - session handle
 *  \param[in]    : module_array_index - array index of the module information
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
/* ULive00877918 */
static MHC_API_HANDLE MHC_MODULE_CreateHandle (
                            MHC_API_HANDLE  session_handle,
                            uint16_t        module_array_index)
{
    static uint16_t mhc_module_unique_handle = MHC_UNIQUE_HANDLE_COUNT_MIN_VALUE;
    MHC_API_HANDLE  module_handle = MHC_API_INVALID_HANDLE;

    /* Generate module handle from array index and unique number */
    module_handle = MHC_MODULE_CREATE_HANDLE(
                                    MHC_SESSION_GET_ARRAY_INDEX(session_handle),
                                    module_array_index,
                                    mhc_module_unique_handle);

    /* Increment unique number to next level */
    MHC_GET_NEXT_UNIQUE_HANDLE(mhc_module_unique_handle);
    return module_handle;
}

/******************************************************************************
 *  Function Name : MHC_MODULE_AllocateModuleNotifySlot
 *****************************************************************************/
 /*!
 *  \brief        : Allocates module notify slot
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
/* ULive00877918 */
static MHC_API_STATUS MHC_MODULE_AllocateModuleNotifySlot (
                            MHC_INT_MODULE_MONITOR_NOTIFY_INFO ** notify_info)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    uint8_t         loop_idx = 0;

    if (f_mhc_max_module_notify == 0)
    {
        return_status = MHC_API_STATUS_FEATURE_NOT_SUPPORTED;
    }
    else
    {
        for (loop_idx = 0; loop_idx < f_mhc_max_module_notify; loop_idx++)
        {
            if (f_int_module_monitor_notify_info[loop_idx].session_handle ==
                                                        MHC_API_INVALID_HANDLE)
            {
                *notify_info = &f_int_module_monitor_notify_info[loop_idx];
                return_status = MHC_API_STATUS_OK;
                break;
            }
        }
    }

    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_FreeModuleNotifySlot
 *****************************************************************************/
 /*!
 *  \brief        : Frees the modle notify slot
 *
 *  \param[in]    : session_handle - session handle
 *  \param[in]    : module_name - name of the module
 *  \param[in]    : session_del_flag - if this flag true due to session
 *                                      deleted module notification
 *                                      node has to free
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
/* ULive00877918 */
MHC_API_STATUS MHC_MODULE_FreeModuleNotifySlot (
                        MHC_API_HANDLE      session_handle,
                        const uint8_t *     module_name,
                        bool                session_del_flag)
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;
    uint16_t        module_name_length;
    uint8_t         loop_idx = 0;

    /* ULive00582658 */
    /* If session gets deleted, then notification node
       created for monitoring through AC has to get freed */
    if(session_del_flag)
    {
        for (loop_idx = 0; loop_idx < f_mhc_max_module_notify; loop_idx++)
        {
            if ((f_int_module_monitor_notify_info[loop_idx].session_handle == session_handle))
            {
                f_int_module_monitor_notify_info[loop_idx].session_handle = MHC_API_INVALID_HANDLE;
                f_int_module_monitor_notify_info[loop_idx].module_nmsc_version = 0xFFFF;
                (void) MHC_MEM_POOL_FreeMemory(f_int_module_monitor_notify_info[loop_idx].module_name);
                f_int_module_monitor_notify_info[loop_idx].module_name = NULL;
            }
        }
        /* Everything is OK */
        return_status = MHC_API_STATUS_OK;
    }
    else
    {

        for (loop_idx = 0; loop_idx < f_mhc_max_module_notify; loop_idx++)
        {
            if (f_int_module_monitor_notify_info[loop_idx].session_handle == session_handle)
            {
                if (NULL != f_int_module_monitor_notify_info[loop_idx].module_name)
                {
                    module_name_length = (uint16_t)strlen((const char *)f_int_module_monitor_notify_info[loop_idx].module_name);
                    if ((0 == strncmp((const char*)f_int_module_monitor_notify_info[loop_idx].module_name,
                                      (const char*)module_name,
                                      module_name_length)))
                    {
                        f_int_module_monitor_notify_info[loop_idx].session_handle = MHC_API_INVALID_HANDLE;
                        f_int_module_monitor_notify_info[loop_idx].module_nmsc_version = 0xFFFF;
                        (void) MHC_MEM_POOL_FreeMemory(f_int_module_monitor_notify_info[loop_idx].module_name);
                        f_int_module_monitor_notify_info[loop_idx].module_name = NULL;
                        return_status = MHC_API_STATUS_OK;
                        break;
                    }
                }
            }
        }
    }

    return return_status;
}

/******************************************************************************
 *  Function Name : MHC_MODULE_MonitorModuleNotify
 *****************************************************************************/
 /*!
 *  \brief        : Registers the module name for which version change notification
 *                  has to be sent on AC updates
 *
 *  \param[in]    : session_handle - session handle
 *  \param[in]    : module_name - name of the module
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
/* ULive00877918 */
static MHC_API_STATUS MHC_MODULE_MonitorModuleNotifyEnable (
                            MHC_API_HANDLE      session_handle,
                            const uint8_t *     module_name )
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_PL_MODULE_NOTIFY_MONITORING event_payload;
    uint16_t                        module_name_length = 0;
    uint32_t                        loop_idx=0;

    MHC_LOG_FN_ENTRY("MHC_MODULE_MonitorModuleNotifyEnable");

    do
    {
        if (f_is_notify_monitor_supported == false)
        {
            return_status = MHC_API_STATUS_FEATURE_NOT_SUPPORTED;
            break;
        }

        /* check if the same module is already */
        for (loop_idx = 0; loop_idx < f_mhc_max_module_notify; loop_idx++)
        {
            if (f_int_module_monitor_notify_info[loop_idx].session_handle == session_handle)
            {
                if (NULL != f_int_module_monitor_notify_info[loop_idx].module_name)
                {
                    module_name_length = (uint16_t)strlen((const char *)f_int_module_monitor_notify_info[loop_idx].module_name);
                    if ((0 == strncmp((const char*)f_int_module_monitor_notify_info[loop_idx].module_name,
                                      (const char*)module_name,
                                      module_name_length)))
                    {
                        return_status = MHC_API_STATUS_MODULE_ALREADY_MONITORED;
                        MHC_LOG_ERROR(("Module [%s] already monitored", module_name));
                        break;
                    }
                }
            }
        }
        if(return_status == MHC_API_STATUS_MODULE_ALREADY_MONITORED)
        {
            break; /* to exit the function */
        }

        module_name_length = (uint16_t)strlen((const char *)module_name);
        if (module_name_length > (MHC_API_MAX_STRING_LENGTH - 1U))
        {
            module_name_length = MHC_API_MAX_STRING_LENGTH - 1U;
        }

        if (MHC_API_STATUS_OK == MHC_MEM_POOL_AllocateMemory((module_name_length + 1),
                                                          (void **)&event_payload.module_name))
        {
            event_payload.session_handle = session_handle;
            memcpy(event_payload.module_name,
                   module_name, module_name_length);
            event_payload.module_name[module_name_length] = '\0';
        }
        else
        {
            return_status = MHC_API_STATUS_NOT_OK;
            MHC_LOG_FATAL(("Failed to allocate memory for module name"));
            break;
        }

        MHC_PostEventToMHC(
                    MHC_INT_EV_MODULE_ENABLE_NOTIFY_MONITORING,
                    (void *)&event_payload,
                    sizeof(event_payload));
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}

/******************************************************************************
 *  Function Name : MHC_MODULE_MonitorModuleNotifyDisable
 *****************************************************************************/
 /*!
 *  \brief        : Registers the module name for which version change notification
 *                  has to be sent on AC updates
 *
 *  \param[in]    : session_handle - session handle
 *  \param[in]    : module_name - name of the module
 *
 *  \return       : MHC_API_STATUS
 *
 *****************************************************************************/
/* ULive00877918 */
static MHC_API_STATUS MHC_MODULE_MonitorModuleNotifyDisable (
                            MHC_API_HANDLE      session_handle,
                            const uint8_t *     module_name )
{
    MHC_API_STATUS                  return_status = MHC_API_STATUS_OK;
    MHC_PL_MODULE_NOTIFY_MONITORING event_payload;
    uint16_t                        module_name_length = 0;

    MHC_LOG_FN_ENTRY("MHC_MODULE_MonitorModuleNotifyDisable");

    do
    {
        if (f_is_notify_monitor_supported == false)
        {
            return_status = MHC_API_STATUS_FEATURE_NOT_SUPPORTED;
            break;
        }

        module_name_length = (uint16_t)strlen((const char *)module_name);
        if (module_name_length > (MHC_API_MAX_STRING_LENGTH - 1U))
        {
            module_name_length = MHC_API_MAX_STRING_LENGTH - 1U;
        }

        if (MHC_API_STATUS_OK == MHC_MEM_POOL_AllocateMemory((module_name_length + 1),
                                                          (void **)&event_payload.module_name))
        {
            event_payload.session_handle = session_handle;
            memcpy(event_payload.module_name,
                   module_name, module_name_length);
            event_payload.module_name[module_name_length] = '\0';
        }
        else
        {
            return_status = MHC_API_STATUS_NOT_OK;
            MHC_LOG_FATAL(("Failed to allocate memory for module name"));
            break;
        }

        MHC_PostEventToMHC(
                    MHC_INT_EV_MODULE_DISABLE_NOTIFY_MONITORING,
                    (void *)&event_payload,
                    sizeof(event_payload));
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return (return_status);
}


/* CQ: 1302723 */
/******************************************************************************
*  Function Name : MHC_MODULE_DeleteAndNotify
*****************************************************************************/
/*!
*  \brief          This function deletes the module & notifying to client.
*
*  \param[in]      module_info  - Pointer to the MHC Internal module
*                        structure
*  \param[in]      notify_event  - Event To be notify to the Client
*
*  \param[in]      payload  - payload to be send to the Client
*
*  \return         MHC_API_STATUS
*
*****************************************************************************/
static MHC_API_STATUS MHC_MODULE_DeleteAndNotify(
                        const MHC_INT_MODULE_INFO *module_info,
                        uint32_t                  notify_event,
                        MHC_API_TAG               payload)
{
    MHC_API_STATUS              return_status = MHC_API_STATUS_NOT_OK;
    MHC_INT_SESSION_INFO *      session_info;
    MHC_INT_CLIENT_INFO *       client_info = NULL;
    MHC_API_HANDLE              temp_module_handle;

    MHC_LOG_FN_ENTRY("MHC_MODULE_DeleteAndNotify");

   do
    {
        session_info = MHC_SESSION_GetSessionInfoFromModuleHandle(
                           module_info->handle);
        if (NULL == session_info)
        {
            return_status = MHC_API_STATUS_INVALID_HANDLE;

            MHC_LOG_ERROR(("Failed to get session_info for module handle: 0x%08X", module_info->handle));
            break;
        }

        /* Store handle for notification */
        temp_module_handle = module_info->handle;

        /* Get client infor for notification */
        client_info = MHC_SESSION_GetClientInfoByIndex(
                            MHC_SESSION_GET_ARRAY_INDEX(session_info->handle));
        if (NULL == client_info)
        {
            return_status = MHC_API_STATUS_INVALID_PARAMETER;
            MHC_LOG_ERROR(("Failed to get client info for module handle: 0x%08X", temp_module_handle));
            break;
        }

        /* Delete the module without notification */
        return_status = MHC_MODULE_DeleteModule(
                            module_info->handle,
                            (bool)true,
                            (bool)false);
        if(MHC_API_STATUS_OK != return_status)
        {
            MHC_LOG_FATAL(("MHC_MODULE_DeleteModule() failed for module handle: 0x%08X on return_status: 0x%08X",
                           temp_module_handle,
                           return_status));
        }
        MHC_CLIENT_NotifyListenerEx(
                client_info,
                MHC_API_HANDLE_TYPE_MODULE,
                temp_module_handle,
                (MHC_API_EVENT)notify_event,
                payload);
    } while (false);

    MHC_LOG_FN_EXITX(return_status);
    return(return_status);
}

