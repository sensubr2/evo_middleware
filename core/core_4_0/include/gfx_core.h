/*****************************************************************************
*  Copyright (c) 1996-99  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : NDS Core 4.0
*  Task/Module Name    : Service Monitoring
*  File Name           : gfx_core.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.16  $$Author:   rameshbabup  $$Date:   Jul 19 2007 15:01:18  $
*
******************************************************************************/
#ifndef _GFX_CORE_H_
#define _GFX_CORE_H_

/* OSD SD screen resolution for PAL mode */
#define SD_PAL_OSD_SCREEN_WIDTH   (720)
#define SD_PAL_OSD_SCREEN_HEIGHT  (576)

/* OSD SD screen resolution for NTSC mode */
#define SD_NTSC_OSD_SCREEN_WIDTH  (720)
#define SD_NTSC_OSD_SCREEN_HEIGHT (480)

/* OSD HD screen resolution for 720p mode */
#define HD_720p_OSD_SCREEN_WIDTH  (1280)
#define HD_720p_OSD_SCREEN_HEIGHT (720)

/* OSD HD screen resolution for 1080i mode */
#define HD_1080i_OSD_SCREEN_WIDTH  (1920)
#define HD_1080i_OSD_SCREEN_HEIGHT (1080)

/***************************************************************************
Function Name  : CORE_SetScreenDimension
Description    : Used to set the current screen width and height.
Pre            : Parameter value should not be '0' (ZERO).
Post           :
Parameters     :
    (IN) : new_width - New value for screen width.
    (IN) : new_height - New value for screen height.

Global Effects : Sets screen_width and screen_height to new value.
Returns        :
	OK - If the new values is set.
	NOT_OK - If any of the parameter is '0' (zero).
****************************************************************************/
STATUS CORE_SetScreenDimension(USHORT new_width, USHORT new_height);

/***************************************************************************
Function Name  : CORE_GetScreenDimension
Description    : Used to get the current screen width and height.
Pre            : None of the Parameters should be NULL.
Post           :
Parameters     :
    (OUT) : *current_width - Current value for screen width.
    (OUT) : *current_height - Current value for screen height.

Global Effects : None.
Returns        :
	OK - If the current values were set to parameter.
	NOT_OK - If the parameter were NULL.
****************************************************************************/
STATUS CORE_GetScreenDimension(USHORT *current_width, USHORT *current_height);

/* CQ1280867 */
/****************************************************************************
 *
 * Function Name: GetSubtitleScreenDimension()
 *
 * Description  : This is used to get the screen dimension while creating
 *                subtitle graphic object. First it will get the current
 *                output window resulution and it matches with the font
 *                resolution. If both the resolution matches then updates the
 *                dimension with current output window resolution, else updates
 *                with font resolution.
 *
 * Parameters   :
 *               *screen_width[OUT]  - screen width
 *               *screen_height[OUT] - screen height
 *
 * Returns      : None.
 *
 ***************************************************************************/
void GetSubtitleScreenDimension(USHORT *screen_width,USHORT *screen_height);

#endif /* _GFX_CORE_H_ */

