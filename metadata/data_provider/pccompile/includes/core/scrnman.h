/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :     Core 2.5
*  Task/Module Name    :     Screen Manager
*  File Name           :
*  Author              :     Peter Rogers
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.8  $$Author:   WOZNYB  $$Date:   Oct 29 1999 13:15:48  $
*
******************************************************************************/

/* This is the public interface of the Screen Manager to the GUI */
typedef TAG HW_AREA;

STATUS InitScreenManager(void);

STATUS GetAreaBitsPerPixel(TAG area, BPP *bpp);

/* retrieves the hardware specific data supplied to the screen manager when the area was created */
/* STATUS GetAreaHardwareTag(TAG area, HW_AREA *hw_area); */
STATUS GetAreaHardwareTag(TAG area, TAG *hw_tag); 
STATUS GetAreaSize(TAG area_tag, USHORT *width, USHORT *height);

STATUS FreeOSDArea(TAG area_tag);
STATUS RequestOSDArea(const OSDAREA *area, TAG *area_tag);
STATUS ShowArea(TAG area_tag, BOOLEAN show);
STATUS ClearArea(TAG area_tag, UBYTE bg_colour);

STATUS SetOSDAreaPalette(TAG area_tag, const OSDYUVCOLOUR *palette);
STATUS GetOSDAreaPalette(TAG area_tag, OSDYUVCOLOUR **palette);
STATUS GetOSDAreaWidth(TAG area_tag, USHORT *width);
STATUS GetOSDAreaHeight(TAG area_tag, USHORT *height);

STATUS GetFreeOffscreenPosition(TAG offscreen_area, USHORT width, USHORT height, USHORT *x, USHORT *y);
 
STATUS CoreMoveOSDArea(TAG area_tag, USHORT new_x, USHORT new_y); 
STATUS GetAreaPos(TAG area_tag, USHORT *x_start, USHORT *y_start, USHORT *width, USHORT *height);

