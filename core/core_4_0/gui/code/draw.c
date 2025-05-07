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
*  Project Name        :    Phase One API
*  Task/Module Name    :    GUI
*  File Name           :
*  Author              :    Peter Rogers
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
*  $Revision:   1.12  $$Author:   prakashk  $$Date:   Jan 25 2007 12:47:14  $
*
******************************************************************************/

/* Changes have been made in some internal functions only for loop variables */
/*  to change from a USHORT an int to speed up code and reduce code size     */


#include "type.h"
#include "apitype.h"

#include "apigui.h"

#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"

#include "scrnman.h"
#include "coregui.h"

#include "hditype.h"
#include "hdiosd.h"

static STATUS DrawLine4Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style);
static STATUS DrawLine16Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style);
static STATUS DrawVLine4Colour(TAG hw_area_tag, USHORT x, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style);
static STATUS DrawHLine4Colour(TAG hw_area_tag, USHORT x1, USHORT y, USHORT x2, UBYTE colour, const LINE_FORMAT *style);
static STATUS DrawVLine16Colour(TAG hw_area_tag, USHORT x, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style);
static STATUS DrawHLine16Colour(TAG hw_area_tag, USHORT x1, USHORT y, USHORT x2, UBYTE colour, const LINE_FORMAT *style);

static STATUS DrawRectangle4Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour);
static STATUS DrawRectangle16Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour);

static STATUS DrawBorder4Colour(TAG hw_area_tag, USHORT x1, USHORT y1, USHORT x2, USHORT y2, const OSDOBJFORMAT *format);
static STATUS DrawBorder16Colour(TAG hw_area_tag, USHORT x1, USHORT y1, USHORT x2, USHORT y2, const OSDOBJFORMAT *format);

#ifdef BUILD_2BPP_DRAWING
static STATUS DrawLRBars4Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bar_width, UBYTE colour1, UBYTE colour2, UBYTE colour3);
static STATUS DrawChamfer4Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bw, SHORT step, UBYTE colour1, UBYTE colour2);
#endif
static STATUS DrawLRBars16Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bar_width, UBYTE colour1, UBYTE colour2, UBYTE colour3);
static STATUS DrawChamfer16Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bw, SHORT step, UBYTE colour1, UBYTE colour2);

#ifdef BUILD_2BPP_DRAWING
static void ColourByte(UBYTE colour, UBYTE *colour_b);
#endif

#ifdef TWOFIVESIX_COLOURS_USED
static STATUS DrawLine256Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style);
static STATUS DrawVLine256Colour(TAG hw_area_tag, USHORT x, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style);
static STATUS DrawHLine256Colour(TAG hw_area_tag, USHORT x1, USHORT y, USHORT x2, UBYTE colour, const LINE_FORMAT *style);
static STATUS DrawRectangle256Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour);
static STATUS DrawBorder256Colour(TAG hw_area_tag, USHORT x1, USHORT y1, USHORT x2, USHORT y2, const OSDOBJFORMAT *format);
static STATUS DrawChamfer256Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bw, SHORT step, UBYTE colour1, UBYTE colour2);
static STATUS DrawLRBars256Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bar_width, UBYTE colour1, UBYTE colour2, UBYTE colour3);
#endif /* TWOFIVESIX_COLOURS_USED */

/* Drawing - draw.c                                                                             */
/* API Functions                                                                                */

/* API Draw OSD Area                                                                            */
/* Take an area TAG and walk though the linked list of objects drawing each object.             */

/* API Draw OSD Object                                                                          */
/* Draw the object background then call the object뭩 class Draw function.                       */
STATUS APIDrawOSDObject(TAG tag, enum DR_OPT option)
{
    OSDOBJ *obj;

    if ((obj = LocateTagMemory(tag, OBJECT)) != NULL)
    {
        return((*(obj->class->Draw))(tag, option));
    }
    else
    {
        return(ERROR);
    }
}


/* API Draw Line                                                                                */
/* Use HDI line draw function for Horizontal line, and multiple times for Vertical Line.        */
STATUS APIDrawLine(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
{
    BPP area_bpp;
    TAG hw_area;
    /*STATUS  status;*/
    USHORT  area_height;
    USHORT  area_width;

    /* Validate parameters */
    if(!((x2 >= x1)&&(y2 >= y1)&&(x2 <= SCREEN_WIDTH)&&(y2 <= SCREEN_HEIGHT))) return(ERROR);
    /* Check line will fit in area */
    if(GetAreaSize(area_tag, &area_width, &area_height) != OK) return(ERROR);
    if(!(((x2-x1)<=area_width)&&((y2-y1)<=area_height))) return(ERROR);
    /* Check line width */
    if((style->line_width == 0)||(style->line_width >= SCREEN_WIDTH)) return(ERROR);
    if(GetAreaBitsPerPixel(area_tag, &area_bpp) != OK) return(ERROR);
    if(GetAreaHardwareTag(area_tag, &hw_area) != OK) return(ERROR);

    if(area_bpp == BPP2)
    {
        return(DrawLine4Colour(hw_area, x1, x2, y1, y2, colour, style));
    }
    else if(area_bpp == BPP4)
    {
        return(DrawLine16Colour(hw_area, x1, x2, y1, y2, colour, style));
    }
#ifdef TWOFIVESIX_COLOURS_USED
    else if(area_bpp == BPP8)
    {
        return(DrawLine256Colour(hw_area, x1, x2, y1, y2, colour, style));
    }
#endif
    else
    {
        return(ERROR);
    }
}

static STATUS DrawLine4Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
{
    if(x1 == x2) return(DrawVLine4Colour(hw_area_tag, x1, y1, y2, colour, style));

    if(y1 == y2) return(DrawHLine4Colour(hw_area_tag, x1, y1, x2, colour, style));

    /* draw diagonal line */
    return(ERROR);
}

static STATUS DrawLine16Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
{
    if(x1 == x2) return(DrawVLine16Colour(hw_area_tag, x1, y1, y2, colour, style));

    if(y1 == y2) return(DrawHLine16Colour(hw_area_tag, x1, y1, x2, colour, style));

    /* draw diagonal line */
    return(ERROR);  /* not supported */
}

static STATUS DrawVLine4Colour(TAG hw_area_tag, USHORT x, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
{
#ifndef BUILD_2BPP_DRAWING
    return(ERROR);
#else
    UBYTE *lb;
    USHORT xx; /*y;*/
    USHORT pixels_in;

    lb = line_buf;

    if(style->ls != LINE_NORM) return(ERROR);

    AccessLineBuf();

    pixels_in = x%4;
    *lb = 0;

    for(xx = 0; xx < style->line_width; xx++)
    {
        *lb = *lb << 2;
        *lb |= colour;
        pixels_in++;
        if(pixels_in == 4)
        {
            lb++;
        }
    }

    while(pixels_in != 4)
    {
        *lb = *lb << 2;
        pixels_in++;
    }

    DrawMultiRow(hw_area_tag,x, y1, style->line_width, y2-y1, line_buf);
    ReleaseLineBuf();
    return(OK);
#endif
}

static STATUS DrawHLine4Colour(TAG hw_area_tag, USHORT x1, USHORT y, USHORT x2, UBYTE colour, const LINE_FORMAT *style)
{
#ifndef BUILD_2BPP_DRAWING
    return(ERROR);
#else
    UBYTE *lb;
    UBYTE colour_b;
    USHORT xx; /*yy;*/
    USHORT w, bytes;
    USHORT pixels_in;

    lb = line_buf;

    ColourByte(colour, &colour_b);

    if(style->ls != LINE_NORM) return(ERROR);

    AccessLineBuf();

    pixels_in = x1%4;
    *lb = 0;

    w = x2 - x1;

    while(pixels_in != 4 && w)
    {
        *lb = *lb << 2;
        *lb |= colour;
        w--;
        pixels_in++;
        if(pixels_in == 4)
        {
            lb++;
        }
    }

    bytes = w/4;
    for(xx=0; xx < bytes; xx++)
    {
        *lb = colour_b;
        lb++;
        *lb = 0;
        pixels_in = 0;
    }

    w = w%4;
    while(w)
    {
        *lb = *lb << 2;
        *lb |= colour;
        w--;
        pixels_in++;
        if(pixels_in == 4)
        {
            lb++;
            pixels_in = 0;
            *lb = 0;
        }
    }

    while(pixels_in != 4)
    {
        *lb = *lb << 2;
        pixels_in++;
    }

    DrawMultiRow(hw_area_tag, x1, y, x2-x1, style->line_width, line_buf);
    ReleaseLineBuf();
    return(OK);
#endif
}


static STATUS DrawVLine16Colour(TAG hw_area_tag, USHORT x, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
{
    UBYTE *lb;
    int xx;
    UBYTE dbl_colour;

    lb = line_buf;
    colour &= 0x0F;
    dbl_colour = (UBYTE)((colour << 4) | colour);

    if(style->ls != LINE_NORM) return(ERROR);

    AccessLineBuf();

    xx = style->line_width;
    if(x & 1)
    {
        *(lb++) = (UBYTE)((*lb & 0xf0) | colour);
        xx--;
    }

    while(xx >= 2)
    {
        *(lb++) = dbl_colour;
        xx-=2;
    }

    if(xx)
    {
        *lb = (UBYTE)(colour << 4);
    }

    DrawMultiRow(hw_area_tag, x, y1, style->line_width, (USHORT)(y2-y1), line_buf);
    ReleaseLineBuf();
    return(OK);
}

static STATUS DrawHLine16Colour(TAG hw_area_tag, USHORT x1, USHORT y, USHORT x2, UBYTE colour, const LINE_FORMAT *style)
{
    UBYTE *lb;
    int xx;
    UBYTE dbl_colour;

    lb = line_buf;
    colour &= 0x0F;
    dbl_colour = (UBYTE)((colour << 4) | colour);

    if(style->ls != LINE_NORM) return(ERROR);

    AccessLineBuf();

    xx = x2-x1;

    if(x1 & 1)
    {
        *(lb++) = (UBYTE)((*lb & 0xf0) | colour);
        xx--;
    }

    while(xx >= 2)
    {
        *(lb++) = dbl_colour;
        xx-=2;
    }
    if(xx)
    {
        *lb = (UBYTE)(colour << 4);
    }

    DrawMultiRow(hw_area_tag, x1, y, (USHORT)(x2-x1), style->line_width, line_buf);
    ReleaseLineBuf();
    return(OK);
}

/* API Draw Rectangle                                                                           */
/* Use HDI block draw for filled-in area.                                                       */
STATUS APIDrawRectangle(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour)
{
    BPP area_bpp;
    TAG hw_area_tag;
    /*STATUS  status;*/
    USHORT  area_height;
    USHORT  area_width;

    /* Validate parameters */
    if(!((x2 > x1)&&(y2 > y1)&&(x2 <= SCREEN_WIDTH)&&(y2 <= SCREEN_HEIGHT))) return(ERROR);
    /* Check line will fit in area */
    if(GetAreaSize(area_tag, &area_width, &area_height)!= OK) return(ERROR);

    if(!(((x2-x1)<=area_width)&&((y2-y1)<=area_height))) return(ERROR);

    if(GetAreaBitsPerPixel(area_tag, &area_bpp) != OK) return(ERROR);
    if(GetAreaHardwareTag(area_tag, &hw_area_tag) != OK) return(ERROR);

    if(area_bpp == BPP2)
    {
        return(DrawRectangle4Colour(hw_area_tag, x1, x2, y1, y2, colour));
    }
    else if(area_bpp == BPP4)
    {
        return(DrawRectangle16Colour(hw_area_tag, x1, x2, y1, y2, colour));
    }
#ifdef TWOFIVESIX_COLOURS_USED
    else if(area_bpp == BPP8)
    {
        return(DrawRectangle256Colour(hw_area_tag, x1, x2, y1, y2, colour));
    }
#endif
    else
    {
        return(ERROR);
    }
}

static STATUS DrawRectangle4Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour)
{
#ifndef BUILD_2BPP_DRAWING
    return(ERROR);
#else
    UBYTE *lb;
    UBYTE colour_b;
    USHORT xx; /*yy;*/
    USHORT w, bytes;
    USHORT pixels_in;

    lb = line_buf;

    ColourByte(colour, &colour_b);

    AccessLineBuf();

    pixels_in = x1%4;
    *lb = 0;

    w = x2 - x1;

    while(pixels_in != 4 && w)
    {
        *lb = *lb << 2;
        *lb |= colour;
        w--;
        pixels_in++;
        if(pixels_in == 4)
        {
            lb++;
        }
    }

    bytes = w/4;
    for(xx=0; xx < bytes; xx++)
    {
        *lb = colour_b;
        lb++;
        *lb = 0;
        pixels_in = 0;
    }

    w = w%4;
    while(w)
    {
        *lb = *lb << 2;
        *lb |= colour;
        w--;
        pixels_in++;
        if(pixels_in == 4)
        {
            lb++;
            pixels_in = 0;
            *lb = 0;
        }
    }

    while(pixels_in != 4)
    {
        *lb = *lb << 2;
        pixels_in++;
    }

    DrawMultiRow(hw_area_tag, x1, y1, x2-x1, y2-y1, line_buf);
    ReleaseLineBuf();
    return(OK);
#endif
}

static STATUS DrawRectangle16Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour)
{
    UBYTE *lb;
    int xx;
    UBYTE dbl_colour;

    AccessLineBuf();

    lb = line_buf;
    colour &= 0x0F;
    dbl_colour = (UBYTE)((colour << 4) | colour);

    xx = x2-x1;

    if(x1 & 1)
    {
        *(lb++) = (UBYTE)((*lb & 0xf0) | colour);
        xx--;
    }

    while(xx >= 2)
    {
        *(lb++) = dbl_colour;
        xx-=2;
    }
    if(xx)
    {
        *lb = (UBYTE)(colour << 4);
    }

    DrawMultiRow(hw_area_tag, x1, y1, (USHORT)(x2-x1), (USHORT)(y2-y1), line_buf);
    ReleaseLineBuf();
    return(OK);
}


/* API Draw Frame                                                                               */
/* Uses frame draw                                                                              */
STATUS APIDrawFrame(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
{
    BPP area_bpp;
    USHORT lw;
    TAG hw_area_tag;
    /*STATUS  status;*/
    USHORT  area_height;
    USHORT  area_width;

    /* Validate parameters */
    if(!((x2 > x1)&&(y2 > y1)&&(x2 <= SCREEN_WIDTH)&&(y2 <= SCREEN_HEIGHT))) return(ERROR);
    /* Check line will fit in area */
    if(GetAreaSize(area_tag, &area_width, &area_height) != OK) return(ERROR);
    if(!(((x2-x1)<=area_width)&&((y2-y1)<=area_height))) return(ERROR);
    /* Check line width */
    lw = style->line_width;
    if(!((lw > 0)&&(lw < SCREEN_WIDTH))) return(ERROR);
    if(GetAreaBitsPerPixel(area_tag, &area_bpp) != OK) return(ERROR);
    if(GetAreaHardwareTag(area_tag, &hw_area_tag) != OK) return(ERROR);

    if(area_bpp == BPP2)
    {
        DrawHLine4Colour(hw_area_tag, x1, y1, x2, colour, style);
        DrawVLine4Colour(hw_area_tag, x1, (USHORT)(y1+lw), (USHORT)(y2-lw), colour, style);
        DrawVLine4Colour(hw_area_tag, (USHORT)(x2-lw), (USHORT)(y1+lw), (USHORT)(y2-lw), colour, style);
        DrawHLine4Colour(hw_area_tag, x1, (USHORT)(y2-lw), x2, colour, style);
        return(OK);
    }
    else if(area_bpp == BPP4)
    {
        DrawHLine16Colour(hw_area_tag, x1, y1, x2, colour, style);
        DrawVLine16Colour(hw_area_tag, x1, (USHORT)(y1+lw), (USHORT)(y2-lw), colour, style);
        DrawVLine16Colour(hw_area_tag, (USHORT)(x2-lw), (USHORT)(y1+lw), (USHORT)(y2-lw), colour, style);
        DrawHLine16Colour(hw_area_tag, x1, (USHORT)(y2-lw), x2, colour, style);
        return(OK);
    }
#ifdef TWOFIVESIX_COLOURS_USED
    else if(area_bpp == BPP8)
    {
        if (DrawHLine256Colour(hw_area_tag, x1, y1, x2, colour, style) != OK) return(ERROR);
        if (DrawVLine256Colour(hw_area_tag, x1, (USHORT)(y1+lw), (USHORT)(y2-lw), colour, style) != OK) return(ERROR);
        if (DrawVLine256Colour(hw_area_tag, (USHORT)(x2-lw), (USHORT)(y1+lw), (USHORT)(y2-lw), colour, style) != OK) return(ERROR);
        if (DrawHLine256Colour(hw_area_tag, x1, (USHORT)(y2-lw), x2, colour, style) != OK) return(ERROR);
        return(OK);
    }
#endif
    else
    {
        return(ERROR);
    }
}

/* API Draw Bitmap                                                                              */
/* Calls local support function to display                                                      */
STATUS APIDrawBitmap(TAG area, USHORT x, USHORT y, const BITMAP *bm, const UBYTE *colour_map, enum SF scale)
{
    BPP area_bpp;
    STATUS  status;
    USHORT  area_height;
    USHORT  area_width;
#ifdef TWOFIVESIX_COLOURS_USED
    DRAW_OBJECT draw;
#endif

    /* Validate parameters */
    status = GetAreaSize(area, &area_width, &area_height);

    if((status == OK)&&
       (x <= area_width)&&
       (y <= area_height))
    {

        if(GetAreaBitsPerPixel(area, &area_bpp) != OK) return(ERROR);

        if(!bm) return(ERROR);

        if(colour_map)  /* indirect bitmap */
        {
            if(area_bpp == BPP2)
            {
                if(bm->bits_per_pixel == BPP1)
                {
                    DrawIndirectBitmap2To4Colour(area, x, y, bm, colour_map, scale);
                }
                else if(bm->bits_per_pixel == BPP2)
                {
                    DrawIndirectBitmap4Colour(area, x, y, bm, colour_map, scale);
                }
                else
                {
                    return(ERROR);
                }
            }
            else if(area_bpp == BPP4)
            {
                if(bm->bits_per_pixel == BPP1)
                {
                    DrawIndirectBitmap2To16Colour(area, x, y, bm, colour_map, scale);
                }
                else if(bm->bits_per_pixel == BPP2)
                {
                    DrawIndirectBitmap4To16Colour(area, x, y, bm, colour_map, scale);
                }
                else if(bm->bits_per_pixel == BPP4)
                {
                    DrawIndirectBitmap16Colour(area, x, y, bm, colour_map, scale);
                }
                else
                {
                    return(ERROR);
                }
            }
#ifdef TWOFIVESIX_COLOURS_USED
            else if(area_bpp == BPP8)
            {
                draw.area_bpp = area_bpp;
                if(GetAreaHardwareTag(area, &draw.hw_area_tag) != OK)  return(ERROR);
                DrawGuiBitmap(bm->bits_per_pixel, 
                                    area, 
                                    x,
                                    y,
                                    bm, 
                                    colour_map, 
                                    scale,
                                    &draw);
            }
#endif
            else
            {
                return(ERROR);
            }
        }
        else  /* direct bitmap */
        {
            if(area_bpp == BPP2)
            {
                if(bm->bits_per_pixel == BPP2)
                {
                    DrawDirectBitmap4Colour(area, x, y, bm, scale);
                }
                else
                {
                    return(ERROR);
                }
            }
            else if(area_bpp == BPP4)
            {
                if(bm->bits_per_pixel == BPP4)
                {
                    DrawDirectBitmap16Colour(area, x, y, bm, scale);
                }
                else
                {
                    return(ERROR);
                }
            }
#ifdef TWOFIVESIX_COLOURS_USED
            else if(area_bpp == BPP8)
            {
                draw.area_bpp = area_bpp;
                if(GetAreaHardwareTag(area, &draw.hw_area_tag) != OK)  return(ERROR);
                DrawGuiBitmap(bm->bits_per_pixel, 
                                    area, 
                                    x,
                                    y,
                                    bm, 
                                    colour_map, 
                                    scale,
                                    &draw);
            }
#endif
            else
            {
                return(ERROR);
            }
        }
    }
    else
    {
        status = ERROR;
    }
    return(status);

}

STATUS APIMoveObject(TAG obj, USHORT new_x, USHORT new_y, TAG new_area)
{
    USHORT x, y, h, w; 
    TAG hw_area_tag  = NULL; /* hardware tag of area associated with obj */
    TAG hw_area_tag2 = NULL; /* hardware tag of new_area (if not NULL)   */
    TAG area_tag;

    if (obj == NULL)
    {
        return(ERROR);
    }

    if (APIGetOSDObjectPos(obj, &x, &y) != OK)
    {
        return(ERROR);
    }

    if (APIGetOSDObjectArea(obj, &area_tag) != OK)
    {
        return(ERROR);
    }

    if (GetAreaHardwareTag(area_tag, &hw_area_tag) != OK)
    {
        return(ERROR);
    }

    if (APIGetOSDObjectSize(obj, &h, &w) != OK)
    {
        return(ERROR);
    }
    
    if (new_area != NULL)
    {
        /* object being moved to a possibly new area */

        if (GetAreaHardwareTag(new_area, &hw_area_tag2) != OK)
        {
            return(ERROR);
        }
    }
    else
    {
        /* assuming movement is in the same area */

        hw_area_tag2 = hw_area_tag;
    }

    (void)HDICopyOSDBlock(hw_area_tag, hw_area_tag2, x, y, w, h, new_x, new_y);

    if (APISetOSDObjectPos(obj, new_x, new_y) != OK)
    {
        return(ERROR);
    }

    if (hw_area_tag2 != hw_area_tag)
    {
        /* moved to different areas so associate object with new area */

        if (APISetOSDObjectArea(obj, new_area) != OK)
        {
            return(ERROR);
        }
    }


    return(OK);
}




STATUS APICopyPixels(TAG area, USHORT x, USHORT y, USHORT w, USHORT h, TAG dest_area, USHORT new_x, USHORT new_y)
{
    TAG hw_area_tag;
    TAG hw_area_tag2;
    STATUS     retstate = OK;  /* return state of routine */

    if(GetAreaHardwareTag(area, &hw_area_tag) != OK)
    {
        retstate = ERROR;
    }
    else
    {
        if(GetAreaHardwareTag(dest_area, &hw_area_tag2) != OK)
        {
            retstate = ERROR;
        }
        else
        { 
            if (HDICopyOSDBlock(hw_area_tag, hw_area_tag2, x, y, w, h, new_x, new_y) != OK)
            {
                retstate = ERROR;
            }
        }
    }
    
    return( retstate);
}

STATUS APIDrawBorder(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, const OSDOBJFORMAT *format)
{
    BPP area_bpp;
    TAG hw_area_tag;
    USHORT  area_height;
    USHORT  area_width;

    /* Validate parameters */
    if(!((x2 > x1)&&(y2 > y1)&&(x2 <= SCREEN_WIDTH)&&(y2 <= SCREEN_HEIGHT))) return(ERROR);
    /* Check line will fit in area */
    if(GetAreaSize(area_tag, &area_width, &area_height) != OK) return(ERROR);

    if(!(((x2-x1)<=area_width)&&((y2-y1)<=area_height))) return(ERROR);
    /* Check border width */
    if(!(((USHORT)(format->border_width * 2)<(x2-x1)) &&
        ((USHORT)(format->border_width * 2)<(y2-y1)))) return(ERROR);

    if (format->border_width==0 && !(format->border==BDR_NONE || format->border==BDR_BACK_GND))
    {
        return (ERROR);
    }

    if(GetAreaBitsPerPixel(area_tag, &area_bpp) != OK) return(ERROR);
    if(GetAreaHardwareTag(area_tag, &hw_area_tag) != OK) return(ERROR);

    if(area_bpp == BPP2)
    {
        return(DrawBorder4Colour(hw_area_tag, x1, y1, x2, y2, format));
    }
    else if(area_bpp == BPP4)
    {
        return(DrawBorder16Colour(hw_area_tag, x1, y1, x2, y2, format));
    }
#ifdef TWOFIVESIX_COLOURS_USED
    else if(area_bpp == BPP8)
    {
        return(DrawBorder256Colour(hw_area_tag, x1, y1, x2, y2, format));
    }
#endif
    else
    {
        return(ERROR);
    }
}

/* Local Functions */

/* Draw Border Obj                                                                              */
/* Draws the basic background of an object with the specified border.                           */
/* Prototype                                                                                    */
/* STATUS DrawBorderObj(OSDOBJ *obj);                                                           */
/* Parameters                                                                                   */
/* � obj                                                                                        */
/* Return                                                                                       */
STATUS DrawBorderObj(OSDOBJ *o)
{
    BPP area_bpp;
    TAG hw_area_tag;

    if(GetAreaHardwareTag(o->area, &hw_area_tag) != OK) return(ERROR);

    if(GetAreaBitsPerPixel(o->area, &area_bpp) != OK) return(ERROR);

    if(area_bpp == BPP2)
    {
        return(DrawBorder4Colour(hw_area_tag, o->x, o->y, (USHORT)(o->x+o->width), (USHORT)(o->y+o->height), o->format));
    }
    else if(area_bpp == BPP4)
    {
        return(DrawBorder16Colour(hw_area_tag, o->x, o->y, (USHORT)(o->x+o->width), (USHORT)(o->y+o->height), o->format));
    }
#ifdef TWOFIVESIX_COLOURS_USED
    else if(area_bpp == BPP8)
    {
        return(DrawBorder256Colour(hw_area_tag, o->x, o->y, (USHORT)(o->x+o->width), (USHORT)(o->y+o->height), o->format));
    }
#endif
    else
    {
        return ERROR;
    }
}
/* Draw Border                                                                                  */
/* Draw the basic background for an object                                                      */
/* Prototype                                                                                    */
/* STATUS DrawBorder(TAG area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2,                  */
/*               const OSDOBJFORMAT *format);                                                         */
/* Parameters                                                                                   */
/* � area_tag                                                                                   */
/* � x1, y1,x2,y2                                                                               */
/* � format                                                                                     */
/* Return                                                                                       */
/* hardware area tag */

static STATUS DrawBorder4Colour(TAG hw_area_tag, USHORT x1, USHORT y1, USHORT x2, USHORT y2, const OSDOBJFORMAT *format)
{
#ifndef BUILD_2BPP_DRAWING
    return(ERROR);
#else
    UBYTE colour1, colour2, fill_colour;
    USHORT bw;
    LINE_FORMAT style;

    /* verify area is valid */
    /* verify x,y dimensions are within area */

    /* deal with very narrow objects */

    fill_colour = format->fill_colour;
    colour1 = format->border_colour1;
    colour2 = format->border_colour2;
    bw = format->border_width;

    style.ls = LINE_NORM;
    style.line_width = bw;

    switch(format->border)
    {
        case BDR_NONE:
            break;

        case BDR_BACK_GND:
            DrawRectangle4Colour(hw_area_tag, x1, x2, y1, y2, fill_colour);
            break;

        case BDR_OUTLN1:
            DrawHLine4Colour(hw_area_tag, x1, y1, x2, colour1, &style);
            DrawLRBars4Colour(hw_area_tag, x1, x2, y1+bw, y2-bw, bw, colour1, fill_colour, colour1);
            DrawHLine4Colour(hw_area_tag, x1, y2-bw, x2, colour1, &style);
            break;

        case BDR_DROP_SDW1:
            DrawChamfer4Colour(hw_area_tag, x1, x2, y1, y1+bw, 0, +1, colour1, colour2);
            DrawLRBars4Colour(hw_area_tag, x1, x2, y1+bw, y2-bw, bw, colour1, fill_colour, colour2);
            DrawChamfer4Colour(hw_area_tag, x1, x2, y2-bw, y2, x2-x1-bw, +1, colour1, colour2);
            break;

        case BDR_DROP_SDW2:
            DrawChamfer4Colour(hw_area_tag, x1, x2, y1, y1+bw, x2-x1, -1, colour1, colour2);
            DrawLRBars4Colour(hw_area_tag, x1, x2, y1+bw, y2-bw, bw, colour1, fill_colour, colour2);
            DrawChamfer4Colour(hw_area_tag, x1, x2, y2-bw, y2, bw, -1, colour1, colour2);
            break;

        case BDR_TOP_BTM_LINE:
            DrawHLine4Colour(hw_area_tag, x1, y1, x2, colour1, &style);
            DrawRectangle4Colour(hw_area_tag, x1, x2, y1+bw, y2-bw, fill_colour);
            DrawHLine4Colour(hw_area_tag, x1, y2-bw, x2, colour2, &style);
            break;

        case BDR_LFT_RGT_LINE:
            DrawLRBars4Colour(hw_area_tag, x1, x2, y1, y2, bw, colour1, fill_colour, colour2);
            break;

        default:
            return(ERROR);
            break;
    }
    return(OK);
#endif
}

#ifdef BUILD_2BPP_DRAWING
static STATUS DrawLRBars4Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bar_width, UBYTE colour1, UBYTE colour2, UBYTE colour3)
{
    UBYTE *lb;
    UBYTE colour2_b;
    USHORT x, w, bw;  /*y,*/
    USHORT centre_bytes;
    USHORT pixels_in;

    ColourByte(colour2, &colour2_b);

    AccessLineBuf();

    lb = line_buf;
    pixels_in = x1%4;
    *lb = 0;

    /* calculate the number of pixels between the borders */
    w = x2-x1-(2*bar_width); /* assume this is greater than zero */

    bw = bar_width;
    while(bw)
    {
        *lb = *lb << 2;
        *lb |= colour1;
        bw--;
        pixels_in++;
        if(pixels_in == 4)
        {
            lb++;
            pixels_in = 0;
            *lb = 0;
        }
    }
    while(pixels_in != 4)
    {
        *lb = *lb << 2;
        *lb |= colour2;
        w--;
        pixels_in++;
        if(pixels_in == 4)
        {
            lb++;
        }
    }
    centre_bytes = w/4;
    for(x = 0; x < centre_bytes; x++)
    {
        *(lb++) = colour2_b;
    }
    w = w%4;
    pixels_in = 0;
    *lb = 0;
    while(w)
    {
        *lb = *lb << 2;
        *lb |= colour2;
        w--;
        pixels_in++;
        if(pixels_in == 4)
        {
            lb++;
            pixels_in = 0;
            *lb = 0;
        }
    }
    bw = bar_width;
    while(bw)
    {
        *lb = *lb << 2;
        *lb |= colour3;
        pixels_in++;
        bw--;
        if(pixels_in == 4)
        {
            lb++;
            pixels_in = 0;
            *lb = 0;
        }
    }
    while(pixels_in != 4)
    {
        *lb = *lb << 2;
        pixels_in++;
    }

    DrawMultiRow(hw_area_tag, x1, y1, x2-x1, y2-y1, line_buf);
    ReleaseLineBuf();
    return(OK);
}
#endif

#ifdef BUILD_2BPP_DRAWING
static STATUS DrawChamfer4Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bw, SHORT step, UBYTE colour1, UBYTE colour2)
{
    USHORT left, right;
    USHORT w, bytes;
    USHORT x, y;
    USHORT pixels_in;
    UBYTE *lb;
    UBYTE colour1_b, colour2_b;

    ColourByte(colour1, &colour1_b);
    ColourByte(colour2, &colour2_b);

    AccessLineBuf();

    left = bw;
    right = x2-x1-bw;

    for(y = y1; y < y2; y++)
    {
        lb = line_buf;
        pixels_in = x1%4;
        *lb = 0;

        w = left;
        while(pixels_in != 4 && w)
        {
            *lb = *lb << 2;
            *lb |= colour1;
            w--;
            pixels_in++;
            if(pixels_in == 4)
            {
                lb++;
            }
        }
        bytes = w/4;
        for(x = 0; x < bytes; x++)
        {
            *lb = colour1_b;
            lb++;
            *lb = 0;
            pixels_in = 0;
        }
        w = w%4;
        while(w)
        {
            *lb = *lb << 2;
            *lb |= colour1;
            w--;
            pixels_in++;
            if(pixels_in == 4)
            {
                lb++;
                pixels_in = 0;
                *lb = 0;
            }
        }

        w = right;
        while(pixels_in != 4 && w)
        {
            *lb = *lb << 2;
            *lb |= colour2;
            w--;
            pixels_in++;
            if(pixels_in == 4)
            {
                lb++;
            }
        }
        bytes = w/4;
        for(x = 0; x < bytes; x++)
        {
            *lb = colour2_b;
            lb++;
            *lb = 0;
            pixels_in = 0;
        }
        w = w%4;
        while(w)
        {
            *lb = *lb << 2;
            *lb |= colour2;
            w--;
            pixels_in++;
            if(pixels_in == 4)
            {
                lb++;
                pixels_in = 0;
                *lb = 0;
            }
        }

        while(pixels_in != 4)
        {
            *lb = *lb << 2;
            pixels_in++;
        }

        (void) HDIDrawOSDRow(hw_area_tag, x1, y, line_buf, x2-x1);
        left += step;
        right -= step;
    }
    ReleaseLineBuf();
    return(OK);
}
#endif

static STATUS DrawBorder16Colour(TAG hw_area_tag, USHORT x1, USHORT y1, USHORT x2, USHORT y2, const OSDOBJFORMAT *format)
{
    UBYTE colour1, colour2, fill_colour;
    USHORT bw;
    LINE_FORMAT style;
    STATUS status = OK;

    /* verify area is valid */
    /* verify x,y dimensions are within area */

    /* deal with very narrow objects */

    fill_colour = format->fill_colour;
    colour1 = format->border_colour1;
    colour2 = format->border_colour2;
    bw = format->border_width;

    style.ls = LINE_NORM;
    style.line_width = bw;

    switch(format->border)
    {
        case BDR_NONE:
            break;

        case BDR_BACK_GND:
            DrawRectangle16Colour(hw_area_tag, x1, x2, y1, y2, fill_colour);
            break;

        case BDR_OUTLN1:
            DrawHLine16Colour(hw_area_tag, x1, y1, x2, colour1, &style);
            DrawLRBars16Colour(hw_area_tag, x1, x2, (USHORT)(y1+bw), (USHORT)(y2-bw), bw, colour1, fill_colour, colour1);
            DrawHLine16Colour(hw_area_tag, x1, (USHORT)(y2-bw), x2, colour1, &style);
            break;

        case BDR_DROP_SDW1:
            DrawChamfer16Colour(hw_area_tag, x1, x2, y1, (USHORT)(y1+bw), 0, +1, colour1, colour2);
            DrawLRBars16Colour(hw_area_tag, x1, x2, (USHORT)(y1+bw), (USHORT)(y2-bw), bw, colour1, fill_colour, colour2);
            DrawChamfer16Colour(hw_area_tag, x1, x2, (USHORT)(y2-bw), y2, (USHORT)(x2-x1-bw), +1, colour1, colour2);
            break;

        case BDR_DROP_SDW2:
            DrawChamfer16Colour(hw_area_tag, x1, x2, y1, (USHORT)(y1+bw), (USHORT)(x2-x1), -1, colour1, colour2);
            DrawLRBars16Colour(hw_area_tag, x1, x2, (USHORT)(y1+bw), (USHORT)(y2-bw), bw, colour1, fill_colour, colour2);
            DrawChamfer16Colour(hw_area_tag, x1, x2, (USHORT)(y2-bw), y2, bw, -1, colour1, colour2);
            break;

        case BDR_TOP_BTM_LINE:
            DrawHLine16Colour(hw_area_tag, x1, y1, x2, colour1, &style);
            DrawRectangle16Colour(hw_area_tag, x1, x2, (USHORT)(y1+bw), (USHORT)(y2-bw), fill_colour);
            DrawHLine16Colour(hw_area_tag, x1, (USHORT)(y2-bw), x2, colour2, &style);
            break;

        case BDR_LFT_RGT_LINE:
            DrawLRBars16Colour(hw_area_tag, x1, x2, y1, y2, bw, colour1, fill_colour, colour2);
            break;

        default:
             status = ERROR;
            break;
    }
    return(status);
}

static STATUS DrawLRBars16Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bar_width, UBYTE colour1, UBYTE colour2, UBYTE colour3)
{
    UBYTE *lb;
    BOOLEAN odd_pixel;
    int x;

    odd_pixel = x1&1;
    lb = line_buf;

    AccessLineBuf();
    *lb = 0;

    for(x = x1; x < x1+bar_width; x++)
    {
        if(odd_pixel)
        {
            *lb |= colour1;
            lb++;
            odd_pixel = FALSE;
        }
        else
        {
            *lb = (UBYTE)(colour1 << 4);
            odd_pixel = TRUE;
        }
    }
    for( ; x < x2-bar_width; x++)
    {
        if(odd_pixel)
        {
            *lb |= colour2;
            lb++;
            odd_pixel = FALSE;
        }
        else
        {
            *lb = (UBYTE)(colour2 << 4);
            odd_pixel = TRUE;
        }
    }
    for( ; x < x2; x++)
    {
        if(odd_pixel)
        {
            *lb |= colour3;
            lb++;
            odd_pixel = FALSE;
        }
        else
        {
            *lb = (UBYTE)(colour3 << 4);
            odd_pixel = TRUE;
        }
    }
    DrawMultiRow(hw_area_tag, x1, y1, (USHORT)(x2-x1), (USHORT)(y2-y1), line_buf);
    ReleaseLineBuf();
    return(OK);
}

static STATUS DrawChamfer16Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bw, SHORT step, UBYTE colour1, UBYTE colour2)
{
    UBYTE *lb;
    BOOLEAN odd_pixel;
    int x;
    USHORT y;

    AccessLineBuf();

    for(y = y1; y < y2; y++)
    {
        odd_pixel = x1&1;
        lb = line_buf;
        *lb = 0;
        for(x = x1; x < x1+bw; x++)
        {
            if(odd_pixel)
            {
                *lb |= colour1;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = (UBYTE)(colour1 << 4);
                odd_pixel = TRUE;
            }
        }
        for( ; x < x2; x++)
        {
            if(odd_pixel)
            {
                *lb |= colour2;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = (UBYTE)(colour2 << 4);
                odd_pixel = TRUE;
            }
        }
        (void) HDIDrawOSDRow(hw_area_tag, x1, y, line_buf, (USHORT)(x2-x1));
        bw += step;
    }
    ReleaseLineBuf();
    return(OK);
}


STATUS DrawMultiRow(TAG hw_area_tag, USHORT x, USHORT y_base, USHORT width, USHORT height, UBYTE *l_buf)
{
    /*USHORT y;*/

    USHORT completed_size;
    USHORT copy_size;

    if(height) /* If height is zero then there is nothing to draw! */
    {
        (void) HDIDrawOSDRow(hw_area_tag, x, y_base, l_buf, width);
        completed_size = 1;
        while(completed_size != height)
        {
            if(completed_size < height-completed_size)
            {
                copy_size = completed_size;
            }
            else
            {
                copy_size = height-completed_size;
            }
            (void) HDICopyOSDBlock(hw_area_tag, hw_area_tag, x, y_base, width, copy_size, x, (USHORT)(y_base+completed_size));
            completed_size += copy_size;
        }
    }

    return(OK);
}

STATUS APISetAreaPalette(TAG area_tag, const OSDYUVCOLOUR *palette)
{
    TAG hw_area_tag;
    STATUS retstate = OK; /* return value of routine */

    if (GetAreaHardwareTag(area_tag, &hw_area_tag) != OK)
    {
        retstate = ERROR;
    }
    else
    {
        if (HDISetOSDAreaPalette(hw_area_tag,(OSDYUVCOLOUR *) palette) != OK)
        {
            retstate = ERROR;
        }
        else
        {
           /* Update the screen manager's internal record of the pointer to the palette */
           SetOSDAreaPalette(area_tag, palette);
        }
    }

    return(retstate);
}

STATUS APIGetAreaPalette(TAG area_tag, OSDYUVCOLOUR **palette)
{
    TAG hw_area_tag;
    STATUS retstate = OK; /* return value of routine */

    if (GetAreaHardwareTag(area_tag, &hw_area_tag) != OK)
    {
        retstate = ERROR;
    }
    else
    {
       /* Retrieve the screen manager's internal record of the pointer to the palette */
       GetOSDAreaPalette(area_tag, palette);
    }

    return(retstate);
}

STATUS APISetAreaPaletteColour(TAG area_tag, UBYTE colour, const OSDYUVCOLOUR *palette)
{
    TAG hw_area_tag;
    STATUS retstate = OK; /* return value of routine */

    if (GetAreaHardwareTag(area_tag, &hw_area_tag) != OK)
    {
        retstate = ERROR;
    }
    else
    {
        if (HDISetOSDAreaPaletteColour(hw_area_tag, (OSDYUVCOLOUR *) palette, colour) != OK)
        {
            retstate = ERROR;
        }
    }

    return(retstate);
}

/*******************************************************************************
 *
 *  Function Name :  PixelsToBuffer
 *  Description   :  Puts "width" pixels in the given line buffer with the colour specified,
                     from position x_start 
 *  Parameters    :  
 *  Changes       :
 *  Returns       :  
 ******************************************************************************/
void PixelsToBuffer(USHORT x_start, USHORT width, UBYTE colour, BPP bpp, UBYTE *p_line_buf)
{
    UBYTE *lb;
    SHORT xx; 
    SHORT byte_pos; 
    UBYTE multi_colour;
    
    if(width == 0) 
    {
        return;
    }
    
    switch (bpp)
    {
    case BPP2:
        colour &= 0x03;
        lb = &(p_line_buf[x_start/4]);
        multi_colour = (UBYTE)((colour << 6) | (colour << 4) | (colour << 2) | (colour));
        xx = width;
        byte_pos = x_start % 4; /* where about in byte pixel is to go */
        
        while (byte_pos && xx) 
        {
            if (byte_pos == 1)
            {
                *lb = (UBYTE)((*lb & 0xCF) | (colour << 4));
            }
            else if (byte_pos == 2)
            {
                *lb = (UBYTE)((*lb & 0xF3) | (colour << 2));
            }
            else /*if (byte_pos == 3)*/
            {
                *lb = (UBYTE)((*lb & 0xFC) | (colour));
            }
            xx--;
            byte_pos++;
            if (byte_pos >3) /* the next pixel needs to go into the next byte of line buffer */
            {
                byte_pos = 0;
                lb++;                  
            }
        }     
        
        while(xx >= 4)
        {
            *(lb++) = multi_colour;
            xx -= 4;
        }
        while (xx) 
        {
            if (byte_pos == 0)
            {
                *lb = (UBYTE)((*lb & 0x3F) | (colour << 6));
            }
            else if (byte_pos == 1)
            {
                *lb = (UBYTE)((*lb & 0xCF) | (colour << 4));
            }
            else if (byte_pos == 2)
            {
                *lb = (UBYTE)((*lb & 0xF3) | (colour << 2));
            }
            else /*if (byte_pos == 3)*/
            {
                *lb = (UBYTE)((*lb & 0xFC) | (colour));
            }
            xx--;
            byte_pos++;
            byte_pos = byte_pos % 4;
        }
        break;
        
    case BPP4:
        lb = &(p_line_buf[x_start/2]);
        multi_colour = (UBYTE)((colour << 4) | (colour & 0x0F));
        xx = width;
        if(x_start & 1)
        {
            *lb = (UBYTE)((*lb & 0xF0) | (colour & 0x0F));
            lb++;
            xx--;
        }
        while(xx >= 2)
        {
            *(lb++) = multi_colour;
            xx-=2;
        }
        if(xx && (xx > 0))
        {
            *lb = (UBYTE)((*lb & 0x0F) | (colour << 4));
        }
        break;
        
#ifndef HDI2
    case BPP8:
        lb = &(p_line_buf[x_start]);
        xx = width;
        while(xx)
        {
            *(lb++) = colour;
            xx--;
        }
        break;
#endif
    default:
        break;
    }
}

/*****************************************************************************
Function:      (API) Rgb2Yuv
Description:   
Parameters:   
Returns:       
 *****************************************************************************/
STATUS APIRgb2Yuv(const OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv)
{
    return(Rgb2Yuv(rgb, yuv));
}

STATUS Rgb2Yuv(const OSDRGBCOLOUR *rgb, OSDYUVCOLOUR *yuv)
{
    LONG r, g, b;
    LONG y, u, v;

    r = rgb->r;
    g = rgb->g;
    b = rgb->b;

    y = ((76*r) + (150*g) + (29*b)) >> 8;

    v = 185 * (r - y);
    u = 144 * (b - y);

    yuv->y = (UBYTE) y;
    yuv->u = (UBYTE) ((u+32768) >> 8);
/*    yuv->v = (UBYTE) ((v+32768) >> 8);*/
    v += 32768;
    if (v > 0xFFFF)
       yuv->v = 0xFF;
    else if (v < 0)
       yuv->v = 0;
    else    
      yuv->v = (UBYTE) (v >> 8);

    return(OK);
}

/*****************************************************************************
Function:      (API) Yuv2Rgb
Description:   
Parameters:   
Returns:       
 R = Y + 1.4 V
 G = Y - 0.344 U - 0.713 V
 B = Y + 1.773 U

 Y = 0.299 R + 0.587 G + 0.114 B
 U = 0.564 (B - Y)
 V = 0.713 (R - Y)
 *****************************************************************************/

STATUS APIYuv2Rgb(const OSDYUVCOLOUR *yuv, OSDRGBCOLOUR *rgb)
{
  STATUS status;

  status = Yuv2Rgb((const OSDYUVCOLOUR *)yuv, rgb);

  return (status);
}


STATUS Yuv2Rgb(const OSDYUVCOLOUR *yuv, OSDRGBCOLOUR *rgb)
{
    LONG y, u, v;
    LONG r, g, b;

    y = yuv->y;
    u = yuv->u - 128;
    v = yuv->v - 128;

    r = y + ((358 * v) >> 8);
    g = y - (((88 * u) + (183 * v)) >> 8);
    b = y + ((454 * u) >>8);

    if (r < 0)
    {
      r = 0;
    }
    if (g < 0)
    {
      g = 0;
    }
    if (b < 0)
    {
      b = 0;
    }
    if (r > 0xff)
    {
      r = 0xff;
    }
    if (g > 0xff)
    {
      g = 0xff;
    }
    if (b > 0xff)
    {
      b = 0xff;
    }

    rgb->r = (UBYTE)r;
    rgb->g = (UBYTE)g;
    rgb->b = (UBYTE)b;

    rgb->transp = yuv->transp;
    return (OK);
}

/*****************************************************************************
Function:      NearestColourRgb
Description:   Returns the nearest colour in the RGB palette passed in to the 
               RGB colour passed in
               
Parameters:   
               rgb - RGB colour to match
               rgb_palette - osd palette
               cols - number of colours in osd palette
               exclude - palette entry to exclude (for example because it's a transparent colour)

Returns:       Nearest colour in palette
 *****************************************************************************/
UBYTE NearestColourRgb(OSDRGBCOLOUR *rgb, OSDRGBCOLOUR *rgb_palette, USHORT cols, USHORT exclude)
{
    UBYTE closest = 0;  /* closet colour in palette */
    ULONG min_diff = 0xFFFFFFFF; /* minimum colour difference found */
    ULONG diff;    /*  colour diference found */
    USHORT loop;
    
    for (loop = 0; loop < cols; loop++)
    {
        if (loop != exclude)
        {
            if ((rgb->r == rgb_palette[loop].r)
                && (rgb->g == rgb_palette[loop].g)
                && (rgb->b == rgb_palette[loop].b))
            {
                /* found exact match - no need to look further! */
                closest = (UBYTE)loop;
                break; /* out of the for loop */
            }
            diff  = (rgb->r - rgb_palette[loop].r) * (rgb->r - rgb_palette[loop].r);
            diff += (rgb->g - rgb_palette[loop].g) * (rgb->g - rgb_palette[loop].g);
            diff += (rgb->b - rgb_palette[loop].b) * (rgb->b - rgb_palette[loop].b);
            if (diff < min_diff)
            {
                min_diff = diff;
                closest = (UBYTE)loop;
            }
        }
    }
    return (closest);
}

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
            Yuv2Rgb(&(yuv_palette[loop]), &rgb_pal_colour);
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

STATUS APIClearArea(TAG area_tag, UBYTE bg_colour)
{
    /* Pass it onto the screen manager */
    return (ClearArea(area_tag, bg_colour));
}

STATUS GuiDrawRow(TAG area_tag, USHORT x, USHORT y, UBYTE *l_buf, USHORT width)
{
    BPP bpp;
    TAG hw_area_tag;
    STATUS retstate = OK; /* return value of routine */

    if(GetAreaBitsPerPixel(area_tag, &bpp) != OK)
    {
        retstate = ERROR;
    }
    else
    {
        if(GetAreaHardwareTag(area_tag, &hw_area_tag) != OK)
        {
            retstate = ERROR;
        }
        else
        {
            if (HDIDrawOSDRow(hw_area_tag, x, y, l_buf, width) != OK)
            {
                retstate = ERROR;
            }
        }
    }

    return(retstate);
}

#ifdef BUILD_2BPP_DRAWING
static void ColourByte(UBYTE colour, UBYTE *colour_b)
{
    switch(colour&0x03)  /* modify index to bitmask */
    {
        case 0:
            *colour_b = 0x00;
            break;
        case 1:
            *colour_b = 0x55;
            break;
        case 2:
            *colour_b = 0xAA;
            break;
        case 3:
            *colour_b = 0xFF;
            break;

        default:
            break;
    }
}
#endif

#ifdef TWOFIVESIX_COLOURS_USED
static STATUS DrawLine256Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
{
    if(x1 == x2) return(DrawVLine256Colour(hw_area_tag, x1, y1, y2, colour, style));

    if(y1 == y2) return(DrawHLine256Colour(hw_area_tag, x1, y1, x2, colour, style));

    /* draw diagonal line */
    return(ERROR);  /* not supported */
}

static STATUS DrawVLine256Colour(TAG hw_area_tag, USHORT x, USHORT y1, USHORT y2, UBYTE colour, const LINE_FORMAT *style)
{
    UBYTE *lb;
    USHORT xx;

    lb = line_buf;

    if(style->ls != LINE_NORM) return(ERROR);

    AccessLineBuf();

    xx = style->line_width;

    while (xx != 0)
    {
      *(lb++) = colour;
      xx--;
    }
   
    DrawMultiRow(hw_area_tag, x, y1, style->line_width, (USHORT)(y2-y1), line_buf);
    ReleaseLineBuf();
    return(OK);
}

static STATUS DrawHLine256Colour(TAG hw_area_tag, USHORT x1, USHORT y, USHORT x2, UBYTE colour, const LINE_FORMAT *style)
{
    UBYTE *lb;
    int xx;

    lb = line_buf;

    if(style->ls != LINE_NORM) return(ERROR);

    AccessLineBuf();

    xx = x2-x1;

    while(xx)
    {
        *(lb++) = colour;
        xx--;
    }

    DrawMultiRow(hw_area_tag, x1, y, (USHORT)(x2-x1), style->line_width, line_buf);
    ReleaseLineBuf();
    return(OK);
}

static STATUS DrawRectangle256Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, UBYTE colour)
{
    UBYTE *lb;
    int xloop; 

    AccessLineBuf();

    lb = line_buf;
    xloop = x2-x1;

    while(xloop > 0)
    {
        *(lb++) = colour;
        xloop--;
    }

    DrawMultiRow(hw_area_tag, x1, y1, (USHORT)(x2-x1), (USHORT)(y2-y1), line_buf);
    ReleaseLineBuf();
    return(OK);
}

static STATUS DrawBorder256Colour(TAG hw_area_tag, USHORT x1, USHORT y1, USHORT x2, USHORT y2, const OSDOBJFORMAT *format)
{
    UBYTE colour1, colour2, fill_colour;
    USHORT bw;
    LINE_FORMAT style;

    /* verify area is valid */
    /* verify x,y dimensions are within area */

    /* deal with very narrow objects */

    fill_colour = format->fill_colour;
    colour1 = format->border_colour1;
    colour2 = format->border_colour2;
    bw = format->border_width;

    style.ls = LINE_NORM;
    style.line_width = bw;

    switch(format->border)
    {
        case BDR_NONE:
            break;

        case BDR_BACK_GND:
            DrawRectangle256Colour(hw_area_tag, x1, x2, y1, y2, fill_colour);
            break;

        case BDR_OUTLN1:
            DrawHLine256Colour(hw_area_tag, x1, y1, x2, colour1, &style);
            DrawLRBars256Colour(hw_area_tag, x1, x2, (USHORT)(y1+bw), (USHORT)(y2-bw), bw, colour1, fill_colour, colour1);
            DrawHLine256Colour(hw_area_tag, x1, (USHORT)(y2-bw), x2, colour1, &style);
            break;

        case BDR_DROP_SDW1:
            DrawChamfer256Colour(hw_area_tag, x1, x2, y1, (USHORT)(y1+bw), 0, +1, colour1, colour2);
            DrawLRBars256Colour(hw_area_tag, x1, x2, (USHORT)(y1+bw), (USHORT)(y2-bw), bw, colour1, fill_colour, colour2);
            DrawChamfer256Colour(hw_area_tag, x1, x2, (USHORT)(y2-bw), y2, (USHORT)(x2-x1-bw), +1, colour1, colour2);
            break;

        case BDR_DROP_SDW2:
            DrawChamfer256Colour(hw_area_tag, x1, x2, y1, (USHORT)(y1+bw), (USHORT)(x2-x1), -1, colour1, colour2);
            DrawLRBars256Colour(hw_area_tag, x1, x2, (USHORT)(y1+bw), (USHORT)(y2-bw), bw, colour1, fill_colour, colour2);
            DrawChamfer256Colour(hw_area_tag, x1, x2, (USHORT)(y2-bw), y2, bw, -1, colour1, colour2);
            break;

        case BDR_TOP_BTM_LINE:
            DrawHLine256Colour(hw_area_tag, x1, y1, x2, colour1, &style);
            DrawRectangle256Colour(hw_area_tag, x1, x2, (USHORT)(y1+bw), (USHORT)(y2-bw), fill_colour);
            DrawHLine256Colour(hw_area_tag, x1, (USHORT)(y2-bw), x2, colour2, &style);
            break;

        case BDR_LFT_RGT_LINE:
            DrawLRBars256Colour(hw_area_tag, x1, x2, y1, y2, bw, colour1, fill_colour, colour2);
            break;

        default:
            return(ERROR);
            break;
    }
    return(OK);
}


static STATUS DrawChamfer256Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bw, SHORT step, UBYTE colour1, UBYTE colour2)
{
    UBYTE *lb;
    USHORT x, y;

    AccessLineBuf();

    for(y = y1; y < y2; y++)
    {
        lb = line_buf;
        for(x = x1; x < x1+bw; x++)
        {
            *lb = colour1;
            lb++;
        }
        for( ; x < x2; x++)
        {
            *lb = colour2;
            lb++;
        }
        (void) HDIDrawOSDRow(hw_area_tag, x1, y, line_buf, (USHORT)(x2-x1));
        bw += step;
    }
    ReleaseLineBuf();
    return(OK);
}

static STATUS DrawLRBars256Colour(TAG hw_area_tag, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT bar_width, UBYTE colour1, UBYTE colour2, UBYTE colour3)
{
    UBYTE *lb;
    USHORT x;

    lb = line_buf;

    AccessLineBuf();

    for(x = x1; x < x1+bar_width; x++)
    {
        *lb = colour1;
        lb++;
    }
    for( ; x < x2-bar_width; x++)
    {
        *lb = colour2;
        lb++;
    }
    for( ; x < x2; x++)
    {
        *lb = colour3;
        lb++;
    }
    DrawMultiRow(hw_area_tag, x1, y1, (USHORT)(x2-x1), (USHORT)(y2-y1), line_buf);
    ReleaseLineBuf();
    return(OK);
}


#endif /*TWOFIVESIX_COLOURS_USED*/

