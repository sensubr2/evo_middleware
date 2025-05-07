/* General Includes */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes */
#include "apimhsi.h"
#include "apimhc.h"
#include "bfs.h"

/* Intermodule Includes */
#include "mhsi_log.h"
#include "mhsi_test_mhc_internal.h"
//#include "mhsi_test_internal.h" /* BB: testing commented while moving to latest baseline */

#if 1 /* BB: testing commented for new mock */
MHC_API_STATUS MHC_API_Init( MHC_API_TAG data )
{
    MHC_API_STATUS status = MHC_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHC_API_Init");
    MHSI_LOG_FN_ENTRY();

    status = MOCK_MHC_Initialise();

    status = Create_MOCK_MHC_Task();

    MHSI_LOG_FN_EXIT(status);

   return(status);
}

MHC_API_STATUS MHC_API_CLIENT_CreateClient (
                      MHC_API_CLIENT_INFO * client_info,
                      MHC_API_HANDLE *      client_handle )
{
    MHC_API_STATUS     return_status = MHC_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHC_API_CLIENT_CreateClient");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("client_info 0x%X client_handle 0x%X",
                    client_info,
                    client_handle));

    MHC_UpdateClientListener(client_info->listener);

    MHSI_LOG_INFO1((" - MHC_API_EVENT_CLIENT_APPLICATION_FOUND"));

    return_status = PostEventToMockMHCTask(
                                MHC_API_EVENT_CLIENT_APPLICATION_FOUND,
                                NULL,
                                0U);

    return (return_status);
}


MHC_API_STATUS MHC_API_SESSION_CreateSession (
                      MHC_API_HANDLE            client_handle,
                      MHC_API_HANDLE *          session_handle,
                      MHC_API_SESSION_INFO *    session_info )
{
    MHC_API_STATUS                status = MHC_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHC_API_SESSION_CreateSession");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1((" - MHC_API_EVENT_SESSION_AC_ACQUIRED"));

    status = PostEventToMockMHCTask(
                                MHC_API_EVENT_SESSION_AC_ACQUIRED,
                                NULL,
                                0U);

    MHSI_LOG_INFO1((" Post status 0x%X\n",status));

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


MHC_API_STATUS MHC_API_SESSION_DestroySession (
                      MHC_API_HANDLE session_handle )
{
    MHC_API_STATUS                status = MHC_API_STATUS_OK;
    MHC_API_STATUS                 mhc_status;

    MHSI_DECLARE_FUNCTION("MHC_API_SESSION_DestroySession");
    MHSI_LOG_FN_ENTRY();

    status = PostEventToMockMHCTask(
                                MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS,
                                NULL,
                                0U);

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


MHC_API_STATUS MHC_API_ACNM_OpenModuleByName(
                MHC_API_HANDLE              session_handle,
                MHC_API_HANDLE *            module_handle,
                UBYTE *                     module_name,
                MHC_API_MODULE_STORAGE_TYPE storage_type,
                MHC_API_TAG                 storage_data)
{
    MHC_API_STATUS                status = MHC_API_STATUS_NOT_OK;
    uint32_t                       in_file_handle = 0;
    uint32_t                       file_index;
    MHC_API_MODULE_ACQUIRE_DATA     acquire_payload;

    MHSI_DECLARE_FUNCTION("MHC_API_ACNM_OpenModuleByName");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("MHC_API_ACNM_OpenModuleByName file_name %s storage_filename %s ",
                    module_name,
                     (int8_t *)storage_data));

    status = MOCK_MHC_GetFileDetailsBasedOnModuleName(
                        module_name,
                        &in_file_handle,
                        &file_index);

    if(status == MHC_API_STATUS_OK)
    {
        strcpy(acquire_payload.file_name,module_name);
        strcpy(acquire_payload.storage_filename,(int8_t *)storage_data);
        acquire_payload.file_index = file_index;

        printf("Postin event MHC_API_EVENT_MODULE_ACQUIRE_INT %s\n",module_name);
        status = PostEventToMockMHCTask(
                            MHC_API_EVENT_MODULE_ACQUIRE_INT,
                            &acquire_payload,
                            sizeof(acquire_payload));
        if(status == MHC_API_STATUS_OK)
        {
            *module_handle = MHC_GetFileHandleBasedOnIndex(file_index);
             printf("Return Handle %d\n", *module_handle);
        }
        else
        {
            printf("Postin event MHC_API_EVENT_MODULE_ACQUIRE_INT failed for %s\n",acquire_payload.file_name);
        }
    }
    else
    {
        MHSI_LOG_INFO1(("MHC_API_ACNM_OpenModuleByName file_handle MHC Open Module by name Failed"));
        /*
         * Simualtion for MHC Open Module by name Failed is to remove the
         * file from the list and once the notification is sent to client,
         * the same file is added back in the list
         */
        MHC_SetAlarmForFileToBeAdded();
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

MHC_API_STATUS MHC_API_MODULE_DeleteModule(
                      MHC_API_HANDLE     module_handle)
{
    MHC_API_STATUS           status = MHC_API_STATUS_OK;
    MHC_API_DELETE_MOD_DATA  payload;
    uint32_t                 file_index = 0;
    int8_t                   file_name[64];
    bool                     is_alarm_set;
    uint32_t                 alarm_handle;

    MHSI_DECLARE_FUNCTION("MHC_API_MODULE_DeleteModule");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("delete module file_handle 0x%X", module_handle));

    status = MOCK_MHC_GetFileDetailsBasedOnModuleHandle(
                                                module_handle,
                                                file_name,
                                                &file_index);

    if(status == MHC_API_STATUS_OK)
    {
        status = MHC_GetAlarmDetailsBasedOnIndex(
                                                 file_index,
                                                 &is_alarm_set,
                                                 &alarm_handle);

        if((status == MHC_API_STATUS_OK) &&
           (is_alarm_set == true))
        {
            status = MHC_CancelAlarm(alarm_handle);
            if(status == MHC_API_STATUS_OK)
            {
                status = MHC_SetAlarmDetailsBasedOnIndex(file_index,false);
            }
        }
        payload.status = MHC_API_STATUS_OK;
        payload.handle = MHC_GetFileHandleBasedOnIndex(file_index);

        status = PostEventToMockMHCTask(
                        MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS,
                        &payload,
                        sizeof(MHC_API_DELETE_MOD_DATA));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

MHC_API_STATUS MHC_API_SESSION_SuspendSession (
                      MHC_API_HANDLE session_handle )
{
    MHC_API_STATUS                status = MHC_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_Suspend");
    MHSI_LOG_FN_ENTRY();

    status = PostEventToMockMHCTask(
                                MHC_API_EVENT_SESSION_SUSPENDED,
                                NULL,
                                0U);

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

MHC_API_STATUS MHC_API_SESSION_AssignConnection (
                      MHC_API_HANDLE            session_handle,
                      MHC_API_MEDIA_CONNECTION  media_connection )
{
    MHC_API_STATUS                status = MHC_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHC_API_SESSION_AssignConnection");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("media_connection hMC=0x%X", media_connection));

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

MHC_API_STATUS MHC_API_SESSION_ResumeSession (
                      MHC_API_HANDLE session_handle )
{
    MHC_API_STATUS                status = MHC_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_MHCH_Resume");
    MHSI_LOG_FN_ENTRY();

    status = PostEventToMockMHCTask(
                                MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS,
                                NULL,
                                0U);

   MHSI_LOG_FN_EXIT(status);

    return (status);
}

MHC_API_STATUS MHC_API_CLIENT_DestroyClient (
                      MHC_API_HANDLE client_handle )
{
	return (MHC_API_STATUS_NOT_OK);
}

MHC_API_STATUS MHC_API_MODULE_CloseModule (
                      MHC_API_HANDLE     module_handle )
{
    MHC_API_STATUS             status = MHC_API_STATUS_OK;

    return (status);

}

MHC_API_STATUS MHC_API_Term ( MHC_API_TAG data )
{
    MHC_API_STATUS  return_status = MHC_API_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHC_API_Term");
    MHSI_LOG_FN_ENTRY();
#if 0 /* BB: testing commented time being, need to have proper implementation */
    /* Do-while to check parameters and break */
    do
    {
        if (!MHC_IS_MHC_INITIATED)
        {
            return_status = MHC_API_STATUS_MHC_NOT_INITIALIZED;
            break;
        }

        /* Parameter validation done */
        return_status = MOCK_MHC_Term (data);

    } while (false);
#endif
    MHSI_LOG_FN_EXIT(return_status);
    return return_status;
}

#endif

MHC_API_STATUS MHC_API_MODULE_MonitorModule (
                      MHC_API_HANDLE    module_handle,
                      bool           monitor_module,
                      uint8_t *           update_file_path)
{
    MHC_API_STATUS                  status = MHC_API_STATUS_NOT_OK;
    MHC_API_MODULE_ACQUIRE_DATA     acquire_payload;
    int8_t                          filename[64];
    uint32_t                        file_index;


    return (status);
}

