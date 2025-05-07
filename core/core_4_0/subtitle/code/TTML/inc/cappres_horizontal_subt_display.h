#ifndef CAPPRES_HORI_SUBT_DISPLAY_H
#define CAPPRES_HORI_SUBT_DISPLAY_H

/* Copyright © 2007 : NDS Ltd
 *
 *	 PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its content must not be published, adapted or reproduced
 * in any form or disclosed or issued to any third party.
*/

#ifndef ENABLE_TTML_SUBTITLES
#include "cappres_friend.h"
#include "CWB_array.h"
#include <pthread.h>
#include "gfx_font.h"
#else
#include "cappres_friend.h"
#include "cwb_array.h"
#include <pthread.h>
#include "gfx_font.h"
#endif


#define CAPPRES_HORI_SUBT_ALIGN_CENTRE 0U

/*---------------------------------------------------------------------------*/

void
CAPPRES_DisplayHorizontalSubtStartFunc( void*   display,
                             size_t  pts_hi,
                             size_t  pts_lo,
                             int     num_bitmaps);
void
CAPPRES_DisplayHorizontalSubtBitmapFunc( void*                 display,
                                int                   x,
                                int                   y,
                                int                   w,
                                int                   h,
                                GFX_FONT_Layout layout,
                                uint32_t fontColor,
                                uint32_t backgroundColor,
                                int32_t  adjustY);
void
CAPPRES_DisplayHorizontalSubtBitmapPNGFunc( void* display,
                                int                   x,
                                int                   y,
                                int                   w,
                                int                   h,
                                uint8_t               *pngBinData,
                                uint32_t              pngBinDataLen);

void
CAPPRES_DisplayHorizontalSubtEndFunc( void*   display );

SYSTEM_STATUS CAPPRES_HorizontalSubtOpenFontObject( void );
void CAPPRES_HorizontalSubtCloseFontObject( void );
/*---------------------------------------------------------------------------*/


#endif /*CAPPRES_HORI_SUBT_DISPLAY_H*/
