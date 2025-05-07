/*****************************************************************************
*  Copyright (c) 2007  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Generic CA Interface
*  Task/Module Name    :    GUI/GFX DV3
*  File Name           :    fp_bitmap.c
*  Author              :    Janaki Ram R
*  Originated          :    01/04/07
*
*  Description         :    This file houses the CORE_ bitmap functions used
*                      :    for fingerprinting.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.7  $$Author:   janakiramr  $$Date:   Jun 22 2007 18:26:14  $
*
******************************************************************************/
#include "type.h"
#include "apitype.h"
#include "ca_core.h"
#include "apigui.h"
#include "ndsbmpv1.h"
#include "ucos.h"
#include "guicfg.h"
#include "osdobj.h"
#include "apiscrmn.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "covertfp.h"
#include "davinci2d.h"
/* #include "fingerprint.h" */

#define GRAPHICS_FINGERPRINTS_DEBUG

#ifdef GRAPHICS_FINGERPRINTS_DEBUG
extern void CoreDebug(const char *msg_str, ...);
#endif /* GRAPHICS_FINGERPRINTS_DEBUG */

#define  MAX_OSD_WIDTH          (720)
#define  NUMBER_OF_COLOURS_IN_THE_PALETTE (2)

#define GET_USHORT(p_byte)  (USHORT)((USHORT)*(p_byte) << 8 | *(p_byte+1))
static TAG fp_tag  = 0;
extern WINDOW_MANAGER_CLIENT_ID LGClientID;
extern STATUS APIDavinci_GetColourDepth( COLOUR_DEPTH *colour_depth);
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
TAG CORE_DisplayBitmap(USHORT x, USHORT y, const UBYTE *bitmap)
{
    STATUS status;
    OSDAREA area;
    UBYTE *p_bitmap = (UBYTE *)bitmap;
    BITMAP bitmap_image;
    BITMAP_IMAGE image;
    static NDS_BITMAP_HEADER *nds_bitmap;
    UBYTE clut[] = {0, 1, 2, 3}; /* 0->0, 1->1 trivial mapping */
    LGDavinciArea *da = NULL;
    OSDYUVCOLOUR *two_colour_palette;
    OSDRGBCOLOUR  rgba = { 0,0,0,0};
    uint32_t      argb = 0;
    int i= 0;
    uint32_t index = 0;
    COLOUR_DEPTH osdColorDepth ;
    UBYTE *colourTable = NULL;
    uint32_t trueColor[NUMBER_OF_COLOURS_IN_THE_PALETTE] = {0};
    uint32_t blit_mode = 0;
    hDavinciCanvas canvas = NULL;

    nds_bitmap = (NDS_BITMAP_HEADER *)bitmap;
    
    if(fp_tag >(void *)1)
    {
        CORE_ClearBitmap(fp_tag);
    }    
    
    if(p_bitmap)
    {

        /* Colour table needs to be considered */        
        /* Two_colour_palette = (OSDYUVCOLOUR *)nds_bitmap->colour_table; */
    
        /* format the area request structure */
        area.x_start = 0; 
        area.y_start = 0; 
        area.width = GET_USHORT(nds_bitmap->width);;
        area.height = GET_USHORT(nds_bitmap->height);
        area.palette =NULL; /* &two_colour_palette[0];*/  /* Not using palette for now */
        /* Lower nibble indicates the color depth */
        two_colour_palette = (OSDYUVCOLOUR *)nds_bitmap->colour_table;

        APIDavinci_GetColourDepth(&osdColorDepth); 
        for(i=0; i<NUMBER_OF_COLOURS_IN_THE_PALETTE; i++)/* Do it twice since the image is 1BPP image */
        {
            if(two_colour_palette[i].transp == 0)
            {  
                argb = 0x00000000;
            }
            else
            {
                APIYuv2Rgb(&two_colour_palette[i], &rgba);
                argb = ((two_colour_palette[i].transp)<<24) | ((rgba.r)<<16) | ((rgba.g) <<8) | (rgba.b);
            }    

            if ((osdColorDepth == SIXTEEN_BIT_COLOURS) || (osdColorDepth == THIRTYTWO_BIT_COLOURS))
            {
                /* Platform supports TRUE Color , hence do not refer to System/Custom pallet */
                trueColor[i] = argb; 
            }
            else
            {
                daVinci3_GetGlobalPaletteIndexForColor(LGClientID, argb, &index);
                clut[i] = (UBYTE)index;
            }    
        }    

        if ((osdColorDepth == SIXTEEN_BIT_COLOURS) || (osdColorDepth == THIRTYTWO_BIT_COLOURS))
        {
            colourTable = (UBYTE*)trueColor;
            /* Use Local Color Palette of the Image as color_map in TrueColor Platforms */            
            blit_mode = BLITMODE_BITMAPDECODER_LOCAL_PALETTE_AS_COLORMAP; 
        }                
        else 
        {
            colourTable = clut;
            blit_mode = BLITMODE_DECODER_DEFAULT;
        }

        if((status = RequestOSDAreaXt(&area, &fp_tag, AREA_TYPE_DYNAMIC_MEMORY)) == OK)
        {
            ClearAreaTrueColour(fp_tag, 0x00000000); /* Background Colour, is it always same? */
        }    
        else 
        {
            fp_tag = (void *)1;
        }    
    
        if((ULONG)fp_tag > 1)
        {
            bitmap_image.width = GET_USHORT(nds_bitmap->width);
            bitmap_image.height = GET_USHORT(nds_bitmap->height);
            /*  nds_bitmap->flags
                           bits 76543210
                           AABCDDEE

                           key  AA- aspect ratio, B- run-length encoded, C- RGB/YUV
                           DD- colour res. of colour table, EE- bits per pixel
                    */
            if(nds_bitmap->flags & FP_2BPP_BITMAP)
            {
                bitmap_image.bits_per_pixel = BPP2;
               
#ifdef GRAPHICS_FINGERPRINTS_DEBUG                
                CoreDebug(" BPP2 Fingerprint"); 
#endif          
            }
            else
            {
                bitmap_image.bits_per_pixel = BPP1; 
#ifdef GRAPHICS_FINGERPRINTS_DEBUG                
                CoreDebug(" BPP1 Fingerprint"); 
#endif      
            }
            
            bitmap_image.compression = BMP_CMPR_NONE; /* Hardcoded in CORE, so did here too */
            bitmap_image.data = (UBYTE *)&nds_bitmap[1];

            /* Upper nibble indicates the bitmap nature */
            image.bitmap_type = BITMAP_IMAGE_CORE_BITMAP_TYPE;
            image.prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;
            image.colour_map = colourTable;
            image.bm = &bitmap_image;
            image.scale = SF_1_1; /* Default Scaling */
            /* image.colour_table = nds_bitmap->colour_table; */
            
            canvas = (hDavinciCanvas)LGGetCanvas(fp_tag);
            status = daVinci3_DrawImage(LGClientID, canvas, (uint8_t *)&image, 0 /*length*/, 0, 0, 0, 0, blit_mode);            
            if (OK == status)
            {
                da = (LGDavinciArea *)LGGetAreaPointer(fp_tag);
                fingerprint_init(fp_tag, x, y, bitmap_image.width, bitmap_image.height, da->canvas, 0);
                fingerprint_show(TRUE);
                FreeOSDAreaXt(fp_tag); 
            }
            else
            {
                FreeOSDAreaXt(fp_tag);
                fp_tag = (void *)1;
            }
        }

    }

    return(fp_tag);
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
    if((int)tag > 1 )
    {
        fingerprint_deinit(tag);
    }
    fp_tag = 0;
}


