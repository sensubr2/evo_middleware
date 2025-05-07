/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Generic CA Interface
*  Task/Module Name    :    MPEG interface
*  File Name           :    fing_Bmp.c
*  Author              :    Chris Power
*  Originated          :    26/11/01
*
*  Description         :    This file houses the CORE_ bitmap functions used
*                      :    for fingerprinting.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.6  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:55:06  $
*
******************************************************************************/
#include "type.h"
#include "ucos.h"

#include "apitype.h"
#include "apigui.h"
#include "apiscrmn.h"

#include "ca_core.h"
#include "ndsbmpv1.h"
#include "scrnman.h"
#include "guipool.h"
#include "guicfg.h"
#include "osdobj.h"
#include "gui.h"

TAG f_screen_tag = NULL;
OS_EVENT *fp_sem = NULL;

#define  MAX_OSD_WIDTH          (720)

static void FPSemPend(void);
static void FPSemPost(void);

/****************************************************************************
 *
 *  Function Name : CORE_DisplayBitmap
 *  Description   : This function will display a bitmap on screen, at the xy
 *                : coordinates given, the image is later referenced by the
 *                : tag returned by the function.
 *                : This function will initialy decide if the image format
 *                : can be supported, then if it can, it will create an OSD
 *                : area, then call the APIDrawImage function to render the
 *                : image.
 *
 *  Parameters    : USHORT x                IN
 *                : USHORT y                IN
 *                : const UBYTE *bitmap     IN
 *
 *  Changes       :
 *  Returns       : TAG
 *
 ******************************************************************************/

#define GET_USHORT(p_byte)  (USHORT)((USHORT)*(p_byte) << 8 | *(p_byte+1))

TAG CORE_DisplayBitmap(USHORT x, USHORT y, const UBYTE *bitmap)
{
    STATUS status;
    OSDAREA area;
    UBYTE *p_bitmap = (UBYTE *)bitmap;
    OSDYUVCOLOUR *two_colour_palette;
    BITMAP bitmap_image;
    static NDS_BITMAP_HEADER *nds_bitmap;
    UBYTE bg_color;

    const UBYTE clut[] = {0, 1, 2, 3}; /* 0->0, 1->1 trivial mapping */


    nds_bitmap = (NDS_BITMAP_HEADER *)bitmap;

    if(p_bitmap)
    {
        FPSemPend();

#ifdef FP_DEBUG
        CaInfo("CORE_DisplayBitmap: x = %d,y=%d, lengh=%d",x,y);
#endif

        two_colour_palette = (OSDYUVCOLOUR *)nds_bitmap->colour_table;
        if((ULONG)f_screen_tag <= 1)
        {
            /* format the area request structure */
            area.x_start = x;

            /*
             * The HDI does not currently appear to support OSD's
             * at 0,0 even for fingerprinting, so for the time
             * being lets start at 4
             *
             */
            area.y_start = y;
            area.width = GET_USHORT(nds_bitmap->width);
            area.height = GET_USHORT(nds_bitmap->height);
            area.palette = &two_colour_palette[0];
            /* Lower nibble indicates the color depth */
            switch(nds_bitmap->flags & 0x03)
            {
                case 0:
                case 1:
                    area.c4_16 = FOUR_COLOURS;
                    bg_color = 0x03;
                    break;
                case 2:
                    area.c4_16 = SIXTEEN_COLOURS;
                    bg_color = 0x0f;
                    break;
                case 3:
                default:
                    area.c4_16 = TWO_FIVE_SIX_COLOURS;
                    bg_color = 0xff;
                    break;
            }

            if((status = RequestOSDArea(&area, &f_screen_tag)) == OK)
                ClearArea(f_screen_tag, bg_color);
            else if (status != ILLEGAL_COORDINATES)
                f_screen_tag = (void *)1;
#ifdef FP_DEBUG
        CaInfo("CORE_DisplayBitmap: areax = %d,y=%d, width=%d,height=%d",x,y,area.width,area.height);
        CaInfo("CORE_DisplayBitmap: OSD Request status = %d tag=%x",status,f_screen_tag);
#endif
        }
        if((ULONG)f_screen_tag > 1)
        {
            /* hide the area while we draw to it */
            ShowArea(f_screen_tag, FALSE);

            /* the OSD has been created, now lets display
               the image on it, we can have zero length
               as the NDS Bitmap rendering version 1 does
               not use it. */
            bitmap_image.width = GET_USHORT(nds_bitmap->width);
            bitmap_image.height = GET_USHORT(nds_bitmap->height);
            bitmap_image.bits_per_pixel = BPP1;
            bitmap_image.compression = BMP_CMPR_NONE;
            bitmap_image.data = (UBYTE *)&nds_bitmap[1];

            /* Upper nibble indicates the bitmap nature */
            if(nds_bitmap->flags & FP_2BPP_BITMAP)
            {
                status = DrawIndirectBitmap4Colour(f_screen_tag, 0, 0, &bitmap_image,
                                clut, SF_1_1);
#ifdef FP_DEBUG
        CaInfo("CORE_DisplayBitmap: DrawIndirectBitmap4Colour status = %d",status);
#endif
            }
            else
            {
                status = DrawIndirectBitmap2To4Colour(f_screen_tag, 0, 0, &bitmap_image,
                clut, SF_1_1);
            }

            if (OK == status)
            {
                ShowArea(f_screen_tag, TRUE);
            }
            else
            {
                FreeOSDArea(f_screen_tag);
                f_screen_tag = (void *)1;
            }

/*
            if(APIDrawImage(f_screen_tag,
                            x,
                            y,
                            p_bitmap,
                            0x00) != OK)
            {
                FreeOSDArea(f_screen_tag);
                f_screen_tag = NULL;
            }
            else
                ShowArea(f_screen_tag, TRUE);
*/
        }

        FPSemPost();
    }

    return(f_screen_tag);
}

/****************************************************************************
 *
 *  Function Name : CORE_ClearBitmap
 *  Description   : This function will cancel the display of a  currently
 *                : displayed bitmap
 *
 *  Parameters    : TAG tag     IN
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void CORE_ClearBitmap(TAG tag)
{
    FPSemPend();

    if(tag == f_screen_tag)
        f_screen_tag = NULL;

    FreeOSDArea(tag);

    FPSemPost();
}

void FP_BitmapRemoved(TAG tag)
{
    FPSemPend();

    if(tag == f_screen_tag)
        f_screen_tag = NULL;

    FPSemPost();

    CA_BitmapRemoved(tag);
}

static void FPSemPend(void)
{
    UBYTE err;
    static BOOLEAN initialised = FALSE;

    if(initialised == FALSE)
    {
        fp_sem = OSSemCreate(1);
        initialised = TRUE;
    }

    OSSemPend(fp_sem, 0, &err);
}

static void FPSemPost(void)
{
    OSSemPost(fp_sem);
}

