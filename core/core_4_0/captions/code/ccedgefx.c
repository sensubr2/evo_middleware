/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC Edge FX
*  File Name           :    ccedgefx.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Tue 24 May 2005
*
*  Description         :    Closed Captioning Edge FX Support
*                      :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.8  $$Author:   charreta  $$Date:   Feb 23 2007 16:04:16  $
*
******************************************************************************/

#include <string.h>
#include <stdio.h>
#include "type.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apigui.h"
#include "apicc.h"
#include "cctypes.h"
#include "gfxwrap.h"
#include "ccstate.h"
#include "ccfont.h"
#include "ccpalett.h"
#include "ccedgefx.h"
#include "ccdebug.h"
#include "guiheap.h"

#include <stdarg.h>
#include "coredbg.h"

/************************
 *
 *   Defines/Macros
 *
 ************************/

/* Pixel diagonal distance from foreground to shadow */
#define SHADOW_DISTANCE             1

/* Distance from foreground to outside of Edge effect */
#define RAISED_DEPRESSED_DISTANCE   2

/* Maximum gradient value in a pixmap. */
#define  GRAD_MAX   4   /* must be >= 4 */
#define  MAGNITUDE  4   /* used in raised/depressed FX */


 /************************
 *
 *   Typedefs
 *
 ************************/

typedef struct cc_growing_buf
{
    size_t buf_size;
    UBYTE *buf;

} CC_GROWING_BUF;

 /************************
 *
 *   Statics
 *
 ************************/

/* Re-usable edge data buffer */
static CC_GROWING_BUF f_edge_buf = { 0, 0 };
static CC_GROWING_BUF f_edge_line_buf = { 0, 0 };

static UBYTE *f_edgeValidateBufferSize(CC_GROWING_BUF *buf, size_t min_size);



/****************************************************************************
 *
 *  Function Name : ccEdgeGetExtraDimensions
 *  Description   : Modifies the given dimensions to cater for the
 *                  pen style's edge effect.
 *
 *  Arguments In  : pen_style   Pointer to the pen style to use.
 *                  left        Left offset from the origin.
 *                  top         Top offset above the text baseline/origin.
 *                              Positive is above the baseline.
 *                  width       Width of the box.
 *                  height      Height of the box.
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
void ccEdgeGetExtraDimensions(CC_PEN_STYLE *pen_style, 
                                 int *left, int *top, 
                                 int *width, int *height)
{
    switch (pen_style->EdgeType)
    {
    default:
    case eNone:
        break;
        
    case eRaised:
    case eDepressed:
        *left -= RAISED_DEPRESSED_DISTANCE + 1;
        *top += RAISED_DEPRESSED_DISTANCE + 1;
        *width += RAISED_DEPRESSED_DISTANCE * 2 + 2;
        *height += RAISED_DEPRESSED_DISTANCE * 2 + 2;
        break;

    case eUniform:
        *left -= 1;
        *top += 1;
        *width += 2;
        *height += 2;
        break;

    case eLeftDropShadow:
        *left -= SHADOW_DISTANCE;
        *width += SHADOW_DISTANCE;
        *height += SHADOW_DISTANCE;
        break;

    case eRightDropShadow:
        *width += SHADOW_DISTANCE;
        *height += SHADOW_DISTANCE;
        break;
    }
}

#if 0
/****************************************************************************
 *
 *  Function Name : ccEdgeProcessEdgeFX
 *  Description   : Processes the edge effects for the given glyph using
 *                  the pen style's edge effect settings.
 *
 *  Arguments In  : pen_style   Pointer to the pen style to use.
 *                  glyph       Pointer to the glyph to process.
 *                   
 *  Modifies      : 
 *  Returns       : 
 *    
 ******************************************************************************/
void ccEdgeProcessEdgeFX(CC_PEN_STYLE *pen_style, CC_GLYPH_BITMAP *glyph)
{
    ULONG x, y;
    UBYTE *p, *e;

    if ((pen_style != 0) && (glyph != 0) && (glyph->data != 0))
    {
        switch (pen_style->EdgeType)
        {
        default:
        case eNone:
            break;


        case eUniform:
            if (f_edgeValidateBufferSize(&f_edge_buf, (size_t)(glyph->width * glyph->height)) != 0)
            {
                CC_COLOR edge_color = g_ccPaletteMappingTable[pen_style->EdgeColor];

                /* Copy the glyph over */
                (void)memcpy(f_edge_buf.buf, glyph->data, (size_t)(glyph->width * glyph->height));

                p = glyph->data + glyph->width;
                e = f_edge_buf.buf + glyph->width;
                for (y = 1; y + 1 < glyph->height; y++)
                {
                    for (x = 1; x + 1 < glyph->width; x++)
                    {
                        if (p[x] != 0xFF)
                        {
                            if (p[x - 1] == 0xFF)
                            {
                                e[x - 1] = edge_color;
                            }
                            if (p[x + 1] == 0xFF)
                            {
                                e[x + 1] = edge_color;
                            }
                            if (p[x - 1 - glyph->width] == 0xFF)
                            {
                                e[x - 1 - glyph->width] = edge_color;
                            }
                            if (p[x - glyph->width] == 0xFF)
                            {
                                e[x - glyph->width] = edge_color;
                            }
                            if (p[x + 1 - glyph->width] == 0xFF)
                            {
                                e[x + 1 - glyph->width] = edge_color;
                            }
                            if (p[x - 1 + glyph->width] == 0xFF)
                            {
                                e[x - 1 + glyph->width] = edge_color;
                            }
                            if (p[x + glyph->width] == 0xFF)
                            {
                                e[x + glyph->width] = edge_color;
                            }
                            if (p[x + 1 + glyph->width] == 0xFF)
                            {
                                e[x + 1 + glyph->width] = edge_color;
                            }
                        }
                    }
                    p += glyph->width;
                    e += glyph->width;
                }

                glyph->data = f_edge_buf.buf;
            }
            break;


        case eLeftDropShadow:
        case eRightDropShadow:
            if (f_edgeValidateBufferSize(&f_edge_buf, (size_t)(glyph->width * glyph->height)) != 0)
            {
                CC_COLOR edge_color = g_ccPaletteMappingTable[pen_style->EdgeColor];
                ULONG shadow_offset, x_start, x_end;

                if (pen_style->EdgeType == eLeftDropShadow)
                {
                    shadow_offset = (glyph->width - 1) * SHADOW_DISTANCE;
                    x_start = 1;
                    x_end = glyph->width - 1;
                }
                else
                {
                    shadow_offset = (glyph->width + 1) * SHADOW_DISTANCE;
                    x_start = 0;
                    x_end = glyph->width - 2;
                }

                /* Copy the glyph over */
                (void)memcpy(f_edge_buf.buf, glyph->data, (size_t)(glyph->width * glyph->height));

                p = glyph->data;
                e = f_edge_buf.buf;
                for (y = 0; y + SHADOW_DISTANCE < glyph->height; y++)
                {
                    for (x = x_start; x <= x_end; x++)
                    {
                        if (p[x] != 0xFF)
                        {
                            if (p[x + shadow_offset] == 0xFF)
                            {
                                e[x + shadow_offset] = edge_color;
                            }
                        }
                    }
                    p += glyph->width;
                    e += glyph->width;
                }

                glyph->data = f_edge_buf.buf;
            }
            break;

        
        case eRaised:
        case eDepressed:
#define  DO_PIX(p,v)    if ( *(p) < (v) ) *(p) = (unsigned char)(v)
            if (f_edgeValidateBufferSize(&f_edge_buf,(size_t)( glyph->width * glyph->height)) != 0)
            {
                CC_COLOR edge_color = g_ccPaletteMappingTable[pen_style->EdgeColor];
                static const f_pattern[5][5] =
                {
                    {  0,  1,  1,  1,  0 },
                    {  1,  2,  3,  2,  1 },
                    {  1,  3,  0,  3,  1 },
                    {  1,  2,  3,  2,  1 },
                    {  0,  1,  1,  1,  0 }
                };
                ULONG w;
                ULONG pitch  = glyph->width;
                ULONG pitch2 = 2*pitch;
                UBYTE *line, *line_edge;
                CC_COLOR grad_colors[3 + MAGNITUDE * 2];

                /* Reset the buffer to 0 */
                (void)memset(f_edge_buf.buf, 0, (size_t)(glyph->width * glyph->height));


                /*******************************/
                /* Step 1: Create gradient map */
                line = glyph->data + (pitch * RAISED_DEPRESSED_DISTANCE);
                line_edge = f_edge_buf.buf + (pitch * RAISED_DEPRESSED_DISTANCE);
                for (y = RAISED_DEPRESSED_DISTANCE; y + RAISED_DEPRESSED_DISTANCE < glyph->height; y++)
                {
                    p = line + RAISED_DEPRESSED_DISTANCE;
                    line += pitch;
                    e = line_edge + RAISED_DEPRESSED_DISTANCE;
                    line_edge += pitch;
                    for (x = RAISED_DEPRESSED_DISTANCE; x + RAISED_DEPRESSED_DISTANCE < pitch; x++, p++, e++)
                    {
                        if (*p != 0xFF)
                        {
                            *e = GRAD_MAX;    /* Foreground pixel colour */

                            w = 1;

                            while ( (w + x + RAISED_DEPRESSED_DISTANCE < pitch) 
                                && (p[w] != 0xFF) )
                            {
                                e[w] = GRAD_MAX;
                                w++;
                            }

                            x += w;

                            /* Left edges */
                            DO_PIX( e-2-pitch2, f_pattern[0][0] );
                            DO_PIX( e-1-pitch2, f_pattern[0][1] );
                            DO_PIX( e-2-pitch,  f_pattern[1][0] );
                            DO_PIX( e-1-pitch,  f_pattern[1][1] );
                            DO_PIX( e-2,        f_pattern[2][0] );
                            DO_PIX( e-1,        f_pattern[2][1] );
                            DO_PIX( e-2+pitch,  f_pattern[3][0] );
                            DO_PIX( e-1+pitch,  f_pattern[3][1] );
                            DO_PIX( e-2+pitch2, f_pattern[4][0] );
                            DO_PIX( e-1+pitch2, f_pattern[4][1] );

                            /* Horizontal section */
                            for ( ; w > 0; w--, e++, p++ )
                            {
                                DO_PIX( e-pitch2, f_pattern[0][2] );
                                DO_PIX( e-pitch,  f_pattern[1][2] );
                                DO_PIX( e+pitch,  f_pattern[3][2] );
                                DO_PIX( e+pitch2, f_pattern[4][2] );
                            }
                            e--;
                            p--;

                            /* Right edges */
                            DO_PIX( e+1-pitch2, f_pattern[0][3] );
                            DO_PIX( e+2-pitch2, f_pattern[0][4] );
                            DO_PIX( e+1-pitch,  f_pattern[1][3] );
                            DO_PIX( e+2-pitch,  f_pattern[1][4] );
                            DO_PIX( e+1,        f_pattern[2][3] );
                            DO_PIX( e+2,        f_pattern[2][4] );
                            DO_PIX( e+1+pitch,  f_pattern[3][3] );
                            DO_PIX( e+2+pitch,  f_pattern[3][4] );
                            DO_PIX( e+1+pitch2, f_pattern[4][3] );
                            DO_PIX( e+2+pitch2, f_pattern[4][4] );

                            e++;
                            p++;
                        }
                    }
                }
#undef DO_PIX


                /*********************************************/
                /* Step 2: Set the gradient map colour table */
                {
                    int edge_r = CC_GET_R(pen_style->EdgeColor);
                    int edge_g = CC_GET_G(pen_style->EdgeColor);
                    int edge_b = CC_GET_B(pen_style->EdgeColor);
                    int edge_o = CC_GET_O(pen_style->EdgeColor);
                    int cand_r;
                    int cand_g;
                    int cand_b;
                    int diff_r = 0x03 - edge_r;
                    int diff_g = 0x03 - edge_g;
                    int diff_b = 0x03 - edge_b;
                    int nn;
                    
                    grad_colors[0] = 0xFF;      /* Transparent background */
                    grad_colors[1] = g_ccPaletteMappingTable[pen_style->FgColor];
                    grad_colors[2 + MAGNITUDE] = edge_color;      

                    for ( nn = 0; nn < MAGNITUDE; nn++ )
                    {
                        /* Fade to black */
                        cand_r = (edge_r * (MAGNITUDE - nn)) / (MAGNITUDE + 1);
                        cand_g = (edge_g * (MAGNITUDE - nn)) / (MAGNITUDE + 1);
                        cand_b = (edge_b * (MAGNITUDE - nn)) / (MAGNITUDE + 1);
                        grad_colors[2+nn] = g_ccPaletteMappingTable[CC_MAKE_COLOR(cand_r, cand_g, cand_b, edge_o)];
                        
                        /* Fade to white */
                        cand_r = edge_r + (diff_r * nn) / (MAGNITUDE + 1);
                        cand_g = edge_g + (diff_g * nn) / (MAGNITUDE + 1);
                        cand_b = edge_b + (diff_b * nn) / (MAGNITUDE + 1);
                        grad_colors[2+MAGNITUDE+1+nn] = g_ccPaletteMappingTable[CC_MAKE_COLOR(cand_r, cand_g, cand_b, edge_o)];
                    }
                }


                {
                    unsigned char*  line_ptr= f_edge_buf.buf + pitch + 1;
                    ULONG           width   = pitch - 2;
                    ULONG           h       = glyph->height - 2;
                    unsigned char*  line1;
                    unsigned char*  line2;
                    int reverse = (pen_style->EdgeType == eDepressed);

                    /* Ensure the double line buffer is big enough */
                    if (f_edgeValidateBufferSize(&f_edge_line_buf, (size_t)(2 * width)))
                    {
                        (void)memset( f_edge_line_buf.buf, 0, (size_t)(2*width));
                    
                        line1 = f_edge_line_buf.buf;
                        line2 = f_edge_line_buf.buf + width;
                    
                        for ( ; h > 0; h--, line_ptr += pitch )
                        {
                            ULONG xx;
                            UBYTE prev = 0;
                        
                            for ( xx = 0; xx < width; xx++ )
                            {
                                UBYTE c = line_ptr[xx];
                            
                                if ( c == GRAD_MAX )
                                {
                                    line2[xx] = 1; /* index of foreground color */
                                }
                                else if ( c == 0 )
                                {
                                    line2[xx] = 0; /* index of background color */
                                }
                                else
                                {
                                    int  v;
                                
                                    v  = 2 * (line_ptr[xx+1]     - prev)     + line_ptr[xx + pitch + 1];
                                    v += 2 * (line_ptr[xx+pitch] - line1[xx]) + line1[xx - 1];
                                    v  = (v * MAGNITUDE) / (3 * GRAD_MAX);
                                
                                    if ( v < -MAGNITUDE )
                                        v = -MAGNITUDE;
                                    else if ( v > MAGNITUDE )
                                        v = MAGNITUDE;
                                
                                    if ( reverse )
                                        v = -v;
                                
                                    line2[xx] = (UBYTE)((2 + MAGNITUDE) + v);
                                    if (line2[xx] == 1)
                                    {
                                        xx = xx; /* ?????? */
                                    }
                                }
                            
                                prev = c;
                            }
                        
                            /* write the current line into line1, and line2 into the current line
                            */
                            (void)memcpy( line1,    line_ptr, (size_t)width );
                            (void)memcpy( line_ptr, line2, (size_t)width );
                        }
                    }
                    else
                    {
                        break; /* Buffer alloc error */
                    }
                }
                

                /*********************************************/
                /* Step 3: Convert gradient map into colours */
                line_edge = f_edge_buf.buf;
                for (y = 0; y < glyph->height; y++)
                {
                    e = line_edge;
                    line_edge += pitch;
                    for (x = 0; x < pitch; x++, e++)
                    {
                        *e = grad_colors[*e];
                    }
                }


                glyph->data = f_edge_buf.buf;
            }
            break;
        }
    }
}
#endif

/*****************************************************************************/
UBYTE *f_edgeValidateBufferSize(CC_GROWING_BUF *buf, size_t min_size)
{
    if (buf->buf_size < min_size)
    {
        buf->buf_size = min_size;
        if (buf->buf == 0)
        {
            buf->buf = (UBYTE*)GUIMalloc(buf->buf_size);
        }
        else
        {
            buf->buf = (UBYTE*)GUIRealloc(buf->buf, buf->buf_size);
        }
        CC_DBG((MW_LOG_DEBUG, __FILE__, "f_edgeValidateBufferSize", __LINE__,
                "allocated buf as %d bytes", buf->buf_size));
    }

    return buf->buf;
}


/*****************************************************************************/
