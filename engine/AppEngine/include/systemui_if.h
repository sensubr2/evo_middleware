/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * systemui_if.h
  * ============================
  */
#ifndef __SYSTEMUI_IF_H__
#define __SYSTEMUI_IF_H__

typedef void (*SystemUINativeVolumeCallback)(SHORT volume_level);
typedef void (*SystemUINativeMuteCallback)(BOOLEAN mute_state);

/*******************************************************************************
 *  Function Name : SYSTEM_RegisterSystemUIHandlerVolume
 *  Description   : API to register the systemUI handler for volume change operation
 *
 *  Parameters    : None
 *  Returns       : None
 *
 ******************************************************************************/
void SYSTEM_RegisterSystemUIHandlerVolume(_in_ SystemUINativeVolumeCallback callback);

/*******************************************************************************
 *  Function Name : SYSTEM_RegisterSystemUIHandler
 *  Description   : API to register the systemUI handler for mute change operation
 *
 *  Parameters    : None
 *  Returns       : None
 *
 ******************************************************************************/
void SYSTEM_RegisterSystemUIHandlerMute(_in_ SystemUINativeMuteCallback callback);

/*******************************************************************************
 *  Function Name : ENGAPISystemUIStart
 *  Description   : API to initialize the systemUI
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemUIStart(void);

/*******************************************************************************
 *  Function Name : ENGAPISystemUIStop
 *  Description   : API to stop the systemUI
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemUIStop(void);

/*******************************************************************************
 *  Function Name : ENGAPISystemUISetVisible
 *  Description   : API to set the visibility of the systemUI
 *
 *  Parameters    : BOOLEAN    TRUE => Register for volume change event, on any change display will be shown.
 *                             FALSE => UnRegister the volume change event.
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemUISetVisible(BOOLEAN visibility);

/*******************************************************************************
 *  Function Name : ENGAPISystemUIAnimCreate
 *  Description   : API to create the native animation using the systemUI
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemUIAnimCreate(void);

/*******************************************************************************
 *  Function Name : ENGAPISystemUIAnimDestroy
 *  Description   : API to destroy the native animation used in the systemUI
 *
 *  Parameters    : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
 STATUS ENGAPISystemUIAnimDestroy(void);

/*******************************************************************************
 *  Function Name : ENGAPISystemUIAnimSetVisible
 *  Description   : API to set the visibility of the animation used in the systemUI
 *
 *  Parameters    : BOOLEAN    TRUE => Shows the animation
 *                             FALSE => Hides the animation
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS ENGAPISystemUIAnimSetVisible(BOOLEAN visibility);

#endif /*__SYSTEMUI_IF_H__*/
