/* ***************************************************************************
*  Copyright (c) 2017  : Cisco Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Keyevent
*  Task/Module Name    : DaVinci Graphics Library API Header
*  File Name           : apigfxkeyevent.h
*  Author              : Josie Kokkat
*  Originated          : Josie Kokkat
*
******************************************************************************/


#ifndef __APIGFXKEYEVENT_H__
#define  __APIGFXKEYEVENT_H__

/* Structure: GfxKeyEventInfo
 ******************************************************************************/
 /*
 *
  * \brief      .        This structure contains the data about the key events 
  *                      recievedby graphics
  *
  * \param[in]  .        event         -  this is the type of key event passed
  *                      payload       -  Contains payload of the event
  *                      payload_size  -  size of the payload
  *                      key_origin    -  Origin of the keys 
  *
 ******************************************************************************/
typedef struct {
    ULONG event;
    void *payload;
    USHORT payload_size;
    ULONG key_origin;
}GfxKeyEventInfo;

/* Enum: GFX_INPROC_CLIENT_TYPE
 ******************************************************************************/
 /*
 *
  * \brief   This enum describes the type of IN-Process Client
  *
  * GFX_INPROC_CLIENT_TYPE_INVALID - Invalid Client Type
  *
  * GFX_INPROC_CLIENT_TYPE_ACTIVE  - Visible Client, where the key is consumed.
  *                                  Used in case the focus is on
  *                                  Java Apps/Legacy HTML Apps
  *
  * GFX_INPROC_CLIENT_TYPE_PASSIVE - Dummy Client, will not consume key,
  *                                  Regardless of the focus, key will be
  *                                  notified to Middleware.
  *                                  Currently used for AutoStandby feature.
  *
 ******************************************************************************/

typedef enum {
	GFX_INPROC_CLIENT_TYPE_INVALID,
	GFX_INPROC_CLIENT_TYPE_ACTIVE,
	GFX_INPROC_CLIENT_TYPE_PASSIVE
}GFX_INPROC_CLIENT_TYPE;

/* Callback function : KeyEventHandler
 ******************************************************************************/
 /*
 *
 * \brief      .        This api signature should be used for registering for 
                        callbacks to grahics key events
 *
 * \param[in]  .        event_info        - GfxKeyEventInfo
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - event not recognized or supported
 *
 ******************************************************************************/
typedef STATUS (*KeyEventHandler)(GfxKeyEventInfo* event_info); 

/* Function: APIGFXKeyEvent_NofityEvent
 ******************************************************************************/
 /*
 *
 * \brief      .        This api is used to notify a key event to graphics
 *
 * \param[in]  .        event_info        - GfxKeyEventInfo
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - event not recognized or supported
 *
 ******************************************************************************/
STATUS APIGFXKeyEvent_NofityEvent(GfxKeyEventInfo* event_info);

/* Function: APIGFXKeyEvent_RegisterKeyEvents
 ******************************************************************************/
 /*
 *
 * \brief      .      This api is register for keyevents from graphics
 *
 * \param[in]  .      event_info        - GfxKeyEventInfo
 *                    inproc_client_type - In Process Client Type
 * \return     .      GFX client_handle - nonZero value if registration success
 *                    0                 - if registration fails
 *
 ******************************************************************************/
ULONG APIGFXKeyEvent_RegisterKeyEvents(
                                   KeyEventHandler keyEventHandler,
                                   GFX_INPROC_CLIENT_TYPE inproc_client_type);

/* Function: APIGFXKeyEvent_UnRegisterKeyEvents
 ******************************************************************************/
 /*
 *
 * \brief      .        This api is used to unregister keyevents from graphics
 *
 * \param[in]  .        client_handle     - GFX client handle
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - clint ID doesnot exist
 *
 ******************************************************************************/
STATUS APIGFXKeyEvent_UnRegisterKeyEvents(ULONG client_handle);

/* Function: isRequiredToCacheKeyEvent
 ******************************************************************************/
 /*
 *
 * \brief      .        This api is used to decide, whether key event needs
                        to be cached or not.
 *
 * \param[in]  .        none
 * \return     .        status
 *                      TRUE  - Graphics needs to cache the Key
 *                      FALSE - Graphics not to cache the key.
 *
 ******************************************************************************/
typedef BOOLEAN (*isRequiredToCacheKeyEvent)(void);

/* Function: APIGFXKeyEvent_RegisterCacheKeyEvent
 ******************************************************************************/
 /*
 *
 * \brief      .        This api is used to register a callback (by VWS-NWM)
 *
 * \param[in]  .        call_back     - to decide key event needs to be cached or not.
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - failure
 *
 ******************************************************************************/
STATUS APIGFXKeyEvent_RegisterCacheKeyEventDecider(
                                   isRequiredToCacheKeyEvent call_back);

/* Function: APIGFXKeyEvent_SendCachedKeyEvent
 ******************************************************************************/
 /*
 *
 * \brief      .        This api is used to release the cached key from graphics.
 * \param[in]  .        none
 * \return     .        status
 *                      OK                - success
 *                      ERROR             - clint ID doesnot exist
 *
 ******************************************************************************/
STATUS APIGFXKeyEvent_SendCachedKeyEvent(void);

#endif //  __APIGFXKEYEVENT_H__

