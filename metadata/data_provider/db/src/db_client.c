/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         : Evolution Metadata (EMD)
*  Task/Module Name     : EMD
*  File Name            : db_client.c
*  Author               : Pravallika Choudhary T & D. G. Patel
*  Originated           : 10-Sep-2013
*
*  Description          : Handles Client registration, deregistration and
*                               notifications
*
******************************************************************************/
#ifdef __cplusplus

    extern "C" {

#endif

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
#include "db_client_api.h"
#include "dp_common.h"
#include "dp_internal.h"
#include "service_internal.h"
#include "event_internal.h"
#include "service_db.h"

/* Client handle prefix */
#define DBC_CLIENT_HANDLE_PREFIX    (0xCC)

bool g_dbc_pvrdb_ready = false;


/* Internal client info structure */
typedef struct _CLIENT_INFO_
{
    DBC_CLIENT_HANDLE   handle;     /* Client handle,
        this shall be filled by DP. */

    DBC_CLIENT_INFO     info;     /* Client info */

    DBC_DB_ACCESS_TYPE  access_type[DBC_SOURCE_DB_LAST]; /* Access type for each DB source */

    sqlite3 *           db_handles[DBC_SOURCE_DB_LAST]; /* SQLite
        DB handles, this needs not be filled by caller. */

} CLIENT_INFO;

static bool f_dbc_initialized = FALSE;

/* Mutext to protect client information */
static sem_t                f_dbc_sem;

/* Client information structure */
static CLIENT_INFO          f_dbc_info[DBC_MAX_NUMBER_OF_CLIENT] = {{0}};

static USHORT f_num_pvr_clients = 0;

/* Static funcitons */
static CLIENT_INFO * getClientInfo (DBC_CLIENT_HANDLE client_handle);
static SYSTEM_STATUS CloseAllEventDB(uint32_t  client_index);

#if DB_DEBUG_LEVEL > 0

static int32_t f_dbc_lock_count[DBC_SOURCE_DB_LAST] = {0};

#endif /* DB_DEBUG_LEVEL > 0 */

/* For details refer to header file */
SYSTEM_STATUS DBC_Init(void)
{
    SYSTEM_STATUS           return_status = DP_API_STATUS_NOT_OK;
    int32_t                 status;

    DB_DECLARE_FUNCTION ("DBC_Init");
    DB_LOG_FN_ENTRY();

    if(f_dbc_initialized == TRUE)
    {
        DB_LOG_INFO1(("DBC is already initialized"));
        return_status = DP_API_STATUS_OK;
    }
    else if(!SYSTEM_STATUS_IS_OK((status = sem_init(&f_dbc_sem, 0, 1))))
    {
        DB_LOG_FATAL(("sem_init() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        /* Reset all client information */
        memset(f_dbc_info, 0x00, sizeof(f_dbc_info));

        /* Release client lock */
        if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem))))
        {
            DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            f_dbc_initialized = TRUE;
            return_status = DP_API_STATUS_OK;
        }
    }

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

/* For details refer to header file */
SYSTEM_STATUS DBC_RegisterClient(
                        DBC_CLIENT_INFO *   client_info,
                        DBC_CLIENT_HANDLE * client_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         status;
    uint32_t        client_index;
    uint32_t        empty_client_slot;
    bool            is_client_registered = FALSE;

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
    else if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem))))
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
            if ((f_dbc_info[client_index].info.callback == client_info->callback) &&
                (0 == strncmp(
                        (const char *)f_dbc_info[client_index].info.name,
                        (const char *)client_info->name,
                        (size_t)DBC_MAX_CLIENT_NAME_LENGTH)))
            {
                is_client_registered = TRUE;
                break;
            }

            if ((DBC_MAX_NUMBER_OF_CLIENT == empty_client_slot) &&
                ((DBC_CLIENT_HANDLE)NULL == f_dbc_info[client_index].handle))
            {
                empty_client_slot = client_index;
            }
        }

        if (TRUE == is_client_registered)
        {
            DB_LOG_WARN(("Given client \"%s\" with callback: 0x%08X already exits",
                client_info->name, client_info->callback));

            *client_handle = f_dbc_info[client_index].handle;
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
                (char *)&(f_dbc_info[empty_client_slot].info.name[0]),
                (const char *)client_info->name,
                (size_t)DBC_MAX_CLIENT_NAME_LENGTH);

            f_dbc_info[empty_client_slot].info.callback = client_info->callback;

            DP_CREATE_UNIQUE_HANDLE(
                f_dbc_info[empty_client_slot].handle,
                DBC_CLIENT_HANDLE_PREFIX,
                empty_client_slot);

            f_dbc_info[empty_client_slot].info.db_mask = client_info->db_mask;
            if(((client_info->db_mask) & DBC_DB_PLANNER_MASK) == DBC_DB_PLANNER_MASK)
            {
                f_num_pvr_clients++;
            }

            *client_handle = f_dbc_info[empty_client_slot].handle;

            return_status = DP_API_STATUS_OK;
        }

        /* Release client lock */
        if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem))))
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

/* For details refer to header file */
SYSTEM_STATUS DBC_DeRegisterClient (
                        DBC_CLIENT_HANDLE client_handle)

{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         status;
    CLIENT_INFO *   client_info = NULL;

    DB_DECLARE_FUNCTION ("DBC_DeRegisterClient");
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("client_handle: 0x%08X", client_handle));

    if (TRUE != f_dbc_initialized)
    {
        DB_LOG_FATAL(("DBC is not initialized."));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem))))
    {
        DB_LOG_FATAL(("sem_wait() failed with 0x%08X", status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        if (NULL == (client_info = getClientInfo(client_handle)))
        {
            DB_LOG_ERROR(("getClientInfo(client_handle: 0x%08X) return NULL",
                client_handle));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            memset(client_info, 0x00, sizeof(CLIENT_INFO));
            return_status = DP_API_STATUS_OK;
        }

        /* Release client lock */
        if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem))))
        {
            DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }

   }

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

/* For details refer to header file */
SYSTEM_STATUS DBC_AcquireDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type,
                        sqlite3 **          db_handle)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    CLIENT_INFO *   client_info = NULL;

    DB_DECLARE_FUNCTION ("DBC_AcquireDBAccess");
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("client_handle: 0x%08X, source_db: %d, access_type: %d, db_handle: 0x%08X",
        client_handle, source_db, access_type, db_handle));

    /*
     * NOTE: THIS INTERFACE DOES NOT TAKE SEM LOCK AND RELEASE
     * This is different from other interfaces
     * of client because parallel request to read DB should be allowed, this
     * semaphore will serialize the request.
     *
     * ASSUMPTION: Moreover it is not expected to de-register a client once
     * register in Evolution.
     */

#ifdef ENABLE_EXTENDED_MHSI_SUPPORT
    if (DBC_SOURCE_DB_SERVICE != source_db)
    {
        DB_LOG_WARN(("This API won't support other than DBC_SOURCE_DB_SERVICE"));
    }
    else
#endif /* ENABLE_EXTENDED_MHSI_SUPPORT */
    if (TRUE != g_db_initialized)
    {
        DB_LOG_FATAL(("DB is not initialized."));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if ( (source_db <= DBC_SOURCE_DB_UNDEF) ||
              (source_db >= DBC_SOURCE_DB_LAST) ||
              (access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
              (access_type >= DBC_DB_ACCESS_TYPE_LAST) )
    {
        DB_LOG_ERROR(("source_db: %d or access_type: %d is invalid",
            source_db, access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (NULL == (client_info = getClientInfo(client_handle)))
        {
            DB_LOG_ERROR(("getClientInfo(client_handle: 0x%08X) return NULL",
                client_handle));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            switch(source_db)
            {
                case DBC_SOURCE_DB_EVENT:
                    if (!SYSTEM_STATUS_IS_OK(return_status = DBE_AcquireDBAccess(access_type)))
                    {
                        DB_LOG_ERROR(("DBE_AcquireDBAccess(access_type: %d) failed with 0x%08X",
                            access_type, return_status));

                        return_status = DP_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        /* Check if same access type for given source DB */
                        if ( (client_info->access_type[source_db] == access_type) &&
                             ((sqlite3 *)NULL != client_info->db_handles[source_db]) )
                        {
                            *db_handle = client_info->db_handles[source_db];
                            return_status = DP_API_STATUS_OK;
                        }
                        else
                        {
                            /* Check and open DB */
                            if ((sqlite3 *)NULL != client_info->db_handles[source_db])
                            {
                                if (!SYSTEM_STATUS_IS_OK(return_status = DBE_CloseDBs(
                                                                &client_info->db_handles[source_db])))
                                {
                                    DB_LOG_WARN(("DBE_CloseDBs(handle: 0x%08x) return 0x%08X" \
                                        "!!! Ignoring error [0x%08X] !!! possible SQLite handle leak",
                                        client_info->db_handles[source_db], return_status, return_status));
                                }
                                else
                                {
                                    /* Set invalid value */
                                    client_info->access_type[source_db] = DBC_DB_ACCESS_TYPE_UNDEF;
                                }
                            }

                            /* Try to open DBs */
                            if (!SYSTEM_STATUS_IS_OK(return_status = DBE_OpenDBs(
                                                            access_type,
                                                            &client_info->db_handles[source_db])))
                            {
                                DB_LOG_ERROR(("DBE_OpenDBs(access_type: %d) failed with 0x%08X",
                                    access_type, return_status));

                                /* Access should be release as unable to open DB */
                                DBE_ReleaseDBAccess(access_type);
                                return_status = DP_API_STATUS_NOT_OK;
                            }
                            else
                            {
                                *db_handle = client_info->db_handles[source_db];
                                client_info->access_type[source_db] = access_type;

                                DB_LOG_INFO1(("client_handle: 0x%08X access_type: %d => *db_handle: 0x%08X",
                                    client_info->handle, client_info->access_type[source_db],
                                    client_info->db_handles[source_db]));

                                return_status = DP_API_STATUS_NEW_DB_HANDLE;
                            }
                        }
                    }
                    break;

                case DBC_SOURCE_DB_SERVICE:
                    if (!SYSTEM_STATUS_IS_OK(return_status = DBS_AcquireDBAccess(access_type)))
                    {
                        DB_LOG_ERROR(("DBS_AcquireDBAccess(access_type: %d) failed with 0x%08X",
                            access_type, return_status));

                        return_status = DP_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        /* Check if same access type for given source DB */
                        if ( (client_info->access_type[source_db] == access_type) &&
                             ((sqlite3 *)NULL != client_info->db_handles[source_db]) )
                        {
                            *db_handle = client_info->db_handles[source_db];
                            return_status = DP_API_STATUS_OK;
                        }
                        else
                        {
                            /* Check and open DB */
                            if ((sqlite3 *)NULL != client_info->db_handles[source_db])
                            {
                                if (!SYSTEM_STATUS_IS_OK(return_status = DBE_CloseDBs(
                                                                &client_info->db_handles[source_db])))
                                {
                                    DB_LOG_WARN(("DBE_CloseDBs(handle: 0x%08x) return 0x%08X" \
                                        "!!! Ignoring error [0x%08X] !!! possible SQLite handle leak",
                                        client_info->db_handles[source_db], return_status, return_status));
                                }
                                else
                                {
                                    /* Set invalid value */
                                    client_info->access_type[source_db] = DBC_DB_ACCESS_TYPE_UNDEF;
                                }
                            }

                            /* Try to open DBs */
                            if (!SYSTEM_STATUS_IS_OK(return_status = DBS_DB_OpenDB(
                                                            access_type,
                                                            &client_info->db_handles[source_db])))
                            {
                                DB_LOG_ERROR(("DBS_DB_OpenDB(access_type: %d) failed with 0x%08X",
                                    access_type, return_status));

                                /* Access should be release as unable to open DB */
                                DBS_ReleaseDBAccess(access_type);
                                return_status = DP_API_STATUS_NOT_OK;
                            }
                            else
                            {
                                *db_handle = client_info->db_handles[source_db];
                                client_info->access_type[source_db] = access_type;

                                DB_LOG_INFO1(("client_handle: 0x%08X access_type: %d => *db_handle: 0x%08X",
                                    client_info->handle, client_info->access_type[source_db],
                                    client_info->db_handles[source_db]));

                                return_status = DP_API_STATUS_NEW_DB_HANDLE;
                            }
                        }
                    }
                    break;

                default:
                    DB_LOG_ERROR(("Invalid source_db: %d", source_db));

                    return_status = DP_API_STATUS_NOT_OK;
                    break;
            }
        }
    }

#if DB_DEBUG_LEVEL > 0

    if (DP_API_STATUS_OK == return_status || DP_API_STATUS_NEW_DB_HANDLE == return_status)
    {
        f_dbc_lock_count[source_db]++;
        DB_LOG_INFO1(("f_dbc_lock_count[%d]: %d", source_db, f_dbc_lock_count[source_db]));
    }

#endif /* DB_DEBUG_LEVEL > 0 */

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

/* For details refer to header file */
SYSTEM_STATUS DBC_ReleaseDBAccess(
                        DBC_CLIENT_HANDLE   client_handle,
                        DBC_SOURCE_DB       source_db,
                        DBC_DB_ACCESS_TYPE  access_type)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    CLIENT_INFO *   client_info = NULL;

    DB_DECLARE_FUNCTION ("DBC_ReleaseDBAccess");
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("client_handle: 0x%08X, source_db: %d, access_type: %d",
        client_handle, source_db, access_type));

    /*
     * NOTE: THIS INTERFACE DOES NOT TAKE SEM LOCK AND RELEASE
     * This is different from other interfaces
     * of client because parallel request to read DB should be allowed, this
     * semaphore will serialize the request.
     *
     * ASSUMPTION: Moreover it is not expected to de-register a client once
     * register in Evolution.
     */
#ifdef ENABLE_EXTENDED_MHSI_SUPPORT
    if (DBC_SOURCE_DB_SERVICE != source_db)
    {
        DB_LOG_WARN(("This API won't support other than DBC_SOURCE_DB_SERVICE"));
    }
    else
#endif /* ENABLE_EXTENDED_MHSI_SUPPORT */
    if (TRUE != g_db_initialized)
    {
        DB_LOG_FATAL(("DB is not initialized."));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if ( (source_db <= DBC_SOURCE_DB_UNDEF) ||
              (source_db >= DBC_SOURCE_DB_LAST) ||
              (access_type <= DBC_DB_ACCESS_TYPE_UNDEF) ||
              (access_type >= DBC_DB_ACCESS_TYPE_LAST) )
    {
        DB_LOG_ERROR(("source_db: %d or access_type: %d is invalid",
            source_db, access_type));

        /* This statement is to avoid empty block in case of release mode */
        return_status = DP_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (NULL == (client_info = getClientInfo(client_handle)))
        {
            DB_LOG_ERROR(("getClientInfo(client_handle: 0x%08X) return NULL",
                client_handle));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            switch(source_db)
            {
                case DBC_SOURCE_DB_EVENT:
                    if (!SYSTEM_STATUS_IS_OK(return_status = DBE_ReleaseDBAccess(access_type)))
                    {
                        DB_LOG_ERROR(("DBE_ReleaseDBAccess(access_type: %d) failed with 0x%08X",
                            access_type, return_status));

                        return_status = DP_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        return_status = DP_API_STATUS_OK;
                    }
                    break;

                case DBC_SOURCE_DB_SERVICE:
                    if (!SYSTEM_STATUS_IS_OK(return_status = DBS_ReleaseDBAccess(access_type)))
                    {
                        DB_LOG_ERROR(("DBS_ReleaseDBAccess(access_type: %d) failed with 0x%08X",
                            access_type, return_status));

                        return_status = DP_API_STATUS_NOT_OK;
                    }
                    else
                    {
                        return_status = DP_API_STATUS_OK;
                    }
                    break;

                default:
                    DB_LOG_ERROR(("Invalid source_db: %d", source_db));

                    return_status = DP_API_STATUS_NOT_OK;
                    break;
            }
        }
    }

#if DB_DEBUG_LEVEL > 0

    if (DP_API_STATUS_OK == return_status)
    {
        f_dbc_lock_count[source_db]--;
        DB_LOG_INFO1(("f_dbc_lock_count[%d]: %d", source_db, f_dbc_lock_count[source_db]));
    }

#endif /* DB_DEBUG_LEVEL > 0 */

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

/* For details refer to header file */
SYSTEM_STATUS DBC_NotifyClient (
                    DBC_CLIENT_HANDLE       client_handle,
                    uint32_t                event,
                    void *                  payload)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;
    int32_t         status;
    CLIENT_INFO *   client_info = NULL;
    uint32_t        client_index = 0;

    DB_DECLARE_FUNCTION ("DBC_NotifyClient");
    DB_LOG_FN_ENTRY();
    DB_LOG_PARAMS(("client_handle: 0x%08X, event: 0x%08X, payload: 0x%08X",
        client_handle, event, payload));

    if (TRUE != g_db_initialized)
    {
        DB_LOG_FATAL(("DB is not initialized."));
        return_status = DP_API_STATUS_NOT_INITIALIZED;
    }
    else if (!SYSTEM_STATUS_IS_OK((status = sem_wait(&f_dbc_sem))))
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
                /* Client name or callback matches */
                if ( ((DBC_CLIENT_HANDLE)NULL != f_dbc_info[client_index].handle) &&
                    ((DBC_CallbackFunction)NULL != f_dbc_info[client_index].info.callback) )
                {
                    DB_LOG_INFO1(("Client handle: 0x%08X notified event: 0x%08X, payload: 0x%08X",
                        f_dbc_info[client_index].handle, event, payload));

                    (void)f_dbc_info[client_index].info.callback(f_dbc_info[client_index].handle, event, payload);

                    if (event == EVENT_DBE_DB_CLOSED)
                    {
                        return_status = CloseAllEventDB(client_index);
                    }

                }

            }
            return_status = DP_API_STATUS_OK;
        }
        else if (NULL == (client_info = getClientInfo(client_handle)))
        {
            DB_LOG_ERROR(("getClientInfo(client_handle: 0x%08X) return NULL",
                client_handle));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
        else
        {
            return_status = DP_API_STATUS_OK;

            DB_LOG_INFO1(("Client handle: 0x%08X notified event: 0x%08X, payload: 0x%08X",
                client_info->handle, event, payload));

            (void)client_info->info.callback(client_info->handle, event, payload);

            if (event == EVENT_DBE_DB_CLOSED)
            {
                return_status = CloseAllEventDB(client_index);
            }

        }

        /* Release client lock */
        if (!SYSTEM_STATUS_IS_OK((status = sem_post(&f_dbc_sem))))
        {
            DB_LOG_FATAL(("sem_post() failed with 0x%08X", status));

            /* This statement is to avoid empty block in case of release mode */
            return_status = DP_API_STATUS_NOT_OK;
        }
    }

    DB_LOG_FN_EXIT (return_status);
    return (return_status);
}

/*
 * Validates client handle and provides pointer to client info structure if
 * everything is OK.
 */
static CLIENT_INFO * getClientInfo (DBC_CLIENT_HANDLE client_handle)
{
    CLIENT_INFO *   return_client_info = NULL;
    uint32_t        client_index = DP_GET_ARRAY_INDEX_FROM_HANDLE (client_handle);

    DB_DECLARE_FUNCTION("getClientInfo");
    DB_LOG_FN_ENTRY();

    DB_LOG_PARAMS(("client_handle: 0x%08X", client_handle));

    /* Check for boundary condition */
    if (DBC_MAX_NUMBER_OF_CLIENT <= client_index)
    {
        DB_LOG_ERROR(("Invalid client_index: %d for client_handle: 0x%08X",
            client_index, client_handle));

        return_client_info = NULL;
    }
    /* Check for handle values */
    else if (f_dbc_info[client_index].handle != client_handle)
    {
        DB_LOG_ERROR(("Handle missmatch f_dbc_info[%d].handle: 0x%08X " \
            "and client_handle: 0x%08X",
                client_index, f_dbc_info[client_index].handle, client_handle));

        return_client_info = NULL;
    }
    else
    {
        return_client_info = &f_dbc_info[client_index];
    }

    DB_LOG_FN_EXIT (return_client_info);
    return (return_client_info);
}

static SYSTEM_STATUS CloseAllEventDB(uint32_t  client_index)
{
    SYSTEM_STATUS   return_status = DP_API_STATUS_NOT_OK;

    DB_DECLARE_FUNCTION("CloseAllEventDB");
    DB_LOG_FN_ENTRY();

    if (!SYSTEM_STATUS_IS_OK(return_status =
        DBE_CloseDBs(&f_dbc_info[client_index].db_handles[DBC_SOURCE_DB_EVENT])))
    {
        DB_LOG_ERROR(("DBE_CloseDBs(client_index: %d, db_handles[%d]: 0x%08X) failed with 0x%08X",
            client_index, DBC_SOURCE_DB_EVENT, f_dbc_info[client_index].db_handles[DBC_SOURCE_DB_EVENT],
            return_status));
    }
    else
    {
        f_dbc_info[client_index].db_handles[DBC_SOURCE_DB_EVENT] = NULL;
    }

    DB_LOG_FN_EXIT (return_status);
    return return_status;
}

#ifdef __cplusplus

}

#endif
