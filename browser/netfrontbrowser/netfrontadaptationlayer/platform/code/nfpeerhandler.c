/*****************************************************************************
*  Copyright (c) Cisco Systems Inc. 2014
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc..
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  
*  File Name           :  nfpeerhandler.c
*  Author              :  sasikumard
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>

#include "type.h"
#include "nfengine_intf.h"

#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"

#ifdef SLIM_CONFIG_USE_HBBTV
#include "oipfpeer_oipfinstance.h"
#endif /* SLIM_CONFIG_USE_HBBTV */

#include "nfpeerhandler.h"
#include "apiofs.h"
#include "nfcfg.h"
#include "netfronteventhandler.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_ENG_DBG(params)
#else
    #define NF_DBG(params)
#endif /* NF_DEBUG */

static SHORT f_last_comm_link_status = -1;

STATUS NFPeer_StateChange(_in_ ULONG event, _in_ void *payload)
{
    ITV_STATE_CHANGE *state_change = NULL;
    STATUS           status        = STATUS_DEFER_DEFAULT;

    NF_ENTRY_DBG(("NFPeer_StateChange"));
    if (NULL != payload)
    {
        state_change = (ITV_STATE_CHANGE*)payload;
        /* Check for plugin type before handling the state change event */
        if (NF_HBBTV_TYPE == state_change->plugin_type)
        {
            NF_DBG(("NFPeer_StateChange: NF_HBBTV_TYPE"));

#ifdef SLIM_CONFIG_USE_HBBTV
            if (OipfInstanceAVControl == state_change->instance->fType)
            {
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
                status = AVCONTROL_StateChangeEvent(state_change);
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
            }
            else if (OipfInstanceVideoBroadcast == state_change->instance->fType)
            {
                /* TODO: Notify state change event to OipfInstanceVideoBroadcast */
            }
            else
            {
                NF_ERROR_DBG(("NFPeer_StateChange: Unsupported oipf_instance_type[%d]",
                    state_change->instance->fType));
            }
#endif /* SLIM_CONFIG_USE_HBBTV */
        }
        else if(NF_VIDEO_TAG_TYPE == state_change->plugin_type)
        {
            NF_DBG(("NFPeer_StateChange: NF_VIDEO_TAG_TYPE"));
#ifdef SLIM_CONFIG_USE_MEDIA

#ifdef ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT
            /* Notify the events to Tracklist before videotagpeer*/
            status = TRACKLIST_MediaplayerEvent(state_change);
            NF_DBG(("NFPeer_StateChange: TRACKLIST_MediaplayerEvent - status[%d]", status));
            
            /* NOTE: If status is OK, then event is consumed and saved by tracklist plugin
             * and later the saved event will be re-posted to videotagpeer once
             * tracklist is updated on media element by TrackList.js otherwise 
             * event will be delivered as is.
             */
            if(OK != status)
            {
#endif /* ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT */

                status = MEDIAPLAYER_StateChangeEvent(state_change);
                NF_DBG(("NFPeer_StateChange: MEDIAPLAYER_StateChangeEvent - status[%d]", status));

#ifdef ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT
            }
#endif /* ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT */

#endif /* SLIM_CONFIG_USE_MEDIA */
        }
        else
        {
            NF_DBG(("NFPeer_StateChange: NF_LEGACY_TYPE"));

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
            status = PLAYER_StateChangeEvent(state_change);
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
        }
    }
    else
    {
        NF_ERROR_DBG(("NFPeer_StateChange: payload is NULL"));
    }
    
    NF_EXIT_DBG(("NFPeer_StateChange"));
    return(status);
}

STATUS NFPeer_FullScreenChange(_in_ ULONG event, _in_ void *payload)
{
    ITV_FULL_SCREEN_CHANGE *full_screen_change = NULL;
    STATUS                 status              = STATUS_DEFER_DEFAULT;

    if (NULL != payload)
    {
        full_screen_change = (ITV_FULL_SCREEN_CHANGE*)payload;

#ifdef SLIM_CONFIG_USE_HBBTV
        if (OipfInstanceAVControl == full_screen_change->instance->fType)
        {
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
            status = AVCONTROL_FullScreenChangeEvent(full_screen_change);
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
        }
        else if (OipfInstanceVideoBroadcast == full_screen_change->instance->fType)
        {
            /* TODO: Notify fullscreen change event to OipfInstanceVideoBroadcast */
        }
        else
        {
            NF_ERROR_DBG(("NFPeer_FullScreenChange: Unsupported oipf_instance_type[%d]",
                full_screen_change->instance->fType));
        }
#else
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
        status = PLAYER_FullScreenChangeEvent(full_screen_change);
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
#endif /* SLIM_CONFIG_USE_HBBTV */
    }
    else
    {
        NF_ERROR_DBG(("NFPeer_FullScreenChange: payload is NULL"));
    }

    return(status);
}

STATUS NFPEER_NetworkStatusHandler(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    PL_OFS_COMM_LINK_STATUS  *pl = NULL;

    NF_ENTRY_DBG(("NFPeer_NetworkStatusHandler "));

    if(payload != NULL)
    {
        pl = (PL_OFS_COMM_LINK_STATUS*)payload;

        if ( f_last_comm_link_status != pl->conx_state )
        {
            f_last_comm_link_status = pl->conx_state;

#ifdef   ENABLE_PLUGIN_IP_SUPPORT
            status = IPConfig_NetworkStatusHandler(event,payload);
#endif /* ENABLE_PLUGIN_IP_SUPPORT */
        }
    }

    NF_EXIT_DBG(("NFPeer_NetworkStatusHandler"));
    return status;
}

void NFPEER_Initialize(void)
{
   f_last_comm_link_status = -1;
}

BOOLEAN NFPEER_IsNetworkConnected( void )
{
   BOOLEAN isconnected = TRUE;


   if((f_last_comm_link_status == MODEM_NOT_CONNECTED)||
      (f_last_comm_link_status == MODEM_ERROR))
   {
      isconnected = FALSE;
   }

   return isconnected;
}

