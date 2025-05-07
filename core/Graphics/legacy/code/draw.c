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
*  File Name           :    draw.c
*  Author              :    Mans Rullgard
*  Creation Date       :    05/2006
*
*  Description         :    Legacy 2D graphics emulation
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.31  $$Author:   janakiramr  $$Date:   May 30 2007 18:02:00  $
*
******************************************************************************/

#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apiscrmn.h"
#include "apigui.h"
#include "api_cmm.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "apigui32.h"
#include "apigfx.h"
/* CQ-245258 */
#include "davinci2d.h"
#include "davinciheap.h"
#define NOOP_INDEX_DEFAULT -2 

unsigned int noop_index = NOOP_INDEX_DEFAULT;

/**************************************************************/
static STATUS GetOSDOBJFORMAT_TRUECOLOUR(const OSDOBJFORMAT *format, OSDOBJFORMAT_TRUECOLOUR *format_tc);
STATUS LGDrawRowOnCanvas(hDavinciCanvas canvas, USHORT x, USHORT y, USHORT width, UBYTE *bitmapBuffer, BPP bpp, UBYTE *clut);



static void swapUSHORT(USHORT *a,USHORT *b)
{
    USHORT t = *a;
    *a = *b;
    *b = t;
    return;
}

extern OSDYUVCOLOUR *pg_ayuv_palette;
#ifndef UNIT_TESTING 
STATUS LGDecodeBitmap(const BITMAP *bm, const UBYTE *cm, uint8_t **data)
{
    STATUS core_status = NOT_OK;
    uint8_t *img = NULL;
    int i, j;
    DBG((CVR_API, MOD_LGC, "LGDecodeBitmap"));
    switch(bm->compression)
    {
    case BMP_CMPR_NONE:
        img = (uint8_t *)daVinciHEAP_allocate((bm->width * bm->height),DAVINCI_HEAP_USER_LEGACY);
        if(img != NULL)
        {
            if(bm->bits_per_pixel == BPP1)
            {
                const uint8_t *d = bm->data;
                uint8_t *ip = img;
                for(j = 0; j < bm->height; j++)
                {
                    for(i = 0; i < bm->width; i++)
                    {
                        ip[i] = cm[(d[i/8] >> (7 - (i & 7))) & 1];
                    }
                    d += (bm->width + 7) / 8;
                    ip += bm->width;
                }
            }
            else if(bm->bits_per_pixel == BPP2)
            {
                const uint8_t *d = bm->data;
                uint8_t *ip = img;
                for(j = 0; j < bm->height; j++)
                {
                    for(i = 0; i < bm->width; i++)
                    {
                        ip[i] = cm[(d[i/4] >> ((3 - (i & 3)) << 1)) & 3];
                    }
                    d += (bm->width + 3) / 4;
                    ip += bm->width;
                }
            }
            else
            {
                DBG((CVR_API, MOD_LGC, "BITMAP depth %d not supported", bm->bits_per_pixel));
                daVinciHEAP_free(img);
                img = NULL;
            }
        }
        break;
    case BMP_CMPR_RL1:
        img = (uint8_t *)daVinciHEAP_allocate((bm->width * bm->height),DAVINCI_HEAP_USER_LEGACY);
        if(img != NULL)
        {
            if(bm->bits_per_pixel == BPP1)
            {
                const uint8_t *d = bm->data;
                uint8_t *ip = img;
                for(j = 0; j < bm->height; j++)
                {
                    int pix_in = 0;
                    int pix = 0;
                    int rl = 0;
                    i = 0;
                    while(i < bm->width)
                    {
                        switch(pix_in)
                        {
                        case 0:
                            rl = *d >> 3;
                            if(*d & 0x04)
                            {
                                pix = 1;
                            }
                            else
                            {
                                pix = 0;
                            }
                            pix_in = 2;
                            break;
                        case 2:
                            rl = *d & 0x03;
                            d++;
                            rl = (rl << 3) | (*d >> 5);
                            if(*d & 0x10)
                            {
                                pix = 1;
                            }
                            else
                            {
                                pix = 0;
                            }
                            pix_in = 4;
                            break;
                        case 4:
                            rl = *d & 0x0F;
                            d++;
                            rl = (rl << 1) | (*d >> 7);
                            if(*d & 0x40)
                            {
                                pix = 1;
                            }
                            else
                            {
                                pix = 0;
                            }
                            pix_in = 6;
                            break;
                        case 6:
                            rl = (*d >> 1) & 0x1F;
                            if(*d & 0x01)
                            {
                                pix = 1;
                            }
                            else
                            {
                                pix = 0;
                            }
                            d++;
                            pix_in = 0;
                            break;
               
                        default:
                            break;
                        }
                        if(rl == 0)
                            rl = 32;
                        i += rl;
                        while (rl--)
                        {
                            *ip++ = cm[pix];
                        }
                    }
                    if(pix_in)
                    {
                        d++;
                    }
                }
            }
            else
            {
                DBG((CVR_ERR, MOD_LGC, "BITMAP depth %d not supported", bm->bits_per_pixel));
                daVinciHEAP_free(img);
                img = NULL;
            }
        }
        break;
    default:
        DBG((CVR_ERR, MOD_LGC, "BITMAP compression %d not supported", bm->compression));
        break;
    }

    *data = img;
    if(img != NULL)
    {
      core_status = OK;
    }

    DBG((CVR_API, MOD_LGC, "LGDecodeBitmap - status:0x%0X", core_status));
	return core_status;
}

#endif 

/* Protect the caller with AreaList Semaphore */
STATUS ClearAreaTrueColour(TAG area_tag, ULONG bg_colour)
{
    LGDavinciArea *da = (LGDavinciArea *)GetAreaPointer(area_tag);
    uint32_t argb = bg_colour; 
    hDavinciCanvas canvas = (hDavinciCanvas *)GetCanvas(area_tag);
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "ClearAreaTrueColour"));
	
    if (da == NULL)
    {
        DBG((CVR_ERR, MOD_LGC, "ClearAreaTrueColour - status:0x%0X", ERROR));
		return ERROR;
    }
		
    DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, canvas, argb));
    DAVINCI(daVinci3_FillRect(LGClientID, canvas, 0, 0, da->w, da->h));
    DBG((CVR_API, MOD_LGC, "ClearAreaTrueColour - status:0x%0X", CORE_STATUS));
	return CORE_STATUS;
}

STATUS LGClearAreaTrueColour(TAG area_tag, ULONG bg_colour)
{
    STATUS status= OK;
    AreaListWaitOnSemaphore();
    status = ClearAreaTrueColour(area_tag, bg_colour);
    AreaListReleaseSemaphore();
    return status;
}

/* Used by CORE_DisplayBitmap */
/* Protect the caller with AreaList Semaphore */
STATUS ClearArea(TAG area_tag, UBYTE bg_colour)
{
    uint32_t argb = (bg_colour == 0) ? 0X00000000 : argb_palette[bg_colour];
    LGDavinciArea *da = (LGDavinciArea *)GetAreaPointer(area_tag);
    hDavinciCanvas *canvas = (hDavinciCanvas *)GetCanvas(area_tag);
    DAVINCI_DECL;

    if(da == NULL || canvas == NULL)
        return ERROR;
        
    DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, canvas, argb));
    DAVINCI(daVinci3_FillRect(LGClientID, canvas, 0, 0, da->w, da->h));
    return CORE_STATUS;
}


STATUS LGClearArea(TAG area_tag, UBYTE bg_colour)
{
    STATUS status= OK;
    AreaListWaitOnSemaphore();
    status = ClearArea(area_tag, bg_colour);
    AreaListReleaseSemaphore();
    return status;
}

STATUS APIClearAreaTrueColour(TAG area_tag, ULONG bg_colour)
{
    STATUS status;
    status = LGClearAreaTrueColour(area_tag, bg_colour);
    return status;

}


#ifndef UNIT_TESTING 
STATUS APICopyPixels(TAG area, USHORT x, USHORT y, USHORT w, USHORT h,
                     TAG dest_area, USHORT new_x, USHORT new_y)
{
    hDavinciCanvas src_canvas = (hDavinciCanvas )LGGetCanvas(area);
    hDavinciCanvas dst_canvas = (hDavinciCanvas )LGGetCanvas(dest_area);
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APICopyPixels"));
    DAVINCI(daVinci3_Blit(LGClientID, dst_canvas, new_x, new_y,
                     new_x + w - 1, new_y + h - 1,
                     src_canvas, x, y, x + w - 1, y + h - 1,
                     0, BLITMODE_NO_TRANSPARENT));
    DBG((CVR_API, MOD_LGC, "APICopyPixels - status:0x%0X", CORE_STATUS));
	return CORE_STATUS;
}
#endif

STATUS APIDrawLineTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2,
ULONG argb, const LINE_FORMAT *style)
{
    hDavinciCanvas canvas = (hDavinciCanvas )LGGetCanvas(area_tag);
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawLineTrueColour"));
    DAVINCI_CHECK_POINTER(canvas);
    DAVINCI_CHECK_POINTER(style);
    DAVINCI_CHECK(style->line_width);
    DAVINCI(daVinci3_SetLineWidth(LGClientID, canvas, style->line_width));
	DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, canvas, argb));
/* CQ#244827 : Adjust the border width here only*/
	if (x1 == x2)
		/* Need to subtract 1 from vertical coordinates to counter graphics implementation. Core does not expect +1 for this call. */
		DAVINCI(daVinci3_DrawLine(LGClientID, canvas, x1, y1, x2, y2 - 1));
	else if (y1 == y2 )
		DAVINCI(daVinci3_DrawLine(LGClientID, canvas, x1, y1, x2 - style->line_width, y2));
	else
		DAVINCI(daVinci3_DrawLine(LGClientID, canvas, x1, y1, x2-style->line_width, y2 - style->line_width));
/* End */
    DBG((CVR_API, MOD_LGC, "APIDrawLineTrueColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIDrawLine(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2,
                   UBYTE colour, const LINE_FORMAT *style)
{
    uint32_t argb = argb_palette[colour];
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawLine"));
    DAVINCI(APIDrawLineTrueColour(area_tag, x1, x2,  y1,  y2,  argb, style));
    
    DBG((CVR_API, MOD_LGC, "APIDrawLine - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS LGDrawFillRect(hDavinciCanvas canvas , USHORT x1, USHORT y1, USHORT w, USHORT h, ULONG argb)
{
    DAVINCI_DECL;
    DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, canvas, argb));
    DAVINCI(daVinci3_FillRect(LGClientID, canvas, x1, y1, w, h));
    return (CORE_STATUS);
}

STATUS APIDrawRectangleTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, ULONG true_colour)
{
    int32_t screen_width = 0, screen_height = 0, w = 0,h = 0;
    hDavinciCanvas hcanvas = (hDavinciCanvas)LGGetCanvas(area_tag);
    uint32_t argb = true_colour;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawRectangleTrueColour"));
    DAVINCI(daVinci3_GetRealCanvasDimensions(LGClientID, hcanvas, &screen_width, &screen_height));
    
    /* Correct the co-ordinates */
    if( x1>x2) swapUSHORT(&x1, &x2);
    if( y1>y2) swapUSHORT(&y1, &y2);
    
    if(!((x2 > x1)&&(y2 > y1)&&(x2 <= screen_width)&&(y2 <= screen_height))) 
        return(ERROR);
    w = x2 - x1 ;
    h = y2 - y1 ;

    DAVINCI_CHECK_POINTER(hcanvas);
    DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, hcanvas, argb));
    DAVINCI(daVinci3_FillRect(LGClientID, hcanvas, x1, y1, w, h));
    
    DBG((CVR_API, MOD_LGC, "APIDrawRectangleTrueColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}


STATUS APIDrawRectangle(TAG area_tag, USHORT x1, USHORT x2, USHORT y1,
                        USHORT y2, UBYTE colour)
{
    uint32_t argb = argb_palette[colour];
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawRectangle"));
    DAVINCI(APIDrawRectangleTrueColour(area_tag,  x1,  x2,  y1, y2, argb));
    DBG((CVR_API, MOD_LGC, "APIDrawRectangle - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}


STATUS APIDrawFrameTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, ULONG true_colour, const LINE_FORMAT *style)
{
    hDavinciCanvas hcanvas = (hDavinciCanvas)LGGetCanvas(area_tag);
    int w = 0, h = 0;
    uint32_t argb = true_colour;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawFrameTrueColour"));
    /* Correct the co-ordinates */
    if( x1>x2) swapUSHORT(&x1, &x2);
    if( y1>y2) swapUSHORT(&y1, &y2);
    w = x2 - x1 ;
    h = y2 - y1 ;

    DAVINCI_CHECK_POINTER(hcanvas);
    DAVINCI_CHECK_POINTER(style);
    DAVINCI_CHECK((style->line_width != 0) && (style->line_width < w) && (style->line_width < h) );
    DAVINCI(daVinci3_SetLineWidth(LGClientID, hcanvas, style->line_width));
    DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, argb));
    DAVINCI(daVinci3_DrawRect(LGClientID, hcanvas, x1, y1, w, h));

    DBG((CVR_API, MOD_LGC, "APIDrawFrameTrueColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIDrawFrame(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2,
                    UBYTE colour, const LINE_FORMAT *style)
{
    uint32_t argb = argb_palette[colour];
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawFrame"));
    DAVINCI(APIDrawFrameTrueColour(area_tag,  x1, x2, y1, y2, argb, style));
    DBG((CVR_API, MOD_LGC, "APIDrawFrame - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIDrawBorderTrueColour(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, const OSDOBJFORMAT_TRUECOLOUR *format)
{
    hDavinciCanvas hcanvas = (hDavinciCanvas)LGGetCanvas(area_tag);
    int w = 0 , h = 0; 
    uint32_t bd1;
    uint32_t bd2; 
    uint32_t fill; 
    int lw ;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawBorderTrueColour"));
    /* CQ 131424   Handling reverse co-ordinates */
    if( x1>x2) swapUSHORT(&x1, &x2);
    if( y1>y2) swapUSHORT(&y1, &y2);

    /* Removed '+1' to make APIDrawBorderTrueColour consitent with the other APIs */
    w = x2 - x1;   /*  was   w = x2 - x1 + 1;    */
    h = y2 - y1;   /*  was   h = y2 - y1 + 1;    */
    
    DAVINCI_CHECK_POINTER(hcanvas);
    DAVINCI_CHECK_POINTER(format);
    DAVINCI_RETURN_IF_FAILED;
    DAVINCI_IF{
        bd1 = format->border_colour1;
        bd2 = format->border_colour2;
        fill = format->fill_colour;
        lw = format->border_width;
        if(lw > 0)
        {
            if(lw > w || lw > h )
                return ERROR;
            DAVINCI(daVinci3_SetLineWidth(LGClientID, hcanvas, lw));
        }
        else if(format->border !=BDR_BACK_GND && format->border != BDR_NONE)
        {
            return ERROR;
        }

        switch(format->border)
        {
        case BDR_BACK_GND:
            DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, hcanvas, fill));
            DAVINCI(daVinci3_FillRect(LGClientID, hcanvas, x1, y1, w, h));
            break;
        case BDR_DROP_SDW1:
            DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, bd1));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x1, y1, x2-lw, y1));
			/* CQ#244827 : No need to adjust the border width */
			/* Need to subtract 1 from vertical coordinates to counter graphics implementation. Core does not expect +1 for this call. */
			/* Same is applicable for all border styles. */
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x1, y1+lw, x1, y2 -1));
            DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, bd2));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x1 + lw, y2-lw, x2-lw, y2-lw));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x2-lw,y1+lw, x2-lw,y2 - lw - 1));
            break;
        case BDR_DROP_SDW2:
            DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, bd1));
			/* CQ#244827 : No need to adjust the border width */
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x1, y1, x2-lw, y1));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x2-lw, y1 + lw, x2-lw, y2 -1));
			DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, bd2));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x1, y2-lw, x2-lw-lw, y2-lw));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x1, y1+lw, x1, y2 - 1));
			/* End */
            break;
        case BDR_OUTLN1:
            DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, bd1));
            DAVINCI(daVinci3_DrawRect(LGClientID, hcanvas, x1, y1, w, h));
            DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, hcanvas, fill));
            DAVINCI(daVinci3_FillRect(LGClientID, hcanvas, x1+lw, y1+lw, w-lw-lw, h-lw-lw));
            break;
    	case BDR_TOP_BTM_LINE:
			/* CQ#244827 : No need to adjust the border width */
    		DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, hcanvas, fill));
            DAVINCI(daVinci3_FillRect(LGClientID, hcanvas, x1, y1, w, h));
    		DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, bd1));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x1, y1, x2-lw, y1)); /* Top Line */
            DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, bd2));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x1, y2-lw, x2-lw, y2-lw)); /*Bottom Line */
			/* End */
    		break;
    	case BDR_LFT_RGT_LINE:
			/* CQ#244827 : No need to adjust the border width */
    		DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, hcanvas, fill));
            DAVINCI(daVinci3_FillRect(LGClientID, hcanvas, x1, y1, w, h));
    		DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, bd2));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x2-lw, y1, x2-lw, y2-lw)); /*Right Line */
            DAVINCI(daVinci3_SetGraphicColorARGB(LGClientID, hcanvas, bd1));
            DAVINCI(daVinci3_DrawLine(LGClientID, hcanvas, x1, y1, x1, y2-lw));  /*Left Line*/
			/* End */
    		break;
    	case BDR_GRV:
    	    /* Deprecated */
    	    davinci_rc = ERR_DAVINCI_UNIMPLEMENTED;
    		break;
    	default:
    	    davinci_rc = ERR_DAVINCI_BADPARAM;
    	    break;

        }
    } /* DAVINCI_IF */

    DBG((CVR_API, MOD_LGC, "APIDrawBorderTrueColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

static STATUS GetOSDOBJFORMAT_TRUECOLOUR(const OSDOBJFORMAT *format, OSDOBJFORMAT_TRUECOLOUR *format_tc)
{
	DAVINCI_DECL;
    DAVINCI_CHECK_POINTER(format_tc);
    DAVINCI_CHECK_POINTER(format);
    DAVINCI_IF
    {
        format_tc->border = format->border;
        format_tc->border_width = format->border_width;
        format_tc->border_colour1 = argb_palette[format->border_colour1];
        format_tc->border_colour2 = argb_palette[format->border_colour2];
        format_tc->fill_colour = argb_palette[format->fill_colour];
    }    
    return CORE_STATUS;
}

STATUS APIDrawBorder(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2,
                     const OSDOBJFORMAT *format)
{
    OSDOBJFORMAT_TRUECOLOUR format_tc;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawBorder"));
    /*Construct OSDOBJFORMAT_TRUECOLOUR and pass it to  APIDrawBorderTrueColour */
    DAVINCI(GetOSDOBJFORMAT_TRUECOLOUR(format,&format_tc));
    DAVINCI(APIDrawBorderTrueColour( area_tag,  x1,  x2,  y1,  y2, &format_tc));

    DBG((CVR_API, MOD_LGC, "APIDrawBorder - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}
#ifndef UNIT_TESTING
STATUS LGDrawImage(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data,
                    ULONG length)
{
    hDavinciCanvas hcanvas = (hDavinciCanvas)LGGetCanvas(area_tag);
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "LGDrawImage"));

	if(hcanvas == NULL)
		return ERROR;
		
    DAVINCI(daVinci3_DrawImage(LGClientID, hcanvas, (uint8_t *)image_data, length,
                               x, y, 0, 0, BLITMODE_DECODER_DEFAULT));
    
    DBG((CVR_API, MOD_LGC, "LGDrawImage - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS LGDrawFingerprintImage(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data,
                    ULONG length)
{
    LGDavinciArea *da = (LGDavinciArea *) LGGetAreaPointer(area_tag);
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "LGDrawFingerprintImage"));
    DAVINCI_CHECK_POINTER(da);
    DAVINCI_CHECK_POINTER(da->canvas);
    if(area_tag == NULL)
        return ERROR;
/* mem_canvas concept is not applicable for AREA_TYPE_OFFSCREENs & OFFSCREEN_AREAs */
    DAVINCI(daVinci3_DrawImage(LGClientID, da->canvas, (uint8_t *)image_data, length,
                               0, 0, 0, 0, BLITMODE_DECODER_DEFAULT/*BLITMODE_SRC_NO_TRANSLATE*/));
    DBG((CVR_API, MOD_LGC, "LGDrawFingerprintImage - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}


/* DO NOT use this function, as it is not ready to be used by HTML engine */
STATUS APIDrawAnimatedGif(TAG area_tag, USHORT x, USHORT y, const UBYTE *gif_data,
                    ULONG length)
{
    STATUS  status = OK;
    USHORT  gif_width = 0,  gif_height = 0;
    TAG     gif_tag = NULL;

    BOOLEAN isAnimated=0;
    
    APIIsAnimatedGif(gif_data, &isAnimated);
    if(!isAnimated)
        return ERROR;
            
    status = APIGetGifSize(gif_data, &gif_width, &gif_height);
    
    if( status == OK)
        status = APIGifInitialize(gif_data, &gif_tag);
        
    if( status == OK)
        status = APIGifSetDisplayParameters(area_tag,  gif_tag, x, y, gif_width, gif_height);

    if( status == OK)
        status = APIGifShow(gif_tag); 
        
    if( status == OK)
        status = APIGifStart(gif_tag,TRUE);

    return status;    
}

/* GIF Image is not yet fully supported for HTML engine */
STATUS APIDrawImage(TAG area_tag, USHORT x, USHORT y, const UBYTE *image_data,
                    ULONG length)
{
    hDavinciCanvas hcanvas = (hDavinciCanvas)LGGetCanvas(area_tag);
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawImage"));
    DAVINCI_CHECK_POINTER(hcanvas);
    DAVINCI_IF
    {
    
        DAVINCI(daVinci3_DrawImage(LGClientID, hcanvas, (uint8_t *)image_data, length,
                               x, y, 0, 0, BLITMODE_DECODER_DEFAULT));
        if (davinci_rc) /* It should be a GIF Image */
        {
            static UBYTE *gif_data= NULL;
            
            if (gif_data != NULL)
                daVinciHEAP_free(gif_data);
                
            gif_data = (UBYTE *)daVinciHEAP_allocate(length,DAVINCI_HEAP_USER_LEGACY);
            if (gif_data == NULL)
                return ERROR;
                
            memcpy((void *) gif_data, image_data, length);
            core_status = APIDrawAnimatedGif(area_tag, x, y, gif_data, length);
        }

    }
    DBG((CVR_API, MOD_LGC, "APIDrawImage - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}
#endif 

static uint32_t f_pngID=1;  /* May be used by Core */
STATUS APIDrawBitmapPng(TAG area, USHORT x, USHORT y, const UBYTE *png_data, TAG *png_tag)
{
    hDavinciCanvas hcanvas = (hDavinciCanvas)LGGetCanvas(area);
    ULONG length;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIDrawBitmapPng"));
    DAVINCI_CHECK_POINTER(hcanvas);
    DAVINCI_CHECK_POINTER(png_data);
    DAVINCI_IF
    {
        /*What is the significance of png_tag? Why does core/Applicaton really need this?     */
        if(NULL != png_tag)
        {
            *png_tag = (TAG)f_pngID++; /* This should be a unique ID per PNG */
            if (f_pngID==0)
            {  
                f_pngID++;
            }
        }
        length = 0; 
        DAVINCI(daVinci3_DrawImage(LGClientID, hcanvas,(uint8_t *) png_data, length,
                               x, y, 0, 0, BLITMODE_NO_TRANSPARENT));
    }
    DBG((CVR_API, MOD_LGC, "APIDrawBitmapPng - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}
#ifndef UNIT_TESTING
STATUS APIDrawBitmapGif(TAG area, USHORT x, USHORT y, const UBYTE *gif_data, TAG *gif_tag)
{
    DBG((CVR_API, MOD_LGC, "APIDrawBitmapGif"));
    DBG((CVR_API, MOD_LGC, "APIDrawBitmapGif - status:0x%0X", ILLEGAL_FEATURE));
    return ILLEGAL_FEATURE;
}


STATUS APIDrawBitmap(TAG area, USHORT x, USHORT y, const BITMAP *bm, const UBYTE *colour_map, enum SF scale)
{
    DAVINCI_DECL;
    BITMAP_IMAGE bitmap_img;
    int32_t data_length;
    DBG((CVR_API, MOD_LGC, "APIDrawBitmap"));
    DAVINCI_CHECK_POINTER(bm);
    DAVINCI_IF{
        bitmap_img.bm = (BITMAP *)bm;
        bitmap_img.prefix_type = BITMAP_IMAGE_NDS_PREFIX_TYPE;
        bitmap_img.bitmap_type = BITMAP_IMAGE_CORE_BITMAP_TYPE;
        bitmap_img.scale = scale;
        /* If colour_map is null, the global palette should be used */
        bitmap_img.colour_map = colour_map; 
        data_length = 0; /* Unknown & will be found out in a later stage  */
    }
    DAVINCI(APIDrawImage(area, x, y, (const UBYTE *) &bitmap_img, data_length));
    DBG((CVR_API, MOD_LGC, "APIDrawBitmap - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}



STATUS APIGetImageSize(const UBYTE *image_data, ULONG length,
                       USHORT *width, USHORT *height)
{
    int32_t w, h;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIGetImageSize"));
    DAVINCI_CHECK_POINTER(image_data);
    DAVINCI_CHECK_POINTER(width);
    DAVINCI_CHECK_POINTER(height);

    DAVINCI(daVinci3_GetImageSize(LGClientID, (UBYTE *)image_data, length, &w, &h)); /* Bala - BUILD */
    DAVINCI_IF{
        *width = w;
        *height = h;
    }
    DBG((CVR_API, MOD_LGC, "APIGetImageSize - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

 /*  The APIGetPngSize has been replaced by the generic function APIGetImageSize */
STATUS APIGetPngSize(const UBYTE *image_data, USHORT *width, USHORT *height)
{
    int32_t w, h;
    int32_t length = 0;   /* Just to make init function to work.  Width and height parameters are found at bytes 8 & 12 of the PNG */
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIGetPngSize"));
    DAVINCI_CHECK_POINTER(width);
    DAVINCI_CHECK_POINTER(height);

    DAVINCI(daVinci3_GetImageSize(LGClientID, (UBYTE *)image_data, length, &w, &h));/* Bala - BUILD */
    DAVINCI_IF{
            *width = w;
            *height = h;
    }
    DBG((CVR_API, MOD_LGC, "APIGetPngSize - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}


#ifdef SUBTITLE_SUPPORTED
static FONT *subtitle_font; /* Defined for the support of APISetSubtitleFont */
STATUS APISetSubtitleFont(const FONT *font)
{
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APISetSubtitleFont"));
    subtitle_font = (FONT *)font;
    DBG((CVR_API, MOD_LGC, "APISetSubtitleFont - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}
#endif 

STATUS APISetAreaPalette(TAG area_tag, const OSDYUVCOLOUR *palette)
{
    unsigned int i;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APISetAreaPalette"));
    DAVINCI_CHECK_AREA_TAG(area_tag); /* Un-necessary check to support legacy documentation */
    DAVINCI_CHECK_POINTER(palette);
    DAVINCI_RETURN_IF_FAILED;
    for(i = 0; i < 256; i++)
    {
        if(i != noop_index)
        {
            OSDRGBCOLOUR rgb = {0};
            APIYuv2Rgb(palette + i, &rgb);
            argb_palette[i] = (palette[i].transp << 24) |
                (rgb.r << 16) | (rgb.g << 8) | rgb.b;
        }
    }

    DAVINCI(daVinci3_SetPaletteRange(LGClientID, 0, 255, argb_palette));
    DAVINCI_IF
    {
        osd_palette = pg_ayuv_palette;
    }
    DBG((CVR_API, MOD_LGC, "APISetAreaPalette - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIGetAreaPalette(TAG area_tag, OSDYUVCOLOUR **palette)
{
     DAVINCI_DECL;
     DBG((CVR_API, MOD_LGC, "APIGetAreaPalette"));
    /* No need to check for area_tag, 
       bacause in da Vinci3, a global palette is used, and the palette is not 
       specific to the area 
       */
    if(palette != NULL)
    {
        *palette = (OSDYUVCOLOUR*)pg_ayuv_palette; 
    }
    else
    {
        SET_STATUS(ERROR);
    }
    DBG((CVR_API, MOD_LGC, "APIGetAreaPalette - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APISetAreaPaletteColour(TAG area_tag, UBYTE colour,
                               const OSDYUVCOLOUR *palette)
{
    OSDRGBCOLOUR rgb;
    uint32_t argb;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APISetAreaPaletteColour"));
    DAVINCI_CHECK_POINTER(palette);
    DAVINCI_IF
    {
        APIYuv2Rgb(palette, &rgb);
        argb = (palette->transp << 24) | (rgb.r << 16) | (rgb.g << 8) | rgb.b;
        DAVINCI(daVinci3_SetPaletteRange(LGClientID, colour, colour, &argb));
    }
    DBG((CVR_API, MOD_LGC, "APISetAreaPaletteColour - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APISetAreaOSDFormats(TAG area_tag, OSD_FORMATS osd_formats)   
{
    LGDavinciArea *da = (LGDavinciArea *)LGGetAreaPointer(area_tag);
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APISetAreaOSDFormats"));

    if (da == NULL)
    {
        DBG((CVR_ERR, MOD_LGC, "APISetAreaOSDFormats - status:0x%0X", ERROR));
        return ERROR;
    }
    
    DAVINCI_IF
    {
        da->osd_formats = osd_formats;
    }
    DBG((CVR_API, MOD_LGC, "APISetAreaOSDFormats - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIGetAreaOSDFormats(TAG area_tag, OSD_FORMATS *osd_formats)   
{
    LGDavinciArea *da = (LGDavinciArea *) LGGetAreaPointer(area_tag);
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIGetAreaOSDFormats"));
    
    if (da == NULL)
    {   
        DBG((CVR_ERR, MOD_LGC, "APIGetAreaOSDFormats - status:0x%0X", ERROR));
        return ERROR;
    }
        
    DAVINCI_CHECK_POINTER(osd_formats);
    DAVINCI_IF
    {
        *osd_formats = da->osd_formats ;
    }

    DBG((CVR_API, MOD_LGC, "APIGetAreaOSDFormats - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

STATUS APIRegisterNOOPPaletteIndex(USHORT palette_index)
{
    if(noop_index < 256 && osd_palette != NULL)
    {
        OSDRGBCOLOUR rgb = {0};
        APIYuv2Rgb(osd_palette + palette_index, &rgb);
        argb_palette[palette_index] = (osd_palette[palette_index].transp << 24) |
            (rgb.r << 16) | (rgb.g << 8) | rgb.b;
        daVinci3_SetPaletteRange(LGClientID, noop_index, noop_index,
                                 &argb_palette[noop_index]);
    }
    noop_index = palette_index;

    if(palette_index < 256)
    {
        argb_palette[palette_index] = 0;
        daVinci3_SetPaletteRange(LGClientID, palette_index, palette_index,
                                 &argb_palette[palette_index]);
    }
    return OK;
}

STATUS APIYuv2Rgb(const OSDYUVCOLOUR *yuv, OSDRGBCOLOUR *rgb)
{
    uint32_t ayuv, argb;
    if(!yuv || !rgb)
        return ERROR;
    ayuv = (yuv->transp << 24) | (yuv->y << 16) | (yuv->u << 8) | yuv->v;
    argb = daVinci3_AYUV2ARGB(ayuv);
    rgb->transp = argb >> 24;
    rgb->r = argb >> 16;
    rgb->g = argb >> 8;
    rgb->b = argb;

    return OK;
}

STATUS APIRgb2Yuv(const OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv)
{
    uint32_t ayuv, argb;
    if(!yuv || !rgb)
        return ERROR;
    argb = (rgb->transp << 24) | (rgb->r << 16) | (rgb->g << 8) | rgb->b;
    ayuv = daVinci3_ARGB2AYUV(argb);
    yuv->transp = ayuv >> 24;
    yuv->y = ayuv >> 16;
    yuv->u = ayuv >> 8;
    yuv->v = ayuv;

    return OK;
}

#endif

/* 
Function Name   :   LGDrawRow
Description     :   Draws a row of pixels to the screen
                    LGDrawRow() supports input pixels data of type 1BPP, 2BPP, 4BPP and 8BPP
                    LGDrawRow() is less efficient than LGDrawRowExt()
*/
/* TODO: Name as DrawRow */
STATUS LGDrawRow(TAG area_tag, USHORT x, USHORT y, USHORT width, UBYTE *l_buf, BPP bpp, UBYTE * clut)
{
    hDavinciCanvas canvas = NULL ;   
    if(area_tag == NULL) 
    {
        return ERROR;
    }    
    canvas = (hDavinciCanvas*)GetCanvas(area_tag);   
    if(canvas)
    {
        return (LGDrawRowOnCanvas(canvas, x, y, width, l_buf, bpp, clut));
    }

    return ERROR;
}

STATUS LGDrawRowOnCanvas(hDavinciCanvas canvas, USHORT x, USHORT y, USHORT width, UBYTE *bitmapBuffer, BPP bpp, UBYTE *clut)
{
    BITMAP bm;
    BITMAP_IMAGE image;
    int32_t errorCode = ERR_DAVINCI_BADPARAM ;
    uint32_t byteperpixel = 0;
    uint32_t blit_mode = 0;
    uint32_t data_length = 0; /* Length of the image data has no significance in case of Core Bitmap */
    
    /* Construct a bitmap image of hight one row */
    bm.bits_per_pixel  = bpp;
    bm.compression     = BMP_CMPR_NONE;
    bm.data     = bitmapBuffer;
    bm.width    = width;
    bm.height   = 1; /* Single Row */
    
    image.bm = &bm;
    image.bitmap_type = BITMAP_IMAGE_CORE_BITMAP_TYPE;              
    image.prefix_type =  BITMAP_IMAGE_NDS_PREFIX_TYPE;
    image.colour_map = clut;
    image.scale = SF_1_1;
    
    errorCode = daVinci3_GetCanvasBytesPerPixel(LGClientID, canvas, &byteperpixel);
    if ( errorCode == ERR_DAVINCI_OK )
    {
        /* Use Local Color Palette of the Image as color_map in TrueColor Platforms */
        blit_mode = (byteperpixel ==1)?BLITMODE_DECODER_DEFAULT:BLITMODE_BITMAPDECODER_LOCAL_PALETTE_AS_COLORMAP;
        errorCode = daVinci3_DrawImage(LGClientID, canvas, (uint8_t *)&image, data_length, x, y , width, 1,blit_mode);
    }
    return errorCode;
}


/* 
Function Name   :   LGDrawRowExt
Description     :   Draws an 8BPP input row to the screen
                    LGDrawRowExt() is much more efficient than LGDrawRow()
*/
STATUS LGDrawRowExt(TAG area_tag, USHORT x, USHORT y, USHORT width, UBYTE *buffer, BPP bpp, ULONG mode )
{
    LGDavinciArea *da = NULL;
    DAVINCI_DECL;
    da = GetAreaPointer(area_tag);
    
    if (da == NULL || da->h <= y)
        return ERROR;
        
    davinci_rc = daVinci3_DrawRow(LGClientID, GetCanvas(area_tag), (int32_t)x, (int32_t)y, (int32_t)width, (void *)buffer,  (uint32_t)mode);
    return(CORE_STATUS);
}

#ifdef GIF_ROW_ACCESS_TO_SURFACE_ENABLED
/* 
Function Name   :   LGReadRow
Description     :   Reads data of a row of given size from an area
                    Irrespective of the OSDFormat that of the area, the data read 
                    is always in 8BPP
*/
STATUS LGReadRow(TAG area_tag, USHORT area_x, USHORT area_y, 
                UBYTE *read_buffer, USHORT num_pixels)
{
    LGDavinciArea *da = NULL;
    hDavinciCanvas canvas= NULL;
    DAVINCI_DECL;
    da = (LGDavinciArea *)LGGetAreaPointer(area_tag);

    if (da == NULL || da->h <= area_y || num_pixels == 0 || read_buffer == NULL)
        return ERROR;
    
    if(da->lg_area_type != AREA_TYPE_OSD1 && da->lg_area_type != AREA_TYPE_OFFSCREEN)
        return ERROR;
    canvas = (hDavinciCanvas)LGGetCanvas(area_tag);
    if(canvas != NULL)
        DAVINCI(daVinci3_ReadRow(LGClientID, canvas, (int32_t)area_x, (int32_t)area_y, (void *)read_buffer, (int32_t)num_pixels));

    return (CORE_STATUS);
}
#endif

STATUS LGDrawBlock(TAG area_tag, USHORT x, USHORT y, USHORT width, USHORT height, UBYTE *buffer, BPP bpp, ULONG mode )
{
    LGDavinciArea *da = NULL;
    DAVINCI_DECL;
    da = GetAreaPointer(area_tag);
	
    if (da == NULL || da->h <= y)
        return ERROR;
		
    davinci_rc = daVinci3_DrawBlock(LGClientID, GetCanvas(area_tag), (int32_t)x, (int32_t)y, (int32_t)width, (int32_t)height, (void *)buffer,  (uint32_t)mode);
    return(CORE_STATUS);
}

STATUS LGReadBlock(TAG area_tag, USHORT area_x, USHORT area_y, 
                USHORT width, USHORT height, UBYTE *read_buffer, USHORT num_pixels)
{
    LGDavinciArea *da = NULL;
    hDavinciCanvas canvas= NULL;
    DAVINCI_DECL;
    da = (LGDavinciArea *)LGGetAreaPointer(area_tag);

    if( da == NULL || da->h <= area_y || read_buffer == NULL)
        return ERROR;
    
    if(da->lg_area_type != AREA_TYPE_OSD1 && da->lg_area_type != AREA_TYPE_OFFSCREEN)
        return ERROR;
    canvas = (hDavinciCanvas)LGGetCanvas(area_tag);
    if(canvas != NULL)
        DAVINCI(daVinci3_ReadBlock(LGClientID, canvas, (int32_t)area_x, (int32_t)area_y, (int32_t)width, (int32_t)height, (void *)read_buffer, 0));

    return (CORE_STATUS);
}

/* Used by GIF */
#if 0
/*****************************************************************************
Function:      NearestColourYuv
Description:   Returns the nearest colour in the YUV palette passed in to the 
               RGB colour passed in
               
Parameters:   
               rgb - RGB colour to match
               rgb_palette - osd palette
               cols - number of colours in osd palette
               exclude - palette entry to exclude (for example because it's a transparent colour)

Returns:       Nearest colour in palette
 *****************************************************************************/
UBYTE NearestColourYuv(OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv_palette, USHORT cols, USHORT exclude)
{
    UBYTE closest = 0;  /* closet colour in palette */
    ULONG min_diff = 0xFFFFFFFF; /* minimum colour difference found */
    ULONG diff;    /*  colour diference found */
    USHORT loop;
    OSDRGBCOLOUR rgb_pal_colour;
    
    for (loop = 0; loop < cols; loop++)
    {
        if (loop != exclude)
        {
            APIYuv2Rgb(&(yuv_palette[loop]), &rgb_pal_colour);
            if ((rgb->r == rgb_pal_colour.r)
                && (rgb->g == rgb_pal_colour.g)
                && (rgb->b == rgb_pal_colour.b))
            {
                /* found exact match - no need to look further! */
                closest = (UBYTE)loop;
                break; /* out of the for loop */
            }
            diff  = (rgb->r - rgb_pal_colour.r) * (rgb->r - rgb_pal_colour.r);
            diff += (rgb->g - rgb_pal_colour.g) * (rgb->g - rgb_pal_colour.g);
            diff += (rgb->b - rgb_pal_colour.b) * (rgb->b - rgb_pal_colour.b);
            if (diff < min_diff)
            {
                min_diff = diff;
                closest = (UBYTE)loop;
            }
        }
    }
    return (closest);
}

#endif

/*Stubbing below API for enzbb1 (Android DTH) target in case of Droid build*/
#ifdef DISABLE_DROID_GRAPHICS
STATUS APIClearArea(TAG area_tag,UBYTE bg_colour)
{
    STATUS rc = OK;
    return rc;
}
#else
STATUS APIClearArea(TAG area_tag, UBYTE bg_colour)
{
    STATUS status;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "APIClearArea"););
    DAVINCI_CHECK(area_tag);
    DAVINCI_RETURN_IF_FAILED;
    status = LGClearArea(area_tag, bg_colour);
    DBG((CVR_API, MOD_LGC, "APIClearArea - status:0x%0X", status));
	return status;
}
#endif

