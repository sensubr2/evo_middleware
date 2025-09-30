/******************************************************************************
*           Copyright (c) 2006       : CISCO
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in CISCO
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Utitlity Module for Planner DB access               *
*  File Name           :  pvrclient.c
*  Description         :  Interface to provide Utitlity for PVR clients       *
*                      :                                                      *
*                                                                             *
*******************************************************************************/

/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "locator.h"
#include "system_common.h"

/* AppEngine specific headers */
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "pvr_log.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "dp_db_util.h"
#include "db_client_internal.h"


#define PVRCLIENT_MAX_CLIENTS   5

typedef struct _pvrclient_entry_
{
    DBC_CLIENT_HANDLE   client_handle;
    BOOLEAN             is_used;
} PVRCLIENT_ENTRY;

extern bool g_dbc_pvrdb_ready;


SYSTEM_STATUS DBP_DeregisterClientHandle(DBC_CLIENT_HANDLE client_handle);

void PVRCLIENT_NotifyClients(ULONG event, void *payload);

void PVRCLIENT_NotifyClient(DBC_CLIENT_HANDLE  handle, ULONG event, void *payload);

static PVRCLIENT_ENTRY f_pvrclient_handle_list[PVRCLIENT_MAX_CLIENTS];

static SYSTEM_STATUS PVRCLIENT_GetIndexByClientHandle(_in_ DBC_CLIENT_HANDLE client_handle,
        _out_ ULONG *client_indx);


/******************** API Definition ********************/

static SYSTEM_STATUS PVRCLIENT_GetIndexByClientHandle(_in_ DBC_CLIENT_HANDLE client_handle,
        _out_ ULONG *client_indx)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG   indx = 0;

    PVR_DECLARE_FUNCTION("PVRCLIENT_GetIndexByClientHandle");
    for (indx = 0; indx < PVRCLIENT_MAX_CLIENTS; indx++)
    {
        if ((f_pvrclient_handle_list[indx].is_used == TRUE)
            && (f_pvrclient_handle_list[indx].client_handle == client_handle))
        {
            *client_indx = indx;
            status = DP_API_STATUS_OK;
            PVR_LOG_INFO1(("PVRCLIENT_GetIndexByClientHandle : indx[%u]",
                indx));
            break;
        }
    }

    return status;
}

SYSTEM_STATUS DBP_RegisterClientHandle(DBC_CLIENT_HANDLE client_handle)
{
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;
    ULONG   indx = 0;
    ULONG   client_indx = 0;
    DBC_NOTIFY_PL payload;
    DP_DB_INFO *pvrdb_info = NULL;

    PVR_DECLARE_FUNCTION("DBP_RegisterClientHandle");
    if (DP_API_STATUS_NOT_OK == PVRCLIENT_GetIndexByClientHandle(client_handle, &client_indx))
    {
        for (indx = 0; indx < PVRCLIENT_MAX_CLIENTS; indx++)
        {
            if (f_pvrclient_handle_list[indx].is_used == FALSE)
            {
                f_pvrclient_handle_list[indx].is_used = TRUE;
                f_pvrclient_handle_list[indx].client_handle = client_handle;
                status = DP_API_STATUS_OK;
                PVR_LOG_INFO1(("DBP_RegisterClientHandle : client_handle[0x%x] alloc slot[%u]"
                    , client_handle, indx));

                if(g_dbc_pvrdb_ready == true)
                {
                    pvrdb_info = DP_DB_GetDataBaseInfo(PVRDB_DB_TYPE_PLANNER, DBP_GetCurrentSystemMode());
                    if(pvrdb_info)
                    {
                        payload.event_id = EVENT_DBP_DB_CREATED;
                        payload.pl = pvrdb_info->file_name;
                        payload.size_of_payload = strlen(pvrdb_info->file_name[PVRDB_INDEX_PRIMARY]);
                        payload.source_db = DBC_SOURCE_DB_PVR;
                        PVR_LOG_INFO1(("DBP_RegisterClientHandle:payload->pl[%s]",(char*)payload.pl));
                           /* this allows to notify new pvr clients after old clients are already notified */
                           DBC_NotifyClient(f_pvrclient_handle_list[indx].client_handle,
                                            EVENT_DBP_DB_CREATED,
                                            &payload);
                    }
                }

                break;

            }
        }
    }
    else
    {
        /* Client already registered, so simply return OK */
        status = DP_API_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS DBP_DeregisterClientHandle(DBC_CLIENT_HANDLE client_handle)
{
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    ULONG           client_indx = 0;

    PVR_DECLARE_FUNCTION("DBP_DeregisterClientHandle");
    if (DP_API_STATUS_OK == PVRCLIENT_GetIndexByClientHandle(client_handle, &client_indx))
    {
        if ((f_pvrclient_handle_list[client_indx].is_used == TRUE)
            && (f_pvrclient_handle_list[client_indx].client_handle == client_handle))
        {
            f_pvrclient_handle_list[client_indx].is_used = FALSE;
            f_pvrclient_handle_list[client_indx].client_handle = 0;
            PVR_LOG_INFO1(("DBP_DeregisterClientHandle : indx[%u]",
                client_indx));
            status = DP_API_STATUS_OK;
        }
    }
    else
    {
        /* Client not registered, so simply return OK */
        status = DP_API_STATUS_NOT_OK;
    }

    return status;
}


void PVRCLIENT_NotifyClients(ULONG event, void *payload)
{
    ULONG   indx = 0;

    PVR_DECLARE_FUNCTION("PVRCLIENT_NotifyClients");
    for (indx = 0; indx < PVRCLIENT_MAX_CLIENTS; indx++)
    {
        if (f_pvrclient_handle_list[indx].is_used == TRUE)
        {
            PVR_LOG_INFO1(("PVRCLIENT_NotifyClients : indx[%u] client_handle[0x%x] event[0x%x]",
                indx, f_pvrclient_handle_list[indx].client_handle, event));
            DBC_NotifyClient(f_pvrclient_handle_list[indx].client_handle, event, payload);
        }
    }
}


/*****************************************************************************
*
* Function Name :   PVRCLIENT_NotifyClient
* Description   :   Notifies the given client on the event with the specified payload
*
* Parameters    :PVRCLIENT_NotifyClient: client handle
*                event: event to notify for
*
* Returns       :None
*
*****************************************************************************/
void PVRCLIENT_NotifyClient(DBC_CLIENT_HANDLE  handle, ULONG event, void *payload)
{
    ULONG   indx = 0;

    PVR_DECLARE_FUNCTION("PVRCLIENT_NotifyClient");

    for (indx = 0; indx < PVRCLIENT_MAX_CLIENTS; indx++)
    {
        if ((f_pvrclient_handle_list[indx].is_used == TRUE) && (f_pvrclient_handle_list[indx].client_handle == handle))
        {
            PVR_LOG_INFO1(("PVRCLIENT_NotifyClient : indx[%u] client_handle[0x%x] event[0x%x]",
                indx, f_pvrclient_handle_list[indx].client_handle, event));

            DBC_NotifyClient(f_pvrclient_handle_list[indx].client_handle, event, payload);
        }
    }
}



SYSTEM_STATUS DBC_PLANNER_RegisterClientInterest(
                        DBC_CLIENT_HANDLE client_handle,
                        uint8_t num_props,
                        uint32_t*  interested_props)

{
    uint32_t  client_index = 0;

    for (client_index = 0; client_index < PVRCLIENT_MAX_CLIENTS; client_index++)
    {
        if(client_handle == f_pvrclient_handle_list[client_index].client_handle)
        {
            DBP_RegisterClientMonitoredProperties(client_handle, num_props, interested_props);
        }
    }
    return DP_API_STATUS_OK;
}

