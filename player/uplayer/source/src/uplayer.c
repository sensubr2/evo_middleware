
/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/

/******************************************************************************\
  \Include Files
\******************************************************************************/

/* project include files */
#include <string.h>
#include "tv_core.h"
#include "uplayer.h"
#include "uplayer_version.h"
#include "uplayer_internal.h"
#include "content_util.h"
#include "ucos.h"
#include "xdebug_ng.h"
#ifdef FEATURE_ANALYTICS_LOGGER
#include "logger_dbus_init.h"
#endif

/* Debug definitions */
XDEBUG_DEFINE_VAR(UPLAYER)
XDEBUG_DEFINE_FILE(__FILE__, UPLAYER)

/******************************************************************************\
  \Definitions
\******************************************************************************/
#define MAX_NO_OF_INSTANCES_PER_SESSION (MAX_SESSIONS_PER_PLUGIN)   /*Note:Randomly assigned this value. But should be concluded logically later */
#define MAX_NO_OF_SESSION_INSTANCES (PLAYER_SESSION_TYPE_MAXIMUM*MAX_NO_OF_INSTANCES_PER_SESSION)
#define TURNBITON(pos)  (1UL<<pos)

const char *UPLAYER_VersionString = "UPLAYER-"UPLAYER_VERSION ;


/* Unified player playback instance information */

typedef struct _PLAYER_INSTANCE_INFO
{
    BOOLEAN                 IsInUse;
    PLAYER_SESSION_TYPE     session_type;
    PLAYER_SESSION_HANDLE   session_handle;
    ULONG                   session_idx;

} PLAYER_INSTANCE_INFO;

/* Global structure containing unified player information */

typedef struct _UNIFIED_PLAYER_INFO
{
    BOOLEAN                     bIsInitialized; /* Module initialized */
    PLAYER_PLUGIN_INSTANCE      plugin_info[PLAYER_SESSION_TYPE_MAXIMUM];
    PLAYER_CLIENT_INFO          client_info[PLAYER_MAXIMUM_CLIENTS_SUPPORTED];
    PLAYER_INSTANCE_INFO        session_reference [MAX_NO_OF_SESSION_INSTANCES];
    SHORT                       NoOfSessionReferences;
    SHORT                       NoOfClients;
    SHORT                       NoOfPlugins;
    OS_EVENT                    *sem_object;
    LONG                        thread_id;
    ULONG                       counter;

} UNIFIED_PLAYER_INIFO;

/******************************************************************************\
  \Constants
\******************************************************************************/



/******************************************************************************\
  \Variables
\******************************************************************************/

UNIFIED_PLAYER_INIFO    unified_player;


/******************************************************************************\
  \Functions prototypes
\******************************************************************************/



/******************************************************************************\
  \Functions bodies
\******************************************************************************/


/*============================================================================*/

STATUS PLAYER_Init (void)
{
    XDEBUG_DEFINE_FUNC("PLAYER_Init")

    XDEBUG_REGISTER(UPLAYER,XTRUE,NORMAL_DEBUG,UPLAYER_VersionString,XDEBUG_UNIT_TEST_NONE);

    /* Return if unified player exists already */
    if(unified_player.bIsInitialized)
    {
        XDEBUG_LOW_REPORT_0(0u, "Unified player initialized already" );
        return PLAYER_ERROR_ALREADY_EXISTS;
    }

    /* Reset all the params */
    unified_player.bIsInitialized = TRUE;
    memset ((void*)unified_player.client_info, 0, (sizeof(PLAYER_CLIENT_INFO)*PLAYER_MAXIMUM_CLIENTS_SUPPORTED));
    memset ((void*)unified_player.plugin_info, 0, (sizeof(PLAYER_PLUGIN_INSTANCE)*PLAYER_SESSION_TYPE_MAXIMUM));
    memset ((void*)unified_player.session_reference, 0, (sizeof(PLAYER_INSTANCE_INFO)*MAX_NO_OF_SESSION_INSTANCES));

    unified_player.NoOfClients = 0;
    unified_player.NoOfPlugins = 0;
    unified_player.NoOfSessionReferences = 0;
    unified_player.sem_object = OSSemCreate(1);
    unified_player.thread_id = -1;
    unified_player.counter = 0;
    if(unified_player.sem_object==NULL)
    {
        XDEBUG_LOW_REPORT_0 (0u, "Failed to create semaphore" );
        unified_player.bIsInitialized = FALSE;
        return PLAYER_ERROR_OS_FAILURE;
    }
    XDEBUG_LOW_REPORT_0 ( 0u, "Unified player initialized successfully" );

    return PLAYER_STATUS_OK;
}

/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_Term(void)
{
    XDEBUG_DEFINE_FUNC("PLAYER_Term")
    BYTE result;

    /* Return if unified player exists already */
    if(unified_player.bIsInitialized==FALSE)
    {
        XDEBUG_LOW_REPORT_0 ( 0u, "Unified player is not initialized already" );
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    /* Wait until semaphore is available */
    OSSemPend(unified_player.sem_object,0,&result);


    if((unified_player.NoOfClients!=0)||
        (unified_player.NoOfPlugins!=0)||
        (unified_player.NoOfSessionReferences!=0) )
    {
        OSSemPost(unified_player.sem_object);
        XDEBUG_LOW_REPORT_3 (
            0u,
            "Unified player is still under use. NoOfClients:%d NoOfPlubins:%d NoOfSessions:%d",
            unified_player.NoOfClients,
            unified_player.NoOfPlugins,
            unified_player.NoOfSessionReferences );

        return PLAYER_ERROR_INCORRECT_STATE;
    }

    PLAYER_LOW_REPORT_0 ( "%s", "" );

    /* NOTE: Delete semaphore not found */

    /* Reset the initialized flag */
    unified_player.bIsInitialized = FALSE;

    XDEBUG_LOW_REPORT_0 (0u, "Unified player termindated" );

    return PLAYER_STATUS_OK;

}

/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_RegisterClient (
                _in_ UBYTE * client_name,
                _in_ PLAYER_CLIENT_CALLBACK_FUNC  nCallback,
                _in_ LONG client_data,
                _in_ PLAYER_NOTIFY_EVENT_MASK event_group,
                _out_ PLAYER_CLIENT_HANDLE *hClient )
{
    XDEBUG_DEFINE_FUNC("PLAYER_RegisterClient")
    STATUS  stat = PLAYER_STATUS_OK;
    SHORT   idx = 0;
    SHORT   free_idx = -1;

    /* Return if unified player exists already */
    if(unified_player.bIsInitialized==FALSE)
    {
        XDEBUG_LOW_REPORT_0 ( 0u, "Unified player is not initialized" );
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    PLAYER_Lock();

    /* Check if maximum number of clients supported limit reached */
    if(unified_player.NoOfClients >= PLAYER_MAXIMUM_CLIENTS_SUPPORTED)
    {
        XDEBUG_LOW_REPORT_1 ( 0u, "No of client supported limit reached : %d", unified_player.NoOfClients );
        stat = PLAYER_ERROR_MAX_LIMIT_REACHED;
    }

    /* Check if the client exists already */
    if(stat==PLAYER_STATUS_OK)
    {
        for (idx = 0;
                ((idx < PLAYER_MAXIMUM_CLIENTS_SUPPORTED)&&(stat==PLAYER_STATUS_OK));
                ++idx )
        {
            if(strcmp(unified_player.client_info[idx].ClientName, client_name)==0)
            {
                stat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
            }

            if((free_idx==-1)&&(unified_player.client_info[idx].IsInUse==FALSE))
            {
                free_idx = idx;
            }
        }
    }


    if(stat==PLAYER_STATUS_OK)
    {
        unified_player.client_info[free_idx].IsInUse = TRUE;
        strncpy (unified_player.client_info[free_idx].ClientName, client_name, PLAYER_CLIENT_NAME_SIZE);
        unified_player.client_info[free_idx].cbFunc = nCallback;
        unified_player.client_info[free_idx].client_data = client_data;
        unified_player.client_info[free_idx].EventMask = event_group;
        unified_player.NoOfClients ++;

        *hClient = free_idx;
    }

    XDEBUG_LOW_REPORT_3 ( 0u, "Client handle :%d stat:%d event group:%d", *hClient, stat, unified_player.client_info[free_idx].EventMask );

    PLAYER_Release();

    return stat;
}

/*-----------------------------------------------------------------------------------------------*/


STATUS PLAYER_SetClientEventGroup (
                _in_ PLAYER_CLIENT_HANDLE  hClient,
                _in_ PLAYER_NOTIFY_EVENT_MASK  event_group )
{
    XDEBUG_DEFINE_FUNC("PLAYER_SetClientEventGroup")
    STATUS stat = PLAYER_STATUS_OK;

    XDEBUG_LOW_REPORT_2 ( 0u, "Client:%d eventgroup:%d", hClient, event_group);

    /* Return if unified player exists already */
    if(unified_player.bIsInitialized==FALSE)
    {
        XDEBUG_LOW_REPORT_0 ( 0u, "Not initialized" );
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    PLAYER_Lock();

    /* Check if the given client handle is valid or not */
    if((hClient>=PLAYER_MAXIMUM_CLIENTS_SUPPORTED)||\
        (unified_player.client_info[hClient].IsInUse==FALSE))
    {
        XDEBUG_LOW_REPORT_2 ( 0u, "hClient:%d is_in_use:%d", hClient, unified_player.client_info[hClient].IsInUse );

        stat = PLAYER_ERROR_BADPARAM;
    }

    if(stat==PLAYER_STATUS_OK)
    {
        unified_player.client_info[hClient].EventMask = event_group;
    }

    PLAYER_Release();

    return stat;
}
/*-----------------------------------------------------------------------------------------------*/


STATUS PLAYER_UnRegisterClient (
                _in_ PLAYER_CLIENT_HANDLE  hClient )
{
    XDEBUG_DEFINE_FUNC("PLAYER_UnRegisterClient")
    STATUS stat = PLAYER_STATUS_OK;

    /* Return if unified player exists already */
    if(unified_player.bIsInitialized==FALSE)
    {
        XDEBUG_LOW_REPORT_0 ( 0u, "Unified player is not initialized" );
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    PLAYER_Lock();

    /* Check if the given client handle is valid or not */
    if((hClient>=PLAYER_MAXIMUM_CLIENTS_SUPPORTED)||\
        (unified_player.client_info[hClient].IsInUse==FALSE))
    {
        XDEBUG_LOW_REPORT_2 (
            0u,
            "hClient:%d IsInUse:%d",
            hClient,
            unified_player.client_info[hClient].IsInUse );

        stat = PLAYER_ERROR_BADPARAM;
    }

    if(stat==PLAYER_STATUS_OK)
    {
        memset ( &unified_player.client_info[hClient], 0, sizeof(PLAYER_CLIENT_INFO));
        unified_player.NoOfClients--;
    }

    PLAYER_Release();

    XDEBUG_LOW_REPORT_1 (0u, "Client got unregistered:%d", hClient );

    return stat;

}
/*-----------------------------------------------------------------------------------------------*/


STATUS PLAYER_RegisterPlugin (
                _in_ PLAYER_SESSION_TYPE  ptype,
                _in_ PLAYER_PLUGIN_PARAMS *pparams )
{
    XDEBUG_DEFINE_FUNC("PLAYER_RegisterPlugin")
    STATUS  stat = PLAYER_STATUS_OK;

    XDEBUG_LOW_REPORT_1 (0u, "ptype:%d", ptype );


    /* Return if unified player exists already */
    if(unified_player.bIsInitialized==FALSE)
    {
        XDEBUG_LOW_REPORT_0 (0u, "unified player not initialized");
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    PLAYER_Lock();

    /* Check if maximum number of clients supported limit reached */
    if(unified_player.NoOfPlugins >= PLAYER_SESSION_TYPE_MAXIMUM)
    {
        XDEBUG_LOW_REPORT_1 (0u, "Max no of client limit reached", unified_player.NoOfPlugins );
        stat = PLAYER_ERROR_MAX_LIMIT_REACHED;
    }

    /* Check if the client exists already */
    if((stat==PLAYER_STATUS_OK)&&\
        (unified_player.plugin_info[ptype].IsInUse==TRUE))
    {
        XDEBUG_LOW_REPORT_1 (0u, "Plugin %d already exists", ptype );
        stat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
    }


    if(stat==PLAYER_STATUS_OK)
    {
        unified_player.plugin_info[ptype].IsInUse=TRUE;
        unified_player.plugin_info[ptype].pType = ptype;
        unified_player.plugin_info[ptype].plugin_init_params = *pparams;
        memset(
            unified_player.plugin_info[ptype].sessions,
            0,
            (sizeof(PLAYER_SESSION_INSTANCE)*MAX_SESSIONS_PER_PLUGIN));

        unified_player.NoOfPlugins++;
    }

    XDEBUG_LOW_REPORT_1 (0u, "Plugin registered. No of plugins:%d", unified_player.NoOfPlugins );

    PLAYER_Release();

    return stat;

}

/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_UnRegisterPlugin (
                _in_ PLAYER_SESSION_TYPE  ptype )
{
    XDEBUG_DEFINE_FUNC("PLAYER_UnRegisterPlugin")
    STATUS stat = PLAYER_STATUS_OK;

    XDEBUG_LOW_REPORT_1 (0u, "Unregistering plugin:%d", ptype );

    /* Return if unified player exists already */
    if(unified_player.bIsInitialized==FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    PLAYER_Lock();

    /* Check if the given client handle is valid or not */
    if((ptype>=PLAYER_SESSION_TYPE_MAXIMUM)||\
        (unified_player.plugin_info[ptype].IsInUse==FALSE))
    {
        XDEBUG_LOW_REPORT_1 (0u, "Plugin %d doesn't exists", ptype );
        stat = PLAYER_ERROR_BADPARAM;
    }

    if(stat==PLAYER_STATUS_OK)
    {
        memset ( &unified_player.plugin_info[ptype], 0, sizeof(PLAYER_CLIENT_INFO));
        unified_player.NoOfPlugins--;
        XDEBUG_LOW_REPORT_1 (0u, "NoOfPlugins:%d", unified_player.NoOfPlugins );
    }

    PLAYER_Release();

    return stat;

}


/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_StartSession (
                _in_ PLAYER_SESSION_START_PARAM start_param,
                _out_ PLAYER_SESSION_HANDLE *hPlayer )
{
    XDEBUG_DEFINE_FUNC("PLAYER_StartSession")
    STATUS                      stat        = PLAYER_STATUS_OK;
    PLAYER_SESSION_TYPE         session_type = PLAYER_SESSION_TYPE_MAXIMUM;
    PLUGIN_SESSION_START_PARAM  session_st_param = {0};
    PLAYER_SESSION_HANDLE       plugin_handle;
    LONG                        idx;
    PLAYER_SESSION_TYPE         session_type_iterator;
    BOOLEAN                     is_supported = FALSE;

    XDEBUG_LOW_REPORT_2(0u, "play type:%d context_id:%d", start_param.play_type, start_param.context_id );

    /* Return if unified player exists already */
    if(unified_player.bIsInitialized==FALSE)
    {
        XDEBUG_LOW_REPORT_0 ( 0u, "Unified player not initialized" );
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    PLAYER_Lock();

    /* Derive plugin type */
    if(stat==PLAYER_STATUS_OK)
    {
        session_type = PLAYER_GetPluginType (start_param.content_id, start_param.play_type,start_param.sourceDevType, start_param.destnDevType);


        if(session_type==PLAYER_SESSION_TYPE_MAXIMUM)
        {
            XDEBUG_LOW_REPORT_0 ( 0u, "invalid session type" );
            stat = PLAYER_ERROR_BADPARAM;
        }

        if(unified_player.plugin_info[session_type].IsInUse==FALSE)
        {
            XDEBUG_LOW_REPORT_0 ( 0u, "Plug-in is not initialized yet" );
            stat = PLAYER_ERROR_NOT_SUPPORTED;
        }
    }
    /*
     * Note: Comparing the context of the existing playback and the new one should be added later, because
     * unified player has to stop the previos playback instance on getting request for the new one
     * OR check if the responsiblity falls on RCM
     */
    if(stat==PLAYER_STATUS_OK)
    {
        *hPlayer = PLAYER_GenerateHandle (session_type);
        XDEBUG_LOW_REPORT_1(0u,"player session handle %d",*hPlayer);
        session_st_param.unique_id = *hPlayer;
        session_st_param.context_id = start_param.context_id;
        if(start_param.content_id[0] != '\0')
        {
            memcpy ((void*)session_st_param.content_id, (void*)start_param.content_id, MAX_CONENTID_STRING_SIZE );
        }
        session_st_param.start_param = start_param.start_param;

#ifdef FEATURE_MULTIDRM_SUPPORT
        if(start_param.play_type == PLAYER_TYPE_NON_TS_STREAMING)
        {
            session_st_param.pl_drmInfo.content_source = start_param.plyrdrmInfo.content_source;
            if(start_param.plyrdrmInfo.content_source == PLAYER_DRM_CONTENT_SOURCE_SYNAMEDIA)
            {
                /* Only for "SYNAMEDIA" DASH encyrpted content playback */
                if(start_param.plyrdrmInfo.asset_length!=0 && start_param.plyrdrmInfo.auth_token_length!=0)
                {
                    session_st_param.pl_drmInfo.asset_id = start_param.plyrdrmInfo.asset_id;
                    session_st_param.pl_drmInfo.asset_length = start_param.plyrdrmInfo.asset_length;
                    session_st_param.pl_drmInfo.auth_token = start_param.plyrdrmInfo.auth_token;
                    session_st_param.pl_drmInfo.auth_token_length = start_param.plyrdrmInfo.auth_token_length;
                }

                session_st_param.pl_drmInfo.content_type = start_param.plyrdrmInfo.content_type;
            }
            else if(start_param.plyrdrmInfo.content_source == PLAYER_DRM_CONTENT_SOURCE_THIRD_PARTY)
            {
                /* Only for "THIRD-PARTY" encyrpted content playback */
                if(start_param.plyrdrmInfo.tp_cp_blob_len!=0)
                {
                    session_st_param.pl_drmInfo.tp_cp_blob = start_param.plyrdrmInfo.tp_cp_blob;
                    session_st_param.pl_drmInfo.tp_cp_blob_len = start_param.plyrdrmInfo.tp_cp_blob_len;
                    if(start_param.plyrdrmInfo.tp_token_len!=0)
                    {
                        session_st_param.pl_drmInfo.tp_tokens = start_param.plyrdrmInfo.tp_tokens;
                        session_st_param.pl_drmInfo.tp_token_len = start_param.plyrdrmInfo.tp_token_len;
                    }
                }
            }
        }
#endif
        session_st_param.lo_player_noIpCheck = start_param.lo_plyrnoIpCheck;
        for (idx = 0;
                idx < MAX_NO_OF_INSTANCES_PER_SESSION;
                idx ++ )
        {
            if(unified_player.plugin_info[session_type].sessions[idx].isInUse==FALSE)
            {
                break;
            }
        }

        if(idx < MAX_NO_OF_INSTANCES_PER_SESSION)
        {
            if(start_param.content_id[0] != '\0')
            {
                memcpy (
                    (void*)unified_player.plugin_info[session_type].sessions[idx].content_id,
                    (void*)start_param.content_id,
                    MAX_CONENTID_STRING_SIZE );
            }

            unified_player.plugin_info[session_type].sessions[idx].context_id = start_param.context_id;
            unified_player.plugin_info[session_type].sessions[idx].session_user_data = start_param.session_user_data;
            unified_player.plugin_info[session_type].sessions[idx].session_reference_index = *hPlayer;
            unified_player.plugin_info[session_type].sessions[idx].isInUse = TRUE;
            unified_player.plugin_info[session_type].sessions[idx].pType = session_type;
            unified_player.plugin_info[session_type].NoOfInstances++;
            unified_player.plugin_info[session_type].sessions[idx].state = PLAYER_SESSION_STATE_STARTING;

            if(unified_player.plugin_info[session_type].plugin_init_params.fp_player_start!=NULL)
            {
                stat = unified_player.plugin_info[session_type].plugin_init_params.fp_player_start(&session_st_param, &plugin_handle);
            }

            if((stat==PLAYER_STATUS_OK)||(stat==PLAYER_STATUS_ASYNCHRONOUS))
            {
                unified_player.plugin_info[session_type].sessions[idx].hPlayer = plugin_handle;
                PLAYER_UpdatePluginHandle(*hPlayer, plugin_handle, idx);
            }
            else if (stat == PLAYER_ERROR_UNKNOWN_SERVICE)
            {
                XDEBUG_LOW_REPORT_0 (0u, "PLAYER_ERROR_UNKNOWN_SERVICE" );
                PLAYER_FreeSession(*hPlayer);
                *hPlayer = PLAYER_INVALID_SESSION_HANDLE;
            }
            else if(stat==PLAYER_ERROR_PLUGIN_NOT_READY_FOR_SRC)
            {
                XDEBUG_LOW_REPORT_0 (0u, "<PARTIALSTREAMING> Event is still part of RB" );

                PLAYER_FreeSession(*hPlayer);

                *hPlayer = PLAYER_INVALID_SESSION_HANDLE;

                /*
                    When the plug-in is not ready to start playback,
                    as a second option check if any other plug-in supports the same content
                */
                for(session_type_iterator = PLAYER_SESSION_TYPE_LIVE;
                    session_type_iterator < PLAYER_SESSION_TYPE_MAXIMUM;
                    session_type_iterator ++ )
                {
                    if(unified_player.plugin_info[session_type_iterator].plugin_init_params.fp_player_is_src_supported!=NULL)
                    {
                        is_supported = unified_player.plugin_info[session_type_iterator].plugin_init_params.fp_player_is_src_supported(&session_st_param);

                        XDEBUG_LOW_REPORT_2 (\
                                    0u,
                                    "<PARTIALSTREAMING> plugin (type:%d) %s the content",
                                    session_type_iterator,
                                    (is_supported==XTRUE)?"supports":"doesn't support");

                        if(is_supported==TRUE)
                        {
                            *hPlayer = PLAYER_GenerateHandle (session_type_iterator);
                            XDEBUG_LOW_REPORT_1(0u,"<PARTIALSTREAMING> player session handle %d",*hPlayer);

                            for (idx = 0;
                                    idx < MAX_NO_OF_INSTANCES_PER_SESSION;
                                    idx ++ )
                            {
                                if(unified_player.plugin_info[session_type_iterator].sessions[idx].isInUse==FALSE)
                                {
                                    break;
                                }
                            }

                            if(start_param.content_id[0] != '\0')
                            {
                                memcpy (
                                    (void*)unified_player.plugin_info[session_type_iterator].sessions[idx].content_id,
                                    (void*)start_param.content_id,
                                    MAX_CONENTID_STRING_SIZE );
                            }
                            session_st_param.unique_id = *hPlayer;
                            unified_player.plugin_info[session_type_iterator].sessions[idx].context_id = start_param.context_id;
                            unified_player.plugin_info[session_type_iterator].sessions[idx].session_user_data = start_param.session_user_data;
                            unified_player.plugin_info[session_type_iterator].sessions[idx].session_reference_index = *hPlayer;
                            unified_player.plugin_info[session_type_iterator].sessions[idx].isInUse = TRUE;
                            unified_player.plugin_info[session_type_iterator].sessions[idx].pType = session_type_iterator;
                            unified_player.plugin_info[session_type_iterator].NoOfInstances++;
                            unified_player.plugin_info[session_type_iterator].sessions[idx].state = PLAYER_SESSION_STATE_STARTING;
                            if(unified_player.plugin_info[session_type_iterator].plugin_init_params.fp_player_start!=NULL)
                            {
                                stat = unified_player.plugin_info[session_type_iterator].plugin_init_params.fp_player_start(
                                                                                                        &session_st_param,
                                                                                                        &plugin_handle);
                            }

                            if((stat==PLAYER_STATUS_OK)||(stat==PLAYER_STATUS_ASYNCHRONOUS))
                            {
                                unified_player.plugin_info[session_type_iterator].sessions[idx].hPlayer = plugin_handle;
                                PLAYER_UpdatePluginHandle(*hPlayer, plugin_handle, idx);
                            }
                            else
                            {
                                unified_player.plugin_info[session_type_iterator].sessions[idx].isInUse = FALSE;
                                unified_player.plugin_info[session_type_iterator].sessions[idx].state = PLAYER_SESSION_STATE_NONE;
                                unified_player.plugin_info[session_type_iterator].NoOfInstances--;
                            }
                            break;
                        }
                    }
                }
            }
            else
            {
                unified_player.plugin_info[session_type].sessions[idx].isInUse = FALSE;
                unified_player.plugin_info[session_type].sessions[idx].state = PLAYER_SESSION_STATE_NONE;
                unified_player.plugin_info[session_type].NoOfInstances--;
            }
        }
        else
        {
            stat = PLAYER_ERROR_MAX_LIMIT_REACHED;
            unified_player.session_reference[*hPlayer].IsInUse = FALSE;
            unified_player.session_reference[*hPlayer].session_type = PLAYER_SESSION_TYPE_MAXIMUM;
            unified_player.NoOfSessionReferences--;
        }

        XDEBUG_LOW_REPORT_1 ( 0u, "start sesion returns %d", stat );
    }

    XDEBUG_LOW_REPORT_1 ( 0u, "stat:%d", stat );

    PLAYER_Release();

    return stat;

}
/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_StopSession (
            _in_ PLAYER_SESSION_HANDLE  hPlayer,
            _in_ PLAYER_STOP_MODE       stop_mode,
            _in_ LONG                   stop_reason )
{
    XDEBUG_DEFINE_FUNC("PLAYER_StopSession")
    STATUS  stat        = PLAYER_STATUS_OK;
    PLAYER_SESSION_INSTANCE     *session;

    XDEBUG_LOW_REPORT_3 ( 0u, "hPlayer:%d stop_mode:%d stop_reason:%d", hPlayer, stop_mode, stop_reason );
    /* Return if unified player exists already */
    if(unified_player.bIsInitialized==FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }
    PLAYER_Lock();

    if(stat==PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetSession(hPlayer, &session );
    }

    if(stat==PLAYER_STATUS_OK)
    {
#ifdef FEATURE_ANALYTICS_LOGGER
        /* Through mediaplayer, Stop notification was not reaching the
         * registered client (logging_client), so tapping the event from here.
         */
        NotifyStopSession((ULONG)session->context_id, (session->pType == PLAYER_SESSION_TYPE_HDDPLAY));
#endif
        session ->param1 = stop_mode;
        session ->param2 = stop_reason;
        XDEBUG_LOW_REPORT_0 (0u, "Posted PLAYER_INPUT_STOP input to UPLAYER FSM" );
        stat = PLAYER_HandleFSMInput(session, PLAYER_INPUT_STOP);
    }

    PLAYER_Release();

    return stat;
}
/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_SetPosition (
                _in_ PLAYER_SESSION_HANDLE hPlayer,
                _in_ PLAYER_OFFSET origin,
                _in_ LONG   position )
{
    XDEBUG_DEFINE_FUNC("PLAYER_SetPosition")
    PLAYER_SESSION_INSTANCE     *session;
    PLAYER_PLUGIN_PARAMS    *init_param;

    STATUS  stat        = PLAYER_STATUS_OK;

    if(unified_player.bIsInitialized==FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }
    PLAYER_Lock();

    if(stat==PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetSession(hPlayer, &session );
    }
    if(stat==PLAYER_STATUS_OK){
        stat = PLAYER_GetPluginParams(session->pType, &init_param );
    }

    if((stat==PLAYER_STATUS_OK) && (init_param->fp_player_setposition!=NULL))
    {
        stat = init_param ->fp_player_setposition(session->hPlayer,origin,position);
    }

    PLAYER_Release();

    return stat;
}

STATUS PLAYER_SetSpeed (_in_ PLAYER_SESSION_HANDLE hPlayer,_in_ LONG pSpeed )
{
    XDEBUG_DEFINE_FUNC("PLAYER_SetSpeed")
    PLAYER_SESSION_INSTANCE     *session;
    PLAYER_PLUGIN_PARAMS    *init_param;

    STATUS  stat        = PLAYER_STATUS_OK;

    XDEBUG_LOW_REPORT_2 (0u, "hPlayer:%d pSpeed:%d", hPlayer, pSpeed );

    if(unified_player.bIsInitialized==FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }
    PLAYER_Lock();

    if(stat==PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetSession(hPlayer, &session );
    }
    if(stat==PLAYER_STATUS_OK){
        stat = PLAYER_GetPluginParams(session->pType, &init_param );
}

    if((stat==PLAYER_STATUS_OK) && (init_param ->fp_player_setspeed!=NULL))
    {
        stat = init_param ->fp_player_setspeed(session->hPlayer,pSpeed);
    }
    XDEBUG_LOW_REPORT_1 (0u, "plugin returns %d", stat);
    PLAYER_Release();

    return stat;
}

/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_SetConfig (
                _in_ PLAYER_SESSION_HANDLE hPlayer,
                _in_ PLAYER_CONFIG_PARAM param )
{
    XDEBUG_DEFINE_FUNC("PLAYER_SetConfig")
    PLAYER_SESSION_INSTANCE     *session;
    PLAYER_PLUGIN_PARAMS    *init_param;
    STATUS  stat        = PLAYER_STATUS_OK;

    if(unified_player.bIsInitialized==FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
}
    PLAYER_Lock();

    if(stat==PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetSession(hPlayer, &session );
    }
    if(stat==PLAYER_STATUS_OK){
        stat = PLAYER_GetPluginParams(session->pType, &init_param );
    }

    if(stat==PLAYER_STATUS_OK)
    {
        if(init_param ->fp_player_setconfig != NULL)
        {
            stat = init_param ->fp_player_setconfig(session->hPlayer,&param);
        }
}

    PLAYER_Release();

    return stat;
}

/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_GetSpeed (
                _in_ PLAYER_SESSION_HANDLE hPlayer,
                _out_ LONG *pSpeed )

{
    XDEBUG_DEFINE_FUNC("PLAYER_GetSpeed")
    PLAYER_SESSION_INSTANCE     *session;
    PLAYER_PLUGIN_PARAMS    *init_param;
    STATUS  stat        = PLAYER_STATUS_OK;

    if(unified_player.bIsInitialized==FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }
    PLAYER_Lock();

    if(stat==PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetSession(hPlayer, &session );
}
    if(stat==PLAYER_STATUS_OK){
        stat = PLAYER_GetPluginParams(session->pType, &init_param );
    }

    if((stat==PLAYER_STATUS_OK) && (init_param ->fp_player_getspeed!=NULL))
    {
        stat = init_param ->fp_player_getspeed(session->hPlayer,pSpeed);
    }
    PLAYER_Release();

            return stat;
}

STATUS PLAYER_GetDuration(_in_ PLAYER_SESSION_HANDLE hPlayer, _out_ LONG *duration)

{
    XDEBUG_DEFINE_FUNC("PLAYER_GetDuration")
    PLAYER_SESSION_INSTANCE *session;
    PLAYER_PLUGIN_PARAMS    *init_param;
    STATUS                  stat = PLAYER_STATUS_OK;

    if (unified_player.bIsInitialized == FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    PLAYER_Lock();

    if (stat == PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetSession(hPlayer, &session);
    }

    if (stat == PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetPluginParams(session->pType, &init_param);
    }

    if (stat == PLAYER_STATUS_OK && init_param ->fp_player_getduration != NULL)
    {
        stat = init_param ->fp_player_getduration(session->hPlayer, duration);
    }

    PLAYER_Release();

    return stat;
}

STATUS PLAYER_GetMetadata(_in_ PLAYER_SESSION_HANDLE hPlayer, _out_ PLAYER_METADATA *player_metadata)
{
    PLAYER_SESSION_INSTANCE *session=NULL;
    PLAYER_PLUGIN_PARAMS    *init_param=NULL;
    STATUS                  stat = PLAYER_STATUS_OK;

    XDEBUG_DEFINE_FUNC("PLAYER_GetMetaData")

    if (unified_player.bIsInitialized == FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    if (player_metadata == NULL)
    {
        return PLAYER_ERROR_BADPARAM;
    }

    PLAYER_Lock();

    stat = PLAYER_GetSession(hPlayer, &session);
    if (stat == PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetPluginParams(session->pType, &init_param);
    }

    if (stat == PLAYER_STATUS_OK && init_param ->fp_player_getmetadata != NULL)
    {
        stat = init_param ->fp_player_getmetadata(session->hPlayer, player_metadata);
    }

    PLAYER_Release();

    return stat;
}

STATUS PLAYER_GetBufferProgressMetadata(_in_ PLAYER_SESSION_HANDLE hPlayer, _out_ PLAYER_BUFFER_PROGRESS_METADATA *player_buffer_progress_metadata)
{
    PLAYER_SESSION_INSTANCE *session=NULL;
    PLAYER_PLUGIN_PARAMS    *init_param=NULL;
    STATUS                  stat = PLAYER_STATUS_OK;

    XDEBUG_DEFINE_FUNC("PLAYER_GetBufferProgressMetadata")

    if (unified_player.bIsInitialized == FALSE)
    {
        stat = PLAYER_ERROR_NOT_INITIALIZED;
    }

    if (player_buffer_progress_metadata == NULL)
    {
        stat = PLAYER_ERROR_BADPARAM;
    }

    PLAYER_Lock();

    stat = PLAYER_GetSession(hPlayer, &session);
    if (stat == PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetPluginParams(session->pType, &init_param);
    }

    if (stat == PLAYER_STATUS_OK && init_param ->fp_player_getbufferprogressmetadata != NULL)
    {
        stat = init_param ->fp_player_getbufferprogressmetadata(session->hPlayer, player_buffer_progress_metadata);
    }

    PLAYER_Release();

    return stat;
}

STATUS PLAYER_GetAdList(_in_ PLAYER_SESSION_HANDLE hPlayer, _out_ PLAYER_AD_LIST *play_list)
{
    XDEBUG_DEFINE_FUNC("PLAYER_GetAdList")
    PLAYER_SESSION_INSTANCE *session=NULL;
    PLAYER_PLUGIN_PARAMS    *init_param=NULL;
    STATUS                  stat = PLAYER_STATUS_OK;

    if (unified_player.bIsInitialized == FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    if (play_list == NULL)
    {
        return PLAYER_ERROR_BADPARAM;
    }

    PLAYER_Lock();

    stat = PLAYER_GetSession(hPlayer, &session);
    if (stat == PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetPluginParams(session->pType, &init_param);
    }

    if (stat == PLAYER_STATUS_OK && init_param ->fp_player_getadlist != NULL)
    {
        stat = init_param ->fp_player_getadlist(session->hPlayer, play_list);
    }

    PLAYER_Release();

    return stat;
}

/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_GetPosition (
                _in_ PLAYER_SESSION_HANDLE hPlayer,
                _in_ PLAYER_OFFSET  offset,
                _out_ LONG  *pCurPosition )
{
    XDEBUG_DEFINE_FUNC("PLAYER_GetPosition")
        PLAYER_SESSION_INSTANCE     *session;
        PLAYER_PLUGIN_PARAMS    *init_param;

        STATUS  stat        = PLAYER_STATUS_OK;

        if(unified_player.bIsInitialized==FALSE)
        {
            return PLAYER_ERROR_NOT_INITIALIZED;
}
        PLAYER_Lock();

        if(stat==PLAYER_STATUS_OK)
        {
            stat = PLAYER_GetSession(hPlayer, &session );

            XDEBUG_LOW_REPORT_1(0u,"PLAYER_GetSession stat %d",stat);
        }
        if(stat==PLAYER_STATUS_OK){
            stat = PLAYER_GetPluginParams(session->pType, &init_param );

            XDEBUG_LOW_REPORT_1(0u,"PLAYER_GetPluginParams stat %d",stat);
}

        if(stat==PLAYER_STATUS_OK)
        {
            if (NULL != init_param ->fp_player_getpositionEx)
            {
                stat = init_param ->fp_player_getpositionEx(session->hPlayer, offset, pCurPosition);
            }
            else if (NULL != init_param->fp_player_getposition)
            {
                stat = init_param->fp_player_getposition(session->hPlayer, pCurPosition);
            }
            XDEBUG_LOW_REPORT_1(0u,"player get config stat %d",stat);
        }

        PLAYER_Release();

        return stat;
}

/*-----------------------------------------------------------------------------------------------*/

STATUS PLAYER_GetConfig (
                _in_ PLAYER_SESSION_HANDLE hPlayer,
                _out_ PLAYER_CONFIG_PARAM *pConfig )
{
    XDEBUG_DEFINE_FUNC("PLAYER_GetConfig")
            PLAYER_SESSION_INSTANCE     *session;
            PLAYER_PLUGIN_PARAMS    *init_param;

            STATUS  stat        = PLAYER_STATUS_OK;

            if(unified_player.bIsInitialized==FALSE)
            {
                return PLAYER_ERROR_NOT_INITIALIZED;
            }
            PLAYER_Lock();

            if(stat==PLAYER_STATUS_OK)
            {
                stat = PLAYER_GetSession(hPlayer, &session );
            }
            if(stat==PLAYER_STATUS_OK){
                stat = PLAYER_GetPluginParams(session->pType, &init_param );
            }

            if(stat==PLAYER_STATUS_OK)
            {
                if(init_param ->fp_player_getconfig != NULL)
                {
                    stat = init_param ->fp_player_getconfig(session->hPlayer,pConfig);
                }
            }

            PLAYER_Release();

            return stat;
}

/*-----------------------------------------------------------------------------------------------*/
STATUS PLAYER_GetSession (
                _in_ PLAYER_SESSION_HANDLE      hPlayer,
                _out_ PLAYER_SESSION_INSTANCE   **session_param )
{
    XDEBUG_DEFINE_FUNC("PLAYER_GetSession")
    STATUS              stat;
    LONG                plugin_idx;
    PLAYER_SESSION_TYPE session_type;

    PLAYER_Lock();

    stat = PLAYER_ValidateHandle( hPlayer );

    if(stat==PLAYER_STATUS_OK)
    {
        plugin_idx = unified_player.session_reference[hPlayer].session_idx;
        session_type = unified_player.session_reference[hPlayer].session_type;
        *session_param = &(unified_player.plugin_info[session_type].sessions[plugin_idx]);
    }

    PLAYER_Release ();
    return stat;

}
/*-----------------------------------------------------------------------------------------------*/
STATUS PLAYER_GetPluginParams (
                _in_    PLAYER_SESSION_TYPE     session_type,
                _out_   PLAYER_PLUGIN_PARAMS    **plugin_fp )
{
    XDEBUG_DEFINE_FUNC("PLAYER_GetPluginParams")
    STATUS stat = PLAYER_STATUS_OK;

    PLAYER_Lock();


    if(stat==PLAYER_STATUS_OK)
    {
        *plugin_fp = &(unified_player.plugin_info[session_type].plugin_init_params);
    }

    PLAYER_Release();
    return stat;
}


/*-----------------------------------------------------------------------------------------------*/
void PLAYER_Lock ( void )
{
#if 0
    XDEBUG_DEFINE_FUNC("PLAYER_Lock")
    BYTE result;

    if((unified_player.thread_id!=OSGetTaskID())||(unified_player.counter==0))
    {
        OSSemPend(unified_player.sem_object,0,&result);
        unified_player.thread_id = (ULONG)OSGetTaskID();
    }
    unified_player.counter = (unified_player.counter+1);
#endif
}

/*-----------------------------------------------------------------------------------------------*/
void PLAYER_Release ( void )
{
#if 0
    XDEBUG_DEFINE_FUNC("PLAYER_Release")
    BYTE result;

    unified_player.counter = ( unified_player.counter - 1 );
    if(unified_player.counter == 0 )
    {
        unified_player.thread_id = -1;
        OSSemPost(unified_player.sem_object);
    }
#endif
}

/*-----------------------------------------------------------------------------------------------*/
PLAYER_SESSION_TYPE PLAYER_GetPluginType  (UBYTE *content_id,
                                           PLAYER_TYPE_ENUM play_type,
                                           PLAYER_SOURCE_DEVICE_TYPE source_device_type,
                                           PLAYER_DESTINATION_DEVICE_TYPE destn_device_type)
{
    XDEBUG_DEFINE_FUNC("PLAYER_GetPluginType")
    PLAYER_SESSION_TYPE session_type=PLAYER_SESSION_TYPE_MAXIMUM;
    CU_CONTENT_TYPE c_type;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_INVALID;
    STATUS cu_error_status;

    if(content_id[0] == '\0')
    {
        if(play_type==PLAYER_TYPE_LOCAL)
        {
            /* NO valid content id is passed, than just check if play type is
               PLAYER_TYPE_LOCAL, than it must be RB playonly */
            session_type = PLAYER_SESSION_TYPE_HDDPLAY;
        }
        else if (play_type == PLAYER_TYPE_NON_TS_STREAMING)
        {
            /* For playing video content from open internet, which will not have
             the content identifier associated with them, so we will identify
             them by play_type. */
            session_type = PLAYER_SESSION_TYPE_NON_TS_HTTP;
        }
        else if (play_type == PLAYER_TYPE_HLS_STREAMING)
        {
            /* For playing video content from open internet, which will not have
             the content identifier associated with them, so we will identify
             them by play_type. */
            session_type = PLAYER_SESSION_TYPE_ABRCONTENT;
        }
    }
    else
    {
        cu_error_status = CU_GetContentType(content_id, &c_type);
        /* Note: Check if the comparision can be replaced by a 2D matrix */

        XDEBUG_LOW_REPORT_6(
                    0u,
                    "cu_error_status:%d c_type:%d play_type:%d content_id:%s "
                    "source_device_type:%d  destn_device_type %d",
                    cu_error_status,
                    c_type,
                    play_type,
                    (char*)content_id,
                    source_device_type,
                    destn_device_type);

        if(cu_error_status==OK)
        {
            switch (c_type)
            {
                case CU_CONTENT_TYPE_PVR:
                {
                    switch (play_type)
                    {
                        case PLAYER_TYPE_SIDELOADING:
                        {
                            session_type =  PLAYER_SESSION_TYPE_SIDELOAD;
                        }
                        break;

                        case PLAYER_TYPE_TRANSFER:
                        {
                            session_type = PLAYER_SESSION_TYPE_FILE_TRANSFER;
                        }
                        break;

                        case PLAYER_TYPE_STREAMING:
                        {
                            if (destn_device_type == PLAYER_DESTINATION_DEVICE_TYPE_HORIZINTAL_WITHOUT_TRANSCODING)
                            {
                                session_type = PLAYER_SESSION_TYPE_PLAY_TO_HORIZONTAL_DEVICE;
                            }
                            else if (destn_device_type == PLAYER_DESTINATION_DEVICE_TYPE_HORIZINTAL_WITH_TRANSCODING)
                            {
                                session_type = PLAYER_SESSION_TYPE_CONTENT_STREAMING;
                            }
                            else if (destn_device_type == PLAYER_DESTINATION_DEVICE_TYPE_VERTICAL_WITHOUT_TRANSCODING)
                            {
                                session_type = PLAYER_SESSION_TYPE_PLAY_TO_HTTP;
                            }
                        }
                        break;
                        case PLAYER_TYPE_LOCAL:
                        {
                            cu_error_status = CU_GetContentSource(content_id, &content_source);
                            if((cu_error_status == OK) && (content_source == CU_CONTENT_SOURCE_PPS))
                            {
                                session_type = PLAYER_SESSION_TYPE_ABRCONTENT;
                            }
                            else if (source_device_type == PLAYER_SOURCE_DEVICE_TYPE_VERICAL_WITHOUT_TRANSCODING )
                            {
                                 session_type = PLAYER_SESSION_TYPE_PLAY_FROM_HTTP;
                            }
                            else
                            {
                                session_type = PLAYER_SESSION_TYPE_HDDPLAY;
                            }
                        }
                        break;
                    }
                }
                break;

                case CU_CONTENT_TYPE_SERVICE:
                {
                    switch (play_type)
                    {
                        case PLAYER_TYPE_STREAMING :
                        {
                            if (destn_device_type == PLAYER_DESTINATION_DEVICE_TYPE_HORIZINTAL_WITHOUT_TRANSCODING)
                            {
                                session_type = PLAYER_SESSION_TYPE_LIVE_TO_HORIZONTAL_DEVICE;
                            }
                            else if (destn_device_type == PLAYER_DESTINATION_DEVICE_TYPE_VERTICAL_WITHOUT_TRANSCODING)
                            {
                                session_type = PLAYER_SESSION_TYPE_LIVE_TO_HTTP;
                            }
                            else
                            {
                                session_type = PLAYER_SESSION_TYPE_LIVE_STREAMING;
                            }
                        }
                        break;
                        case PLAYER_TYPE_IPC_RB_STREAMING:
                        {
                            if (destn_device_type == PLAYER_DESTINATION_DEVICE_TYPE_VERTICAL_WITHOUT_TRANSCODING)
                            {
                                session_type = PLAYER_SESSION_TYPE_PLAY_TO_HTTP;
                            }
                        }
                        break;
                        case PLAYER_TYPE_LOCAL:
                        {
                            if (source_device_type == PLAYER_SOURCE_DEVICE_TYPE_VERICAL_WITHOUT_TRANSCODING )
                            {
                                 session_type = PLAYER_SESSION_TYPE_PLAY_FROM_HTTP;
                            }
                            else if (source_device_type == PLAYER_SOURCE_DEVICE_TYPE_NETWORK_ABR)
                            {
                                session_type = PLAYER_SESSION_TYPE_ABRCONTENT;
                            }
                            else
                            {
                                session_type = PLAYER_SESSION_TYPE_LIVE;
                            }
                        }
                        break;
                        case PLAYER_TYPE_NON_TS_STREAMING:
                        {
                            session_type = PLAYER_SESSION_TYPE_NON_TS_HTTP;
                        }
                        break;


                    }
                }
                break;
                case CU_CONTENT_TYPE_VOD:
                {
                     switch (play_type)
                    {
                      case PLAYER_TYPE_LOCAL:
                      {
                          session_type = PLAYER_SESSION_TYPE_ABRCONTENT;
                      }
                      break;
                    }
                }
            }
        }
        else
        {
            if(play_type==PLAYER_TYPE_LOCAL)
            {
                /* NO valid content id is passed, than just check if play type is
                   PLAYER_TYPE_LOCAL, than it must be RB playonly */
                session_type = PLAYER_SESSION_TYPE_HDDPLAY;
            }
        }
    }

    XDEBUG_LOW_REPORT_1( 0u, "session_type:%d", session_type);
    return session_type;
}

/*-----------------------------------------------------------------------------------------------*/
PLAYER_SESSION_HANDLE PLAYER_GenerateHandle (PLAYER_SESSION_TYPE session_type)
{
    XDEBUG_DEFINE_FUNC("PLAYER_GenerateHandle")
    PLAYER_SESSION_HANDLE   session_handle=PLAYER_INVALID_SESSION_HANDLE;
    static LONG last_idx = 0;
    LONG start_idx = 0, loop_idx = 0;
    BOOLEAN is_found = FALSE;

    PLAYER_Lock();

    /* for loop will exit automatically once loop reaches back to start point */
    for (start_idx = last_idx + 1; start_idx != last_idx; start_idx++, start_idx %= MAX_NO_OF_SESSION_INSTANCES + 1)
    {
        if (start_idx > last_idx) /* In forward case loop_idx should be  last_idx( or start index -1)  */
            loop_idx = start_idx - 1;
        else /* loop back case, loop index should be equal to start index */
            loop_idx = start_idx;

        if (unified_player.session_reference[loop_idx].IsInUse == FALSE)
        {
            is_found = TRUE;

            if (start_idx > last_idx)
                last_idx = start_idx;
            else
                last_idx = start_idx + 1;

            if (MAX_NO_OF_SESSION_INSTANCES == start_idx)
                last_idx = 0;
            break;
        }
    }

    if (TRUE == is_found)
    {
        unified_player.session_reference[loop_idx].IsInUse = TRUE;
        unified_player.session_reference[loop_idx].session_type = session_type;
        unified_player.NoOfSessionReferences++;
        session_handle = loop_idx;
    }


    PLAYER_Release();
    return session_handle;
}

/*-----------------------------------------------------------------------------------------------*/
void PLAYER_UpdatePluginHandle (PLAYER_SESSION_HANDLE player_handle, PLAYER_SESSION_HANDLE plugin_handle, ULONG plugin_specific_idx)
{
    XDEBUG_DEFINE_FUNC("PLAYER_UpdatePluginHandle")

    PLAYER_Lock();

    if((player_handle < MAX_NO_OF_SESSION_INSTANCES)&&(unified_player.session_reference[player_handle].IsInUse))
    {
        unified_player.session_reference[player_handle].session_handle = plugin_handle;
        unified_player.session_reference[player_handle].session_idx = plugin_specific_idx;
    }

    PLAYER_Release();
}
/*-----------------------------------------------------------------------------------------------*/
STATUS PLAYER_ValidateHandle ( PLAYER_SESSION_HANDLE player_handle )
{
    XDEBUG_DEFINE_FUNC("PLAYER_ValidateHandle")
    PLAYER_Lock();
    if((player_handle<MAX_NO_OF_SESSION_INSTANCES)&&(unified_player.session_reference[player_handle].IsInUse))
    {
        PLAYER_Release();
        return PLAYER_STATUS_OK;
    }
    PLAYER_Release();
    return PLAYER_ERROR_BADPARAM;

}

/*-----------------------------------------------------------------------------------------------*/
STATUS PLAYER_FreeSession ( PLAYER_SESSION_HANDLE   player_handle)
{
    XDEBUG_DEFINE_FUNC("PLAYER_GetSessionTypeAndHandle")
    STATUS stat = PLAYER_STATUS_OK;
    PLAYER_SESSION_TYPE session_type;
    ULONG idx;
    PLAYER_Lock();


    if((player_handle<MAX_NO_OF_SESSION_INSTANCES)&&(unified_player.session_reference[player_handle].IsInUse))
    {

        session_type = unified_player.session_reference[player_handle].session_type;
        idx = unified_player.session_reference[player_handle].session_idx;

        unified_player.plugin_info[session_type].sessions[idx].isInUse = FALSE;
		unified_player.plugin_info[session_type].sessions[idx].state = PLAYER_SESSION_STATE_NONE;
        unified_player.plugin_info[session_type].NoOfInstances --;

		XDEBUG_LOW_REPORT_1 (0u, "freeing session on index:%d", player_handle );

        unified_player.session_reference[player_handle].session_handle=PLAYER_INVALID_SESSION_HANDLE;
        unified_player.session_reference[player_handle].session_type = PLAYER_SESSION_TYPE_MAXIMUM;
        unified_player.session_reference[player_handle].IsInUse = FALSE;
        unified_player.NoOfSessionReferences --;
    }
    else
    {
        stat = PLAYER_ERROR_BADPARAM;
    }

    PLAYER_Release();
    return stat;
}


/*-----------------------------------------------------------------------------------------------*/
STATUS PLAYER_GetSessionTypeAndHandle (
                                PLAYER_SESSION_HANDLE   player_handle,
                                PLAYER_SESSION_TYPE     *session_type,
                                PLAYER_SESSION_HANDLE   *plugin_handle )
{
    XDEBUG_DEFINE_FUNC("PLAYER_GetSessionTypeAndHandle")
    STATUS stat = PLAYER_STATUS_OK;

    PLAYER_Lock();

    if((player_handle<MAX_NO_OF_SESSION_INSTANCES)&&(unified_player.session_reference[player_handle].IsInUse==FALSE))
    {
        stat = PLAYER_ERROR_BADPARAM;
    }


    if(stat==PLAYER_STATUS_OK)
    {
        if(plugin_handle!=NULL)
        {
            *plugin_handle = unified_player.session_reference[player_handle].session_handle;
        }

        if(session_type!=NULL)
        {
            *session_type = unified_player.session_reference[player_handle].session_type;
        }
    }


    PLAYER_Release();
    return stat;
}
/*-----------------------------------------------------------------------------------------------*/
STATUS PLAYER_Execute(_in_ PLAYER_SESSION_HANDLE hPlayer,_in_ PLAYER_COMMAND cmd,_in_ void * cmd_data)
{
    XDEBUG_DEFINE_FUNC("PLAYER_GrabScreen")

    PLAYER_SESSION_INSTANCE     *session;
    PLAYER_PLUGIN_PARAMS        *init_param;
    STATUS  stat                = PLAYER_STATUS_OK;

    if(unified_player.bIsInitialized==FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }
    PLAYER_Lock();

    if(stat==PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetSession(hPlayer, &session );
    }
    if(stat==PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetPluginParams(session->pType, &init_param );
    }
    if((stat==PLAYER_STATUS_OK)&&(init_param->fp_player_execute_cmd))
    {
        if(init_param->fp_player_execute_cmd!=NULL)
        {
            stat = init_param ->fp_player_execute_cmd(session->hPlayer, cmd, cmd_data);
        }
        else
        {
            stat = PLAYER_ERROR_NOT_SUPPORTED;
        }
    }

    PLAYER_Release();

    return stat;
}

STATUS PLAYER_NotifyClients (
                        PLAYER_SESSION_INSTANCE *session,
                        PLAYER_NOTIFY_ENUM      notification,
                        ULONG                   param1,
                        ULONG                   param2 )
{
    XDEBUG_DEFINE_FUNC("PLAYER_NotifyClients")
    LONG                    idx;
    PLAYER_NOTIFY_PAYLOAD   payload = {0};

    PLAYER_Lock();

    XDEBUG_LOW_REPORT_3 ( 0u, "Notifying event:%d param:%d param:%d", notification, param1, param2 );

    for (idx = 0;
            idx < PLAYER_MAXIMUM_CLIENTS_SUPPORTED;
            ++ idx )
    {
        if ((NULL != unified_player.client_info[idx].cbFunc) &&
            ( unified_player.client_info[idx].EventMask & TURNBITON(session->pType)))
        {
            payload.client_data = unified_player.client_info[idx].client_data;
            payload.context_id = session->context_id;
            payload.handle = (PLAYER_SESSION_HANDLE) session->param1;
            payload.session_user_data = session->session_user_data;
            payload.notification = notification;
            payload.reason = param1;
            if((notification == PLAYER_NOTIFY_SESSION_POSITION)||(notification == PLAYER_NOTIFY_SESSION_SPEED))
            {
                payload.param.s_long[0] = param1;
                payload.param.s_long[1] = param2;
            }
            else
            {
                payload.param.u_long[0] = param1;
                payload.param.u_long[1] = param2;
            }
            unified_player.client_info[idx].cbFunc((PLAYER_CLIENT_HANDLE)idx, &payload );
        }
    }

    PLAYER_Release ();
    return X_OK;
}

/*-----------------------------------------------------------------------------------------------*/
STATUS PLAYER_GetContentID (_in_ PLAYER_SESSION_HANDLE hPlayer,
                            _out_ UBYTE *pContentId,
                            _in_out_ USHORT *pContentIdLen)
{
    XDEBUG_DEFINE_FUNC("PLAYER_GrabScreen")

    PLAYER_SESSION_INSTANCE     *session;
    STATUS  stat                = PLAYER_STATUS_OK;

    if(unified_player.bIsInitialized==FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }
    PLAYER_Lock();

    if(stat==PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetSession(hPlayer, &session );
    }
    if(stat==PLAYER_STATUS_OK)
    {
        if ((pContentIdLen == NULL) || (pContentId == NULL) || (*pContentIdLen  < strlen((char*)session->content_id)))
        {
            stat = PLAYER_ERROR_BADPARAM;
        }
        else
        {
            /* Copy content-id to caller memory */
            (void)strcpy((char*)pContentId, (char*)session->content_id);
            (*pContentIdLen) = (size_t) strlen((char*)pContentId);
            stat = PLAYER_STATUS_OK;
        }
    }

    PLAYER_Release();

    return stat;
}

STATUS PLAYER_GetSessionHandle (_in_ UBYTE context_id, _out_
PLAYER_SESSION_HANDLE *hPlayer)
{
    XDEBUG_DEFINE_FUNC("PLAYER_GetSessionHandle")

    PLAYER_PLUGIN_INSTANCE *p_plugin = NULL;
    PLAYER_SESSION_INSTANCE *p_session = NULL;
    STATUS  stat                = PLAYER_ERROR_BADPARAM;
    LONG idx = 0;
    LONG plugin_idx = 0;

    if(unified_player.bIsInitialized == FALSE)
    {
        return PLAYER_ERROR_NOT_INITIALIZED;
    }

    if(hPlayer != NULL)
    {
        stat = PLAYER_STATUS_OK;
    }

    PLAYER_Lock();

    if(stat == PLAYER_STATUS_OK)
    {
        stat = PLAYER_STATUS_ERROR;

        /* Loop for valid Plug-in in use */
        for(plugin_idx = 0;plugin_idx < PLAYER_SESSION_TYPE_MAXIMUM ;plugin_idx++)
        {
            if(unified_player.plugin_info[plugin_idx].IsInUse == TRUE)
            {
                p_plugin = &(unified_player.plugin_info[plugin_idx]);

                /* Loop for valid plug-in session */
                for (idx = 0;
                     idx < MAX_SESSIONS_PER_PLUGIN;
                     idx ++ )
                {
                    /* Match context */
                    if((p_plugin->sessions[idx].isInUse == TRUE) &&
                        (p_plugin->sessions[idx].context_id == context_id))
                    {
                         p_session = &(p_plugin->sessions[idx]);
                         stat = PLAYER_STATUS_OK;
                         break;
                    }
                }
            }
        }
    }

    if ((stat == PLAYER_STATUS_OK) && (p_session != NULL))
    {
        stat = PLAYER_STATUS_ERROR;
        idx = 0;

        /* Match the session handle in plugin-info and session reference */
        for (idx = 0; idx < MAX_NO_OF_SESSION_INSTANCES; idx++)
        {
            if (p_session->hPlayer ==
                unified_player.session_reference[idx].session_handle)
            {
                *hPlayer = idx;
                stat = PLAYER_STATUS_OK;
                break;
            }
        }
    }

    PLAYER_Release();
    return stat;
}

STATUS PLAYER_GetPlayStatusInfo(_in_ PLAYER_SESSION_HANDLE hPlayer, _out_ PLAYER_PLAY_STATUS_INFO *play_status_info)
{
    PLAYER_SESSION_INSTANCE *session=NULL;
    PLAYER_PLUGIN_PARAMS    *init_param=NULL;
    STATUS                  stat = PLAYER_STATUS_OK;

    XDEBUG_DEFINE_FUNC("PLAYER_GetPlayStatusInfo")

    if (unified_player.bIsInitialized == FALSE)
    {
        stat = PLAYER_ERROR_NOT_INITIALIZED;
    }

    if (play_status_info == NULL)
    {
        stat = PLAYER_ERROR_BADPARAM;
    }

    PLAYER_Lock();

    stat = PLAYER_GetSession(hPlayer, &session);
    if (stat == PLAYER_STATUS_OK)
    {
        stat = PLAYER_GetPluginParams(session->pType, &init_param);
    }

    if (stat == PLAYER_STATUS_OK && init_param ->fp_player_getplaystatusinfo != NULL)
    {
        stat = init_param ->fp_player_getplaystatusinfo(session->hPlayer, play_status_info);
    }

    PLAYER_Release();

    return stat;
}

/* ============================================================================
 * CODEQL TEST FUNCTIONS - FOR WORKFLOW VALIDATION ONLY
 * 
 * WARNING: The following functions contain intentional security vulnerabilities
 * to validate CodeQL scanning in PR workflows. These functions are NOT
 * called in production code and exist solely for testing purposes.
 * DO NOT use these patterns in real code!
 * ============================================================================
 */

//#ifdef CODEQL_TEST_DEMO_ENABLED
#include <stdlib.h>

/* Critical: Buffer overflow vulnerability */
static void codeql_test_buffer_overflow(char* user_input)
{
    char buffer[10];
    strcpy(buffer, user_input);  /* CodeQL: Buffer overflow - Critical */
}

/* High: Use after free */
static void codeql_test_use_after_free(void)
{
    char* ptr = (char*)malloc(100);
    free(ptr);
    strcpy(ptr, "danger");  /* CodeQL: Use after free - High */
}

/* High: NULL pointer dereference */
static void codeql_test_null_deref(char* input)
{
    char* ptr = NULL;
    if (input == NULL) {
        ptr = NULL;
    } else {
        ptr = input;
    }
    strcpy(ptr, "test");  /* CodeQL: Potential NULL dereference - High */
}

/* Critical: Double free */
static void codeql_test_double_free(void)
{
    char* ptr = (char*)malloc(50);
    free(ptr);
    free(ptr);  /* CodeQL: Double free - Critical */
}

/* Medium: Integer overflow */
static void codeql_test_integer_overflow(int a, int b)
{
    int result = a + b;  /* CodeQL: Unchecked arithmetic - Medium */
    (void)result;
}

/* Medium: Uninitialized variable */
static void codeql_test_uninitialized(void)
{
    int value;
    if (value > 0) {  /* CodeQL: Uninitialized variable - Medium */
        /* do something */
    }
}

/* Low: Memory leak */
static void codeql_test_memory_leak(void)
{
    char* data = (char*)malloc(1024);
    /* CodeQL: Memory not freed - Low */
    (void)data;
}

/* High: Hardcoded credentials */
static void codeql_test_hardcoded_creds(void)
{
    const char* password = "admin123";  /* CodeQL: Hardcoded password - High */
    const char* api_key = "sk_live_abc123";  /* CodeQL: Hardcoded API key - High */
    (void)password;
    (void)api_key;
}

/* Critical: Array bounds violation */
static void codeql_test_array_bounds(void)
{
    int arr[10];
    arr[15] = 42;  /* CodeQL: Out of bounds access - Critical */
}

/* Medium: Race condition (shared variable) */
static int codeql_shared_counter = 0;
static void codeql_test_race_condition(void)
{
    codeql_shared_counter++;  /* CodeQL: Unsynchronized access - Medium */
}

/* High: Format string vulnerability */
static void codeql_test_format_string(char* user_input)
{
    char buffer[256];
    sprintf(buffer, user_input);  /* CodeQL: Format string vulnerability - High */
}

/* Critical: Command injection */
static void codeql_test_command_injection(char* user_cmd)
{
    char cmd[512];
    sprintf(cmd, "ls %s", user_cmd);
    system(cmd);  /* CodeQL: Command injection - Critical */
}

/* Medium: Insecure random number generation */
static void codeql_test_weak_random(void)
{
    int random_num = rand();  /* CodeQL: Weak randomness - Medium */
    (void)random_num;
}

/* High: Integer truncation */
static void codeql_test_integer_truncation(long long large_value)
{
    int small_value = (int)large_value;  /* CodeQL: Integer truncation - High */
    (void)small_value;
}

/* Medium: Signed/unsigned mismatch */
static void codeql_test_sign_mismatch(int signed_val)
{
    unsigned int unsigned_val = signed_val;  /* CodeQL: Sign conversion - Medium */
    (void)unsigned_val;
}

/* High: Time-of-check time-of-use (TOCTOU) */
static void codeql_test_toctou(const char* filename)
{
    if (access(filename, F_OK) == 0) {  /* CodeQL: TOCTOU - High */
        FILE* fp = fopen(filename, "r");  /* File might change between check and use */
        if (fp) fclose(fp);
    }
}

/* Low: Resource leak (file descriptor) */
static void codeql_test_file_leak(const char* filename)
{
    FILE* fp = fopen(filename, "r");  /* CodeQL: File not closed - Low */
    if (fp) {
        /* File handle leaked */
    }
}

/* Medium: Unchecked return value */
static void codeql_test_unchecked_return(void)
{
    char* ptr = (char*)malloc(100);
    /* CodeQL: Unchecked malloc return - Medium */
    strcpy(ptr, "data");  /* Could crash if malloc failed */
    free(ptr);
}

/* High: Stack buffer overflow with gets */
static void codeql_test_gets_overflow(void)
{
    char buffer[50];
    gets(buffer);  /* CodeQL: Dangerous function gets() - High */
}

/* Critical: SQL injection (simulated) */
static void codeql_test_sql_injection(char* user_input)
{
    char query[256];
    sprintf(query, "SELECT * FROM users WHERE name='%s'", user_input);
    /* CodeQL: SQL injection - Critical */
    /* Simulated - actual SQL execution would be here */
}

/* Medium: Potential division by zero */
static void codeql_test_division_by_zero(int divisor)
{
    int result = 100 / divisor;  /* CodeQL: Division by zero - Medium */
    (void)result;
}

/* High: Path traversal vulnerability */
static void codeql_test_path_traversal(char* user_path)
{
    char full_path[512];
    sprintf(full_path, "/var/data/%s", user_path);
    /* CodeQL: Path traversal - High */
    FILE* fp = fopen(full_path, "r");
    if (fp) fclose(fp);
}

//#endif /* CODEQL_TEST_DEMO_ENABLED */


