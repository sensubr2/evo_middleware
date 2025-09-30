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
*  File Name           :  nfpeerhandler.h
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

#ifndef NFPEERHANDLER_H_
#define NFPEERHANDLER_H_

#ifdef SLIM_CONFIG_USE_HBBTV
    typedef TOIPFInstanceID* NF_PEER_INSTANCE;
#else
    typedef NPP NF_PEER_INSTANCE;
#endif /* SLIM_CONFIG_USE_HBBTV */

/*
 * Checking for plugin type (HBBTV/VIDEO TAG/LEGACY) for handling state changes
 */
typedef enum _NF_ITV_PLUGIN_TYPE
{
    NF_HBBTV_TYPE       = 0,
    NF_LEGACY_TYPE      = 1,
    NF_VIDEO_TAG_TYPE   = 2
}NF_ITV_PLUGIN_TYPE;

typedef enum _NF_MP_NOTIFY_EVENT
{
    NF_MP_NOTIFY_EVENT_NONE                   = 0,  
    NF_MP_NOTIFY_EVENT_STATE_CHANGE           = 1,
    NF_MP_NOTIFY_EVENT_POSITION_CHANGE        = 2,
    NF_MP_NOTIFY_EVENT_SPEED_CHANGE           = 3,
    NF_MP_NOTIFY_EVENT_NETWORK_STATUS_CHANGE  = 4,
    NF_MP_NOTIFY_EVENT_LAST
} NF_MP_NOTIFY_EVENT;

typedef enum _NF_MP_POSITION_ENUM
{
    NF_MP_POSITION_BOF      = 0,
    NF_MP_POSITION_EOF      = 1,
    NF_MP_POSITION_CURRENT  = 2,
    NF_MP_OFFSET_LAST
} NF_MP_POSITION;

typedef enum _NF_MP_STATE_ENUM
{
    NF_MP_STATE_NONE        = 0,
    NF_MP_STATE_CONNECTING  = 1,
    NF_MP_STATE_PLAYING     = 2,
    NF_MP_STATE_STOP        = 3,
    NF_MP_STATE_BUFFERING   = 4,
    NF_MP_STATE_PAUSE       = 5,
    NF_MP_STATE_ERROR       = 6,
    NF_MP_STATE_LAST
} NF_MP_STATE;

typedef struct _NF_MP_NOTIFY_SPEED_CHANGE_DATA
{
    LONG speed;
} NF_MP_NOTIFY_SPEED_CHANGE_DATA;

typedef struct _NF_MP_NOTIFY_POSITION_CHANGE_DATA
{
    LONG              position;
    NF_MP_POSITION    position_offset;
} NF_MP_NOTIFY_POSITION_CHANGE_DATA;

typedef struct _NF_MP_NOTIFY_PLAY_STATE_DATA
{
    NF_MP_STATE play_state;
} NF_MP_NOTIFY_PLAY_STATE_DATA;

typedef struct _NF_MP_NOTIFY_NETWORK_STATUS_DATA
{
    BOOLEAN connected;
} NF_MP_NOTIFY_NETWORK_STATUS_DATA;

typedef struct _NF_MP_NOTIFY_PAYLOAD
{
    NF_MP_NOTIFY_EVENT event_type;
    union {
        NF_MP_NOTIFY_SPEED_CHANGE_DATA      speed_change_data;
        NF_MP_NOTIFY_POSITION_CHANGE_DATA   position_change_data;
        NF_MP_NOTIFY_PLAY_STATE_DATA        state_change_data;
        NF_MP_NOTIFY_NETWORK_STATUS_DATA    network_status;
    }event_payload;
} NF_MP_NOTIFY_PAYLOAD;

/*
 * State change event handler for HBBTV peer layers & the respective plug-ins
 */
typedef struct _ITV_STATE_CHANGE
{
    NF_PEER_INSTANCE instance;
    NF_ITV_PLUGIN_TYPE plugin_type;
    NF_MP_NOTIFY_PAYLOAD    mp_payload;
} ITV_STATE_CHANGE;

/*
 * Fullscreen change event handler for HBBTV peer layers  & the respective plug-ins
 */
typedef struct _ITV_FULL_SCREEN_CHANGE
{
    NF_PEER_INSTANCE instance;

} ITV_FULL_SCREEN_CHANGE;


/*****************************************************************************
* Function Name :   NFPeer_StateChange
* Description   :   Register state change event handler in netfront browser
* Parameters    :   _in_ ULONG event, _in_ void *payload
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS NFPeer_StateChange(_in_ ULONG event, _in_ void *payload);


/*****************************************************************************
* Function Name :   NFPeer_FullScreenChange
* Description   :   Register fullscreen change event handler in netfront browser
* Parameters    :   _in_ ULONG event, _in_ void *payload
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS NFPeer_FullScreenChange(_in_ ULONG event, _in_ void *payload);


#ifdef SLIM_CONFIG_USE_HBBTV

/******************************************************************************
*
* Function Name :   VIDEOBROADCAST_CreateInstance
* Description   :   This function will create the Videobroadcast object.
*               :   and service list.
*
* Parameters    :   TOIPFContext in_ctx
*                   TOIPFInstanceID *in_video_broadcast
*
* Returns       :   VOIPFInstanceID*
*******************************************************************************/
slim_int VIDEOBROADCAST_CreateInstance(TOIPFContext in_ctx, TOIPFInstanceID *in_video_broadcast);

/******************************************************************************
*
* Function Name :   VIDEOBROADCAST_DiscardInstance
* Description   :   This function will Destroy the Videobroadcast object.
*               :   and service list.
*
* Parameters    :   TOIPFContext in_ctx
*                   TOIPFInstanceID *in_video_broadcast
*
* Returns       :   void
*******************************************************************************/
void VIDEOBROADCAST_DiscardInstance(TOIPFContext in_ctx, TOIPFInstanceID *in_video_broadcast);

/******************************************************************************
*
* Function Name :   VIDEOBROADCAST_GetInstance
* Description   :   This function will return the current active object.
*
* Parameters    :   void
* Returns       :   TOIPFInstanceID*
*******************************************************************************/
TOIPFInstanceID* VIDEOBROADCAST_GetInstance(void);

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)

/*****************************************************************************
* Function Name :   AVCONTROL_CreateInstance
* Description   :   Create instance for AV Control object
* Parameters    :   _in_ TOIPFContext ctx, _in_out_ TOIPFInstanceID *oipfInstanceId
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS AVCONTROL_CreateInstance(_in_ TOIPFContext ctx, _in_out_ TOIPFInstanceID *oipfInstanceId);


/*****************************************************************************
* Function Name :   AVCONTROL_DiscardInstance
* Description   :   Discard AV Control instance
* Parameters    :   _in_ TOIPFContext ctx, _in_ TOIPFInstanceID *instance
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS AVCONTROL_DiscardInstance(_in_ TOIPFContext ctx, _in_ TOIPFInstanceID *instance);

#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
#endif /* SLIM_CONFIG_USE_HBBTV */


#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
#ifdef SLIM_CONFIG_USE_HBBTV

/*****************************************************************************
* Function Name :   AVCONTROL_StateChangeEvent
* Description   :   Handles the state change events
* Parameters    :   _in_ ITV_STATE_CHANGE *state_change
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS AVCONTROL_StateChangeEvent(_in_ ITV_STATE_CHANGE *state_change);


/*****************************************************************************
* Function Name :   AVCONTROL_FullScreenChangeEvent
* Description   :   Handles the full screen change events
* Parameters    :   _in_ ITV_FULL_SCREEN_CHANGE *full_screen_change
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS AVCONTROL_FullScreenChangeEvent(_in_ ITV_FULL_SCREEN_CHANGE *full_screen_change);

#endif /* SLIM_CONFIG_USE_HBBTV */

/*****************************************************************************
* Function Name :   PLAYER_StateChangeEvent
* Description   :   Handles the state chnage events
* Parameters    :   _in_ ITV_STATE_CHANGE *state_change
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS PLAYER_StateChangeEvent(_in_ ITV_STATE_CHANGE *state_change);


/*****************************************************************************
* Function Name :   PLAYER_FullScreenChangeEvent
* Description   :   Handles the full screen change events
* Parameters    :   _in_ ITV_FULL_SCREEN_CHANGE *full_screen_change
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS PLAYER_FullScreenChangeEvent(_in_ ITV_FULL_SCREEN_CHANGE *full_screen_change);

#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */


/*****************************************************************************
* Function Name :   NFPeer_NetworkStatusHandler
* Description   :   this function is called from core
*                   when the network status is changed,
*                  (ethernet plugout or plugin ).
* Parameters    :   ULONG event
*                   void *payload
* Changes       :
* Returns       :   OK : succesful
*                   STATUS_DEFER_DEFAULT: not successful
*****************************************************************************/
STATUS NFPEER_NetworkStatusHandler(ULONG event, void *payload);

/*****************************************************************************
* Function Name :   NFPEER_IsNetworkConnected
* Description   :   this function is called from read,write
*                   and isconnected function from peernet,
*                   to get the network status
* Parameters    :   void
*
* Changes       :
* Returns       :   TRUE : network is connected
*                   FALSE: network error
*****************************************************************************/
BOOLEAN NFPEER_IsNetworkConnected( void );

/*****************************************************************************
* Function Name :   NFPEER_Initialize
* Description   :   this function is used to initialise the nfpeer
* Parameters    :   void
* Changes       :
* Returns       :   void
*****************************************************************************/
void NFPEER_Initialize(void);

#ifdef SLIM_CONFIG_USE_MEDIA
/*****************************************************************************
* Function Name :   MEDIAPLAYER_StateChangeEvent
* Description   :   Handles the media player state chnage events
* Parameters    :   _in_ ITV_STATE_CHANGE *state_change
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS MEDIAPLAYER_StateChangeEvent(_in_ ITV_STATE_CHANGE *state_change);

#ifdef ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT
/*****************************************************************************
* Function Name :   TRACKLIST_GetMediaplayerEvent
* Description   :   Handles the media player events
* Parameters    :   _in_ ITV_STATE_CHANGE *state_change
* Changes       :
* Returns       :   STATUS
*****************************************************************************/
STATUS TRACKLIST_MediaplayerEvent(ITV_STATE_CHANGE *state_change);
#endif /* ENABLE_PLUGIN_TRACKLIST_VIDEO_ELEMENT */

#endif /* SLIM_CONFIG_USE_MEDIA */

#endif /* !NFPEERHANDLER_H_ */

