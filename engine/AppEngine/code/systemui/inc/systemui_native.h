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
  * systemui_native.h
  * ============================
  */

#ifndef __SYSTEMUI_NATIVE_H__
#define __SYSTEMUI_NATIVE_H__

/**********************************************************************************************
*
* Function Name		:   SYSTEMUI_VolumeChangeEventCallback
*
* Description       :   This function is invoked when there is change in volume operations
*
* Arguments         :   USHORT - Volume level
* Returns           :   Nothing
*
***********************************************************************************************/
void SYSTEMUI_VolumeChangeEventCallback(SHORT volume_level);

/**********************************************************************************************
*
* Function Name		:   SYSTEMUI_MuteChangeEventCallback
*
* Description       :   This function is invoked when there is change in mute operations
*
* Arguments         :   BOOLEAN - Mute state
* Returns           :   Nothing
*
***********************************************************************************************/
void SYSTEMUI_MuteChangeEventCallback(BOOLEAN mute_state);

/**********************************************************************************************
*
* Function Name		:   SYSTEMUI_SetVisibility
*
* Description       :   This function sets the visiblity of the SystemUI
*
* Arguments         :   BOOLEAN - Visibility state
* Returns           :   Nothing
*
***********************************************************************************************/

void SYSTEMUI_SetVisibility(BOOLEAN visibility);
/**********************************************************************************************
*
* Function Name		:   SYSTEMUI_Init
*
* Description       :   This function initializes the component and parses the config file
*
* Arguments         :   Nothing
*
* Returns           :   OK - If all mandatory param read else failure
*
***********************************************************************************************/
STATUS SYSTEMUI_Init(void);

/**********************************************************************************************
*
* Function Name		:   SYSTEMUI_DeInit
*
* Description       :   This function deinitializes the component and release the memoryl*
* Arguments         :   Nothing
*
* Returns           :   OK
*
***********************************************************************************************/
STATUS SYSTEMUI_DeInit(void);

#endif /* __SYSTEMUI_NATIVE_H__ */

