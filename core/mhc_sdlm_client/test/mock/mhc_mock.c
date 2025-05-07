/*****************************************************************************
 * File Name : mhc_mock.c
 * Purpose   : Contains MHC API's with mock implementation
 *
 *****************************************************************************/

#include <string.h>
#include "systemstring.h"
#include "apimhc.h"
#include "apisdlm.h"
#include "diag_log.h"

#include "mhc_sdlm_test_util.h"
#include "mhc_sdlm_test_internal.h"



/* Global declerations */
MHC_API_CLIENT_LISTENER g_mock_mhc_client_listener;



/*****************************************************************************
 * Function Name : MHC_API_Init
 * Description   :
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_Init(MHC_API_TAG data)
{
    MHC_API_STATUS    mhc_status = MHC_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_Init");
    SDLM_LOG_FN_ENTRY();

    data = data; /* to avoide PC LINT warnings */
    mhc_status = MHC_API_STATUS_OK;

    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_Term
 * Description   :
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_Term(MHC_API_TAG data)
{
    MHC_API_STATUS    mhc_status = MHC_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_Term");
    SDLM_LOG_FN_ENTRY();
    data = data; /* to avoide PC LINT warnings */

    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_CLIENT_CreateClient
 * Description   :
 *
 * Events to MHSI:1) MHC_API_EVENT_CLIENT_APPLICATION_FOUND
 *                2) MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND
 *
 * Return status  1) MHC_API_STATUS_OK
 *                2) MHC_API_STATUS_NOT_OK
 *                3) MHC_API_STATUS_INVALID_PARAMETER
 *                4) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *                5) MHC_API_STATUS_INVALID_APPLICATION_NAME
 *                6) MHC_API_STATUS_CLIENT_MAX_CLIENTS_CREATED
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_CreateClient(MHC_API_CLIENT_INFO *client_info,
                                        MHC_API_HANDLE *client_handle)
{
    MHC_API_STATUS        mhc_status = MHC_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_CLIENT_CreateClient");
    SDLM_LOG_FN_ENTRY();

    /* Check if parameters are not NULL */
    if ( (NULL == client_handle) ||
         (NULL == client_info) )
    {
        SDLM_LOG_ERROR(("--ERR-- parameters are NULL"));
        mhc_status = MHC_API_STATUS_INVALID_PARAMETER;
    }

    /* Check if application name is not NULL */
    if ('\0' == client_info->app_name[0])
    {
        SDLM_LOG_ERROR(("--ERR-- application name is NULL"));
        mhc_status = MHC_API_STATUS_CLIENT_INVALID_APPLICATION_NAME;
    }

    MOCK_MHC_UpdateClientListener(client_info->listener);
    mhc_status = MHC_API_STATUS_OK;

    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_CLIENT_DestroyClient
 * Description   :
 *
 * Events to MHSI 1) MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS
 *
 * Return status  1) MHC_API_STATUS_OK
 *                2) MHC_API_STATUS_NOT_OK
 *                3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *                4) MHC_API_STATUS_INVALID_HANDLE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_CLIENT_DestroyClient(MHC_API_HANDLE client_handle)
{
    MHC_API_STATUS        mhc_status = MHC_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_CLIENT_DestroyClient");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("client_handle:[0x%x]", client_handle));
    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_CreateSession
 * Description   :
 *
 * Events to MHSI 1) MHC_API_EVENT_SESSION_AC_ACQUIRED (app container is acquired)
 *                2) MHC_API_EVENT_SESSION_AC_TIMED_OUT (app container is timed out)
 *
 * Return status 1) MHC_API_STATUS_OK
 *               2) MHC_API_STATUS_NOT_OK
 *               3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *               4) MHC_API_STATUS_INVALID_HANDLE
 *               5) MHC_API_STATUS_INVALID_PARAMETER
 *               6) MHC_API_STATUS_MAX_SESSIONS_CREATED
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_CreateSession(
                      MHC_API_HANDLE          client_handle,
                      MHC_API_HANDLE*         session_handle,
                      MHC_API_SESSION_INFO*   session_info)
{
    MHC_API_STATUS        mhc_status = MHC_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_SESSION_CreateSession");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("client_handle:[0x%x]", client_handle));

    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_SuspendSession
 * Description   :
 *
 * Events to MHSI 1) MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS with status
 *
 * Return status 1) MHC_API_STATUS_OK
 *               2) MHC_API_STATUS_NOT_OK
 *               3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *               4) MHC_API_STATUS_INVALID_HANDLE
 *               5) MHC_API_STATUS_INVALID_STATE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_SuspendSession(MHC_API_HANDLE session_handle)
{
    MHC_API_STATUS        mhc_status = MHC_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_SESSION_SuspendSession");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("session_handle:[0x%x]", session_handle));

    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_AssignConnection
 * Description   :
 *
 * Event to MHSI     No events to MHSI
 *
 * Return Status     1) MHC_API_STATUS_OK - Request executed successfully.
 *                   2) MHC_API_STATUS_NOT_OK - Unknown error occurred.
 *                   3) MHC_API_STATUS_MHC_NOT_INITIALIZED - MHC is not initialized.
 *                   4) MHC_API_STATUS_INVALID_HANDLE - Invalid client handle.
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_AssignConnection(
                      MHC_API_HANDLE            session_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection)
{
    MHC_API_STATUS     mhc_status = MHC_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_SESSION_AssignConnection");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("session_handle:[0x%x], media_conn:[%d]",
                                session_handle, media_connection));

    SDLM_LOG_FN_EXIT(mhc_status);

    return(mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_ResumeSession
 * Description   :
 *
 * Events to MHSI   1) MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS with status
 *
 * Return status    1) MHC_API_STATUS_OK
 *                  2) MHC_API_STATUS_NOT_OK
 *                  3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *                  4) MHC_API_STATUS_INVALID_HANDLE
 *                  5) MHC_API_STATUS_INVALID_STATE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_ResumeSession(MHC_API_HANDLE session_handle)
{
    MHC_API_STATUS        mhc_status = MHC_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_SESSION_ResumeSession");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("session_handle:[0x%x]", session_handle));

    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_SESSION_DestroySession
 * Description   :
 *
 * Events to MHSI   1) MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS with status
 *
 * Return status    1) MHC_API_STATUS_OK
 *                  2) MHC_API_STATUS_NOT_OK
 *                  3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *                  4) MHC_API_STATUS_INVALID_HANDLE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_SESSION_DestroySession(MHC_API_HANDLE session_handle)
{
    MHC_API_STATUS        mhc_status = MHC_API_STATUS_OK;
    uint16_t              ev_ct = 0;
    uint32_t          user_data = 0;


    SDLM_DECLARE_FUNCTION("MHC_API_SESSION_DestroySession");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("session_handle:[0x%x]", session_handle));


    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_ACNM_OpenModuleByName
 * Description   :
 *
 * Events to MHSI   1) MHC_API_EVENT_MODULE_OPENED
 *                  2) MHC_API_EVENT_MODULE_TIMEOUT
 *                  3) MHC_API_EVENT_MODULE_ACQUISITION_FAILED
 *
 * Return status    1) MHC_API_STATUS_OK
 *                  2) MHC_API_STATUS_NOT_OK
 *                  3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *                  4) MHC_API_STATUS_INVALID_HANDLE
 *                  5) MHC_API_STATUS_INVALID_PARAMETER
 *                  6) MHC_API_STATUS_MODULE_MAX_MODULES_CREATED
 *                  7) MHC_API_STATUS_AC_NOT_ACQUIRED
 *                  8) MHC_API_STATUS_AC_NOT_FOUND
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_ACNM_OpenModuleByName(
                MHC_API_HANDLE                 session_handle,
                MHC_API_HANDLE*                module_handle,
                uint8_t*                       module_name,
                MHC_API_MODULE_STORAGE_TYPE    storage_type,
                MHC_API_TAG                    storage_data)
{
    MHC_API_STATUS        mhc_status     = MHC_API_STATUS_NOT_OK;
    MHC_API_MODULE_DATA   payload        ={0};
    FILE                  *fp;
    char                  file_str[256]  ={0};
    MHC_API_CLIENT_MEMORY *client_memory = (MHC_API_CLIENT_MEMORY*)storage_data;


    SDLM_DECLARE_FUNCTION("MHC_API_ACNM_OpenModuleByName");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("session_handle:[0x%x], module_handle:[0x%x]",
                                session_handle, module_handle));

    SDLM_LOG_INFO(("module_name:[%s], storage_data:[%s], storage_type:[0x%x]",
                                module_name, storage_data, storage_type));


    if(strstr(module_name, "pait.xml")!= NULL)
    {
        sprintf(file_str,"%s%s",FLASH_PATH,"sdlm/pait.xml");

        fp = fopen (file_str, "r+");

        if(MHC_API_MODULE_STORAGE_TYPE_CLIENT_MEMORY == storage_type)
        {
           if(fp != NULL)
           {
               fread(client_memory->memory, client_memory->memory_size-1, 1, fp);
               client_memory->memory[client_memory->memory_size] = '\0';
           }
        }
        fclose(fp);
        *module_handle = 3;
    }
    else
    {
        *module_handle = 2;
    }

    mhc_status = MHC_API_STATUS_OK;


    g_mock_mhc_client_listener(0, MHC_API_HANDLE_TYPE_MODULE, 0x02, MHC_API_EVENT_MODULE_OPENED, &payload);


    SDLM_LOG_INFO(("*module_handle:[0x%x], mhc_status:[0x%x]", *module_handle, mhc_status));
    SDLM_LOG_FN_EXIT(mhc_status);
    return (mhc_status);
}
/*****************************************************************************
 * Function Name : MHC_API_MODULE_OpenModule
 * Description   :
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_OpenModule (
                      MHC_API_HANDLE        session_handle,
                      MHC_API_HANDLE *      module_handle,
                      MHC_API_MODULE_INFO * module_info)
{
    MHC_API_STATUS        mhc_status     = MHC_API_STATUS_NOT_OK;
    MHC_API_MODULE_DATA   payload        ={0};

    SDLM_DECLARE_FUNCTION("MHC_API_MODULE_OpenModule");
    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("session_handle:[0x%x], module_handle:[0x%x]",
                                session_handle, module_handle));

   *module_handle = 2;

    mhc_status = MHC_API_STATUS_OK;

    g_mock_mhc_client_listener(0, MHC_API_HANDLE_TYPE_MODULE, 0x02, MHC_API_EVENT_MODULE_OPENED, &payload);

    SDLM_LOG_INFO(("*module_handle:[0x%x], mhc_status:[0x%x]", *module_handle, mhc_status));
    SDLM_LOG_FN_EXIT(mhc_status);
    return (mhc_status);

}

/*****************************************************************************
 * Function Name : MHC_API_MODULE_CloseModule
 * Description   :
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_CloseModule(MHC_API_HANDLE module_handle)
{
    MHC_API_STATUS	        mhc_status = MHC_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_MODULE_CloseModule");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("module_handle:[0x%x]", module_handle));
    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_MODULE_DeleteModule
 * Description   :
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_DeleteModule(MHC_API_HANDLE module_handle)
{
    MHC_API_STATUS        mhc_status = MHC_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_MODULE_DeleteModule");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("module_handle:[0x%x]", module_handle));
    SDLM_LOG_FN_EXIT(mhc_status);

    return (mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_MODULE_MonitorModule
 *
 * Description   :
 *
 * Events to MHSI 1) MHC_API_EVENT_MODULE_VERSION_CHANGED + new version
 *                2) MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS + status
 *                3) MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS + status
 *
 * Return status 1) MHC_API_STATUS_OK
 *               2) MHC_API_STATUS_NOT_OK
 *               3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *               4) MHC_API_STATUS_INVALID_PARAMETER
 *               5) MHC_API_STATUS_INVALID_HANDLE
 *               6) MHC_API_STATUS_INVALID_STATE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_MonitorModule(
                      MHC_API_HANDLE   module_handle,
                      bool             monitor_module,
                      uint8_t *     update_file_path)
{
    MHC_API_STATUS	    mhc_status = MHC_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_MODULE_MonitorModule");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("module_handle:[0x%x], update_file_path:[%s], monitor_module:[%d]",
                        module_handle, update_file_path, monitor_module));

    mhc_status = MHC_API_STATUS_OK;
    UpdatePAITFileinCarousel();

    SDLM_LOG_FN_EXIT(mhc_status);

    return(mhc_status);
}


/*****************************************************************************
 * Function Name : MHC_API_MODULE_MonitorModuleEx
 *
 * Description   :
 *
 * Events to MHSI   1) MHC_API_EVENT_MODULE_VERSION_CHANGED + new version
 *                  2) MHC_API_EVENT_MODULE_MONITOR_ENABLE_STATUS + status
 *                  3) MHC_API_EVENT_MODULE_MONITOR_DISABLE_STATUS + status
 *
 * Return status   1) MHC_API_STATUS_OK
 *                 2) MHC_API_STATUS_NOT_OK
 *                 3) MHC_API_STATUS_MHC_NOT_INITIALIZED
 *                 4) MHC_API_STATUS_INVALID_PARAMETER
 *                 5) MHC_API_STATUS_INVALID_HANDLE
 *                 6) MHC_API_STATUS_INVALID_STATE
 *
 *****************************************************************************/
MHC_API_STATUS MHC_API_MODULE_MonitorModuleEx(
                      MHC_API_HANDLE           module_handle,
                      MHC_API_MODULE_MONITOR   monitor_type,
                      uint8_t *                update_file_path)
{
    MHC_API_STATUS    mhc_status = MHC_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_MODULE_MonitorModuleEx");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("module_handle:[0x%x], update_file_path:[%s], monitor_type:[%d]",
                        module_handle, update_file_path, monitor_type));

    /* Check if the expected number of updates have already been given.*/
    /* return with MHC_API_STATUS_NOT_OK after monitoring is done once */
    SDLM_LOG_INFO(("Expected number of updates already sent"));
    mhc_status = MHC_API_STATUS_NOT_OK;
    SDLM_LOG_FN_EXIT(mhc_status);

    return(mhc_status);
}


MHC_API_STATUS MHC_API_ACNM_GetModuleCount (
                    MHC_API_HANDLE  session_handle,
                    uint16_t *      module_count )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    SDLM_DECLARE_FUNCTION("MHC_API_ACNM_GetModuleCount");

    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("session_handle : 0x%08X ",session_handle));
    /* Check if parameter is null */
    if (NULL == module_count)
    {
        return_status = MHC_API_STATUS_INVALID_PARAMETER;
        SDLM_LOG_ERROR(("sc_count is NULL"));
    }
    *module_count = 3;
    return_status = MHC_API_STATUS_OK;
    SDLM_LOG_FN_EXIT(return_status);
    return (return_status);
}


MHC_API_STATUS MHC_API_ACNM_GetModuleInfoByIndex (
                    MHC_API_HANDLE                session_handle,
                    uint16_t                      module_start_index,
                    uint16_t                      module_info_count,
                    MHC_API_NM_MODULE_INFO *      module_info,
                    uint16_t *                    total_module_info)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;
    char *module_names[]= {"keyapp.zip","SampleLibPid.zip", "pait.xml"};
    SDLM_DECLARE_FUNCTION("MHC_API_ACNM_GetModuleInfoByIndex");

    SDLM_LOG_FN_ENTRY();

    SDLM_LOG_INFO(("session_handle: 0x%08X module_count: %u module_start_index: %u",
                    session_handle,
                    module_info_count,
                    module_start_index));

    /* Check if parameter is null */
    if ( (0 == module_info_count) || (NULL == module_info) )
    {
        return_status = MHC_API_STATUS_INVALID_PARAMETER;
        SDLM_LOG_ERROR(("module_count is NULL"));
    }
    for (; module_start_index < module_info_count; module_start_index++)
    {
        module_info[module_start_index].module_id = module_start_index;
        module_info[module_start_index].name_length = strlen(module_names[module_start_index]);
        strncpy(module_info[module_start_index].name, module_names[module_start_index], module_info[module_start_index].name_length );
        module_info[module_start_index].section_period_in_ms = 9360 ;
        if(strstr(module_names[module_start_index], "pait") != NULL)
        {
         module_info[module_start_index].size.lsb = 3842 ;
        }
        else
        {
            module_info[module_start_index].size.lsb= 256 ;
        }
        module_info[module_start_index].size.msb= 0 ;

    }
    *total_module_info= module_start_index;
    return_status = MHC_API_STATUS_OK;

    SDLM_LOG_FN_EXIT(return_status);
    return (return_status);
}


void MHC_MOCK_SendApplicationContainerEvent()
{
    MHC_API_STATUS                  mhc_status = MHC_API_STATUS_OK;

    SDLM_DECLARE_FUNCTION("MHC_MOCK_SendApplicationContainerEvent");
    g_mock_mhc_client_listener(0, MHC_API_HANDLE_TYPE_SESSION, 0x02, MHC_API_EVENT_SESSION_AC_ACQUIRED, &mhc_status);
    sleep(5);
}


void MHC_MOCK_SendApplicationFoundEvent()
{
    MHC_API_APPLICATION_INFO payload= {0};
    uint16_t length = 0;

    SDLM_DECLARE_FUNCTION("MHC_MOCK_SendApplicationFoundEvent");
    memset(&payload, 0 , sizeof(payload));

    payload.app_pid = 1070;
    payload.app_id = 1;
    length =  strlen("sdlm_app_container");

    strncpy(payload.app_name,"sdlm_app_container",length);
    payload.app_name[length] = '\0';

    g_mock_mhc_client_listener(0, MHC_API_HANDLE_TYPE_CLIENT, 0x02, MHC_API_EVENT_CLIENT_APPLICATION_FOUND, &payload);
    sleep(2);

}

void MHC_MOCK_SendModuleVersionChangedEvent()
{
    SDLM_MHC_PAYLOAD_INFO payload= {0};

    SDLM_DECLARE_FUNCTION("MHC_MOCK_ModuleVersionChanged");
    memset(&payload, 0 , sizeof(payload));

    g_mock_mhc_client_listener(0, MHC_API_HANDLE_TYPE_MODULE, 0x03, MHC_API_EVENT_MODULE_VERSION_CHANGED, &payload);
    sleep(5);

}


void MHC_MOCK_SendSDLMStartEvent()
{
    SDLM_INT_STATUS     sdlm_status = SDLM_INT_STATUS_OK;
    XCONNECTION    sdlm_current_xconnection    = XCONNECTION_INVALID +1;

    SDLM_DECLARE_FUNCTION("MHC_MOCK_SendSDLMStartEvent");

    /* Post the Start event to SDLM Task */
    sdlm_status = SDLM_PostEventToSDLMTask(
                     SDLM_CC_EV_REQUEST_START,
                     &sdlm_current_xconnection,
                     sizeof(XCONNECTION));
    sleep(2);
}


void MOCK_MHC_UpdateClientListener(MHC_API_CLIENT_LISTENER listener)
{
    SDLM_DECLARE_FUNCTION("MOCK_MHC_UpdateClientListener");
    SDLM_LOG_FN_ENTRY();

    g_mock_mhc_client_listener = listener;

    SDLM_LOG_FN_EXIT(0U);
}

MHC_API_STATUS MHC_API_MODULE_MonitorModuleVersion (
                    MHC_API_HANDLE              session_handle,
                    MHC_API_HANDLE              module_handle,
                    uint8_t *                   module_name,
                    MHC_API_MODULE_MONITOR_MODE monitor_mode,
                    bool                        using_app_container,
                    uint8_t *                   monitor_storage_location )
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_MODULE_MonitorModuleVersion");

    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("MHC_API_MODULE_MonitorModuleVersion with mod_name[%s] mode[%d] ac_used[%d] loc[%s] ",
        module_name, monitor_mode, using_app_container, monitor_storage_location));

    return_status = MHC_API_STATUS_OK;

    SDLM_LOG_FN_EXIT(return_status);
    return (return_status);

}

MHC_API_STATUS MHC_API_MODULE_GetDownloadProgressInfo( MHC_API_HANDLE  module_handle,
                                                       MHC_API_MODULE_DOWNLOAD_PROGRESS_INFO * module_progress_info)
{
    MHC_API_STATUS          return_status = MHC_API_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("MHC_API_MODULE_GetDownloadProgressInfo");
    SDLM_LOG_FN_ENTRY();

    return_status = MHC_API_STATUS_OK;

    SDLM_LOG_FN_EXIT(return_status);
    return (return_status);
 }

