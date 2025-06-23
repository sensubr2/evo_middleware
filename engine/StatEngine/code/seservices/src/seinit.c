 /******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Statistic Engine                                    *
*  Task/Module Name    :  Statistic Engine Services Module					  *
*  File Name           :  seinit.c											  *
*  Author              :  Dipankar Dey                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Implementation of Statistic Engine's init module  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*                                                                             *
*******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "type.h"
#include "apitype.h"

#include "seevent.h"
#include "setypes.h"
#include "sequery.h"
#include "sedbm.h"
#include "setimer.h"
#include "seconfig.h"
#include "sefeeder.h"
#include "feed.h"
#include "seinit.h"
#include "setask.h"
#include "selog.h"

_PRIVATE_ const EVENTHDL evnt_hndl_start[] = {
    {SE_EV_CHANNEL_CHANGE,                          SE_EVENT_MASK_NONE,     FEED_HandleChannelChange},
    {SE_EV_STANDBY,                                 SE_EVENT_MASK_NONE,     SEDBM_HandleStandby},
    {SE_EV_TIMER,                                   SE_EVENT_MASK_NONE,     SEHPTimer_HandleTimerEvent},
    {SE_EV_ENABLE_LOGGING,                          SE_EVENT_MASK_NONE,     SECONFIGAPI_Handler},
    {SE_EV_CONFIG_UPDATE,                           SE_EVENT_MASK_NONE,     SEDBM_HandleAutoFavConfigUpdate},
    {SE_EV_SUPPRESSION_LIST_UPDATE,                 SE_EVENT_MASK_NONE,     SEDBM_HandleSuppressionListUpdate},
    {SE_EV_SDT_ACQUISITION_COMPLETE,                SE_EVENT_MASK_NONE,     SEDBM_HandleSDTAcquisitionComplete},
    {SE_EV_BAT_UPDATED,                             SE_EVENT_MASK_NONE,     SEDBM_HandleBATUpdate},
    {SE_EV_SUSPEND_LOGGING,                         SE_EVENT_MASK_NONE,     SECONFIGAPI_Handler},

    /* catch all 'un-terminated' events */
    {SE_EV_NONE,                                SE_EVENT_MASK_NONE,         NULL}
};

static SE_CLIENT_PARAMS f_se_client_list[SE_MAX_NUM_CLIENT] = { {{0}}, };
_PRIVATE_ SE_BOOLEAN  IsClientRegistered (SE_CLIENT_PARAMS *client_params);
_PRIVATE_ void  InitialiseClientList (void);

_PUBLIC_ void
    SEINIT_InitSe(void)
    {
        SEAPI_SetHandlerList(&(evnt_hndl_start[0]));
        SEHPTimer_Init();
        SEDBM_Init();
        SECONFIGAPI_Init();

        InitialiseClientList (); /* Initialise the client list       */     
    }

_PUBLIC_ SESTATUS
    SEINIT_AddClient (SE_CLIENT_PARAMS *client_params,
            SE_CLIENT_HANDLE *handle)
    {
        SESTATUS status = SESTATUS_ERROR;
        SEUSHORT client_index  = 1;
    
        if ((client_params == NULL) || (handle == NULL))
        {
            SE_ERROR_DBG(("SDBMINIT_AddClient: Invalid Parameter"));
            return status;
        }
    
        if (!IsClientRegistered(client_params))
        {
            /* Get free client_index from list */
            while ((f_se_client_list[client_index].callback != NULL) &&
                   (client_index < SE_MAX_NUM_CLIENT))
            {
                client_index++;
            }
    
            /* Register the client */
            if (client_index < SE_MAX_NUM_CLIENT)
            {
                f_se_client_list[client_index].callback = client_params->callback;
                strcpy ((char*)f_se_client_list[client_index].name,(const char*) client_params->name);
    
                *((int*)handle) = client_index;
    
                SE_INFO_DBG(("SDBMINIT_AddClient: Client is registered"));
                status = SESTATUS_OK;
            }
            else
            {
                SE_ERROR_DBG(("SDBMINIT_AddClient: Max client is registered"));
            }
        }
        else
        {
            SE_INFO_DBG(("SDBMINIT_AddClient: Client is Already registered"));
        }   
    
        return status;
    }

_PUBLIC_ SESTATUS 
    SEINIT_RemoveClient (SE_CLIENT_HANDLE handle)
    {
        SESTATUS status = SESTATUS_ERROR;
        SEUSHORT client_index = (SEUSHORT)handle;   /* Typecasting to SEUSHORT because we are storing the value in pointer during adding of the client */
    
        if ((client_index < SE_MAX_NUM_CLIENT))
        {
            f_se_client_list[client_index].callback = NULL;
            memset(f_se_client_list[client_index].name, 0 ,MAX_CLIENT_NAME_LENGTH);
            SE_INFO_DBG(("SDBMINIT_RemoveClient: Client is unregistered client_index at[%d]",client_index));
            status = SESTATUS_OK;
        }
    
    
        return status;
    }
    
_PUBLIC_ SESTATUS 
    SEINIT_NotifyClient(SE_CLIENT_HANDLE handle, SEULONG event,
        void *payload)
    {
        SEUSHORT client_index = 0;
    
        if (event == 0)
        {
            SE_INFO_DBG(("SDBMINIT_NotifyClient: invalid param"));
            return SESTATUS_ERROR;
        }
    
        for (client_index= 0; client_index < SE_MAX_NUM_CLIENT; client_index++)
        {
            /*All Client will be notified with payload and handle, so the active client
             * can ignore the updates if that client really don't want */
            if (f_se_client_list[client_index].callback != NULL)
            {
                (*f_se_client_list[client_index].callback)(handle, event, payload);
            }
            else
            {
                SE_INFO_DBG(("SDBMINIT_NotifyClient: invalid entry[%d]",client_index));
            }
        }
    
    
        return SESTATUS_OK;
    }
    
_PRIVATE_ SE_BOOLEAN
     IsClientRegistered (SE_CLIENT_PARAMS *client_params)
    {
        SE_BOOLEAN is_registered = FALSE;
        SEUSHORT    client_index = 0;
    
        for (client_index = 0; client_index < SE_MAX_NUM_CLIENT; client_index++ )
        {
            if (f_se_client_list[client_index].callback == client_params->callback)
            {
                is_registered = TRUE;
            }
        }
    
        SE_INFO_DBG(("IsClientRegistered: handle is_registered:[%d]",is_registered));
    
        return is_registered;
    }
    
_PRIVATE_ void
    InitialiseClientList (void)
    {
        USHORT  client_index = 0; /* client_client_index*/
    
        for (client_index = 0; client_index < SE_MAX_NUM_CLIENT; client_index++)
        {
            f_se_client_list[client_index].callback = NULL;
            memset((void*)&f_se_client_list[client_index].name, 0, MAX_CLIENT_NAME_LENGTH);
        }
    
        SE_INFO_DBG(("InitialiseClientList: ResetClientList"));
    }
    

