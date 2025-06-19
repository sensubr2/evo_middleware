/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  MHC Listner                                         *
*  File Name           :  dlmhc.c                                             *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  MHC                                                 *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#include <string.h>

/* Dynamic Lite Includes */
#include "dltypes.h"
#include "dlutil.h"
#include "dlevent.h"
#include "dlmhc.h"
#include "dltask.h"
#include "dllog.h"

#include "ucos.h"

/* Core */
#include "xtv1_037.h"
#include "device.h"
#include "apirtc.h"
#include "rtc.h"

#include "apisvm.h"
#include "apimhc.h"

#if (defined _DEBUG || defined WIN32)
    #define DL_DBG(params)  DL_DLMHC_DBG(params)
#else
    #define DL_DBG(params)
#endif
/*------------------------ Static Variables ----------------------*/

/* Client Info of all the client */
static DL_MHC_CLIENT_INFO f_dl_mhc_client_info[DL_MAX_APP_CLIENT];

/* Application client Info */
static DL_AD_MHC_CLIENT_INFO f_client_info[DL_MODULE_TYPE_MAX];

/* Client index for how many clients are created with MHC */
static UBYTE f_client_index = 0;

/*------------------------ Static Declarations ----------------------*/

/* Callback Function for MHC Notifications */
static void Mhclistner(ULONG client_id, MHC_API_HANDLE_TYPE handle_type,
                        MHC_API_HANDLE file_handle, MHC_API_EVENT event,
                        MHC_API_TAG payload);

/* Function to handle Client Notifications */
static void ClientListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload);

/* Function to handle Session Notifications */
static void SessionListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload);

/* Function to handle Module Notifications */
static void ModuleListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload);

/* Function to MHC client */
static DL_STATUS CreateClient(_in_ UBYTE *app_name,_out_ ULONG *client_id);

static DL_STATUS CreateSession(_in_ ULONG client_id, _in_ UBYTE app_id,
                _in_ USHORT root_pid,_in_ USHORT max_open_files);

static DL_STATUS ResumeSession(_in_ ULONG client_id);

static DL_STATUS AcquireModule(_in_ ULONG client_id, _in_ UBYTE *module_name,
                _in_ DL_MHC_MODULE_STORAGE_TYPE storage_type, _in_ void *storage_data,
                _out_ ULONG *module_handle);

static DL_STATUS DeleteModule(_in_ ULONG client_id, _in_ ULONG module_handle);

static DL_STATUS GetModuleCount(_in_ ULONG client_id, _out_ USHORT *module_count);

static DL_STATUS GetModuleInfo(_in_ ULONG client_id,
                            _in_ USHORT module_start_index,
                            _in_ USHORT module_info_count,
                            _out_ USHORT *total_module_info_count,
                            _out_ DL_MHC_MODULE_INFO *dl_mhc_module_info);

/* Function to know control module version has changed or not */
static BOOLEAN IsControlModuleUpdated(DL_CONTROL_MODULE *current_module);

static ULONG getModuleType(ULONG client_id);

static DL_STATUS ActionCreateDLClientCallback(TAG param);

static STATUS ActionResumeSessionCallback(TAG param);

/*------------------------ Function Definations ----------------------*/

void DLMHC_Init(void)
{
    UBYTE client_index = 0;

    DL_ENTRY_DBG(("DLMHC_Init"));
    for (client_index = 0; client_index < DL_MAX_APP_CLIENT; client_index++)
    {
        f_dl_mhc_client_info[client_index].session_state = DL_MHC_SESSION_STATE_NOT_INIT;
        f_dl_mhc_client_info[client_index].app_info.media_connection = DL_MHC_ILLIGAL_MEDIA_CONN;
    }

    f_client_info[DL_MODULE_TYPE_CONTROL].client_id = DL_MAX_APP_CLIENT;
    f_client_info[DL_MODULE_TYPE_RESOURCE].client_id= DL_MAX_APP_CLIENT;

    DL_EXIT_DBG(("DLMHC_Init"));
}

void DLMHC_SetAdMHCAppInfo(void *info)
{
    DL_MODULE_TYPE type = DL_MODULE_TYPE_CONTROL;
    DL_MHC_APP_INFO *mhc_info = (DL_MHC_APP_INFO*)info;

    for( ;type < DL_MODULE_TYPE_MAX; type++)
    {
        strncpy((char *)f_client_info[type].app_info.app_name,
        (char *)mhc_info[type].app_name, DL_MAX_APP_NAME_LENGTH);
        f_client_info[type].app_info.app_id         = mhc_info[type].app_id;
        f_client_info[type].app_info.app_root_pid   = mhc_info[type].app_root_pid;
        f_client_info[type].app_info.max_open_files = mhc_info[type].max_open_files;

        if(type == DL_MODULE_TYPE_CONTROL)
        {
            f_client_info[type].app_info.max_open_files = DL_CONTROL_MODULE_TYPE_MAX;
        }
        else if((type == DL_MODULE_TYPE_RESOURCE) && (mhc_info[type].max_open_files > DL_MAX_MODULE_ACQUIRE))
        {
            f_client_info[type].app_info.max_open_files = DL_MAX_MODULE_ACQUIRE;
        }
        DL_DBG(("AppId =[%d], app_root_pid=[%d], max_open_files=[%d], app_name =[%s] \n",
            f_client_info[type].app_info.app_id,f_client_info[type].app_info.app_root_pid,f_client_info[type].app_info.max_open_files,f_client_info[type].app_info.app_name));
    }

}

UBYTE DLMHC_GetMaxOpenFile(DL_MODULE_TYPE module_type)
{
    return f_client_info[module_type].app_info.max_open_files;
}

DL_STATUS DLMHC_CreateClient(DL_MODULE_TYPE module_type)
{
    DL_STATUS status = DL_OK;
    DL_ENTRY_DBG(("DLMHC_CreateClient"));

    DLTASK_SendSelfEvent(DL_EV_CREATE_CLIENT, &module_type, sizeof(DL_MODULE_TYPE));

    DL_EXIT_DBG(("DLMHC_CreateClient"));
    return status;
}

DL_STATUS ActionCreateClient(DL_MODULE_TYPE module_type)
{
    DL_STATUS status = DL_ERROR;
    ULONG xconn = 0;
    ULONG delay = 2;
    ULONG dl_timer_id = INVALID_TIMER_ID;

    DL_ENTRY_DBG(("ActionCreateClient"));

    if(module_type == DL_MODULE_TYPE_RESOURCE)
    {
        if(f_client_info[DL_MODULE_TYPE_RESOURCE].client_id < DL_MAX_APP_CLIENT)
        {
            status = DLMHC_DestroyClient(DL_MODULE_TYPE_RESOURCE);
        }
    }

    status = DLUTIL_GetCurrentDecoderXconn(&xconn);

    if(status == DL_OK)
    {
        /* Create client with MHC */
        status = CreateClient(f_client_info[module_type].app_info.app_name,
                                    &f_client_info[module_type].client_id);

        DL_DBG(("ActionCreateClient :: CreateClient Client app name[%s] client_id [0x%x] status [0x%x]",
                                    f_client_info[module_type].app_info.app_name,
                                    f_client_info[module_type].client_id,status));

        if(status == DL_OK)
        {
            f_dl_mhc_client_info[f_client_info[module_type].client_id].app_info.media_connection = xconn;
            status = CreateSession(f_client_info[module_type].client_id,
                                    f_client_info[module_type].app_info.app_id,
                                    f_client_info[module_type].app_info.app_root_pid,
                                    f_client_info[module_type].app_info.max_open_files);

            DL_DBG(("ActionCreateClient :: CreateSession app_id[0x%x] app_root_pid [0x%x] max_open_files [0x%x] status[0x%x]",
                                    f_client_info[module_type].app_info.app_id,
                                    f_client_info[module_type].app_info.app_root_pid,
                                    f_client_info[module_type].app_info.max_open_files,status));
        }
    }
    else
    {
        status = DLUTIL_StartTimer(delay, &dl_timer_id, &ActionCreateDLClientCallback,(TAG)module_type);
    }

    DL_EXIT_DBG(("ActionCreateClient"));
    return status;
}

DL_STATUS DLMHC_AcquireControlModule(DL_CONTROL_MODULE *current_module)
{
    DL_STATUS status = DL_ERROR;
    DL_MHC_CLIENT_MEMORY client_memory = {0};

    /* If version of Control module is modified then only acquire control module */
    if (IsControlModuleUpdated(current_module) == TRUE)
    {
         /* Allocate memory for module data, memory will be freed after creating database */
         status = DLUTIL_Malloc(current_module->module_size, (void **)&current_module->module_data);
         if (status == DL_OK)
         {
             client_memory.memory_size = current_module->module_size;
             client_memory.memory = current_module->module_data;
             status = AcquireModule(f_client_info[DL_MODULE_TYPE_CONTROL].client_id,
                                                 current_module->module_name,
                                                 DL_MHC_MODULE_STORAGE_TYPE_CLIENT_MEMORY,
                                                 (void*)&client_memory,
                                                  &current_module->module_handle);
         }
         else
         {
             DL_FATAL_DBG(("AcquireControlModules, DLUTIL_Malloc Failed for size = [%x]", current_module->module_size));
         }
    }
    else
    {
        status = DL_STATUS_CONTINUE;
        DL_DBG(("AcquireControlModules : Version not changed"));
    }

    DL_DBG(("AcquireControlModules : status = [%d]",status));
    return status;
}

DL_STATUS DLMHC_AcquireResourcesModule(DL_RESOURCE_MODULE *current_module, UBYTE *module_name)
{
    return AcquireModule(f_client_info[DL_MODULE_TYPE_RESOURCE].client_id,
                                      module_name,
#ifdef FEATURE_TMPFS_SUPPORT
                                      DL_MHC_MODULE_STORAGE_TYPE_POSIX,
#else
                                      DL_MHC_MODULE_STORAGE_TYPE_BFS,
#endif /* FEATURE_TMPFS_SUPPORT */
                                      current_module->storage_path,
                                      &current_module->module_handle);
}

DL_STATUS DLMHC_DeleteModule(ULONG module_handle, DL_MODULE_TYPE module_type)
{
    return DeleteModule(f_client_info[module_type].client_id, module_handle);
}

DL_STATUS DLMHC_DestroyClient(_in_ UBYTE module_type)
{
    DL_STATUS status = DL_ERROR;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    ULONG client_id = f_client_info[module_type].client_id;

    DL_ENTRY_DBG(("DLMHC_DestroyClient"));

    if (client_id < DL_MAX_APP_CLIENT)
    {
        mhc_status = MHC_API_CLIENT_DestroyClient(f_dl_mhc_client_info[client_id].client_handle);
        DL_DBG(("DLMHC_DestroyClient : MHC_API_CLIENT_DestroyClient mhc_status = [0x%x]",mhc_status));
        if(mhc_status == MHC_API_STATUS_OK)
        {
            f_client_info[DL_MODULE_TYPE_RESOURCE].client_id = DL_MAX_APP_CLIENT;
            f_client_index--;
            status = DL_OK;
        }
    }
    else
    {
        DL_ERROR_DBG(("DLMHC_DestroyClient : Invalid Client ID"));
    }
    DL_DBG(("DLMHC_DestroyClient : status = [%d]",status));

    DL_EXIT_DBG(("DLMHC_DestroyClient"));
    return status;
}

DL_STATUS DLMHC_HandleClientACFound(ULONG event, void *payload)
{
    DL_STATUS status = DL_ERROR;
    DL_PAYLOAD_MHC_CLIENT *client_payload = (DL_PAYLOAD_MHC_CLIENT *)payload;

    DL_DBG(("HandleMHCClientACFound, event = [%x]",event));
    if(client_payload != NULL)
    {
        DL_DBG(("HandleMHCClientACFound : client_id = [%x]",client_payload->client_id));
        /* Resume session with MHC on getting Client AC found notification */
        status = ResumeSession(client_payload->client_id);
    }
    else
    {
        DL_ERROR_DBG(("HandleMHCClientACFound : payload is NULL"));
    }

    DL_DBG(("HandleMHCClientACFound, status = [%d]",status));
    return status;
}

DL_STATUS DLMHC_HandleMHCSessionACAcquire(ULONG event, void *payload)
{
    DL_STATUS status = DL_OK;
    DL_PAYLOAD_MHC_SESSION *session_payload = (DL_PAYLOAD_MHC_SESSION*)payload;
    DL_PAYLOAD_ACQUISITION_INIT acquisition_init_payload = {0};

    DL_DBG(("DLMHC_HandleMHCSessionACAcquire, event = [0x%x]",event));
    if(session_payload != NULL)
    {
        DL_DBG(("DLMHC_HandleMHCSessionACAcquire : request_status [%d] client_id = [0x%x]",
                                session_payload->request_status,session_payload->client_id));
        acquisition_init_payload.module_type = getModuleType(session_payload->client_id);
        acquisition_init_payload.request_status = session_payload->request_status;
        DLTASK_SendSelfEvent(DL_EV_ACQUISITION_INIT, &acquisition_init_payload, sizeof(DL_PAYLOAD_ACQUISITION_INIT));
    }
    DL_DBG(("DLMHC_HandleMHCSessionACAcquire, status = [%d]",status));
    return status;
}

DL_STATUS DLMHC_HandleSessionSuspend(ULONG event, void *payload)
{
    DL_STATUS status = DL_ERROR;
    DL_PAYLOAD_MHC_SESSION *session_payload = (DL_PAYLOAD_MHC_SESSION*)payload;

    DL_DBG(("HandleMHCSessionSuspend, event = [%x]",event));
    if(session_payload != NULL)
    {
        DL_DBG(("HandleMHCSessionSuspend : client_id = [0x%x]",session_payload->client_id));
        /* Resume session on getting session suspend notification */
        status = ResumeSession(session_payload->client_id);
    }
    DL_DBG(("HandleMHCSessionSuspend, status = [%d]",status));
    return status;
}

/*------------------------ Static Function -----------------------------*/
static void Mhclistner(ULONG client_id, MHC_API_HANDLE_TYPE handle_type,
                     MHC_API_HANDLE file_handle, MHC_API_EVENT event,
                     MHC_API_TAG payload)
{
    switch(handle_type)
    {
        case MHC_API_HANDLE_TYPE_CLIENT:
            ClientListner(client_id, file_handle, event, payload);
            break;

        case MHC_API_HANDLE_TYPE_SESSION:
            SessionListner(client_id, file_handle, event, payload);
            break;

        case MHC_API_HANDLE_TYPE_MODULE:
            ModuleListner(client_id, file_handle, event, payload);
            break;

        default:
            DL_ERROR_DBG(("Mhclistner: Invalid Handle type"));
            break;
    }
}

static void ClientListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload)
{
    DL_PAYLOAD_MHC_CLIENT client_event_payload = {0};
    MHC_API_APPLICATION_INFO *app_info = (MHC_API_APPLICATION_INFO*)payload;

    client_event_payload.client_id = client_id;
    DL_DBG(("clientListner : Event [0x%x] client_id [0x%x]",event,client_id));
    switch(event)
    {
        case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
            if (app_info != NULL)
            {
                DL_DBG(("clientListner : MHC_API_EVENT_CLIENT_APPLICATION_FOUND media_connection[0x%x]",app_info->media_connection));
                f_dl_mhc_client_info[client_id].app_info.media_connection = app_info->media_connection;
                client_event_payload.request_status = TRUE;
                DLTASK_SendSelfEvent(DL_EV_MHC_CLIENT_AC_FOUND, &client_event_payload,sizeof(DL_PAYLOAD_MHC_CLIENT));
            }
            break;

        case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
            if (app_info != NULL)
            {
                DL_DBG(("clientListner : MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND media_connection[0x%x]",app_info->media_connection));
                f_dl_mhc_client_info[client_id].app_info.media_connection = app_info->media_connection;
                client_event_payload.request_status = FALSE;
                DLTASK_SendSelfEvent(DL_EV_MHC_CLIENT_AC_FOUND, &client_event_payload,sizeof(DL_PAYLOAD_MHC_CLIENT));
            }
            break;

        case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
            DL_DBG(("clientListner : MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS"));
            break;

        default:
            DL_DBG(("clientListner : Event not Handled %x",event));
            break;
    }
}

static void SessionListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload)
{
    DL_PAYLOAD_MHC_SESSION session_event_payload = {0};

    session_event_payload.client_id = client_id;
    session_event_payload.request_status = TRUE;
    switch(event)
    {
        case MHC_API_EVENT_SESSION_AC_ACQUIRED:
            /* Set the session state to Running once application container is acquired */
            DL_DBG(("SessionListner : MHC_API_EVENT_SESSION_AC_ACQUIRED AC Version[0x%x]",*((UBYTE*)payload)));
            f_dl_mhc_client_info[client_id].session_state = DL_MHC_SESSION_STATE_RUNNING;
            DLTASK_SendSelfEvent(DL_EV_MHC_SESSION_AC_ACQUIRED, &session_event_payload,
                                                  sizeof(DL_PAYLOAD_MHC_SESSION));
            break;

        case MHC_API_EVENT_SESSION_SUSPENDED:
        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
            DL_DBG(("SessionListner : session suspend event[0x%x] mhc_statrs[0x%x]",event,(MHC_API_STATUS)payload));
            f_dl_mhc_client_info[client_id].session_state = DL_MHC_SESSION_STATE_SUSPEND;
            f_dl_mhc_client_info[client_id].app_info.media_connection = DL_MHC_ILLIGAL_MEDIA_CONN;
            DLTASK_SendSelfEvent(DL_EV_MHC_SESSION_SUSPEND, &session_event_payload,
                                                  sizeof(DL_PAYLOAD_MHC_SESSION));
            break;

        case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
            DL_DBG(("SessionListner : MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS mhc_status[0x%x]",(MHC_API_STATUS)payload));
            if ((MHC_API_STATUS)payload == MHC_API_STATUS_OK)
            {
                f_dl_mhc_client_info[client_id].session_state = DL_MHC_SESSION_STATE_RUNNING;
            }
            else
            {
                /* Set the session state to Suspended if resume session fails */
                f_dl_mhc_client_info[client_id].session_state = DL_MHC_SESSION_STATE_SUSPEND;
                f_dl_mhc_client_info[client_id].app_info.media_connection = DL_MHC_ILLIGAL_MEDIA_CONN;
                DLTASK_SendSelfEvent(DL_EV_MHC_SESSION_SUSPEND, &session_event_payload,
                                                      sizeof(DL_PAYLOAD_MHC_SESSION));
            }
            break;

        case MHC_API_EVENT_SESSION_AC_VERSION_CHANGED:
            DL_DBG(("SessionListner : MHC_API_EVENT_SESSION_AC_VERSION_CHANGED AC Version[0x%x]",*((UBYTE*)payload)));
            if(getModuleType(client_id)== DL_MODULE_TYPE_CONTROL)
            {
                    DLTASK_SendSelfEvent(DL_EV_VERSION_CHANGED, &session_event_payload,
                                                          sizeof(DL_PAYLOAD_MHC_SESSION));
            }
            else
            {
                DL_DBG(("SessionListner : Resource Module application verion change monitoring is not required for DL.. hence not posting the event"));
            }
            break;

        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
            DL_DBG(("SessionListner : MHC_API_EVENT_SESSION_AC_TIMED_OUT"));
            session_event_payload.request_status = FALSE;
            /* Set the session state to Running once application container is acquired */
            f_dl_mhc_client_info[client_id].session_state = DL_MHC_SESSION_STATE_RUNNING;
            DLTASK_SendSelfEvent(DL_EV_MHC_SESSION_AC_ACQUIRED, &session_event_payload,
                                                  sizeof(DL_PAYLOAD_MHC_SESSION));
            break;

        default:
            DL_DBG(("SessionListner: Event not Handled %x",event));
            break;
    }
}

static void ModuleListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload)
{
    DL_PAYLOAD_MODULE module_payload= {0};

    module_payload.module_type = getModuleType(client_id);
    module_payload.handle = file_handle;
    switch(event)
    {
        case MHC_API_EVENT_MODULE_OPENED:
            if (payload != NULL)
            {
                module_payload.version = ((MHC_API_MODULE_DATA*)payload)->version;
                module_payload.size = ((MHC_API_MODULE_DATA*)payload)->data_length.lsb;
                module_payload.data = ((MHC_API_MODULE_DATA*)payload)->data;
                module_payload.request_status = TRUE;
                DLTASK_SendSelfEvent(DL_EV_MODULE_ACQUIRE, &module_payload,
                                                      sizeof(DL_PAYLOAD_MODULE));
            }
            break;

        case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
        case MHC_API_EVENT_MODULE_TIMED_OUT:
        case MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS:
            DL_DBG(("SessionListner : Module Not acquired event[0x%x] mhc_status[0x%x]",event,(MHC_API_STATUS)payload));
            module_payload.request_status= FALSE;
            DLTASK_SendSelfEvent(DL_EV_MODULE_ACQUIRE, &module_payload,
                                sizeof(DL_PAYLOAD_MODULE));
            break;

        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
            DL_DBG(("ModuleListner : MHC_API_EVENT_SESSION_AC_TIMED_OUT"));
            SessionListner(client_id,file_handle,event,payload);
            break;

        default:
            DL_DBG(("ModuleListner : Event not Handled"));
            break;
    }
}

static DL_STATUS CreateClient(_in_ UBYTE *app_name,_out_ ULONG *client_id)
{
    DL_STATUS status = DL_ERROR;
    MHC_API_TAG data = NULL;
    MHC_API_CLIENT_INFO client_info = {{0}};
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;

    DL_ENTRY_DBG(("CreateClient"));
    if((app_name == NULL) || (client_id == NULL))
    {
        DL_ERROR_DBG(("CreateClient : app_name = NULL or client_id = NULL"));
        return DL_ERROR;
    }
    if(f_client_index < DL_MAX_APP_CLIENT)
    {
        mhc_status = MHC_API_Init(data);
        DL_DBG(("CreateClient : MHC_API_Init mhc_status = [0x%x]",mhc_status));
        if ((mhc_status == MHC_API_STATUS_OK) || (mhc_status == MHC_API_STATUS_MHC_ALREADY_INITIALIZED))
        {
            strcpy((char*)client_info.app_name, (char*)app_name);
            client_info.listener = Mhclistner;
            client_info.user_context = f_client_index;
            mhc_status = MHC_API_CLIENT_CreateClient(&client_info,
                                    &(f_dl_mhc_client_info[f_client_index].client_handle));
            DL_DBG(("CreateClient : MHC_API_CLIENT_CreateClient mhc_status = [0x%x]",mhc_status));
            if (mhc_status == MHC_API_STATUS_OK)
            {
                *client_id = f_client_index++;
                strcpy((char*)f_dl_mhc_client_info[*client_id].app_info.app_name, (char*)app_name);
                f_dl_mhc_client_info[*client_id].session_state = DL_MHC_SESSION_STATE_NOT_INIT;
                f_dl_mhc_client_info[*client_id].app_info.media_connection = DL_MHC_ILLIGAL_MEDIA_CONN;
                status = DL_OK;
            }
            else
            {
                DL_ERROR_DBG(("CreateClient : MHC_API_CLIENT_CreateClient"
                                "returned Error"));
            }
        }
        else
        {
            DL_ERROR_DBG(("CreateClient : MHC_API_Init returned Error"));
        }
    }
    else
    {
        DL_ERROR_DBG(("CreateClient : Max clients created....f_client_index [0x%x]",f_client_index));
    }
    DL_DBG(("CreateClient : status = [%d]",status));
    DL_EXIT_DBG(("CreateClient"));
    return status;
}

static DL_STATUS CreateSession(_in_ ULONG client_id,  _in_ UBYTE app_id, _in_ USHORT root_pid,_in_ USHORT max_open_files)
{
    DL_STATUS                   status           = DL_ERROR;
    MHC_API_STATUS              mhc_status       = MHC_API_STATUS_NOT_OK;
    MHC_API_SESSION_INFO        session_info;
    MHC_API_SESSION_EXTRA_DATA  extra_data;
    BOOLEAN                     xconn_identified = FALSE;

    DL_ENTRY_DBG(("CreateSession"));
    if ((client_id < DL_MAX_APP_CLIENT) &&
        (f_dl_mhc_client_info[client_id].session_state == DL_MHC_SESSION_STATE_NOT_INIT))
    {
        session_info.app_id = app_id;
        session_info.app_pid = root_pid;
        session_info.media_connection = f_dl_mhc_client_info[client_id].app_info.media_connection;
        session_info.max_open_files = max_open_files;
        session_info.flags = MHC_API_SESSION_FLAG_ACQUIRE_AC;
        extra_data.data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
        session_info.extra_data_count = 1;
        extra_data.data = 0;
        session_info.extra_data = &extra_data;
        mhc_status = MHC_API_SESSION_CreateSession(f_dl_mhc_client_info[client_id].client_handle,
                        &f_dl_mhc_client_info[client_id].session_handle, &session_info);
        DL_DBG(("CreateSession : MHC_API_SESSION_CreateSession mhc_status = [0x%x]",mhc_status));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            f_dl_mhc_client_info[client_id].app_info.app_id = app_id;
            f_dl_mhc_client_info[client_id].app_info.root_pid = root_pid;
            /* Set the session state to Started */
            f_dl_mhc_client_info[client_id].session_state = DL_MHC_SESSION_STATE_STARTED;
            status = DL_OK;
        }
        else
        {
            DL_ERROR_DBG(("CreateSession : MHC_API_SESSION_CreateSession returned Error"));
        }
    }
    else
    {
        status = ResumeSession(client_id);
        DL_ERROR_DBG(("CreateSession : Session is already created"));
    }
    DL_DBG(("CreateSession : status = [%d]",status));
    DL_EXIT_DBG(("CreateSession"));
    return status;
}

static DL_STATUS ResumeSession(_in_ ULONG client_id)
{
    DL_STATUS       status           = DL_ERROR;
    MHC_API_STATUS  mhc_status       = MHC_API_STATUS_NOT_OK;
    ULONG delay = 2;
    ULONG dl_timer_id = INVALID_TIMER_ID;

    DL_ENTRY_DBG(("ResumeSession"));
    if ((client_id < DL_MAX_APP_CLIENT) &&
        ((f_dl_mhc_client_info[client_id].session_state == DL_MHC_SESSION_STATE_SUSPEND) ||
        (f_dl_mhc_client_info[client_id].app_info.media_connection == DL_MHC_ILLIGAL_MEDIA_CONN)))
    {
        /* Get the current Xconnection */
        status = DLUTIL_GetCurrentDecoderXconn((ULONG*)&f_dl_mhc_client_info[client_id].app_info.media_connection );
        if (status == DL_OK)
        {
            /* Assign current Xconnection to MHC */
            mhc_status = MHC_API_SESSION_AssignConnection(f_dl_mhc_client_info[client_id].session_handle,
                                                f_dl_mhc_client_info[client_id].app_info.media_connection);
            DL_DBG(("ResumeSession : MHC_API_SESSION_AssignConnection mhc_status = [0x%x]",mhc_status));
            if (mhc_status == MHC_API_STATUS_OK)
            {
                /* Resume session */
                mhc_status = MHC_API_SESSION_ResumeSession(f_dl_mhc_client_info[client_id].session_handle);
                DL_DBG(("TryToResumeSession : MHC_API_SESSION_ResumeSession mhc_status = [0x%x]",
                            mhc_status));
                if (mhc_status == MHC_API_STATUS_OK)
                {
                    /* Set the state to running if Resume session is success */
                    f_dl_mhc_client_info[client_id].session_state = DL_MHC_SESSION_STATE_RESUMING;
                }
                else
                {
                    status = DL_ERROR;
                    /* Set the media connection as Illegal if Resume session failed */
                    f_dl_mhc_client_info[client_id].app_info.media_connection = DL_MHC_ILLIGAL_MEDIA_CONN;
                    DL_ERROR_DBG(("ResumeSession : MHC_API_SESSION_ResumeSession returned Error"));
                }
            }
            else
            {
                status = DL_ERROR;
                /* Set the media connection as Illegal if Assign Xconnection fails */
                f_dl_mhc_client_info[client_id].app_info.media_connection = DL_MHC_ILLIGAL_MEDIA_CONN;
                DL_ERROR_DBG(("ResumeSession : MHC_API_SESSION_AssignConnection returned Error"));
            }
        }
        else
        {
            status = DLUTIL_StartTimer(delay, &dl_timer_id, &ActionResumeSessionCallback,(TAG)client_id);
        }
    }
    else
    {
        DL_ERROR_DBG(("ResumeSession : Session Already Running.. No need to Resume"));
    }
    DL_DBG(("ResumeSession : status = [%d]",status));
    DL_EXIT_DBG(("ResumeSession"));
    return status;
}

static DL_STATUS AcquireModule(_in_ ULONG client_id, _in_ UBYTE *module_name,
                _in_ DL_MHC_MODULE_STORAGE_TYPE storage_type, _in_ void *storage_data,
                _out_ ULONG *module_handle)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("DLMHC_AcquireModule"));
    if ((module_name == NULL) || (storage_data == NULL) || (module_handle == NULL) || (client_id >= DL_MAX_APP_CLIENT))
    {
        DL_ERROR_DBG(("DLMHC_AcquireModule : module_name = NULL or storage_data = NULL"
                    " or module_handle == NULL"));
        return DL_ERROR;
    }
    mhc_status = MHC_API_ACNM_OpenModuleByName(f_dl_mhc_client_info[client_id].session_handle,
                                       (MHC_API_HANDLE *)module_handle,
                                       module_name,
                                       storage_type,
                                       storage_data);
    DL_DBG(("DLMHC_AcquireFile : MHC_API_ACNM_OpenModuleByName mhc_status = [0x%x]",mhc_status));
    if (mhc_status == MHC_API_STATUS_OK)
    {
        status = DL_OK;
    }
    DL_DBG(("DLMHC_AcquireModule : status = [%d]",status));
    DL_EXIT_DBG(("DLMHC_AcquireModule"));
    return status;
}

static DL_STATUS DeleteModule(_in_ ULONG client_id, _in_ ULONG module_handle)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("DeleteModule"));

    if((client_id < DL_MAX_APP_CLIENT) && (module_handle != DL_INVALID_MODULE_HANDLE))
    {
        mhc_status = MHC_API_MODULE_DeleteModule(module_handle);
        DL_DBG(("DeleteModule : MHC_API_MODULE_DeleteModule mhc_status = [0x%x]",mhc_status));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            status = DL_OK;
        }
    }
    else
    {
        DL_ERROR_DBG(("DeleteModule : Invalid Params..."));
    }

    DL_DBG(("DeleteModule : status = [%d]", status));
    DL_EXIT_DBG(("DeleteModule"));
    return status;
}

static DL_STATUS GetModuleCount(_in_ ULONG client_id, _out_ USHORT *module_count)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    DL_STATUS status = DL_ERROR;

    DL_ENTRY_DBG(("GetModuleCount"));

    if((client_id < DL_MAX_APP_CLIENT) && (module_count != NULL))
    {
        mhc_status = MHC_API_ACNM_GetModuleCount(f_dl_mhc_client_info[client_id].session_handle,
                                                module_count);
        DL_DBG(("GetModuleCount : MHC_API_ACNM_GetModuleCount mhc_status = [0x%x]",mhc_status));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            status = DL_OK;
        }
    }
    else
    {
        DL_ERROR_DBG(("GetModuleCount : Invalid Params..."));
    }
    DL_DBG(("GetModuleCount : status = [%d]", status));
    DL_EXIT_DBG(("GetModuleCount"));
    return status;
}

static DL_STATUS GetModuleInfo(_in_ ULONG client_id,
                            _in_ USHORT module_start_index,
                            _in_ USHORT module_info_count,
                            _out_ USHORT *total_module_info_count,
                            _out_ DL_MHC_MODULE_INFO *dl_mhc_module_info)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    DL_STATUS status = DL_ERROR;
    MHC_API_NM_MODULE_INFO *module_info = NULL;
    USHORT module_index = 0;

    DL_ENTRY_DBG(("GetModuleInfo"));
    if ((total_module_info_count == NULL) || (dl_mhc_module_info == NULL) || (client_id >= DL_MAX_APP_CLIENT))
    {
        DL_ERROR_DBG(("GetModuleInfo : total_module_info_count = NULL "
                        "or dl_mhc_module_info = NULL"));
        return DL_ERROR;
    }
    status = DLUTIL_Malloc((module_info_count * sizeof(MHC_API_NM_MODULE_INFO)),
                            (void **)&module_info);
    if (status == DL_OK)
    {
        mhc_status = MHC_API_ACNM_GetModuleInfoByIndex(f_dl_mhc_client_info[client_id].session_handle,
                                module_start_index, module_info_count,
                                module_info, total_module_info_count);
        DL_DBG(("GetModuleInfo : MHC_API_ACNM_GetModuleInfoByIndex mhc_status = [0x%x]",
                    mhc_status));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            for (module_index = 0; module_index < *total_module_info_count; module_index++)
            {
                dl_mhc_module_info[module_index].version = module_info[module_index].version;
                dl_mhc_module_info[module_index].size = module_info[module_index].size.lsb;
                strcpy((char *)dl_mhc_module_info[module_index].module_name,
                            (char *)module_info[module_index].name);
            }
        }
        else
        {
            status = DL_ERROR;
        }
        DLUTIL_Free((void **)&module_info);
    }
    else
    {
        DL_FATAL_DBG(("GetModuleInfo : Malloc Failed for size = [%x]",
            module_info_count * sizeof(MHC_API_NM_MODULE_INFO)));
    }
    DL_DBG(("GetModuleInfo : status = [%d]", status));
    DL_EXIT_DBG(("GetModuleInfo"));
    return status;
}

static BOOLEAN IsControlModuleUpdated(DL_CONTROL_MODULE *current_module)
{
    DL_STATUS status = DL_ERROR;
    USHORT module_count = 0;
    USHORT total_module_info_count = 0;
    DL_MHC_MODULE_INFO *dl_mhc_module_info = NULL;
    BOOLEAN is_updated = FALSE;

    /* Get the total number of modules */
    status = GetModuleCount(f_client_info[DL_MODULE_TYPE_CONTROL].client_id, &module_count);

    if (status == DL_OK)
    {
        status = DLUTIL_Malloc((module_count * sizeof(DL_MHC_MODULE_INFO)),
                                        (void **)&dl_mhc_module_info);
        if (status == DL_OK)
        {
            /* Get the module info all the modules */
            status = GetModuleInfo(f_client_info[DL_MODULE_TYPE_CONTROL].client_id, 0, module_count,
                                &total_module_info_count, dl_mhc_module_info);
            if (status == DL_OK)
            {
                for (module_count = 0; module_count < total_module_info_count; module_count++)
                    {
                        /* Check if module is any of Control module */
                        if (!(strcmp((char *)dl_mhc_module_info[module_count].module_name,
                            (char *)current_module->module_name)))
                        {
                            /* if version of any Control module is modified set isupdated to TRUE */
                            if (dl_mhc_module_info[module_count].version != current_module->module_version)
                            {
                                /* Copy module size and Version of all the control modules */
                                current_module->module_version = dl_mhc_module_info[module_count].version;
                                DL_DBG(("IsAnyControlModuleUpdated, module_version = [%x]", dl_mhc_module_info[module_count].version));
                                current_module->module_size = dl_mhc_module_info[module_count].size;
                                is_updated = TRUE;
                            }
                            break;
                        }
                    }
            }
            else
            {
                DL_ERROR_DBG(("IsAnyControlModuleUpdated, GetModuleInfo returned Error"));
            }
            status = DLUTIL_Free((void **)&dl_mhc_module_info);
        }
        else
        {
            DL_FATAL_DBG(("IsControlModuleUpdated : Malloc Failed for size = [%x]",
                (module_count * sizeof(DL_MHC_MODULE_INFO))));
        }
    }
    else
    {
        DL_ERROR_DBG(("IsAnyControlModuleUpdated, GetModuleCount returned Error"));
    }

    DL_DBG(("IsAnyControlModuleUpdated : status = [%d], is_updated = [%d]", status, is_updated));
    return is_updated;
}

static ULONG getModuleType(ULONG client_id)
{
    ULONG module_type = -1;

    for(module_type = 0; module_type < DL_MODULE_TYPE_MAX;module_type++)
    {
        if(f_client_info[module_type].client_id == client_id)
        {
            break;
        }
    }
    return module_type;
}

static DL_STATUS ActionCreateDLClientCallback(TAG param)
{
    DL_STATUS status = DL_OK;
    DL_MODULE_TYPE module_type = DL_MODULE_TYPE_INVALID;

    module_type = (DL_MODULE_TYPE)param;
    status = DLMHC_CreateClient(module_type);

    return status;
}

static STATUS ActionResumeSessionCallback(TAG param)
{
    DL_STATUS status = DL_OK;
    ULONG client_id = (ULONG) param;
    DL_PAYLOAD_MHC_SESSION session_event_payload = {0};

    session_event_payload.client_id = client_id;
    session_event_payload.request_status = TRUE;
    status = DLTASK_SendSelfEvent(DL_EV_MHC_SESSION_SUSPEND, &session_event_payload,
                                  sizeof(DL_PAYLOAD_MHC_SESSION));

    return status;
}

