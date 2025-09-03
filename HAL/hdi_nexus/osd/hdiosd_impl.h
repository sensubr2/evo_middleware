/****************************************************************************
*   Copyright (c) 2005-2009, Broadcom Corporation
*   All Rights Reserved
*   Confidential Property of Broadcom Corporation
*
*   THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
*   AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
*   EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
*/

#ifndef _HDI_OSD_IMPLEMENTATION_
#define _HDI_OSD_IMPLEMENTATION_

#include "type.h"
#include "hditype.h"

/* Describe a Still Plane. We only have one of these */
typedef struct  {
    BOOLEAN     bIsVisible;
    UBYTE       alpha;
    NEXUS_Rect	rect;
    NEXUS_SurfaceHandle surface;
} BCMOSD_StillSettings;

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMOSD_Init(void);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMOSD_CopyRect(NEXUS_SurfaceHandle src, NEXUS_Rect *srcRect, NEXUS_SurfaceHandle dst, NEXUS_Rect *dstRect);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMOSD_FillRect(NEXUS_SurfaceHandle surface, NEXUS_Rect * pRect, uint32_t color);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMOSD_StillPlane_GetDefaultSettings(BCMOSD_StillSettings *pSettings);

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMOSD_StillPlane_SetSettings(BCMOSD_StillSettings *pSettings);

/****************************************************************************
    Allow the video driver to tell us about the video window
****************************************************************************/
HDI_STATUS
BCMOSD_VideoWindow_SetWindow(NEXUS_Rect * rect, bool bEnabled);

/****************************************************************************
    Allow the video driver to tell us about the video background color
****************************************************************************/
HDI_STATUS
BCMOSD_VideoWindow_SetBackground(YUV_COLOUR * color);

/****************************************************************************
    Allow the video driver to tell us about the video alpha
****************************************************************************/
HDI_STATUS
BCMOSD_VideoWindow_SetAlpha(unsigned alpha);

/****************************************************************************
    Allow the video driver to change video standard
****************************************************************************/
HDI_STATUS
BCMOSD_VideoStandard_Change(VIDEO_STANDARDS standard, bool isEnter, bool isReuseSurface);

/****************************************************************************
    Set the operating mode of the graphics driver
****************************************************************************/
HDI_STATUS
BCMOSD_SetOperatingMode(OPERATING_MODES mode);


#endif /* !defined( _HDI_OSD_IMPLEMENTATION_ ) */

