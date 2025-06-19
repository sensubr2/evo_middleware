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
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Deals with unified player initialization and        *
*                         termination                                         *
*                                                                             *
*  File Name           :  uplayerclientinit.c                                 *
*  Author              :  Guruprasad Jois                                     *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Unified Player           *
*                                                                             *
*                      :                                                      *
******************************************************************************/

/* XTV includes */
#include "xtv1_037.h"

#include "uplayer.h"

#include "type.h"
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apiinit.h"

/* AppEngine */
#include "appevent.h"
#include "xtvappinit.h"
#include "uplayerclientinit.h"
#include "appenglog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_UPLAYER_CLIENT_INIT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define ILLEGAL_CLIENT_HANDLE (0xffff)

/*Unifled Player Event Mask*/
#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
#define UPLAYER_NOTIFY_EVENT_MASK (PLAYER_NOTIFY_EVENT_STYPE_LIVE | PLAYER_NOTIFY_EVENT_STYPE_HDDPLAY | PLAYER_NOTIFY_EVENT_STYPE_MRDVR | PLAYER_NOTIFY_EVENT_STYPE_ABRCONTENT)
#endif

static PLAYER_CLIENT_HANDLE f_client_handle = ILLEGAL_CLIENT_HANDLE;

static STATUS UnifiedPlayerToAppEngineClBk(_in_ PLAYER_CLIENT_HANDLE client_handle,
    _in_ PLAYER_NOTIFY_PAYLOAD *params);

STATUS UPLAYERCLIENTINIT_Init(void)
{
    STATUS status = PLAYER_STATUS_ERROR;
    LONG client_data = 0;
     PLAYER_NOTIFY_EVENT_MASK event_group = {0};

#ifdef ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT
	event_group |= UPLAYER_NOTIFY_EVENT_MASK;
#endif

#ifdef FEATURE_CONTENT_STREAMING
        event_group |= PLAYER_NOTIFY_EVENT_STYPE_CONTENT_STREAMING;
#elif FEATURE_MEDIA_GATEWAY_CLIENT
        event_group |= PLAYER_NOTIFY_EVENT_STYPE_LIVE_FROM_HTTP;
#endif

#ifdef FEATURE_LIVECONTENT_STREAMING_CD
    event_group |= PLAYER_NOTIFY_EVENT_STYPE_LIVE_STREAMING;
#endif /* FEATURE_LIVECONTENT_STREAMING_CD */

    status = PLAYER_RegisterClient((UBYTE *) CLIENT_NAME,
        (PLAYER_CLIENT_CALLBACK_FUNC)UnifiedPlayerToAppEngineClBk,
        client_data,
        event_group,
        &f_client_handle);

    EPGE_DBG(("UPLAYERCLIENTINIT_Init status[%d], f_client_handle[%d],event_group[%d]\n", status,f_client_handle,event_group));
    return status;
}

STATUS UPLAYERCLIENTINIT_Term(void)
{
    STATUS status = PLAYER_STATUS_ERROR;

    if(f_client_handle != ILLEGAL_CLIENT_HANDLE)
    {
        status = PLAYER_UnRegisterClient(f_client_handle);
    }

    if (status == PLAYER_STATUS_OK)
    {
        f_client_handle = ILLEGAL_CLIENT_HANDLE;
    }
    EPGE_DBG(("UPLAYERCLIENTINIT_Term status = %d", status));
    return status;
}

/**********************************STATIC FUNCTIONS*********************************************/
static STATUS UnifiedPlayerToAppEngineClBk(_in_ PLAYER_CLIENT_HANDLE client_handle,
    _in_ PLAYER_NOTIFY_PAYLOAD *params)
{
    STATUS status = PLAYER_STATUS_OK;

    if(params != NULL)
    {
        EPGE_DBG(("UnifiedPlayerToAppEngineClBk notification[%d],handle[%d]", params->notification, params->handle));

        switch(params->notification)
        {
            case PLAYER_NOTIFY_SESSION_STARTED:
            case PLAYER_NOTIFY_SESSION_STOPPED:
            case PLAYER_NOTIFY_SESSION_START_ERROR:
            case PLAYER_NOTIFY_SESSION_PLAY_ERROR:
            case PLAYER_NOTIFY_SESSION_STOP_ERRROR:
            case PLAYER_NOTIFY_SESSION_POSITION:
            case PLAYER_NOTIFY_SESSION_SPEED:
            case PLAYER_NOTIFY_SESSION_WARNING:
            case PLAYER_NOTIFY_SESSION_OFFSET_REACHED:
            case PLAYER_NOTIFY_SESSION_BUFFER_DEPTH_EXPIRED:
            case PLAYER_NOTIFY_SESSION_CONFIGURED:
                APISendSelfEvent(AP_EV_UPLAYER_SESSION, params, sizeof(PLAYER_NOTIFY_PAYLOAD));
                break;

            default:
                break;
        }
    }
    return status;
}

