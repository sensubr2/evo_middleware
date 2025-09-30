/*-----------------------------------------------------------------------
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
-------------------------------------------------------------------------
*
*  Project Name       : IBSI
*  Task/Module Name   : Client Handle Management
*  File Name          : db_client.c
*  Author             : REFUsers
*  Originated         : 24-Jan-2017
*  Description        : Manages db handles for mutiple client ( Acquire DB,
*                     Release DB, Open DB, Close DB, Register, De-Register )
*
-------------------------------------------------------------------------*/

/*################################# INCLUDE ##############################*/
/* ANSI Includes */
#include <stdio.h>
#include <stdint.h>
#include <semaphore.h>
#include <string.h>

/* General Includes */
#include "type.h"

/* CMCF Includes */
#include "system_common.h"

/* DB includes */
#include "dp_api.h"
#include "db_log.h"
#include "db_init.h"
#include "dp_common.h"
#include "dp_internal.h"
#include "db_client_internal.h"
#include "db_ibsi_util.h"
#include "db_dir_cache.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
#include "apimhsi.h"
#endif

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
bool    basic_db_closed_flag = false;
bool    rmd_db_closed_flag = false;
#endif

typedef struct _DBC_IBSI_CLIENT_INFO_
{
    DBC_CLIENT_HANDLE handle;
    DBC_CLIENT_INFO   info;
    sem_t read_access_sem;
    DBC_IBSI_DB_INFO db_info[DBC_MAX_NUMBER_OF_DB_HANDLES];
} DBC_IBSI_CLIENT_INFO;

#define IS_PLANNER_DB_SET(X)        ((X & DBC_DB_PLANNER_MASK) == DBC_DB_PLANNER_MASK) ? TRUE : FALSE
#define IS_IBSI_DB_SET(X)           ((X & DBC_DB_IBSI_MASK) == DBC_DB_IBSI_MASK) ? TRUE : FALSE
#define IS_SERVICE_DB_SET(X)        ((X & DBC_DB_SERVICE_MASK) == DBC_DB_SERVICE_MASK) ? TRUE : FALSE

static DBC_IBSI_CLIENT_INFO *GetClientInfo(
                                      DBC_CLIENT_HANDLE client_handle);

static DBC_IBSI_DB_INFO *GetDBInfo(DBC_IBSI_CLIENT_INFO *client_info,
                                        sqlite3 **db_handle);

static DBC_IBSI_DB_INFO *GetFreeDBHandleSlot(
                            DBC_IBSI_CLIENT_INFO *client_info);

static DBC_IBSI_DB_INFO *GetUnusedDBHandleSlot(
                                DBC_IBSI_CLIENT_INFO *client_info,
                                DBC_IBSI_SOURCE_DB_MASK db_mask,
                                DBC_DB_ACCESS_TYPE access_type);

static SYSTEM_STATUS AquireDBAccess(DBC_IBSI_CLIENT_INFO *client_info,
    DBC_DB_ACCESS_TYPE access_type);

/*  TODO: these has tobe removed once dependency on evo event db
    and db client is removed */
/* semaphore for write/read access to avoid the race condtion with the all legacy engine SQL Query Handler */
static SYSTEM_STATUS AcquireDBAccessSync(
    DBC_DB_ACCESS_TYPE  access_type);

static SYSTEM_STATUS ReleaseDBAccess(DBC_IBSI_CLIENT_INFO *client_info,
    DBC_DB_ACCESS_TYPE access_type);

/*  TODO: these has tobe removed once dependency on evo event db
    and db client is removed */
/* semaphore for write/read access to avoid the race condtion with the all legacy engine SQL Query Handler */
static SYSTEM_STATUS ReleaseDBAccessSync(
    DBC_DB_ACCESS_TYPE  access_type);

static SYSTEM_STATUS GetDBHandle(DBC_IBSI_CLIENT_INFO *client_info,
    DBC_IBSI_SOURCE_DB_MASK src_db_mask, DBC_DB_ACCESS_TYPE access_type,
    sqlite3 **db_handle);

static SYSTEM_STATUS OpenAndAttachDBs(
                                DBC_IBSI_DB_INFO *db_info,
                                DBC_IBSI_SOURCE_DB_MASK src_db_mask,
                                DBC_DB_ACCESS_TYPE access_type,
                                BOOLEAN reuse_handle,
                                sqlite3 **db_handle);

static BOOLEAN IsClientValidationRequired(DBC_SOURCE_DB source_db, DBC_IBSI_CLIENT_INFO   *dbc_client_info);
static BOOLEAN IsClientNotificationRequired(uint32_t event, DBC_CLIENT_INFO   *client_info);
static DBC_DB_MASK GetDBMaskFromDBSource(DBC_SOURCE_DB source);
static BOOLEAN checkRequired(USHORT dir_db_type, DBC_IBSI_SOURCE_DB_MASK db_mask);

/*################################# DEFINES##############################*/

#define DBC_CLIENT_HANDLE_PREFIX    (0xCC)

/*############################# GLOBAL VARIABLES ##########################*/

static bool f_dbc_initialized = FALSE;

static USHORT f_num_pvr_clients = 0;
static DBC_IBSI_CLIENT_INFO f_dbc_ibsi_client_info[ DBC_MAX_NUMBER_OF_CLIENT ] = {{ 0 }};

/* semaphore to protect client information */
static sem_t  f_dbc_sem_client_access;

/* semaphore for write access */
static sem_t f_client_db_write_access_sem = {{0}};

/*  TODO: these has tobe removed once dependency on evo event db
    and db client is removed */
/* semaphore for write/read access to avoid the race condtion with the all legacy engine SQL Query Handler */
static sem_t f_client_db_write_access_sem_sync = {{0}};

/*  TODO: these has tobe removed once dependency on evo event db
    and db client is removed */
/* semaphore for write/read access to avoid the race condtion with the all legacy engine SQL Query Handler */
static sem_t f_client_db_read_access_sem_sync = {{0}};

/* semaphore to protect the db accessing (db_info structure)*/
static sem_t f_dbc_sem_db_access;

/* semaphore to protect the directory db list while Updates are happening from MHSI and Clients are releasing db list */
sem_t f_dbc_sem_db_list_access;

bool g_dbc_pvrdb_ready = false;

/*############################ FUNCTION DEFINITION #########################*/

SYSTEM_STATUS DBC_Init(void)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    int32_t       status;
    USHORT index = 0;

    DB_DECLARE_FUNCTION ("DBC_Init");

    DB_LOG_FN_ENTRY();

    if(f_dbc_initialized == TRUE)
    {
        DB_LOG_INFO1(("DBC is already initialized"));
        return_status = DP_API_STATUS_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK((status = sem_init(&f_dbc_sem_client_access, 0, 1))))
    {
        DB_LOG_FATAL(("sem_init() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK((status = sem_init(&f_dbc_sem_db_access, 0, 1))))
    {
        DB_LOG_FATAL(("sem_init() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK((status = sem_init(&f_client_db_write_access_sem, 0, 1))))
    {
        DB_LOG_FATAL(("sem_init() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK((status = sem_init(&f_client_db_write_access_sem_sync, 0, 1))))
    {
        DB_LOG_FATAL(("sem_init() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = sem_init(&f_client_db_read_access_sem_sync, 0, 1))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = sem_init(&f_dbc_sem_db_list_access, 0, 1))))
    {
        DB_LOG_FATAL(("sem_init() failed with 0x%08X for f_dbc_sem_db_list_access", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem_client_access))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        /* Reset all client information */
        memset(f_dbc_ibsi_client_info, 0x00, sizeof(f_dbc_ibsi_client_info));

        /* Release client lock */
        if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem_client_access))))
        {
            DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = DP_API_STATUS_OK;
            for(; index < DBC_MAX_NUMBER_OF_CLIENT; index++)
            {
                if(!SYSTEM_STATUS_IS_OK((status = sem_init(
                    &f_dbc_ibsi_client_info[index].read_access_sem,
                    0, DBC_MAX_NUMBER_OF_DB_HANDLES))))
                {
                    DB_LOG_FATAL(("sem_init() failed with 0x%08X", status));

                    /* This statement is to avoid empty block in case of release mode */
                    return_status = DP_API_STATUS_NOT_OK;
                    break;
                }
            }

            if (return_status == DP_API_STATUS_OK)
                f_dbc_initialized = TRUE;
        }
    }

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

SYSTEM_STATUS DBC_RegisterClient( DBC_CLIENT_INFO *client_info,
                                         DBC_CLIENT_HANDLE *client_handle)
{
    SYSTEM_STATUS  return_status = DP_API_STATUS_NOT_OK;
    int32_t        status;
    uint32_t       client_index;
    uint32_t       empty_client_slot;
    bool           is_client_registered = FALSE;

    DB_DECLARE_FUNCTION ("DBC_RegisterClient");
    DB_LOG_FN_ENTRY();

    if (TRUE != f_dbc_initialized)
    {
        DB_LOG_FATAL(("DBC is not initialized."));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if ((NULL == client_info) || (NULL == client_handle))
    {
        DB_LOG_ERROR(("Invalid parameters client_params: 0x%08X, client_handle: 0x%08X",
            client_info, client_handle));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem_client_access))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        DB_LOG_PARAMS(("client_info: 0x%08X, name: [%s], callback: 0x%08X",
            client_info, client_info->name, client_info->callback));

        /* Loop through and check for empty slot and duplicate client */
        empty_client_slot = DBC_MAX_NUMBER_OF_CLIENT;
        for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
        {
            /* Client name or callback matches */
            if ((f_dbc_ibsi_client_info[client_index].info.callback == client_info->callback) &&
                (0 == strncmp(
                        (const char *)f_dbc_ibsi_client_info[client_index].info.name,
                        (const char *)client_info->name,
                        (size_t)DBC_MAX_CLIENT_NAME_LENGTH)))
            {
                is_client_registered = TRUE;
                break;
            }

            if ((DBC_MAX_NUMBER_OF_CLIENT == empty_client_slot) &&
                ((DBC_CLIENT_HANDLE)NULL == f_dbc_ibsi_client_info[client_index].handle))
            {
                empty_client_slot = client_index;
            }
        }

        if (TRUE == is_client_registered)
        {
            DB_LOG_WARN(("Given client \"%s\" with callback: 0x%08X already exits",
                client_info->name, client_info->callback));

            *client_handle = f_dbc_ibsi_client_info[client_index].handle;
            return_status = DP_API_STATUS_OK;
        }
        else if (DBC_MAX_NUMBER_OF_CLIENT == empty_client_slot)
        {
            DB_LOG_ERROR(("Maximum client count %d reached, client registration failed.",
                DBC_MAX_NUMBER_OF_CLIENT));

            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            /* Copy client details */
            strncpy(
                (char *)&(f_dbc_ibsi_client_info[empty_client_slot].info.name[0]),
                (const char *)client_info->name,
                (size_t)DBC_MAX_CLIENT_NAME_LENGTH);

            f_dbc_ibsi_client_info[empty_client_slot].info.callback = client_info->callback;

            DP_CREATE_UNIQUE_HANDLE(
                f_dbc_ibsi_client_info[empty_client_slot].handle,
                DBC_CLIENT_HANDLE_PREFIX,
                empty_client_slot);

            f_dbc_ibsi_client_info[empty_client_slot].info.db_mask = client_info->db_mask;
            if(((client_info->db_mask) & DBC_DB_PLANNER_MASK) == DBC_DB_PLANNER_MASK)
            {
                f_num_pvr_clients++;
            }

            *client_handle = f_dbc_ibsi_client_info[empty_client_slot].handle;

            return_status = DP_API_STATUS_OK;
        }

        /* Release client lock */
        if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem_client_access))))
        {
            DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

   }

    if (NULL != client_handle) {
    DB_LOG_INFO1(("client_info: 0x%08X, name: [%s] *client_handle: 0x%08X",
        client_info, client_info->name, *client_handle));
    }

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

USHORT DBC_GetNumPvrClients()
{
    return f_num_pvr_clients;
}

SYSTEM_STATUS DBC_DeRegisterClient ( DBC_CLIENT_HANDLE client_handle)
{
    SYSTEM_STATUS  return_status = DP_API_STATUS_NOT_OK;
    int32_t        status;
    DBC_IBSI_CLIENT_INFO    *client_info = NULL;

    DB_DECLARE_FUNCTION ("DBC_DeRegisterClient");
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("client_handle: 0x%08X", client_handle));

    if (TRUE != f_dbc_initialized)
    {
        DB_LOG_FATAL(("DBC is not initialized."));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem_client_access))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (NULL == (client_info = GetClientInfo(client_handle)))
        {
            DB_LOG_ERROR(("GetClientInfo(client_handle: 0x%08X) return NULL",
                client_handle));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            memset(client_info, 0x00, sizeof(DBC_IBSI_CLIENT_INFO));
            return_status = DP_API_STATUS_OK;
        }

        /* Release client lock */
        if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem_client_access))))
        {
            DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

   }

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

static BOOLEAN IsClientValidationRequired(DBC_SOURCE_DB source_db, DBC_IBSI_CLIENT_INFO   *dbc_client_info)
{
    BOOLEAN validation_required = FALSE;

    DB_DECLARE_FUNCTION ("IsValidationRequired");
    DB_LOG_FN_ENTRY();

    if((dbc_client_info->handle == (DBC_CLIENT_HANDLE)NULL) || (dbc_client_info->info.callback == NULL))
    {
        DB_LOG_WARN(("Either client handle or client callback is NULL"));
        goto Exit;
    }

    switch(source_db)
    {
        case DBC_SOURCE_DB_EVENT:
            validation_required = IS_IBSI_DB_SET(dbc_client_info->info.db_mask);
            break;
        case DBC_SOURCE_DB_PVR:
            validation_required = IS_PLANNER_DB_SET(dbc_client_info->info.db_mask);
            break;
        case DBC_SOURCE_DB_SERVICE:
            validation_required = IS_SERVICE_DB_SET(dbc_client_info->info.db_mask);
            break;
        default:
            DB_LOG_FATAL(("IsValidationRequired() : Invalid source_db[%d]", source_db));
            break;
    }

    DB_LOG_PARAMS(("source_db: %d, db_mask: 0x%x  validation_required=%d", source_db, dbc_client_info->info.db_mask, validation_required));

Exit:
    DB_LOG_FN_EXIT (DP_API_STATUS_OK);
    return validation_required;


}
static BOOLEAN IsClientNotificationRequired(uint32_t event, DBC_CLIENT_INFO   *client_info)
{
    BOOLEAN notification_required = FALSE;

    DB_DECLARE_FUNCTION ("IsClientNotificationRequired");
    DB_LOG_FN_ENTRY();

    switch(event)
    {
        case EVENT_IBSI_DB_OPENED:
        case EVENT_IBSI_DB_CLOSED:
        case EVENT_IBSI_DB_LANG_CHANGE:
        case EVENT_IBSI_DB_SCHEDULE_COMPLETED:
        case EVENT_IBSI_DB_SCHEDULE_FAILED:
            notification_required = IS_IBSI_DB_SET(client_info->db_mask);
            break;

        case EVENT_DBP_DB_CREATED:
        case EVENT_DBP_DB_CLOSED:
        case EVENT_DBP_DB_UPDATED:
        case EVENT_DBP_REMAINDER_UPDATED:
        case EVENT_DBP_REC_UPDATED:
        case EVENT_DBB_DB_CREATED:
        case EVENT_DBB_DB_CLOSED:
        case EVENT_DBP_REGISTERED_PROPERTY_UPDATED:
            notification_required = IS_PLANNER_DB_SET(client_info->db_mask);
            break;

        case EVENT_DBS_BAT_UPDATED:
        case EVENT_DBS_SERVICE_LOGO_DB_UPDATED:
        case EVENT_DBS_SDT_UPDATED:
        case EVENT_DBS_NIT_SUB_TABLE_SIGN_FAILED:
        case EVENT_DBS_NIT_UPDATED:
        case EVENT_DBS_TOT_UPDATED:
        case EVENT_DBS_FAV_UPDATED:
        case EVENT_DBS_BLK_UPDATED:
        case EVENT_DBS_SVC_LIST_STATUS:
        case EVENT_DBS_EPG_LANG_UPDATED:
        case EVENT_DBS_EITREF_UPDATED:
        case EVENT_DBS_EITSCH_UPDATED:
        case EVENT_DBS_EITPF_UPDATED:
        case EVENT_DBS_ONS_NEW_TS_FOUND:
        case EVENT_DBS_ONS_NEW_TS_FOUND_EX:
        case EVENT_DBS_ONS_NEW_CHANNEL_FOUND:
        case EVENT_DBS_ONS_SEARCH_STOP:
        case EVENT_DBS_SERVICE_KEY_UPDATED:
            notification_required = IS_SERVICE_DB_SET(client_info->db_mask);
            break;

        default:
            DB_LOG_FATAL(("IsClientNotificationRequired() : Invalid event[0x%x]", event));
            break;
    }

    DB_LOG_PARAMS(("event: 0x%x, db_mask: 0x%x  notification_required=%d", event, client_info->db_mask, notification_required));

    DB_LOG_FN_EXIT (DP_API_STATUS_OK);
    return notification_required;
}

SYSTEM_STATUS DBC_NotifyClient (
                    DBC_CLIENT_HANDLE       client_handle,
                    uint32_t                event,
                    void *                  payload)
{
    SYSTEM_STATUS  return_status = DP_API_STATUS_NOT_OK;
    int32_t                   status;
    DBC_IBSI_CLIENT_INFO *      client_info = NULL;
    uint32_t                 client_index = 0;

    DB_DECLARE_FUNCTION ("DBC_NotifyClient");
    DB_LOG_FN_ENTRY();
    DB_LOG_PARAMS(("client_handle: 0x%08X, event: 0x%08X, payload: 0x%08X",
        client_handle, event, payload));

    if (TRUE != g_db_initialized) /* do we need this ? */
    {
        DB_LOG_FATAL(("DB is not initialized."));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem_client_access))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (event == EVENT_DBP_DB_CREATED)
        {
            g_dbc_pvrdb_ready = true;
        }
        else if (event == EVENT_DBP_DB_CLOSED)
        {
            g_dbc_pvrdb_ready = false;
        }

        if (DP_API_INVALID_HANDLE == client_handle)
        {
            /* Inform all clients */
            for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
            {
                /* Client name or callback matches. */
                if ( ((DBC_CLIENT_HANDLE)NULL != f_dbc_ibsi_client_info[client_index].handle) &&
                    ((DBC_CallbackFunction)NULL != f_dbc_ibsi_client_info[client_index].info.callback) &&
                    (TRUE == IsClientNotificationRequired(event, &(f_dbc_ibsi_client_info[client_index].info))))
                {
                    DB_LOG_INFO1(("Client handle: 0x%08X notified event: 0x%08X, payload: 0x%08X",
                        f_dbc_ibsi_client_info[client_index].handle, event, payload));

                    (void)f_dbc_ibsi_client_info[client_index].info.callback(f_dbc_ibsi_client_info[client_index].handle, event, payload);
                }

            }
            return_status = DP_API_STATUS_OK;
        }
        else if (NULL == (client_info = GetClientInfo(client_handle)))
        {
            DB_LOG_ERROR(("GetClientInfo(client_handle: 0x%08X) return NULL",
                client_handle));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else if(TRUE == IsClientNotificationRequired(event, &(client_info->info)))
        {
            return_status = DP_API_STATUS_OK;

            DB_LOG_INFO1(("Client handle: 0x%08X notified event: 0x%08X, payload: 0x%08X",
                client_info->handle, event, payload));

            (void)client_info->info.callback(client_info->handle, event, payload);
        }
        else
        {
            DB_LOG_ERROR(("IsClientNotificationRequired return FALSE : client_handle",
                client_info->handle));
            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

        /* Release client lock */
        if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem_client_access))))
        {
            DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
    }

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

SYSTEM_STATUS DBC_IBSI_AcquireDBAccess(DBC_CLIENT_HANDLE client_handle,
                                            DBC_IBSI_SOURCE_DB_MASK src_db_mask,
                                            DBC_DB_ACCESS_TYPE access_type,
                                            sqlite3 **db_handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBC_IBSI_CLIENT_INFO *client_info = NULL;

    DB_DECLARE_FUNCTION ("DBC_IBSI_AcquireDBAccess");
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("client_handle: 0x%08X, source_db: %d, access_type: %d, db_handle: 0x%08X",
        client_handle, src_db_mask, access_type, db_handle));

    if (TRUE != g_db_initialized)
    {
        DB_LOG_FATAL(("DB is not initialized"));
        status = DP_API_STATUS_NOT_INITIALIZED;
        goto Exit;
    }

    if ((access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
        (access_type >= DBC_DB_ACCESS_TYPE_LAST) ||
        (src_db_mask == DBC_IBSI_SOURCE_DB_UNDEFINED))
    {
        DB_LOG_ERROR(( "source_db: %d or access_type: %d is invalid",
            src_db_mask, access_type ));
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    client_info = GetClientInfo(client_handle);
    if (NULL == client_info)
    {
        DB_LOG_ERROR(( "Client is not Registered. Client Handle: 0x%08X",
            client_handle));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    /* This is to block the clients */
    status = AquireDBAccess(client_info, access_type);
    if (DP_API_STATUS_OK != status)
    {
        DB_LOG_ERROR(( "DB acquire access not available" ));
        goto Exit;
    }

    status = GetDBHandle(client_info, src_db_mask, access_type, db_handle);
    if ((DP_API_STATUS_OK != status) &&
        (DP_API_STATUS_NEW_DB_HANDLE != status))
    {
        DB_LOG_ERROR(( "failed to get db handle .. status %x", status));
        if (DP_API_STATUS_OK != ReleaseDBAccess(client_info, access_type))
        {
            DB_LOG_ERROR(( "DB release access failed..." ));
        }
        goto Exit;
    }

Exit:
   DB_LOG_WARN(("client_handle: 0x%08X, source_db: %d, db_handle: 0x%08X",
        client_handle, src_db_mask, *db_handle));
    DB_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS DBC_IBSI_ReleaseDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **db_handle)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    DBC_IBSI_CLIENT_INFO *client_info = NULL;
    DBC_IBSI_DB_INFO *db_info = NULL;

    DB_DECLARE_FUNCTION ("DBC_IBSI_ReleaseDBAccess");
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("client_handle: 0x%08X, access_type: %d",
        client_handle, access_type));

    DB_LOG_WARN(("stmt_handle->db_handle: 0x%08X",*db_handle));

    /*
     * NOTE: THIS INTERFACE DOES NOT TAKE SEM LOCK AND RELEASE
     * This is different from other interfaces
     * of client because parallel request to read DB should be allowed, this
     * semaphore will serialize the request.
     *
     * ASSUMPTION: Moreover it is not expected to de-register a client once
     * register in Evolution.
     */

    if (TRUE != g_db_initialized)
    {
        DB_LOG_FATAL(("DB is not initialized."));
        status = DP_API_STATUS_NOT_INITIALIZED;
        goto Exit;
    }

    if ((access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
              (access_type >= DBC_DB_ACCESS_TYPE_LAST))
    {
        DB_LOG_ERROR(("access_type: %d is invalid", access_type));

        /* This statement is to avoid empty block in case of release mode */
        status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    client_info = GetClientInfo(client_handle);
    if (NULL == client_info)
    {
        DB_LOG_ERROR(("GetClientInfo(client_handle: 0x%08X) return NULL",
            client_handle));
        /* This statement is to avoid empty block in case of release mode */
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem_db_access))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    /* get index to reset in use bit */
    db_info = GetDBInfo(client_info, db_handle);
    if (NULL == db_info)
    {
        DB_LOG_ERROR(("No DB Handle found for client_handle: 0x%08X", client_handle));
        status = DP_API_STATUS_NOT_OK;
        if (!SYSTEM_STATUS_IS_OK((sem_post(&f_dbc_sem_db_access))))
        {
            DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));
        }
        goto Exit;
    }

    db_info->in_use = FALSE;
    *db_handle = NULL;

    DB_LOG_PARAMS(("db_info->in_use: %d",db_info->in_use));

    if (!SYSTEM_STATUS_IS_OK((sem_post(&f_dbc_sem_db_access))))
    {
        DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));
    }

    status = ReleaseDBAccess(client_info, access_type);
    if (DP_API_STATUS_OK != status)
    {
        DB_LOG_ERROR(("DB_IBSI_ReleaseDBAccess(access_type: %d) \
            failed with 0x%08X", access_type, status));
        status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        DB_LOG_WARN(("DB_IBSI_ReleaseDBAccess(access_type: %d) \
            success with 0x%08X", access_type, status));
    }

Exit:
    DB_LOG_FN_EXIT (status);
    return (status);
}

SYSTEM_STATUS DBC_IBSI_AttachAvailableDBs(
                                        DBC_CLIENT_HANDLE client_handle,
                                        sqlite3 **db_handle)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    DBC_IBSI_CLIENT_INFO *client_info = NULL;
    DBC_IBSI_DB_INFO *db_info = NULL;

    DB_DECLARE_FUNCTION ("DBC_IBSI_AttachAvailableDBs");
    DB_LOG_FN_ENTRY();

    if (NULL == db_handle)
    {
        DB_LOG_ERROR(( "Invalid parameters.."));
        return_status = DP_API_STATUS_INVALID_PARAMETER;
        goto Exit;
    }

    if (TRUE != g_db_initialized)
    {
        DB_LOG_FATAL(("DB is not initialized"));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
        goto Exit;
    }

    client_info = GetClientInfo(client_handle);
    if (NULL == client_info)
    {
        DB_LOG_ERROR(( "Client is not Registered. Client Handle: 0x%08X",
            client_handle));
        return_status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    db_info = GetDBInfo(client_info, db_handle);
    if (NULL != db_info)
    {
        /* attach available DB's (Includes recently downloaded DB's) with the same handle*/
        return_status = DB_IBSI_OpenDBs( db_info->db_mask, db_info->access_type,
                                        &db_info->db_handle);

        if (SYSTEM_STATUS_IS_OK(return_status))
        {
            DB_LOG_INFO1(("client_handle: 0x%08X, access_type: %d, source_db: %d, \
                *db_handle: 0x%08X", client_info->handle, db_info->access_type,
                                db_info->db_mask, db_info->db_handle));
            return_status = DP_API_STATUS_OK;
        }
    }

Exit:
    DB_LOG_FN_EXIT(return_status);
    return return_status;
}

/*
 * \brief  DBC_IBSI_DB_OpenAcknowledgement
 *         (1)set the ack_dir_db_opened flag for the input client handle
 *         (2)varify all registered clients ack_dir_db_opened value
 *         (3)notify/ack mhsi of oben db
 */
SYSTEM_STATUS DBC_IBSI_DB_OpenAcknowledgement(DBC_CLIENT_HANDLE client_handle,
                                                  DBC_IBSI_INFO *ibsi_info)
{
    uint32_t              client_index;
    bool                  ack_dir_db_opened_flag = FALSE;
    DBC_IBSI_CLIENT_INFO  *client_info = NULL;
    char                  *dir_db_path = NULL;
    SYSTEM_STATUS         status = DP_API_STATUS_OK;
    char                  *sub_string = NULL;/*required for strstr_s*/

    DB_DECLARE_FUNCTION ("DBC_IBSI_DB_OpenAcknowledgement");
    DB_LOG_FN_ENTRY();

    if (NULL == ibsi_info)
    {
        DB_LOG_ERROR(( "Null payload",
                     client_handle));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }
    client_info = GetClientInfo(client_handle);
    if (NULL == client_info)
    {
        DB_LOG_ERROR(( "Client is not Registered. Client Handle: 0x%08X",
                     client_handle));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    DB_LOG_INFO1(("DBName[%s] ClientName[%s] DirDbType[%d]", ibsi_info->file_name,
                    client_info->info.name, ibsi_info->dir_db_type));

#ifdef ENABLE_SAFEC_LIB_SUPPORT
    if (EOK != strstr_s((char*)ibsi_info->file_name,
                                    strnlen_s((char*)ibsi_info->file_name, IBSI_MAX_FILE_NAME_LENGTH),
                                    (const char *)DIRECTORY_DB_FILE_NAME_PREFIX,
                                    DIRECTORY_DB_FILE_NAME_PREFIX_LENGTH,
                                    &sub_string))
#else
    if(NULL == (sub_string = strstr((const char *)ibsi_info->file_name, (const char *)DIRECTORY_DB_FILE_NAME_PREFIX)))
#endif
    {
        DB_LOG_ERROR(("Not a Directory DB update(%s), skip open Ack to mhsi [Client - %s]!!", ibsi_info->file_name, client_info->info.name));
        goto Exit;
    }

    //Set ack_dir_db_opened flag to indicate the client ready to ack open to mhsi
    client_info->info.ack_db_opened = DBC_DB_IBSI_MASK;

    //Validate all registered clients for IBSI are ready to ack the open to mhsi
    for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
    {
        //Check only the Registered clients for IBSI
        if(((DBC_CLIENT_HANDLE)NULL != f_dbc_ibsi_client_info[client_index].handle) &&
            ((DBC_CallbackFunction)NULL != f_dbc_ibsi_client_info[client_index].info.callback) &&
            (IS_IBSI_DB_SET(f_dbc_ibsi_client_info[client_index].info.db_mask)))
        {

            if (DBC_DB_IBSI_MASK == f_dbc_ibsi_client_info[client_index].info.ack_db_opened)
            {
                ack_dir_db_opened_flag = TRUE;
            }
            else
            {
                ack_dir_db_opened_flag = FALSE;
                DB_LOG_ERROR(("(%s) [Client - %s] Not gonna Ack Since Client:%s is not ready !!\n", ibsi_info->file_name, client_info->info.name,
                       f_dbc_ibsi_client_info[client_index].info.name));
                break;
            }

        }
    }

    if (TRUE == ack_dir_db_opened_flag)
    {
        DB_LOG_INFO1(("(%s) by [%s] clients are ready acknowledge open to mhsi!!\n", ibsi_info->file_name, client_info->info.name));
        dir_db_path = DB_DIR_GetDBPath();
        IBSIAPIDBOpened((char *)ibsi_info->file_name, dir_db_path, ibsi_info->dir_db_type);

        //Reset ack_dir_db_opened flag of all the clients to false.
        for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
        {
            f_dbc_ibsi_client_info[client_index].info.ack_db_opened &= (~(DBC_DB_IBSI_MASK));
        }
    }

Exit:
    DB_LOG_FN_EXIT(status);
    return status;
}

static BOOLEAN checkRequired(USHORT dir_db_type, DBC_IBSI_SOURCE_DB_MASK db_mask)
{
    BOOLEAN required_flag = FALSE;

    if (dir_db_type == IBSI_DIR_DB_BASIC)
    {
        if (((db_mask & DBC_IBSI_SOURCE_DB_EVENT) == DBC_IBSI_SOURCE_DB_EVENT)
            || ((db_mask & DBC_IBSI_SOURCE_DB_EVENT_STRING) == DBC_IBSI_SOURCE_DB_EVENT_STRING))
        {
            required_flag = TRUE;
        }
    }
    else if (dir_db_type == IBSI_DIR_DB_RMD)
    {
         if (((db_mask & DBC_IBSI_SOURCE_DB_RICH_METADATA) == DBC_IBSI_SOURCE_DB_RICH_METADATA)
            || ((db_mask & DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING) == DBC_IBSI_SOURCE_DB_RICH_METADATA_STRING)
            || ((db_mask & DBC_IBSI_SOURCE_DB_ENC) == DBC_IBSI_SOURCE_DB_ENC)
            || ((db_mask & DBC_IBSI_SOURCE_DB_SERVICE_LOGO) == DBC_IBSI_SOURCE_DB_SERVICE_LOGO))
        {
            required_flag = TRUE;
        }
    }

    return required_flag;
}

/*
 * \brief  DBC_CleanUpDBHandles - This API is used to clean both IBSI & PVR DBs
 *         (1)clean up the db handles of specified client.
 *         (2)verify all registered clients closed the associated db handles.
 */
SYSTEM_STATUS DBC_CleanUpDBHandles(DBC_CLIENT_HANDLE client_handle,
                                      DBC_INFO *dbc_info)
{
    uint32_t       client_index;
    uint32_t       client_db_index;
    bool           ack_basic_db_closed_flag = false;
    bool           ack_rmd_db_closed_flag = false;
    DBC_IBSI_CLIENT_INFO *client_info = NULL;
    char          *dir_db_path = NULL;
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    DBC_DB_MASK db_close_mask = DBC_DB_UNDEFINED_MASK;
    bool basic_closed = false, rmd_closed = false;

    DB_DECLARE_FUNCTION ("DBC_CleanUpDBHandles");
    DB_LOG_FN_ENTRY();

    if (NULL == dbc_info)
    {
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    client_info = GetClientInfo(client_handle);
    if (NULL == client_info)
    {
        DB_LOG_ERROR(( "Client is not Registered. Client Handle: 0x%08X",
            client_handle));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    DB_LOG_INFO1(("client requested clean up for source:%d \n",dbc_info->source_db));

    db_close_mask = GetDBMaskFromDBSource(dbc_info->source_db);

    if(DBC_DB_UNDEFINED_MASK == db_close_mask)
    {
        DB_LOG_ERROR(( "Source DB is invalid: %d", dbc_info->source_db));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    if(dbc_info->source_db != DBC_SOURCE_DB_PVR)
    {
    	DB_LOG_WARN(("Client Handle: 0x%08X, dir_db_type: %d", client_handle,dbc_info->data.ibsi_info.dir_db_type));
        /*close all the db's if its not in use*/
        for (client_db_index = 0; client_db_index < DBC_MAX_NUMBER_OF_DB_HANDLES; client_db_index++)
        {
            DB_LOG_WARN(("index: %d db_handle: 0x%08X, db_mask: 0x%08X, dir_db_type: %d", client_db_index, client_info->db_info[client_db_index].db_handle,client_info->db_info[client_db_index].db_mask,dbc_info->data.ibsi_info.dir_db_type));

            if ((client_info->db_info[client_db_index].db_mask != DBC_IBSI_SOURCE_DB_SERVICE) &&
                (TRUE == checkRequired( dbc_info->data.ibsi_info.dir_db_type, client_info->db_info[client_db_index].db_mask)))
            {
                if (FALSE == client_info->db_info[client_db_index].in_use)
                {
                    if (client_info->db_info[client_db_index].db_handle &&
                        (DP_API_STATUS_OK != (status = DB_IBSI_CloseDBs(&client_info->db_info[client_db_index].db_handle))))
                    {
                        DB_LOG_ERROR(("client_handle: 0x%08X, access_type: %d, source_db: %d,"
                            "*db_handle: 0x%08X", client_info->handle, client_info->db_info[client_db_index].access_type,
                            client_info->db_info[client_db_index].db_mask, client_info->db_info[client_db_index].db_handle));
                        status = DP_API_STATUS_NOT_OK;
                        break;
                    }
                }
                else
                {
                         DB_LOG_ERROR(( "Client holding inUse DB handle. Client Handle: 0x%08X",
                             client_handle));
                     status = DP_API_STATUS_NOT_OK;
                     break;
                }
            }
            else
            {
                DB_LOG_WARN(( "check not required ignored....Client Handle[0x%08X] client_info->db_info[client_db_index].db_mask[0x%X]\n",
                         client_handle, client_info->db_info[client_db_index].db_mask));
            }
         }
    }
    if (status == DP_API_STATUS_NOT_OK)
        goto Exit;

        //Set ack_dir_db_closed flag to indicate the client ready to ack close to mhsi
        if (dbc_info->data.ibsi_info.dir_db_type == IBSI_DIR_DB_BASIC)
        {
            client_info->info.ack_basic_db_closed |= db_close_mask;
        }
        else if (dbc_info->data.ibsi_info.dir_db_type == IBSI_DIR_DB_RMD)
        {
            client_info->info.ack_rmd_db_closed |= db_close_mask;
        }

    //Validate all registered clients are ready to close
    for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
    {
        //Check only the Registered clients
        if(IsClientValidationRequired(dbc_info->source_db, &(f_dbc_ibsi_client_info[client_index])))
        {
            if (dbc_info->data.ibsi_info.dir_db_type == IBSI_DIR_DB_BASIC)
            {
                if((f_dbc_ibsi_client_info[client_index].info.ack_basic_db_closed & db_close_mask) == db_close_mask)
                {
                    ack_basic_db_closed_flag = TRUE;
                }
                else
                {
                    ack_basic_db_closed_flag = FALSE;

                    DB_LOG_ERROR(("source_db[%d], BASIC  : (%s) [Client - %s] Not Ack closed, Since Client:%s is not ready !!\n", dbc_info->source_db,
                                                                    (dbc_info->source_db == DBC_SOURCE_DB_PVR) ? dbc_info->data.planner_info.file_name: dbc_info->data.ibsi_info.file_name,
                                                                    client_info->info.name,
                                                                    f_dbc_ibsi_client_info[client_index].info.name));
                    break;
                }
            }
            else if (dbc_info->data.ibsi_info.dir_db_type == IBSI_DIR_DB_RMD)
            {
                if((f_dbc_ibsi_client_info[client_index].info.ack_rmd_db_closed & db_close_mask) == db_close_mask)
                {
                    ack_rmd_db_closed_flag = TRUE;
                }
                else
                {
                    ack_rmd_db_closed_flag = FALSE;

                    DB_LOG_ERROR(("source_db[%d], RMD  : (%s) [Client - %s] Not Ack closed, Since Client:%s is not ready !!\n", dbc_info->source_db,
                                                                    (dbc_info->source_db == DBC_SOURCE_DB_PVR) ? dbc_info->data.planner_info.file_name: dbc_info->data.ibsi_info.file_name,
                                                                    client_info->info.name,
                                                                    f_dbc_ibsi_client_info[client_index].info.name));
                    break;
                }
            }
        }
    }

    for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
    {
        //Check only the Registered clients
        if(IsClientValidationRequired(dbc_info->source_db, &(f_dbc_ibsi_client_info[client_index])))
        {
            if ((f_dbc_ibsi_client_info[client_index].info.ack_basic_db_closed & db_close_mask) == db_close_mask)
            {
                basic_closed = true;
            }
            else
            {
                basic_closed = false;
            }

            if ((f_dbc_ibsi_client_info[client_index].info.ack_rmd_db_closed & db_close_mask) == db_close_mask)
            {
                rmd_closed = true;
            }
            else
            {
                rmd_closed = false;
            }

            DB_LOG_INFO1(("source_db[%d] : (%s) Ack_Basic = %d, Ack_Rmd = %d for Client:%s \n", dbc_info->source_db,
                                                            (dbc_info->source_db == DBC_SOURCE_DB_PVR) ? dbc_info->data.planner_info.file_name: dbc_info->data.ibsi_info.file_name,
                                                            basic_closed,
                                                            rmd_closed,
                                            f_dbc_ibsi_client_info[client_index].info.name));

        }
    }

    if ((TRUE == ack_basic_db_closed_flag) || (TRUE == ack_rmd_db_closed_flag))
    {
        if(dbc_info->source_db != DBC_SOURCE_DB_PVR)
        {
            DB_LOG_INFO1(("(%s) clients are ready to acknowledge close to mhsi!!\n",dbc_info->data.ibsi_info.file_name));
            DB_DIR_UpdateMasterDirDB((const char *)dbc_info->data.ibsi_info.file_name,
                                    dbc_info->data.ibsi_info.dir_db_type);
            dir_db_path = DB_DIR_GetDBPath();
            IBSIAPICloseDB((char *)dbc_info->data.ibsi_info.file_name, (char *)dir_db_path, dbc_info->data.ibsi_info.dir_db_type);
        }
        else
        {
            DB_LOG_INFO1(("(%s) clients are ready to acknowledge close to Planner DB!!\n",dbc_info->data.planner_info.file_name));
            /*TBD - Below API should be uncommented once all planner DB clients hadle Planner DB Open and close notifications*/
            /*DBP_ConfirmStopDeviceActivity();*/
        }

        //Reset ack_dir_db_closed flag of all the clients to false.
        if(TRUE == ack_basic_db_closed_flag)
        {
            for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
            {
                f_dbc_ibsi_client_info[client_index].info.ack_basic_db_closed &= ~ (db_close_mask);

            }
        }
        else if (TRUE == ack_rmd_db_closed_flag)
        {
            for (client_index = 0; client_index < DBC_MAX_NUMBER_OF_CLIENT; client_index++)
            {
                f_dbc_ibsi_client_info[client_index].info.ack_rmd_db_closed &= ~ (db_close_mask);
            }
        }
    }

Exit:
    DB_LOG_FN_EXIT(status);
    return status;
}

/*
 * \brief  DBC_CleanUpLangDBHandles - This API is used to clean IBSI DBs
 *         (1)clean up the db handles of specified client.
 *         (2)verify all registered clients closed the associated db handles.
 */
SYSTEM_STATUS DBC_CleanUpLangDBHandles(DBC_CLIENT_HANDLE client_handle,
                                      DBC_INFO *dbc_info)
{
    uint32_t       client_db_index;
    DBC_IBSI_CLIENT_INFO *client_info = NULL;
    SYSTEM_STATUS   status = DP_API_STATUS_OK;
    DBC_DB_MASK db_close_mask = DBC_DB_UNDEFINED_MASK;
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    char active_dir_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    char rmd_db_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    MHSI_API_STATUS mhsi_api_status = MHSI_API_STATUS_NOT_OK;
#endif
    DB_DECLARE_FUNCTION ("DBC_CleanUpLangDBHandles");
    DB_LOG_FN_ENTRY();

    if (NULL == dbc_info)
    {
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    client_info = GetClientInfo(client_handle);
    if (NULL == client_info)
    {
        DB_LOG_ERROR(( "Client is not Registered. Client Handle: 0x%08X",
            client_handle));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    DB_LOG_INFO1(("client requested clean up for source:%d \n",dbc_info->source_db));

    db_close_mask = GetDBMaskFromDBSource(dbc_info->source_db);

    if(DBC_DB_UNDEFINED_MASK == db_close_mask)
    {
        DB_LOG_ERROR(( "Source DB is invalid: %d", dbc_info->source_db));
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    if(dbc_info->source_db != DBC_SOURCE_DB_PVR)
    {
        DB_LOG_WARN(("Client Handle: 0x%08X, dir_db_type: %d", client_handle,dbc_info->data.ibsi_info.dir_db_type));
        /*close all the db's if its not in use*/
        for (client_db_index = 0; client_db_index < DBC_MAX_NUMBER_OF_DB_HANDLES; client_db_index++)
        {
            DB_LOG_WARN(("index: %d db_handle: 0x%08X, db_mask: 0x%08X, dir_db_type: %d", client_db_index, client_info->db_info[client_db_index].db_handle,client_info->db_info[client_db_index].db_mask,dbc_info->data.ibsi_info.dir_db_type));

            if ((client_info->db_info[client_db_index].db_mask != DBC_IBSI_SOURCE_DB_SERVICE) &&
                (TRUE == checkRequired( dbc_info->data.ibsi_info.dir_db_type, client_info->db_info[client_db_index].db_mask)))
            {
                if (FALSE == client_info->db_info[client_db_index].in_use)
                {
                    if (client_info->db_info[client_db_index].db_handle &&
                        (DP_API_STATUS_OK != (status = DB_IBSI_CloseDBs(&client_info->db_info[client_db_index].db_handle))))
                    {
                        DB_LOG_ERROR(("client_handle: 0x%08X, access_type: %d, source_db: %d,"
                            "*db_handle: 0x%08X", client_info->handle, client_info->db_info[client_db_index].access_type,
                            client_info->db_info[client_db_index].db_mask, client_info->db_info[client_db_index].db_handle));
                        status = DP_API_STATUS_NOT_OK;
                        break;
                    }
                }
                else
                {
                         DB_LOG_ERROR(( "Client holding inUse DB handle. Client Handle: 0x%08X",
                             client_handle));
                     status = DP_API_STATUS_NOT_OK;
                     break;
                }
            }
            else
            {
                DB_LOG_WARN(( "check not required ignored....Client Handle[0x%08X] client_info->db_info[client_db_index].db_mask[0x%X]\n",
                         client_handle, client_info->db_info[client_db_index].db_mask));
            }
         }
    }

    if (status == DP_API_STATUS_NOT_OK)
    {
        goto Exit;
    }
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    if(dbc_info->data.ibsi_info.dir_db_type == IBSI_DIR_DB_BASIC)
    {
        basic_db_closed_flag = TRUE;
    }
    else if(dbc_info->data.ibsi_info.dir_db_type == IBSI_DIR_DB_RMD)
    {
        rmd_db_closed_flag = TRUE;
    }

    if((basic_db_closed_flag == TRUE) && (rmd_db_closed_flag == TRUE))
    {
        mhsi_api_status = MHSI_API_GetActiveDirectoryName(active_dir_name);
        RMD_GetCurrentDirectoryDBName(rmd_db_name);
        if(mhsi_api_status == MHSI_API_STATUS_OK)
        {
            IBSI_NotifyDBStatusUpdate(active_dir_name,IBSI_DB_OPEN, IBSI_DIR_DB_BASIC);
            IBSI_NotifyDBStatusUpdate(rmd_db_name,IBSI_DB_OPEN, IBSI_DIR_DB_RMD);
        }

        basic_db_closed_flag = FALSE;
        rmd_db_closed_flag= FALSE;
    }
    if(mhsi_api_status != MHSI_API_STATUS_OK)
    {
        status = DP_API_STATUS_NOT_OK;
    }
#endif
Exit:
    DB_LOG_FN_EXIT(status);
    return status;
}

static DBC_DB_MASK GetDBMaskFromDBSource(DBC_SOURCE_DB source)
{
    DBC_DB_MASK mask = DBC_SOURCE_DB_UNDEF;

    DB_DECLARE_FUNCTION ("GetUnusedDBHandleSlot");
    DB_LOG_FN_ENTRY();

    switch(source)
    {
        case DBC_SOURCE_DB_SERVICE:
            mask = DBC_DB_SERVICE_MASK;
            break;

        case DBC_SOURCE_DB_EVENT:
            mask = DBC_DB_IBSI_MASK;
            break;

        case DBC_SOURCE_DB_PVR:
            mask = DBC_DB_PLANNER_MASK;
            break;

        default:
            mask = DBC_SOURCE_DB_UNDEF;
            break;
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return mask;
}

static DBC_IBSI_DB_INFO *GetUnusedDBHandleSlot(
                                DBC_IBSI_CLIENT_INFO *client_info,
                                DBC_IBSI_SOURCE_DB_MASK db_mask,
                                DBC_DB_ACCESS_TYPE access_type)
{
    DBC_IBSI_DB_INFO *db_info = NULL;
    USHORT db_info_idx = 0;

    DB_DECLARE_FUNCTION ("GetUnusedDBHandleSlot");
    DB_LOG_FN_ENTRY();

    for(; db_info_idx < DBC_MAX_NUMBER_OF_DB_HANDLES; db_info_idx++)
    {
        if ((db_mask == client_info->db_info[db_info_idx].db_mask) &&
                (FALSE == client_info->db_info[db_info_idx].in_use) &&
                (access_type == client_info->db_info[db_info_idx].access_type) &&
                ((sqlite3 *)NULL != client_info->db_info[db_info_idx].db_handle))
        {
            db_info = &client_info->db_info[db_info_idx];
            break;
        }
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return db_info;
}

static DBC_IBSI_DB_INFO *GetFreeDBHandleSlot(DBC_IBSI_CLIENT_INFO *client_info)
{
    DBC_IBSI_DB_INFO *db_info = NULL;
    USHORT db_info_idx = 0;

    DB_DECLARE_FUNCTION("GetFreeDBHandleSlot");
    DB_LOG_FN_ENTRY();


    for(; db_info_idx < DBC_MAX_NUMBER_OF_DB_HANDLES; db_info_idx++)
    {
        /* check for unused slots */
        if (FALSE == client_info->db_info[db_info_idx].in_use)
        {
            db_info = &client_info->db_info[db_info_idx];
            /* check for empty slots */
            if ((sqlite3 *)NULL == client_info->db_info[db_info_idx].db_handle)
            {
                db_info = &client_info->db_info[db_info_idx];
                break;
            }
        }
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return db_info;
}

static DBC_IBSI_CLIENT_INFO *GetClientInfo(
                                      DBC_CLIENT_HANDLE client_handle)
{
    DBC_IBSI_CLIENT_INFO *client_info   = NULL;
    uint32_t client_index = DP_GET_ARRAY_INDEX_FROM_HANDLE(client_handle);

    DB_DECLARE_FUNCTION ("GetClientInfo");
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("handle: 0x%08X ", client_handle));

    if (DBC_MAX_NUMBER_OF_CLIENT <= client_index)
    {
        DB_LOG_ERROR(( "Invalid index: %d for handle: 0x%08X",
                            client_index,
                            client_handle ));
    }
    else if (f_dbc_ibsi_client_info[client_index].handle != client_handle)
    {
        DB_LOG_ERROR(("Mismatch f_dbc_ibsi_client_info[%d].handle: 0x%08X != handle: 0x%08X",
                                client_index,
                                f_dbc_ibsi_client_info[ client_index ].handle,
                                client_handle ));
    }
    else
    {
        client_info = &f_dbc_ibsi_client_info[ client_index ];
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return client_info;
}

static DBC_IBSI_DB_INFO *GetDBInfo(DBC_IBSI_CLIENT_INFO *client_info,
                                        sqlite3 **db_handle)
{
    DBC_IBSI_DB_INFO *db_info = NULL;
    USHORT db_info_idx = 0;

    DB_DECLARE_FUNCTION ("GetDBInfo");
    DB_LOG_FN_ENTRY();

    for(; db_info_idx < DBC_MAX_NUMBER_OF_DB_HANDLES; db_info_idx++)
    {
        if (*db_handle == client_info->db_info[db_info_idx].db_handle)
        {
            db_info = &client_info->db_info[db_info_idx];
            break;
        }
    }

    DB_LOG_FN_EXIT(DP_API_STATUS_OK);
    return db_info;
}


/******************************************************************************/
/*  TODO: these has tobe removed once dependency on evo event db
    and db client is removed */

SYSTEM_STATUS DBC_AcquireDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **          db_handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION ("DBC_AcquireDBAccess");
    DB_LOG_FN_ENTRY();

    DB_LOG_INFO1(("client_handle:[%x] source_db[%d] access_type[%d]",
        client_handle, source_db, access_type));

    if (source_db != DBC_SOURCE_DB_SERVICE)
    {
        DB_LOG_ERROR(
            ("This api is deprecated instead use DBC_IBSI_AcquireDBAccess "));

        DB_LOG_FN_EXIT(status);
        return status;
    }

    AcquireDBAccessSync(access_type);


    status = DBC_IBSI_AcquireDBAccess(client_handle, DBC_IBSI_SOURCE_DB_SERVICE,
        access_type, db_handle);

    DB_LOG_FN_EXIT(status);
    return status;
}

/*  TODO: these has tobe removed once dependency on evo event db
    and db client is removed */
SYSTEM_STATUS DBC_ReleaseDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    sqlite3 *db_handle = NULL;
    DBC_IBSI_CLIENT_INFO *client_info = NULL;
    USHORT db_info_idx = 0;

    DB_DECLARE_FUNCTION ("DBC_ReleaseDBAccess");
    DB_LOG_FN_ENTRY();

    DB_LOG_INFO1(("client_handle:[%x] source_db[%d] access_type[%d]",
        client_handle, source_db, access_type));

    if (source_db != DBC_SOURCE_DB_SERVICE)
    {
        DB_LOG_ERROR(
            ("This api is deprecated instead use DBC_IBSI_ReleaseDBAccess "));
        goto Exit;
    }

    client_info = GetClientInfo(client_handle);
    if (NULL == client_info)
    {
        DB_LOG_ERROR(("GetClientInfo(client_handle: 0x%08X) return NULL",
            client_handle));
        goto Exit;
    }

    for(; db_info_idx < DBC_MAX_NUMBER_OF_DB_HANDLES; db_info_idx++)
    {
        if (((sqlite3 *)NULL != client_info->db_info[db_info_idx].db_handle)
            && (client_info->db_info[db_info_idx].db_mask ==
                (DBC_IBSI_SOURCE_DB_MASK)DBC_SOURCE_DB_SERVICE))
        {
            db_handle = client_info->db_info[db_info_idx].db_handle;

            status = DBC_IBSI_ReleaseDBAccess(client_handle, access_type,
                                              &db_handle);
            break;
        }
    }
    ReleaseDBAccessSync(access_type);

Exit:
    DB_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AquireDBAccess(DBC_IBSI_CLIENT_INFO *client_info,
    DBC_DB_ACCESS_TYPE access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DB_DECLARE_FUNCTION ("AquireDBAccess");
    DB_LOG_FN_ENTRY();
    DB_LOG_PARAMS(("client_handle: [0X%X]access_type: [%d]",
        client_info->handle, access_type));

    switch (access_type)
    {
    case DBC_DB_ACCESS_TYPE_READ:
        if (0 != sem_wait(&(client_info->read_access_sem)))
        {
            DB_LOG_FATAL(("sem_wait(g_dbe_str_access_read_semaphore) failed"));
            return_status = DP_API_STATUS_NOT_OK;
        }
        break;

    case DBC_DB_ACCESS_TYPE_WRITE:
    case DBC_DB_ACCESS_TYPE_UPDATE:
    case DBC_DB_ACCESS_TYPE_DELETE:
        if (0 != sem_wait(&f_client_db_write_access_sem))
        {
            DB_LOG_FATAL(("sem_wait(g_dbe_str_access_write_semaphore) failed"));
            return_status = DP_API_STATUS_NOT_OK;
        }
        break;

    default:
        DB_LOG_ERROR(("Invalid access_type: %d", access_type));
        return_status = DP_API_STATUS_INVALID_PARAMETER;
        break;
    }

    DB_LOG_FN_EXIT(return_status);
    return return_status;
}

static SYSTEM_STATUS ReleaseDBAccess(DBC_IBSI_CLIENT_INFO *client_info,
    DBC_DB_ACCESS_TYPE access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_OK;

    DB_DECLARE_FUNCTION ("ReleaseDBAccess");
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("client_handle: [0X%X]access_type: [%d]",
        client_info->handle, access_type));

    switch (access_type)
    {
        case DBC_DB_ACCESS_TYPE_READ:
            if (0 != sem_post(&(client_info->read_access_sem)))
            {
                DB_LOG_FATAL(("sem_wait(g_dbe_str_access_read_semaphore) failed"));
                return_status = DP_API_STATUS_NOT_OK;
            }
            break;

        case DBC_DB_ACCESS_TYPE_WRITE:
        case DBC_DB_ACCESS_TYPE_UPDATE:
        case DBC_DB_ACCESS_TYPE_DELETE:
            if (0 != sem_post(&f_client_db_write_access_sem))
            {
                DB_LOG_FATAL(("sem_wait(g_dbe_str_access_write_semaphore) failed"));
                return_status = DP_API_STATUS_NOT_OK;
            }
            break;

        default:
            DB_LOG_ERROR(("Invalid access_type: %d", access_type));
            return_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
    }

    DB_LOG_FN_EXIT( return_status );
    return return_status;
}

/*  TODO: these has tobe removed once dependency on evo event db
    and db client is removed */
/* semaphore for write/read access to avoid the race condtion with the all legacy engine SQL Query Handler */
static SYSTEM_STATUS AcquireDBAccessSync(
    DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("AcquireDBAccessSync");
    DB_LOG_FN_ENTRY();

    if (TRUE != f_dbc_initialized)
    {
        DB_LOG_FATAL(("f_dbc_initialized not initialized " \
            "f_dbc_initialized: 0x%08X",
                f_dbc_initialized));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if ( (access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
              (access_type >= DBC_DB_ACCESS_TYPE_LAST) )
    {
        DB_LOG_ERROR(("access_type: %d is invalid",
            access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
            case DBC_DB_ACCESS_TYPE_VACUUM:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_wait(&f_client_db_write_access_sem_sync))
                {
                    DB_LOG_FATAL(("sem_wait(f_dbs_write_access_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_wait(&f_client_db_read_access_sem_sync))
                {
                    DB_LOG_FATAL(("sem_wait(f_dbs_read_access_semaphore) failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                DB_LOG_FATAL(("Invalid access_type: %d", access_type));
                return_status = DP_API_STATUS_NOT_OK;
                break;
        }
    }

    DB_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*  TODO: these has tobe removed once dependency on evo event db
    and db client is removed */
/* semaphore for write/read access to avoid the race condtion with the all legacy engine SQL Query Handler */
static SYSTEM_STATUS ReleaseDBAccessSync(
    DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("ReleaseDBAccessSync");
    DB_LOG_FN_ENTRY();

    if (TRUE != f_dbc_initialized)
    {
        DB_LOG_FATAL(("f_dbc_initialized not initialized " \
            "f_dbc_initialized: 0x%08X",
                f_dbc_initialized));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if ( (access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
              (access_type >= DBC_DB_ACCESS_TYPE_LAST) )
    {
        DB_LOG_ERROR(("access_type: %d is invalid",
            access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        switch (access_type)
        {
            case DBC_DB_ACCESS_TYPE_WRITE:
            case DBC_DB_ACCESS_TYPE_UPDATE:
            case DBC_DB_ACCESS_TYPE_DELETE:
            case DBC_DB_ACCESS_TYPE_VACUUM:
            case DBC_DB_ACCESS_TYPE_SWAP_STORAGE_BIT:
                if (0 != sem_post(&f_client_db_write_access_sem_sync))
                {
                    DB_LOG_FATAL(("sem_post() failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            case DBC_DB_ACCESS_TYPE_READ:
                if (0 != sem_post(&f_client_db_read_access_sem_sync))
                {
                    DB_LOG_FATAL(("sem_post() failed"));
                    return_status = DP_API_STATUS_NOT_OK;
                }
                else
                {
                    return_status = DP_API_STATUS_OK;
                }
                break;

            default:
                DB_LOG_FATAL(("Invalid access_type: %d", access_type));
                return_status = DP_API_STATUS_NOT_OK;
                break;
        }
    }

    DB_LOG_FN_EXIT(return_status);
    return (return_status);
}


static SYSTEM_STATUS GetDBHandle(DBC_IBSI_CLIENT_INFO *client_info,
    DBC_IBSI_SOURCE_DB_MASK src_db_mask, DBC_DB_ACCESS_TYPE access_type,
    sqlite3 **db_handle)

{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    DBC_IBSI_DB_INFO *db_info = NULL;
    BOOLEAN reuse_handle = FALSE;

    DB_DECLARE_FUNCTION ("DBC_IBSI_ReleaseDBAccess");
    DB_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem_db_access))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));
        return DP_API_STATUS_NOT_OK;
    }

    db_info = GetUnusedDBHandleSlot(client_info, src_db_mask, access_type);
    if (db_info)
    {
        /* attach newly downloaded DB's if any with the same handle*/
        reuse_handle = TRUE;
        status = OpenAndAttachDBs(db_info, src_db_mask, access_type,
                                  reuse_handle, db_handle);
    }
    else
    {
        /* opening new handle in case of different access type or new request */
        db_info = GetFreeDBHandleSlot(client_info);
        if(NULL == db_info)
        {
            DB_LOG_ERROR(("No free db slots.."));
            status = DP_API_STATUS_NOT_OK;
            goto Exit;
        }

        /* if handle is valid closing db to open it again in different access or mask */
        if (db_info->db_handle &&
            (DP_API_STATUS_OK != (status = DB_IBSI_CloseDBs(&db_info->db_handle))))
        {
            /*
                WARNING: This will fail if prepare statements of this db handle
                are not finalized, So returning error from here
            */
            DB_LOG_ERROR(("client_handle: 0x%08X, access_type: %d, source_db: %d,"
                "*db_handle: 0x%08X", client_info->handle, db_info->access_type,
                db_info->db_mask, db_info->db_handle));
            goto Exit;
        }

        /* reset the closed db info data */
        db_info->in_use = FALSE;
        db_info->access_type = DBC_DB_ACCESS_TYPE_UNDEF;
        db_info->db_mask = DBC_IBSI_SOURCE_DB_UNDEFINED;
        db_info->db_handle = NULL;

        /* Try to open and attach required DBs */
        status = OpenAndAttachDBs(db_info, src_db_mask, access_type,
                                  reuse_handle, db_handle);
    }

Exit:
    if (!SYSTEM_STATUS_IS_OK(sem_post(&f_dbc_sem_db_access)))
    {
        DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));
    }

    DB_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS OpenAndAttachDBs(
                                DBC_IBSI_DB_INFO *db_info,
                                DBC_IBSI_SOURCE_DB_MASK src_db_mask,
                                DBC_DB_ACCESS_TYPE access_type,
                                BOOLEAN reuse_handle,
                                sqlite3 **db_handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION ("OpenAndAttachDBs");

    status = DB_IBSI_OpenDBs( src_db_mask, access_type, &db_info->db_handle);
    if (!SYSTEM_STATUS_IS_OK( status))
    {
        DB_LOG_ERROR(("DB_IBSI_OpenDBs(access_type: %d) failed with 0x%08X",
            access_type, status));
        /* Access should be release as unable to open DB */
        status = DP_API_STATUS_NOT_OK;
        goto Exit;
    }

    db_info->in_use = TRUE;
    *db_handle = db_info->db_handle;

    /* update below db info for newly created handle*/
    if (FALSE == reuse_handle)
    {
        db_info->access_type = access_type;
        db_info->db_mask = src_db_mask;
        status = DP_API_STATUS_NEW_DB_HANDLE;
    }
    else
    {
        status = DP_API_STATUS_OK;
    }

    DB_LOG_INFO1(("access_type: %d, source_db: %d, *db_handle: 0x%08X",
                 db_info->access_type, db_info->db_mask, db_info->db_handle));

Exit:
    DB_LOG_FN_EXIT(status);
    return status;
}
