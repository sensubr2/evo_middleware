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
  * systemui_render.h
  * ============================
  */

#ifndef __SYSTEMUI_RENDER_H__
#define __SYSTEMUI_RENDER_H__

/**********************************************************************************************
*
* Function Name     :   SYSUIUXHDLR_PrepareMutePlane
*
* Description       :   This function creates the memory out of the configuration file.
*
* Arguments         :   Configuration file
*
* Returns           :   OK - If all mandatory param read else failure
*
***********************************************************************************************/
STATUS SYSUIUXHDLR_PrepareMutePlane(SYSTEMUI_CONFIGURATION *config);

/**********************************************************************************************
*
* Function Name     :   SYSUIUXHDLR_PrepareVolumePlane
*
* Description       :   This function creates the memory out of the configuration file.
*
* Arguments         :   Configuration file
*
* Returns           :   OK - If all mandatory param read else failure
*
***********************************************************************************************/
STATUS SYSUIUXHDLR_PrepareVolumePlane(SYSTEMUI_CONFIGURATION *config);

/**********************************************************************************************
*
* Function Name     :   SYSUIUXHDLR_SetVisibleMutePlane
*
* Description       :   This function show or hide the mute plane
*
* Arguments         :   BOOLEAN visibility of the plane
*
* Returns           :   OK -If shown
*
***********************************************************************************************/
STATUS SYSUIUXHDLR_SetVisibleMutePlane(BOOLEAN visibility);

/**********************************************************************************************
*
* Function Name     :   SYSUIUXHDLR_ComputeVolumePlane
*
* Description       :   This function compute the display for the volume bar display
*
* Arguments         :   SHORT Level of the volume
*
* Returns           :   OK -If shown
*
***********************************************************************************************/
STATUS SYSUIUXHDLR_ComputeVolumePlane(SHORT volume_level);

/**********************************************************************************************
*
* Function Name     :   SYSUIUXHDLR_DisplayVolumePlane
*
* Description       :   This function to display the volume bar
*
* Arguments         :   SHORT Level of the volume
*
* Returns           :   OK -If shown
*
***********************************************************************************************/
STATUS SYSUIUXHDLR_DisplayVolumePlane(BOOLEAN visibility);

/**********************************************************************************************
*
* Function Name     :   SYSUIUXHDLR_DestroyMutePlane
*
* Description       :   This function destroy the memory allocated for the mute plane
*
* Arguments         :   void
*
* Returns           :   OK - If all mandatory param read else failure
*
***********************************************************************************************/
STATUS SYSUIUXHDLR_DestroyMutePlane(void);

/**********************************************************************************************
*
* Function Name     :   SYSTEMUI_RENDER_Destroy_VolumePlane
*
* Description       :   This function destroy the memory allocated for the volume plane
*
* Arguments         :   void
*
* Returns           :   OK - If all mandatory param read else failure
*
***********************************************************************************************/
STATUS SYSTEMUI_RENDER_Destroy_VolumePlane(void);

#endif /* __SYSTEMUI_RENDER_H__ */


