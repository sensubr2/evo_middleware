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
  * systemui_app.h
  * ============================
  */

#ifndef __SYSTEMUI_APP_H__
#define __SYSTEMUI_APP_H__

/**********************************************************************************************
*
* Function Name		:   SYSTEMUIAPP_Init
*
* Description       :   This function prepare the UI related memorys and screens
*
* Arguments         :   void
*
* Returns           :   On Success if memory is allocated
*
***********************************************************************************************/
STATUS SYSTEMUIAPP_Init(void);

/**********************************************************************************************
*
* Function Name		:   SYSTEMUIAPP_DeInit
*
* Description       :   This function destroys the UI related memorys and screens
*
* Arguments         :   void
*
* Returns           :   On Success if memory is allocated
*
***********************************************************************************************/
STATUS SYSTEMUIAPP_DeInit(void);

/**********************************************************************************************
*
* Function Name		:   SYSTEMUIAPP_SetVisible
*
* Description       :   This function registers the callback with MW,
*                       so any key related to volume operations happens,
*                       it gets updated in the screen.
*
* Arguments         :   BOOLEAN - Enabled the Visibility of the UI screen.
*
* Returns           :   On Success, registered for the callback.
*
***********************************************************************************************/
STATUS SYSTEMUIAPP_SetVisible(_in_ BOOLEAN visibility);

#endif /* __SYSTEMUI_APP_H__ */

