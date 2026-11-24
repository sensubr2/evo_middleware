/******************************************************************************
*           Copyright (c) 2019       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  MHC Client                                          *
*  File Name           :  mhcclient.c                                         *
*  Author              :      Smitha BS                                                *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with acquisition of data from     *
*                      :  MHC                                                 *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.00  $$Author:             $$Date:   jul 18 2011 10:00:00  $ *
*                                                                             *
******************************************************************************/
#include <string.h>

#include "type.h"
#include "device.h"
#include "apitype.h"

#include "appevent.h"
#include "mhcclient.h"

/* Core */
#include "xtv1_037.h"
#include "device.h"


#include "apisvm.h"
#include "apimhc.h"
#include "apiofs.h"
#include "apirtc.h"
#include "appbase.h"

/* For Logger */
#include "appenglog.h"

#include "api_ffs.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_MHC_CLIENT_DBG(params)
#else
    #define EPGE_DBG(params) 
#endif

#define RESUME_SESSION_DELAY     (60) /*1 Minute */
#define CREATE_CLIENT_DELAY     (60) /*1 Minute */

extern STATUS ENGAPITransportStreamGetPrimaryFrontEndType(ULONG *front_end_type);
extern STATUS APIGetXconnByType (XCONNECTION *xconnection,  XCONNTYPE xconn_type);
/*------------------------ Static Variables ----------------------*/

/* Client Info of all the client */
static APPENG_MHC_CLIENT_INFO f_mhc_client_info[APPENG_MHC_MAX_CLIENT];

/* Application client Info */
static APPENG_MHC_APP_INFO f_mhc_app_info[APPENG_MHC_MAX_CLIENT];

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

static STATUS HandleClientACFound(ULONG event, void *payload);

static STATUS HandleMHCSessionACAcquire(ULONG event, void *payload);

static STATUS HandleMHCSessionACVersionChanged(ULONG event, void *payload);

static STATUS HandleSessionSuspend(ULONG event, void *payload);

static STATUS HandleMHCModuleAcquire(ULONG event, void *payload);

static STATUS HandleTPListVersionChanged(ULONG event, void *payload);

/* Function to MHC client */
static STATUS CreateClient(_in_ ULONG client_id,_in_ UBYTE *app_name);

static STATUS CreateSession(_in_ ULONG client_id, _in_ UBYTE app_id,
                _in_ USHORT root_pid,_in_ USHORT max_open_files);

static STATUS ResumeSession(_in_ ULONG client_id);

static STATUS AcquireModule(_in_ ULONG client_id, _in_ UBYTE *module_name,
                _in_ APPENG_MHC_MODULE_STORAGE_TYPE storage_type, _in_ void *storage_data,
                _out_ ULONG *module_handle);

static STATUS ActionCreateClient(APPENG_MHC_CLIENT_ID client_id);

static STATUS DeleteModule(_in_ ULONG client_id, _in_ ULONG module_handle, BOOLEAN synchronous);

static STATUS GetCurrentDecoderXconn(_out_ ULONG *xconnection);

static void Resume_Session_ExpiryCallback(_in_ TIMEUTIL_TIMER *timer);

static void Create_Client_ExpiryCallback(_in_ TIMEUTIL_TIMER *timer);

TIMEUTIL_TIMER resume_session_timer[APPENG_MHC_MAX_CLIENT];/*Timeout for Resume Ression*/

TIMEUTIL_TIMER create_client_timer[APPENG_MHC_MAX_CLIENT];/*Timeout for Create Client Expiry*/

extern void OSTimeDly(USHORT ticks);
/*------------------------ Function Definations ----------------------*/

void MHCCLIENT_Init(void)
{
    UBYTE client_index = 0;
    STATUS status = ERROR;
     UBYTE path_name[255]; 
#ifdef FEATURE_TMPFS_SUPPORT
        STORAGE_PARTITIONS_INFO partition_info;
        FS_MOUNT_OPTIONS_INFO mount_data;
        ULONG mount_flag = FS_MOUNT_OPTION_NONE;
#endif /* FEATURE_TMPFS_SUPPORT */

    EPGE_ENTRY_DBG(("MHCCLIENT_Init"));
    for (client_index = 0; client_index < APPENG_MHC_MAX_CLIENT; client_index++)
    {
        f_mhc_client_info[client_index].session_state = APPENG_MHC_SESSION_STATE_NOT_INIT;
        f_mhc_client_info[client_index].app_info.media_connection = APPENG_MHC_ILLIGAL_MEDIA_CONN;      
    }

#ifdef FEATURE_TMPFS_SUPPORT
        /* Initialising all the local variables */
        memset(&partition_info, 0, sizeof(STORAGE_PARTITIONS_INFO));
        memset(&mount_data, 0, sizeof(FS_MOUNT_OPTIONS_INFO));
    
        partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;   /* Storage type is TMPFS */
        mount_flag = FS_MOUNT_READ_WRITE;                   /* Read and write flag for mount */
    
        strcpy((char *)mount_data.size, (char *)APPENG_MHC_DEFAULT_MEM_SIZE);   /* Setting the size to mount data */
        mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;      /* As we are setting only size as option, i am setting flag to mem size */
          strcpy((char *)path_name, (char*)APPENG_MHC_DEFAULT_TMPFS_PATH);
        status = APIMountStoragePartition(path_name, &partition_info, mount_flag, &mount_data);
    
        EPGE_DBG(("InitializeGlobals, mount path = [%s] : memory size = [%s] status = [%d]",
                path_name, APPENG_MHC_DEFAULT_MEM_SIZE, status));
        if(OK != status)
        {
            /* Incase of mount failure, this shall be considered as warning instead of error */
            EPGE_ERROR_DBG(("APIMountStoragePartition has failed. status = [%d]",status));
        }
#endif /* FEATURE_TMPFS_SUPPORT */

    EPGE_EXIT_DBG(("MHCCLIENT_Init"));
}

STATUS MHCCLIENT_EventHandler( _in_ ULONG  event, _in_ void *payload)
{
    STATUS status = ERROR;

    switch(event) {
        case AP_EV_MHC_CLIENT_AC_FOUND:
            status = HandleClientACFound(event,payload);
            break;

        case AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED:
            status = HandleMHCSessionACAcquire(event,payload);
            break;

        case AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED:
            status = HandleMHCSessionACVersionChanged(event,payload);
            break;

        case AP_EV_MHC_CLIENT_SESSION_SUSPEND:
            status = HandleSessionSuspend(event,payload);
            break;

        case AP_EV_MHC_CLIENT_MODULE_ACQUIRE:
            status = HandleMHCModuleAcquire(event,payload);
            break;

        case AP_EV_MHC_CLIENT_TPLIST_VERSION_CHANGED:
            status = HandleTPListVersionChanged(event,payload);
            break;
    }
    
    return status;
}

STATUS MHCCLIENT_SetMHCAppInfo(APPENG_MHC_CLIENT_ID client_id, APPENG_MHC_APP_INFO *mhc_info)
{
    STATUS status = ERROR;

    if(client_id < APPENG_MHC_MAX_CLIENT)
    {       
        f_mhc_app_info[client_id].app_id        = mhc_info->app_id;
        f_mhc_app_info[client_id].app_root_pid  = mhc_info->app_root_pid;
        f_mhc_app_info[client_id].max_open_files= mhc_info->max_open_files;     
        f_mhc_app_info[client_id].listener      = mhc_info->listener;

        strncpy((char *)f_mhc_app_info[client_id].app_name,
                        (char *)mhc_info->app_name, APPENG_MHC_MAX_APP_NAME_LENGTH);
        
        status = OK;

        EPGE_DBG(("MHCCLIENT_SetMHCAppInfo AppId =[%d], app_root_pid=[%d], max_open_files=[%d], app_name =[%s] \n",
            f_mhc_app_info[client_id].app_id,f_mhc_app_info[client_id].app_root_pid,
            f_mhc_app_info[client_id].max_open_files,f_mhc_app_info[client_id].app_name));
    }
    
    return status;
}

UBYTE MHCCLIENT_GetMaxOpenFile(APPENG_MHC_CLIENT_ID client_id)
{
    return f_mhc_app_info[client_id].max_open_files;
}

STATUS MHCCLIENT_CreateClient(APPENG_MHC_CLIENT_ID client_id)

{
    STATUS status = ERROR;
    EPGE_ENTRY_DBG(("MHCCLIENT_CreateClient"));
    
    if(client_id < APPENG_MHC_MAX_CLIENT) 
    {
        status = ActionCreateClient(client_id);
    }

    EPGE_EXIT_DBG(("MHCCLIENT_CreateClient"));
    return status;
}

static STATUS ActionCreateClient(APPENG_MHC_CLIENT_ID client_id)
{
    STATUS status = ERROR;
    ULONG xconn = 0;

    EPGE_ENTRY_DBG(("ActionCreateClient"));

    if(client_id < APPENG_MHC_MAX_CLIENT) 
    {
        if(f_mhc_client_info[client_id].client_handle != MHC_API_INVALID_HANDLE)
        {
            status = MHCCLIENT_DestroyClient(client_id);
        }

        status = GetCurrentDecoderXconn(&xconn);

        if(status == OK)
        {
            /* Create client with MHC */
            status = CreateClient(client_id,f_mhc_app_info[client_id].app_name);

            EPGE_DBG(("ActionCreateClient :: CreateClient Client app name[%s] client_id [0x%x] status [0x%x]",
                                        f_mhc_app_info[client_id].app_name,client_id,status));

            if(status == OK)
            {
                f_mhc_client_info[client_id].app_info.media_connection = xconn;
                status = CreateSession(client_id,
                                        f_mhc_app_info[client_id].app_id,
                                        f_mhc_app_info[client_id].app_root_pid,
                                        f_mhc_app_info[client_id].max_open_files);

                EPGE_DBG(("ActionCreateClient :: CreateSession app_id[0x%x] app_root_pid [0x%x] max_open_files [0x%x] status[0x%x]",
                                        f_mhc_app_info[client_id].app_id,
                                        f_mhc_app_info[client_id].app_root_pid,
                                        f_mhc_app_info[client_id].max_open_files,status));
            }
        }
        else
        {
            create_client_timer[client_id].delay = CREATE_CLIENT_DELAY;
            create_client_timer[client_id].userdata = (int)client_id;
            create_client_timer[client_id].timer_proc = Create_Client_ExpiryCallback;
            TIMEUTIL_SetTimer(&create_client_timer[client_id]);
            EPGE_ERROR_DBG(("ActionCreateClient : GetCurrentDecoderXconn is failed "));
        }
       
    }
    else
    {
        EPGE_ERROR_DBG(("ActionCreateClient : Ivalid client....client_id [0x%x]",client_id));
    }

    EPGE_EXIT_DBG(("ActionCreateClient"));
    return status;
}

STATUS MHCCLIENT_AcquireModule(ULONG client_id, UBYTE *module_name,ULONG *module_handle)
{
    UBYTE storage_path[255] = {0};
      STATUS status = ERROR;
    APPENG_MHC_MODULE_STORAGE_TYPE storage_type = APPENG_MHC_MODULE_STORAGE_TYPE_START;

#ifdef FEATURE_TMPFS_SUPPORT
        storage_type= APPENG_MHC_MODULE_STORAGE_TYPE_POSIX;
        strcpy((char*)storage_path,(char*)APPENG_MHC_DEFAULT_TMPFS_PATH);
#else
        storage_type= APPENG_MHC_MODULE_STORAGE_TYPE_BFS;
        strcpy((char*)storage_path,(char*)APPENG_MHC_BFS_PARTITION);
#endif /* FEATURE_TMPFS_SUPPORT */

    strcat((char*)storage_path,(char*)module_name);

EPGE_DBG(("MHCCLIENT_AcquireModule storage_path is %s",storage_path));

    status =  AcquireModule(client_id,
                         module_name,
                         storage_type,
                          storage_path,
                          module_handle);
EPGE_DBG(("MHCCLIENT_AcquireModule status is %d",status));

return status;
}

STATUS MHCCLIENT_DeleteModule(ULONG client_id,ULONG module_handle)
{
    return DeleteModule(client_id, module_handle, FALSE);
}

STATUS MHCCLIENT_DeleteModuleSync(ULONG client_id, ULONG module_handle)
{
    return DeleteModule(client_id, module_handle, TRUE);
}

STATUS MHCCLIENT_DestroyClient(APPENG_MHC_CLIENT_ID client_id)
{
    STATUS status = ERROR;
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("MHCCLIENT_DestroyClient"));

    if (client_id < APPENG_MHC_MAX_CLIENT)
    {
        mhc_status = MHC_API_CLIENT_DestroyClient(f_mhc_client_info[client_id].client_handle);
        EPGE_DBG(("MHCCLIENT_DestroyClient : MHC_API_CLIENT_DestroyClient mhc_status = [0x%x]",mhc_status));
        if(mhc_status == MHC_API_STATUS_OK)
        {
            f_mhc_client_info[client_id].client_handle = MHC_API_INVALID_HANDLE;
            f_mhc_app_info[client_id].listener = NULL;
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MHCCLIENT_DestroyClient : Invalid Client ID"));
    }
    EPGE_DBG(("MHCCLIENT_DestroyClient : status = [%d]",status));

    EPGE_EXIT_DBG(("MHCCLIENT_DestroyClient"));
    return status;
}

STATUS MHCCLIENT_GetModuleCount(_in_ ULONG client_id, _out_ USHORT *module_count)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("MHCCLIENT_GetModuleCount"));

    if((client_id < APPENG_MHC_MAX_CLIENT) && (module_count != NULL))
    {
        mhc_status = MHC_API_ACNM_GetModuleCount(f_mhc_client_info[client_id].session_handle,
                                                module_count);
        EPGE_DBG(("MHCCLIENT_GetModuleCount : MHC_API_ACNM_GetModuleCount mhc_status = [0x%x]",mhc_status));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            status = OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("MHCCLIENT_GetModuleCount : Invalid Params..."));
    }
    EPGE_DBG(("MHCCLIENT_GetModuleCount : status = [%d]", status));
    EPGE_EXIT_DBG(("MHCCLIENT_GetModuleCount"));
    return status;
}

STATUS MHCCLIENT_GetModuleInfo(_in_ ULONG client_id,
                            _in_ USHORT module_start_index,
                            _in_ USHORT module_info_count,
                            _out_ USHORT *total_module_info_count,
                            _out_ APPENG_MHC_MODULE_INFO *mhc_module_info)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    STATUS status = ERROR;
    MHC_API_NM_MODULE_INFO *module_info = NULL;
    USHORT module_index = 0;

    EPGE_ENTRY_DBG(("MHCCLIENT_GetModuleInfo"));
    if ((total_module_info_count == NULL) || (mhc_module_info == NULL) || (client_id >= APPENG_MHC_MAX_CLIENT))
    {
        EPGE_ERROR_DBG(("MHCCLIENT_GetModuleInfo : total_module_info_count = NULL "
                        "or mhc_module_info = NULL"));
        return ERROR;
    }
    module_info = APIMalloc(module_info_count * sizeof(MHC_API_NM_MODULE_INFO));
    if (module_info != NULL)
    {
        mhc_status = MHC_API_ACNM_GetModuleInfoByIndex(f_mhc_client_info[client_id].session_handle,
                                module_start_index, module_info_count,
                                module_info, total_module_info_count);
        EPGE_DBG(("MHCCLIENT_GetModuleInfo : MHC_API_ACNM_GetModuleInfoByIndex mhc_status = [0x%x]",
                    mhc_status));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            for (module_index = 0; module_index < *total_module_info_count; module_index++)
            {
                mhc_module_info[module_index].version = module_info[module_index].version;
                mhc_module_info[module_index].size = module_info[module_index].size.lsb;
                strcpy((char *)mhc_module_info[module_index].module_name,
                            (char *)module_info[module_index].name);
            }
            status = OK;
        }
        else
        {
            status = ERROR;
        }
        APIFree(module_info);
    }
    else
    {
        EPGE_FATAL_DBG(("MHCCLIENT_GetModuleInfo : Malloc Failed for size = [%x]",
            module_info_count * sizeof(MHC_API_NM_MODULE_INFO)));
    }
    EPGE_DBG(("MHCCLIENT_GetModuleInfo : status = [%d]", status));
    EPGE_EXIT_DBG(("MHCCLIENT_GetModuleInfo"));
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
            EPGE_ERROR_DBG(("Mhclistner: Invalid Handle type"));
            break;
    }
}

static void ClientListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload)
{
    APPENG_MHC_CLIENT_PAYLOAD client_event_payload = {0};
    MHC_API_APPLICATION_INFO *app_info = (MHC_API_APPLICATION_INFO*)payload;

    client_event_payload.client_id = client_id;
    EPGE_DBG(("clientListner : Event [0x%x] client_id [0x%x]",event,client_id));
    switch(event)
    {
        case MHC_API_EVENT_CLIENT_APPLICATION_FOUND:
            if (app_info != NULL)
            {
                EPGE_DBG(("clientListner : MHC_API_EVENT_CLIENT_APPLICATION_FOUND media_connection[0x%x]",app_info->media_connection));
                f_mhc_client_info[client_id].app_info.media_connection = app_info->media_connection;
                client_event_payload.request_status = TRUE;
                APISendSelfEvent(AP_EV_MHC_CLIENT_AC_FOUND, (void *)&client_event_payload, sizeof(APPENG_MHC_CLIENT_PAYLOAD));              
            }
            break;

        case MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND:
            if (app_info != NULL)
            {
                EPGE_DBG(("clientListner : MHC_API_EVENT_CLIENT_APPLICATION_NOT_FOUND media_connection[0x%x]",app_info->media_connection));
                f_mhc_client_info[client_id].app_info.media_connection = app_info->media_connection;
                client_event_payload.request_status = FALSE;
                APISendSelfEvent(AP_EV_MHC_CLIENT_AC_FOUND, (void *)&client_event_payload, sizeof(APPENG_MHC_CLIENT_PAYLOAD));
            }
            break;

        case MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS:
            EPGE_DBG(("clientListner : MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS"));
            break;

        default:
            EPGE_DBG(("clientListner : Event not Handled %x",event));
            break;
    }
}

static void SessionListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload)
{
    APPENG_MHC_SESSION_PAYLOAD session_event_payload = {0};

    session_event_payload.client_id = client_id;
    session_event_payload.request_status = TRUE;
    EPGE_DBG(("SessionListner :: client_id=%d\n",client_id));
    switch(event)
    {
        case MHC_API_EVENT_SESSION_AC_ACQUIRED:
            /* Set the session state to Running once application container is acquired */
            EPGE_DBG(("SessionListner : MHC_API_EVENT_SESSION_AC_ACQUIRED AC Version[0x%x]",*((UBYTE*)payload)));
            f_mhc_client_info[client_id].session_state = APPENG_MHC_SESSION_STATE_RUNNING;
            APISendSelfEvent(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, (void *)&session_event_payload, sizeof(APPENG_MHC_SESSION_PAYLOAD));                         
            break;

        case MHC_API_EVENT_SESSION_SUSPENDED:
        case MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS:
            EPGE_DBG(("SessionListner : session suspend event[0x%x] mhc_statrs[0x%x]",event,(MHC_API_STATUS)payload));
            f_mhc_client_info[client_id].session_state = APPENG_MHC_SESSION_STATE_SUSPEND;
            f_mhc_client_info[client_id].app_info.media_connection = APPENG_MHC_ILLIGAL_MEDIA_CONN;
            APISendSelfEvent(AP_EV_MHC_CLIENT_SESSION_SUSPEND, (void *)&session_event_payload, sizeof(APPENG_MHC_SESSION_PAYLOAD));
            break;

        case MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS:
            EPGE_DBG(("SessionListner : MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS mhc_status[0x%x]",(MHC_API_STATUS)payload));
            if ((MHC_API_STATUS)payload == MHC_API_STATUS_OK)
            {
                f_mhc_client_info[client_id].session_state = APPENG_MHC_SESSION_STATE_RUNNING;
            }
            else
            {
                /* Set the session state to Suspended if resume session fails */
                f_mhc_client_info[client_id].session_state = APPENG_MHC_SESSION_STATE_SUSPEND;
                f_mhc_client_info[client_id].app_info.media_connection = APPENG_MHC_ILLIGAL_MEDIA_CONN;
                APISendSelfEvent(AP_EV_MHC_CLIENT_SESSION_SUSPEND, (void *)&session_event_payload, sizeof(APPENG_MHC_SESSION_PAYLOAD));
            }
            break;

        case MHC_API_EVENT_SESSION_AC_VERSION_CHANGED:
            EPGE_DBG(("SessionListner : MHC_API_EVENT_SESSION_AC_VERSION_CHANGED AC Version[0x%x]",*((UBYTE*)payload)));
            APISendSelfEvent(AP_EV_MHC_CLIENT_SESSION_VERSION_CHANGED, (void *)&session_event_payload, sizeof(APPENG_MHC_SESSION_PAYLOAD));
            break;

        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
            EPGE_DBG(("SessionListner : MHC_API_EVENT_SESSION_AC_TIMED_OUT"));
            session_event_payload.request_status = FALSE;
            /* Set the session state to Running once application container is acquired */
            f_mhc_client_info[client_id].session_state = APPENG_MHC_SESSION_STATE_RUNNING;
            APISendSelfEvent(AP_EV_MHC_CLIENT_SESSION_AC_ACQUIRED, (void *)&session_event_payload, sizeof(APPENG_MHC_SESSION_PAYLOAD));
            break;

        default:
            EPGE_DBG(("SessionListner: Event not Handled %x",event));
            break;
    }
}

static void ModuleListner(ULONG client_id, MHC_API_HANDLE file_handle,
                    MHC_API_EVENT event, MHC_API_TAG payload)
{
    APPENG_MHC_MODULE_PAYLOAD module_payload= {0};

    module_payload.handle = file_handle;
    module_payload.client_id = client_id;
    switch(event)
    {
        case MHC_API_EVENT_MODULE_OPENED:
            EPGE_DBG(("ModuleListner : Module acquired event[0x%x] mhc_status[0x%x]",event,(MHC_API_STATUS)payload));
            if (payload != NULL)
            {
                module_payload.version = ((MHC_API_MODULE_DATA*)payload)->version;
                module_payload.size = ((MHC_API_MODULE_DATA*)payload)->data_length.lsb;
                module_payload.data = ((MHC_API_MODULE_DATA*)payload)->data;
                module_payload.request_status = TRUE;
                APISendSelfEvent(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, (void *)&module_payload, sizeof(APPENG_MHC_MODULE_PAYLOAD));
            }
            break;

        case MHC_API_EVENT_MODULE_ACQUISITION_FAILED:
        case MHC_API_EVENT_MODULE_TIMED_OUT:
        case MHC_API_EVENT_MODULE_CLIENT_MEMORY_INADEQUATE_STATUS:
            EPGE_DBG(("ModuleListner : Module Not acquired event[0x%x] mhc_status[0x%x]",event,(MHC_API_STATUS)payload));
            module_payload.request_status= FALSE;
            APISendSelfEvent(AP_EV_MHC_CLIENT_MODULE_ACQUIRE, (void *)&module_payload, sizeof(APPENG_MHC_MODULE_PAYLOAD));
            break;

        case MHC_API_EVENT_SESSION_AC_TIMED_OUT:
            EPGE_DBG(("ModuleListner : MHC_API_EVENT_SESSION_AC_TIMED_OUT"));
            SessionListner(client_id,file_handle,event,payload);
            break;

        default:
            EPGE_DBG(("ModuleListner : Event not Handled"));
            break;
    }
}

static STATUS HandleClientACFound(ULONG event, void *payload)
{
    STATUS status = ERROR;
    APPENG_MHC_CLIENT_PAYLOAD *client_payload = (APPENG_MHC_CLIENT_PAYLOAD *)payload;

    EPGE_DBG(("HandleClientACFound, event = [%x]",event));
    if(client_payload != NULL)
    {
        EPGE_DBG(("HandleClientACFound : client_id = [%x]",client_payload->client_id));
        /* Resume session with MHC on getting Client AC found notification */
        status = ResumeSession(client_payload->client_id);
    }
    else
    {
        EPGE_ERROR_DBG(("HandleClientACFound : payload is NULL"));
    }

    EPGE_DBG(("HandleClientACFound, status = [%d]",status));
    return status;
}

static STATUS HandleMHCSessionACAcquire(ULONG event, void *payload)
{
    STATUS status = ERROR;
    APPENG_MHC_SESSION_PAYLOAD *session_payload = (APPENG_MHC_SESSION_PAYLOAD*)payload;

    EPGE_DBG(("HandleMHCSessionACAcquire, event = [0x%x]",event));
    if(session_payload != NULL)
    {
        EPGE_DBG(("HandleMHCSessionACAcquire : request_status [%d] client_id = [0x%x]",
                                session_payload->request_status,session_payload->client_id));
        if((session_payload->client_id < APPENG_MHC_MAX_CLIENT) &&
            (f_mhc_app_info[session_payload->client_id].listener != NULL))
        {
            f_mhc_app_info[session_payload->client_id].listener(event,payload);
            status = OK;
        }
    }
    EPGE_DBG(("HandleMHCSessionACAcquire, status = [%d]",status));
    return status;
}
static STATUS HandleMHCSessionACVersionChanged(ULONG event, void *payload)
{
    STATUS status = ERROR;
    APPENG_MHC_SESSION_PAYLOAD *session_payload = (APPENG_MHC_SESSION_PAYLOAD*)payload;

    EPGE_DBG(("HandleMHCSessionACVersionChanged, event = [0x%x]",event));
    if(session_payload != NULL)
    {
        EPGE_DBG(("HandleMHCSessionACVersionChanged : request_status [%d] client_id = [0x%x]",
                                session_payload->request_status,session_payload->client_id));
        if((session_payload->client_id < APPENG_MHC_MAX_CLIENT) &&
            (f_mhc_app_info[session_payload->client_id].listener != NULL))
        {
            f_mhc_app_info[session_payload->client_id].listener(event,payload);
            status = OK;
        }
    }
    EPGE_DBG(("HandleMHCSessionACVersionChanged, status = [%d]",status));
    return status;
}

static STATUS HandleSessionSuspend(ULONG event, void *payload)
{
    STATUS status = ERROR;
    APPENG_MHC_SESSION_PAYLOAD *session_payload = (APPENG_MHC_SESSION_PAYLOAD*)payload;

    if(session_payload != NULL)
    {
        EPGE_DBG(("HandleMHCSessionSuspend : client_id = [0x%x]",session_payload->client_id));
        /* Resume session on getting session suspend notification */
        status = ResumeSession(session_payload->client_id);
    }
    EPGE_DBG(("HandleMHCSessionSuspend, status = [%d]",status));
    return status;
}

static STATUS HandleMHCModuleAcquire(ULONG event, void *payload)
{
    STATUS status = ERROR;
    APPENG_MHC_MODULE_PAYLOAD *module_payload = (APPENG_MHC_MODULE_PAYLOAD*)payload;

    EPGE_DBG(("HandleMHCModuleAcquire, event = [0x%x]",event));
    if(module_payload != NULL)
    {
        EPGE_DBG(("HandleMHCModuleAcquire : request_status [%d] client_id = [0x%x]",
                                module_payload->request_status,module_payload->client_id));
        if((module_payload->client_id < APPENG_MHC_MAX_CLIENT) &&
            (f_mhc_app_info[module_payload->client_id].listener != NULL))
        {
            f_mhc_app_info[module_payload->client_id].listener(event,payload);
            status = OK;
        }
    }
    EPGE_DBG(("HandleMHCModuleAcquire, status = [%d]",status));
    return status;
}

#ifdef FEATURE_EPGE_NVRAM_TLV_FORMAT
#define RESET_NVRAM_SETTINGS_ARRAY_SIZE E_NV_MAX_ITEM
#else
#define RESET_NVRAM_SETTINGS_ARRAY_SIZE NV_MAX_ITEM
#endif

static STATUS HandleTPListVersionChanged(ULONG event, void *payload)
{
    STATUS status = ERROR;
    ULONG current_time = 0;
    STORAGE_PAIT_TRANSPONDER_LIST_VERSION_INFO tp_version_info = {0};
    static NVRAM_RESET_SETTINGS reset_settings[RESET_NVRAM_SETTINGS_ARRAY_SIZE] = {0};
    USHORT i = 0;
    APPENG_MHC_TPLIST_VERSION_PAYLOAD *version_payload = (APPENG_MHC_TPLIST_VERSION_PAYLOAD *)payload;

    EPGE_DBG(("HandleTPListVersionChanged, event = [0x%x]",event));
    if (version_payload != NULL)
    {
        EPGE_DBG(("HandleTPListVersionChanged: pait_version [%d]"
            " app_major_version [%d] app_minor_version [%d]",
            version_payload->pait_version, version_payload->app_major_version,
            version_payload->app_minor_version));

        /* Reset settings if the transponder list version update was successful */
            
        /*reset_settings is of size RESET_NVRAM_SETTINGS_ARRAY_SIZE, because STORAGE_API_ResetSettings()
         loops throw E_NV_MAX_ITEM */
        /*memset all items with NV_LAST_ITEM_ID as NvReset_ResetSettings() ignores NV_LAST_ITEM_ID*/
        memset(reset_settings, NV_LAST_ITEM_ID, sizeof(reset_settings));
        reset_settings[i].reset_item_id = NV_GENERAL_SETTINGS;
        reset_settings[i].field_reset_mask = E_NV_GS_ENTRY_POINT_FIELD_MASK;
        ++i;
        reset_settings[i].reset_item_id = NV_ENTRY_POINT;
        reset_settings[i].field_reset_mask = E_NV_ALL_FIELD_MASK;
        status = STORAGE_API_ResetSettings(reset_settings);
        EPGE_DBG(("HandleTPListVersionChanged: STORAGE_API_ResetSettings status [%d]",status));

        if (OK == status)
        {
            status = STORAGE_API_GetPAITTransponderListVersionInfo(&tp_version_info);
            if (OK == status)
            {
                tp_version_info.pait_version = version_payload->pait_version;
                tp_version_info.app_major_version = version_payload->app_major_version;
                tp_version_info.app_minor_version = version_payload->app_minor_version;

                if (OK == ENGAPIAppBaseGetCurrentLocalTimeAsLong(&current_time))
                {
                    tp_version_info.last_updated_time = current_time;
                }
                else
                {
                    EPGE_DBG(("HandleTPListVersionChanged: GetCurrentLocalTime failed [%d]", status));
                }

                status = STORAGE_API_PutPAITTransponderListVersionInfo(&tp_version_info);
            }
            else
            {
                EPGE_DBG(("HandleTPListVersionChanged: GetPAITTransponderListVersionInfo failed [%d]", status));
            }
        }
    }
    EPGE_DBG(("HandleTPListVersionChanged, status = [%d]",status));
    return status;
}

static STATUS CreateClient(_in_ ULONG client_id,_in_ UBYTE *app_name)
{
    STATUS status = ERROR;
    MHC_API_TAG data = NULL;
    MHC_API_CLIENT_INFO client_info = {{0}};
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("CreateClient"));
    if((app_name == NULL) || (client_id >= APPENG_MHC_MAX_CLIENT))
    {
        EPGE_ERROR_DBG(("CreateClient : app_name = NULL or client_id = NULL"));
        return ERROR;
    }
    
    if(client_id < APPENG_MHC_MAX_CLIENT)
    {
        mhc_status = MHC_API_Init(data);
        EPGE_DBG(("CreateClient : MHC_API_Init mhc_status = [0x%x]",mhc_status));
        if ((mhc_status == MHC_API_STATUS_OK) || (mhc_status == MHC_API_STATUS_MHC_ALREADY_INITIALIZED))
        {
            strcpy((char*)client_info.app_name, (char*)app_name);
            client_info.listener = (MHC_API_CLIENT_LISTENER)Mhclistner;
            client_info.user_context = client_id;
            mhc_status = MHC_API_CLIENT_CreateClient(&client_info,
                                    &(f_mhc_client_info[client_id].client_handle));
            EPGE_DBG(("CreateClient : MHC_API_CLIENT_CreateClient mhc_status = [0x%x]",mhc_status));
            if (mhc_status == MHC_API_STATUS_OK)
            {
                strcpy((char*)f_mhc_client_info[client_id].app_info.app_name, (char*)app_name);
                f_mhc_client_info[client_id].session_state = APPENG_MHC_SESSION_STATE_NOT_INIT;
                f_mhc_client_info[client_id].app_info.media_connection = APPENG_MHC_ILLIGAL_MEDIA_CONN;
                status = OK;
            }
            else
            {
                EPGE_ERROR_DBG(("CreateClient : MHC_API_CLIENT_CreateClient"
                                "returned Error"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("CreateClient : MHC_API_Init returned Error"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("CreateClient : Ivalid client....client_id [0x%x]",client_id));
    }
    EPGE_DBG(("CreateClient : status = [%d]",status));
    EPGE_EXIT_DBG(("CreateClient"));
    return status;
}

static STATUS CreateSession(_in_ ULONG client_id,  _in_ UBYTE app_id, _in_ USHORT root_pid,_in_ USHORT max_open_files)
{
    STATUS                      status           = ERROR;
    MHC_API_STATUS              mhc_status       = MHC_API_STATUS_NOT_OK;
    MHC_API_SESSION_INFO        session_info;
    MHC_API_SESSION_EXTRA_DATA  extra_data;

    EPGE_ENTRY_DBG(("CreateSession"));
    if ((client_id < APPENG_MHC_MAX_CLIENT) &&
        (f_mhc_client_info[client_id].session_state == APPENG_MHC_SESSION_STATE_NOT_INIT))
    {
        session_info.app_id = app_id;
        session_info.app_pid = root_pid;
        session_info.media_connection = f_mhc_client_info[client_id].app_info.media_connection;
        session_info.max_open_files = max_open_files;
        session_info.flags = MHC_API_SESSION_FLAG_ACQUIRE_AC;
        extra_data.data_type = MHC_API_SESSION_DATA_TYPE_AC_TIMEOUT;
        session_info.extra_data_count = 1;
        extra_data.data = 0;
        session_info.extra_data = &extra_data;
        mhc_status = MHC_API_SESSION_CreateSession(f_mhc_client_info[client_id].client_handle,
                        &f_mhc_client_info[client_id].session_handle, &session_info);
        EPGE_DBG(("CreateSession : MHC_API_SESSION_CreateSession mhc_status = [0x%x]",mhc_status));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            f_mhc_client_info[client_id].app_info.app_id = app_id;
            f_mhc_client_info[client_id].app_info.root_pid = root_pid;
            /* Set the session state to Started */
            f_mhc_client_info[client_id].session_state = APPENG_MHC_SESSION_STATE_STARTED;
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("CreateSession : MHC_API_SESSION_CreateSession returned Error"));
        }
    }
    else
    {
        status = ResumeSession(client_id);
        EPGE_ERROR_DBG(("CreateSession : Session is already created"));
    }
    EPGE_DBG(("CreateSession : status = [%d]",status));
    EPGE_EXIT_DBG(("CreateSession"));
    return status;
}

static STATUS ResumeSession(_in_ ULONG client_id)
{
    STATUS          status           = ERROR;
    MHC_API_STATUS  mhc_status       = MHC_API_STATUS_NOT_OK;
    APPENG_MHC_SESSION_PAYLOAD session_event_payload = {0};

    EPGE_ENTRY_DBG(("ResumeSession"));
    EPGE_DBG(("\n\nResumeSession client_id=%d",client_id));
    if ((client_id < APPENG_MHC_MAX_CLIENT) &&
        ((f_mhc_client_info[client_id].session_state == APPENG_MHC_SESSION_STATE_SUSPEND) ||
        (f_mhc_client_info[client_id].app_info.media_connection == APPENG_MHC_ILLIGAL_MEDIA_CONN)))
    {
        /* Get the current Xconnection */
        status = GetCurrentDecoderXconn((ULONG*)&f_mhc_client_info[client_id].app_info.media_connection);
        if (status == OK)
        {
            /* Assign current Xconnection to MHC */
            mhc_status = MHC_API_SESSION_AssignConnection(f_mhc_client_info[client_id].session_handle,
                                                f_mhc_client_info[client_id].app_info.media_connection);
            EPGE_DBG(("ResumeSession : MHC_API_SESSION_AssignConnection mhc_status = [0x%x]",mhc_status));
            if (mhc_status == MHC_API_STATUS_OK)
            {
                /* Resume session */
                mhc_status = MHC_API_SESSION_ResumeSession(f_mhc_client_info[client_id].session_handle);
                EPGE_DBG(("TryToResumeSession : MHC_API_SESSION_ResumeSession mhc_status = [0x%x]",
                            mhc_status));
                if (mhc_status == MHC_API_STATUS_OK)
                {
                    /* Set the state to running if Resume session is success */
                    if(f_mhc_client_info[client_id].session_state != APPENG_MHC_SESSION_STATE_RUNNING)
                    {
                        f_mhc_client_info[client_id].session_state = APPENG_MHC_SESSION_STATE_RESUMING;
                    }
                }
                else
                {
                    status = ERROR;
                    /* Set the media connection as Illegal if Resume session failed */
                    f_mhc_client_info[client_id].app_info.media_connection = APPENG_MHC_ILLIGAL_MEDIA_CONN;
                    EPGE_ERROR_DBG(("ResumeSession : MHC_API_SESSION_ResumeSession returned Error"));
                }
            }
            else
            {
                status = ERROR;
                /* Set the media connection as Illegal if Assign Xconnection fails */
                f_mhc_client_info[client_id].app_info.media_connection = APPENG_MHC_ILLIGAL_MEDIA_CONN;
                EPGE_ERROR_DBG(("ResumeSession : MHC_API_SESSION_AssignConnection returned Error"));
            }
        }
        else
        {
                resume_session_timer[client_id].delay = RESUME_SESSION_DELAY;
                resume_session_timer[client_id].userdata = (int)client_id;
                resume_session_timer[client_id].timer_proc = Resume_Session_ExpiryCallback;
                TIMEUTIL_SetTimer(&resume_session_timer[client_id]);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ResumeSession : Session Already Running.. No need to Resume"));
    }
    EPGE_DBG(("ResumeSession : status = [%d]",status));
    EPGE_EXIT_DBG(("ResumeSession"));
    return status;
}

static STATUS AcquireModule(_in_ ULONG client_id, _in_ UBYTE *module_name,
                _in_ APPENG_MHC_MODULE_STORAGE_TYPE storage_type, _in_ void *storage_data,
                _out_ ULONG *module_handle)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("AcquireModule"));
    if ((module_name == NULL) || (storage_data == NULL) || (module_handle == NULL) || (client_id >= APPENG_MHC_MAX_CLIENT))
    {
        EPGE_ERROR_DBG(("AcquireModule : module_name = NULL or storage_data = NULL"
                    " or module_handle == NULL"));
        return ERROR;
    }
    EPGE_DBG(("AcquireModule module_name is %s storage_data is %s",module_name,(UBYTE*)storage_data));
    mhc_status = MHC_API_ACNM_OpenModuleByName(f_mhc_client_info[client_id].session_handle,
                                       (MHC_API_HANDLE *)module_handle,
                                       module_name,
                                       (MHC_API_MODULE_STORAGE_TYPE)storage_type,
                                       storage_data);
    EPGE_DBG(("AcquireModule : MHC_API_ACNM_OpenModuleByName mhc_status = [0x%x]",mhc_status));
    if (mhc_status == MHC_API_STATUS_OK)
    {
        status = OK;
    }
    EPGE_DBG(("AcquireModule : status = [%d]",status));
    EPGE_EXIT_DBG(("AcquireModule"));
    return status;
}

static STATUS DeleteModule(_in_ ULONG client_id, _in_ ULONG module_handle, BOOLEAN synchronous)
{
    MHC_API_STATUS mhc_status = MHC_API_STATUS_NOT_OK;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("DeleteModule"));

    if((client_id < APPENG_MHC_MAX_CLIENT) && (module_handle != MHC_API_INVALID_HANDLE))
    {
        mhc_status = synchronous ? MHC_API_MODULE_DeleteModuleSync(module_handle) :
            MHC_API_MODULE_DeleteModule(module_handle);
        EPGE_DBG(("DeleteModule: synchronous=%d mhc_status=0x%x", synchronous, mhc_status));
        if (mhc_status == MHC_API_STATUS_OK)
        {
            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("DeleteModule: release failed, synchronous=%d mhc_status=0x%x",
                synchronous, mhc_status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DeleteModule : Invalid Params..."));
    }

    EPGE_DBG(("DeleteModule : status = [%d]", status));
    EPGE_EXIT_DBG(("DeleteModule"));
    return status;
}

static STATUS GetCurrentDecoderXconn(_out_ ULONG *xconnection)
{
    STATUS status = ERROR;
    ULONG front_end_type = INVALID_FRONTEND;

    if (xconnection != NULL)
    {
#ifndef FEATURE_HYBRID_SINGLE_BOQUET_WITH_MULTICAST
        ENGAPITransportStreamGetPrimaryFrontEndType(&front_end_type);
#else
        /* Fetching the FE type dynamically from CORE for the HYBRID enabled boxes
           using the diagnostics API. */
        ENGAPIDiagnosticsGetFrontEndSourceType(SOURCE_CONNECTION_TYPE_SI, &front_end_type);
#endif
        
        if (IP_FRONTEND == front_end_type)
        {
            /* ULive02389215: Current implementation in Dynamic lite is that if 
               the frontend type is IP, NULL Consumer XCONN is requested from 
               CORE for fetching the Ads resources. There are chances that NULL 
               XCONN is not present based on the frontend being used like in case 
               of IP FRONTEND or MEMORY FRONTEND. Hence it is better to fetch the 
               COMMON XCONN if the frontend selected is IP. */
            status = APIGetCommonXconnId(xconnection);
        }
        else
        {
            status = APIGetXconnByType(xconnection,XCONNTYPE_LIVE_VIEWING);
            if(status != OK)
            {
                status = APIGetXconnByType(xconnection,XCONNTYPE_LIVE_PAUSE_RECORD);
                if(status != OK)
                {
                    status = APIGetXconnByType(xconnection,XCONNTYPE_SCHEDULED_RECORD);
                    if(status != OK)
                    {
                        status = APIGetXconnByType(xconnection,XCONNTYPE_NULL_CONSUMER);
                    }
                }
            }
        }
        
        if(status  != OK)
        {
            EPGE_ERROR_DBG(("GetCurrentDecoderXconn : Not able to get current decoder Xconn"));
        }
        else
        {
            EPGE_DBG(("GetCurrentDecoderXconn : current decoder Xconn[%ld]", *xconnection));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GetCurrentDecoderXconn : Invalid Params"));
    }

    return status;
}

static void Resume_Session_ExpiryCallback(_in_ TIMEUTIL_TIMER *timer)
{
    ULONG user_data=0;
  
    user_data = (ULONG)timer->userdata;
    /*Clearing timer as timer expired*/
    TIMEUTIL_ClearTimer(&resume_session_timer[user_data]);
    ResumeSession(user_data);
}

static void Create_Client_ExpiryCallback(_in_ TIMEUTIL_TIMER *timer)
{
    int user_data=0;
  
    user_data = (int)timer->userdata;
    /*Clearing timer as timer expired*/
    TIMEUTIL_ClearTimer(&create_client_timer[user_data]);
    MHCCLIENT_CreateClient(user_data);
}
