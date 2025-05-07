/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    iEngine
*  Task/Module Name    :    Legacygraphics
*  File Name           :    stubs.c
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.15  $$Author:   janakiramr  $$Date:   Jul 12 2007 19:32:08  $
*
******************************************************************************/

#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "api_cmm.h"
#include "apigui.h"
#include "hdiosd.h"
#include "scrnman.h"

#ifdef C_SIM
#include "apigfx.h"
#endif

typedef struct graphic_object
{          
    GRAPHIC_OBJ_PROPS properties;    /* colour depth, num colours, num bitmaps */
    OSDAREA           osdarea;       /* Contains coords, colour depth, etc. */
    GRAPHIC_OBJ_TYPE  go_type;       /* Either subtitle or fingerprint */
    TAG               go_tag;        /* Unique identifier */
    TAG               mem_tag;       /* Pointer to CMM tag for the palette + bitmap */
    BOOLEAN           sent;          /* Has the bitmap been sent to the EPG yet */
    BOOLEAN           mem_owned;     /* TRUE if CMM block owned by subtitle task */
} GRAPHIC_OBJECT;

void InitialiseOSDLanguage(void); 
STATUS GuiDrawRow(TAG area, USHORT x, USHORT y, UBYTE *l_buf, USHORT width); 

/* OSD Area Stubs */

STATUS CoreMoveOSDArea(TAG area_tag, USHORT new_x, USHORT new_y)
{
	return FEATURE_NOT_SUPPORTED;
}

STATUS GetAreaPos(TAG area_tag, USHORT *x_start, USHORT *y_start, USHORT *width, USHORT *height)
{
	return FEATURE_NOT_SUPPORTED;
}

STATUS GuiDrawRow(TAG area, USHORT x, USHORT y, UBYTE *l_buf, USHORT width)
{
	return FEATURE_NOT_SUPPORTED;
}

STATUS GetAreaBitsPerPixel(TAG area_tag, BPP *bits_per_pixel)
{
	return BPP8; /* GIF assumes that the area is always 8BPP (No support in DV3 for 4BPP & 2BPP) */
}

#ifdef CDI_IMPLEMENTATION
HDI_STATUS CORESetOSDFormats(OSD_FORMATS formats)
{
    return OK;
}
#endif

#ifdef C_SIMULATOR
int gLaunchingIAppFromWithinIApp = 0;
int gKeepIFrameOnAppStart = 0;
#endif

