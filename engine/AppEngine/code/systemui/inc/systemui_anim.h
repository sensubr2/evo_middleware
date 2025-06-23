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
  * systemui_anim.h
  * ============================
  */

#ifndef __SYSTEMUI_ANIM_H__
#define __SYSTEMUI_ANIM_H__

/**********************************************************************************************
*
* Function Name		:   SYSTEMUIANIM_Create
*
* Description       :   This function prepare the native animation
*
* Arguments         :   void
*
* Returns           :   On Success if all success
*
***********************************************************************************************/
STATUS SYSTEMUIANIM_Create(void);

/**********************************************************************************************
*
* Function Name		:   SYSTEMUIANIM_Destroy
*
* Description       :   This function destroys the native animation
*
* Arguments         :   void
*
* Returns           :   On Success if all success
*
***********************************************************************************************/
STATUS SYSTEMUIANIM_Destroy(void);

/**********************************************************************************************
*
* Function Name		:   SYSTEMUIANIM_SetVisible
*
* Description       :   Sets the visibility of the animation.
*
* Arguments         :   BOOLEAN - Enabled the Visibility of the UI screen.
*
* Returns           :   Success
*
***********************************************************************************************/
STATUS SYSTEMUIANIM_SetVisible(_in_ BOOLEAN visibility);

#endif /* __SYSTEMUI_ANIM_H__ */


