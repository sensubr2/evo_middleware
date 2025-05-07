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
*  $Revision:   1.2  $$Author:   muralis  $$Date:   Sep 23 2004 10:15:12  $
*
******************************************************************************/

#include "type.h" 
#include "apitype.h"
#include "apigui.h"

#include "guicfg.h"
#include "osdobj.h"
#include "guipool.h"
#include "gui.h"

#include "scrnman.h"

#include "hditype.h"
#include "hdiosd.h"

static STATUS DrawHScroll16Colour(TAG hw_area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale);
static STATUS DrawHProg16Colour(TAG hw_area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale);
static STATUS DrawVScroll16Colour(TAG hw_area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale);
static STATUS DrawVProg16Colour(TAG hw_area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale);

#ifdef TWOFIVESIX_COLOURS_USED
static STATUS DrawHScroll256Colour(TAG hw_area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale);
static STATUS DrawHProg256Colour(TAG hw_area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale);
static STATUS DrawVScroll256Colour(TAG hw_area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale);
static STATUS DrawVProg256Colour(TAG hw_area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale);
#endif

STATUS DrawScale4Colour(OSDOBJ *scale_obj, UBYTE colour1, UBYTE colour2, enum LIN_SCL pattern, USHORT period, USHORT act, USHORT inact, USHORT scale)
{
    return(ERROR);
}
/***********************************************************************************************
 *
 * Function Name:   DrawScale16Colour
 * Description:     Controls the drawing of  a 16 colour scale by firstly finding the edges
 *                  of the scale, taking into account the objects borders. It then uses a 
 *                  mask to ensure the validity of the colours being used , and finally calls
 *                  the relevant display function depending on the scale pattern being used.
 *      
 *
 * Parameters:            
 *      scale_obj   : The scale object to be drawn
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      pattern     : type of scale to be drawn (vertical, horizontal, scroll or progress)
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 * Changes:
 * Returns:                                    
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
STATUS DrawScale16Colour(OSDOBJ *scale_obj, UBYTE colour1, UBYTE colour2, enum LIN_SCL pattern, USHORT period, USHORT act, USHORT inact, USHORT scale)
{
    USHORT x_start, x_stop;
    USHORT y_start, y_stop;
    UBYTE back_colour;

    TAG hw_area;

    if(GetAreaHardwareTag(scale_obj->area, &hw_area) != OK) return(ERROR);

    x_start = scale_obj->x + scale_obj->format->border_width;
    x_stop  = scale_obj->x + scale_obj->width - scale_obj->format->border_width;

    y_start = scale_obj->y + scale_obj->format->border_width;
    y_stop  = scale_obj->y + scale_obj->height - scale_obj->format->border_width;

    colour1 &= 0x0F; /* ensure only colours 0-15 */
    colour2 &= 0x0F;
    back_colour = scale_obj->format->fill_colour;

    switch(pattern)
    {
        case LIN_SCL_H_SCROLL:
            DrawHScroll16Colour(hw_area, x_start, x_stop, y_start, y_stop, period, act, inact, colour1, colour2, back_colour, scale);
            break;
        case LIN_SCL_H_PROG:
            DrawHProg16Colour(hw_area, x_start, x_stop, y_start, y_stop, period, act, inact, colour1, colour2, back_colour, scale);
            break;
        case LIN_SCL_V_SCROLL:
            DrawVScroll16Colour(hw_area, x_start, x_stop, y_start, y_stop, period, act, inact, colour1, colour2, back_colour, scale);
            break;
        case LIN_SCL_V_PROG:
            DrawVProg16Colour(hw_area, x_start, x_stop, y_start, y_stop, period, act, inact, colour1, colour2, back_colour, scale);
            break;
            
        default:
            break;
    }
    return(OK);
}
/***********************************************************************************************
 *
 * Function Name:   DrawHScroll16Colour
 * Description:     Called by DrawScale16Colour to draw a horizontal scroll bar in 16 colours. 
 *                  After ensuring that the scale will fit in the available width the 
 *                  line_buf is filled with the top row of pixels forming the scale. 
 *                  Firstly the scale is filled with inactive bars up to 1 period from scale,
 *                  the next period is filled with an active bar. If the objects' 
 *                  xstop is greater than 'scale' then the remaining section is filled with 
 *                  inactive bars. Once this line of pixels is completed DrawMultiRow() is 
 *                  called to draw the required number of pixels rows to form the complete 
 *                  scale object.
 *      
 *
 * Parameters:
 *      hw_area     : OSD hardware area tag
 *      x_start     : x co-ordinate pixel start position
 *      x_stop      : x co-ordinate pixel stop position
 *      y_start     : y co-ordinate pixel start position
 *      y_stop      : y co-ordinate pixel stop position
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 * Changes:
 * Returns:
 *      status      : OK
 *
 **********************************************************************************************/
static STATUS DrawHScroll16Colour(TAG hw_area, USHORT x_start, USHORT x_stop, USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale)
{
#ifndef BUILD_H_SCROLL_16C
    return(ERROR);
#else
    BOOLEAN odd_pixel;
    USHORT x; /* y;*/
    UBYTE *lb;
    USHORT w; /* counter through mark or space */

    USHORT bar_active_space_width;
    USHORT bar_inactive_space_width;

    bar_active_space_width    = period - act;
    bar_inactive_space_width  = period - inact;

    AccessLineBuf();

    if(scale > x_stop-x_start) scale = x_stop-x_start;
    odd_pixel = x_start&1;
    lb = line_buf;
    *lb = 0;
    x = 0;
    if(scale >= period)
    {
        while(x <= scale-period) /* draw inactive bars */
        {
            for(w = 0; w < inact; w++)
            {
                if(odd_pixel)
                {
                    *lb |= colour1;
                    lb++;
                    odd_pixel = FALSE;
                }
                else
                {
                    *lb = colour1 << 4;
                    odd_pixel = TRUE;
                }
            }
            for(w = 0; w < bar_inactive_space_width; w++)
            {
                if(odd_pixel)
                {
                    *lb |= back_colour;
                    lb++;
                    odd_pixel = FALSE;
                }
                else
                {
                    *lb = back_colour << 4;
                    odd_pixel = TRUE;
                }
            }
            x += period;
        }
    }
    for(w = 0; w < act; w++) /* draw active bar */
    {
        if(odd_pixel)
        {
            *lb |= colour2;
            lb++;
            odd_pixel = FALSE;
        }
        else
        {
            *lb = colour2 << 4;
            odd_pixel = TRUE;
        }
    }
    for(w = 0; w < bar_active_space_width; w++)
    {
        if(odd_pixel)
        {
            *lb |= back_colour;
            lb++;
            odd_pixel = FALSE;
        }
        else
        {
            *lb = back_colour << 4;
            odd_pixel = TRUE;
        }
    }
    x += period;
    /* this may loop beyond the actual width, but HDI routine will only draw the correct amount */
    while(x < x_stop-x_start) /* draw inactive bars */
    {
        for(w = 0; w < inact; w++)
        {
            if(odd_pixel)
            {
                *lb |= colour1;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = colour1 << 4;
                odd_pixel = TRUE;
            }
        }
        for(w = 0; w < bar_inactive_space_width; w++)
        {
            if(odd_pixel)
            {
                *lb |= back_colour;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = back_colour << 4;
                odd_pixel = TRUE;
            }
        }
        x += period;
    }

    DrawMultiRow(hw_area, x_start, y_start, x_stop-x_start, y_stop-y_start, line_buf);
    ReleaseLineBuf();
    return(OK);
#endif
}
/***********************************************************************************************
 *
 * Function Name:   DrawHProg16Colour
 * Description:     Called by DrawScale16Colour to draw a horizontal progress bar. After 
 *                  ensuring that the scale will fit in the available width the line_buf is 
 *                  filled with the top row of pixels forming the scale. Firstly the left 
 *                  hand part of the progress bar (up to 'scale') is filled with active bars
 *                  and then the rest of the scale (up to x_stop) is filled with inactive 
 *                  bars. DrawMultiRow() is called to draw the required number of pixels 
 *                  rows to form the complete scale object.
 *      
 *
 * Parameters:      
 *      hw_area     : OSD hardware area tag
 *      x_start     : x co-ordinate pixel start position
 *      x_stop      : x co-ordinate pixel stop position
 *      y_start     : y co-ordinate pixel start position
 *      y_stop      : y co-ordinate pixel stop position
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 *
 * Changes:
 * Returns:         
 *      status      : OK
 *
 **********************************************************************************************/
static STATUS DrawHProg16Colour(TAG hw_area, USHORT x_start, USHORT x_stop, USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale)
{
#ifndef BUILD_H_PROG_16C
    return(ERROR);
#else
    BOOLEAN odd_pixel;
    USHORT x; /* y; */
    UBYTE *lb;
    USHORT w; /* counter through mark or space */

    USHORT bar_active_space_width;
    USHORT bar_inactive_space_width;

    bar_active_space_width    = period - act;
    bar_inactive_space_width  = period - inact;

    AccessLineBuf();

    if(scale > x_stop-x_start) scale = x_stop-x_start;
    /* calculate line buffer for all rows */
    odd_pixel = x_start&1;
    lb = line_buf;
    *lb = 0;
    x = 0;
    while(x < scale) /* draw active bars */
    {
        for(w = 0; w < act; w++)
        {
            if(odd_pixel)
            {
                *lb |= colour2;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = colour2 << 4;
                odd_pixel = TRUE;
            }
        }
        for(w = 0; w < bar_active_space_width; w++)
        {
            if(odd_pixel)
            {
                *lb |= back_colour;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = back_colour << 4;
                odd_pixel = TRUE;
            }
        }
        x += period;
    }
    while(x < x_stop-x_start)
    {
        for(w = 0; w < inact; w++)  /* draw inactive bars */
        {
            if(odd_pixel)
            {
                *lb |= colour1;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = colour1 << 4;
                odd_pixel = TRUE;
            }
        }
        for(w = 0; w < bar_inactive_space_width; w++)
        {
            if(odd_pixel)
            {
                *lb |= back_colour;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = back_colour << 4;
                odd_pixel = TRUE;
            }
        }
        x += period;
    }
    DrawMultiRow(hw_area, x_start, y_start, x_stop-x_start, y_stop-y_start, line_buf);
    ReleaseLineBuf();
    return(OK);
#endif
}
/***********************************************************************************************
 *
 * Function Name:   DrawVScrollBar16Colour
 * Description:     This function is called by DrawScale16Colour to draw a Vertical version 
 *                  of the Scroll Bar. Drawing is done in the same way as for horizontal bars 
 *                  except that as only horizontal rows of pixels can be drawn to the OSD 
 *                  the drawing of a vertical bar requires multiple calls to HDIDrawOSDRow().
 *      
 *
 * Parameters:          
 *      hw_area     : OSD hardware area tag
 *      x_start     : x co-ordinate pixel start position
 *      x_stop      : x co-ordinate pixel stop position
 *      y_start     : y co-ordinate pixel start position
 *      y_stop      : y co-ordinate pixel stop position
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 
 *
 * Changes:
 * Returns:         
 *      status      : OK
 **********************************************************************************************/
static STATUS DrawVScroll16Colour(TAG hw_area, USHORT x_start, USHORT x_stop, USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale)
{
#ifndef BUILD_V_SCROLL_16C
    return(ERROR);
#else
    BOOLEAN odd_pixel;
    USHORT x, y;
    UBYTE *lb;
    USHORT w; /* counter through mark or space */

    USHORT bar_active_space_width;
    USHORT bar_inactive_space_width;

    bar_active_space_width    = period - act;
    bar_inactive_space_width  = period - inact;

    AccessLineBuf();

    if(scale >= y_stop-y_start) scale = (y_stop-y_start)-1; /* Draw y = 0 to y_stop-y_start EXCLUSIVE */

    y = 0;

    if(scale >= period)
    {
        while(y <= scale-period)  /* draw inactive bands */
        {
            for(w = 0; w < inact; w++)
            {
                odd_pixel = x_start&1;
                lb = line_buf;
                *lb = 0;
                for(x = x_start; x < x_stop; x++)
                {
                    if(odd_pixel)
                    {
                        *lb |= colour1;
                        lb++;
                        odd_pixel = FALSE;
                    }
                    else
                    {
                        *lb = colour1 << 4;
                        odd_pixel = TRUE;
                    }
                }
                (void) HDIDrawOSDRow(hw_area, x_start, y+y_start, line_buf, x_stop-x_start);
                y++;
                if(y >= y_stop-y_start) break; /* do not allow inactive band to exceed object size */
            }
            for(w = 0; w < bar_inactive_space_width; w++)
            {
                if(y >= y_stop-y_start) break; /* do not allow inactive band to exceed object size */

                odd_pixel = x_start&1;
                lb = line_buf;
                *lb = 0;
                for(x = x_start; x < x_stop; x++)
                {
                    if(odd_pixel)
                    {
                        *lb |= back_colour;
                        lb++;
                        odd_pixel = FALSE;
                    }
                    else
                    {
                        *lb = back_colour << 4;
                        odd_pixel = TRUE;
                    }
                }
                (void) HDIDrawOSDRow(hw_area, x_start, y+y_start, line_buf, x_stop-x_start);
                y++;
            }
        }
    }

    /* -- Draw active band -- */

    for(w = 0; w < act; w++)  
    {
        odd_pixel = x_start&1;
        lb = line_buf;
        *lb = 0;
        for(x = x_start; x < x_stop; x++)
        {
            if(odd_pixel)
            {
                *lb |= colour2;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = colour2 << 4;
                odd_pixel = TRUE;
            }
        }
        (void) HDIDrawOSDRow(hw_area, x_start, y+y_start, line_buf, x_stop-x_start);
        y++;
        if(y >= y_stop-y_start) break; /* do not allow active band to exceed object size */
    }
    for(w = 0; w < bar_active_space_width; w++)
    {
        if(y >= y_stop-y_start) break; /* do not allow inactive band to exceed object size */

        odd_pixel = x_start&1;
        lb = line_buf;
        *lb = 0;
        for(x = x_start; x < x_stop; x++)
        {
            if(odd_pixel)
            {
                *lb |= back_colour;
                lb++;
                odd_pixel = FALSE;
            }
            else
            {
                *lb = back_colour << 4;
                odd_pixel = TRUE;
            }
        }
        (void) HDIDrawOSDRow(hw_area, x_start, y+y_start, line_buf, x_stop-x_start);
        y++;
    }

    while(y < y_stop-y_start)  /* draw inactive bands */
    {
        for(w = 0; w < inact; w++)
        {
            odd_pixel = x_start&1;
            lb = line_buf;
            *lb = 0;
            for(x = x_start; x < x_stop; x++)
            {
                if(odd_pixel)
                {
                    *lb |= colour1;
                    lb++;
                    odd_pixel = FALSE;
                }
                else
                {
                    *lb = colour1 << 4;
                    odd_pixel = TRUE;
                }
            }
            (void) HDIDrawOSDRow(hw_area, x_start, y+y_start, line_buf, x_stop-x_start);
            y++;
            if(y >= y_stop-y_start) break;
        }
        for(w = 0; w < bar_inactive_space_width; w++)
        {
            if(y >= y_stop-y_start) break;

            odd_pixel = x_start&1;
            lb = line_buf;
            *lb = 0;
            for(x = x_start; x < x_stop; x++)
            {
                if(odd_pixel)
                {
                    *lb |= back_colour;
                    lb++;
                    odd_pixel = FALSE;
                }
                else
                {
                    *lb = back_colour << 4;
                    odd_pixel = TRUE;
                }
            }
            (void) HDIDrawOSDRow(hw_area, x_start, y+y_start, line_buf, x_stop-x_start);
            y++;
        }
    }
    ReleaseLineBuf();
    return(OK);
#endif
}
/***********************************************************************************************
 *
 * Function Name:   DrawVProgBar16Colour
 * Description:     This function is called by DrawScale16Colour to draw a Vertical version 
 *                  of the Progress Bar. Drawing is done in the same way as for horizontal bars 
 *                  except that as only horizontal rows of pixels can be drawn to the OSD 
 *                  the drawing of a vertical bar requires multiple calls to HDIDrawOSDRow().
 *      
 *      
 *
 * Parameters:          
 *      hw_area     : OSD hardware area tag
 *      x_start     : x co-ordinate pixel start position
 *      x_stop      : x co-ordinate pixel stop position
 *      y_start     : y co-ordinate pixel start position
 *      y_stop      : y co-ordinate pixel stop position
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 *
 * Changes:
 * Returns:         
 *      status      : OK
 **********************************************************************************************/
static STATUS DrawVProg16Colour(TAG hw_area, USHORT x_start, USHORT x_stop, USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale)
{
#ifndef BUILD_V_PROG_16C
    return(ERROR);
#else
    BOOLEAN odd_pixel;
    USHORT x, y;
    UBYTE *lb;
    USHORT w; /* counter through mark or space */

    USHORT bar_active_space_width;
    USHORT bar_inactive_space_width;

    bar_active_space_width    = period - act;
    bar_inactive_space_width  = period - inact;

    AccessLineBuf();

    if (scale >= y_stop-y_start) scale = (y_stop-y_start)-1; /* Draw between y = 0 to y_stop-y_start exclusive */


    y = 0;

   /* --- Draw active bands --- */

    while(y < scale) /*  was <= this fixes bug at 0% */
    {
        for(w = 0; w < act; w++)
        {    
            odd_pixel = x_start&1;
            lb = line_buf;
            *lb = 0;
            for(x = x_start; x < x_stop; x++)
            {
                if(odd_pixel)
                {
                    *lb |= colour2;
                    lb++;
                    odd_pixel = FALSE;
                }
                else
                {
                    *lb = colour2 << 4;
                    odd_pixel = TRUE;
                }
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;
            if(y >= y_stop-y_start) break; /* boundary reached */
            
        }
        for(w = 0; w < bar_active_space_width; w++)
        {   
            if(y >= y_stop-y_start) break; /* boundary reached */
            
            odd_pixel = x_start&1;
            lb = line_buf;
            *lb = 0;
            for(x = x_start; x < x_stop; x++)
            {
                if(odd_pixel)
                {
                    *lb |= back_colour;
                    lb++;
                    odd_pixel = FALSE;
                }
                else
                {
                    *lb = back_colour << 4;
                    odd_pixel = TRUE;
                }
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;
        }
    }


    /* --- Draw inactive bands --- */

    while(y < y_stop-y_start)  
    {
        for(w = 0; w < inact; w++)
        {
            odd_pixel = x_start&1;
            lb = line_buf;
            *lb = 0;
            for(x = x_start; x < x_stop; x++)
            {
                if(odd_pixel)
                {
                    *lb |= colour1;
                    lb++;
                    odd_pixel = FALSE;
                }
                else
                {
                    *lb = colour1 << 4;
                    odd_pixel = TRUE;
                }
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;
            if(y >= y_stop-y_start) break; /* do not allow inactive band to exceed object size */
        }
        for(w = 0; w < bar_inactive_space_width; w++)
        {  
            if(y >= y_stop-y_start) break; /* limit may have been reached above  */
            odd_pixel = x_start&1;
            lb = line_buf;
            *lb = 0;
            for(x = x_start; x < x_stop; x++)
            {
                if(odd_pixel)
                {
                    *lb |= back_colour;
                    lb++;
                    odd_pixel = FALSE;
                }
                else
                {
                    *lb = back_colour << 4;
                    odd_pixel = TRUE;
                }
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;

        }
    }
    ReleaseLineBuf();
    return(OK);
#endif
}

#ifdef TWOFIVESIX_COLOURS_USED

/***********************************************************************************************
 *
 * Function Name:   DrawScale256Colour
 * Description:     Controls the drawing of  a 16 colour scale by firstly finding the edges
 *                  of the scale, taking into account the objects borders. It then uses a 
 *                  mask to ensure the validity of the colours being used , and finally calls
 *                  the relevant display function depending on the scale pattern being used.
 *      
 *
 * Parameters:            
 *      scale_obj   : The scale object to be drawn
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      pattern     : type of scale to be drawn (vertical, horizontal, scroll or progress)
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 * Changes:
 * Returns:                                    
 *      status      : ERROR, OK
 *
 **********************************************************************************************/
STATUS DrawScale256Colour(OSDOBJ *scale_obj, UBYTE colour1, UBYTE colour2, enum LIN_SCL pattern, USHORT period, USHORT act, USHORT inact, USHORT scale)
{
    USHORT x_start, x_stop;
    USHORT y_start, y_stop;
    UBYTE back_colour;

    TAG hw_area;

    if(GetAreaHardwareTag(scale_obj->area, &hw_area) != OK) return(ERROR);

    x_start = scale_obj->x + scale_obj->format->border_width;
    x_stop  = scale_obj->x + scale_obj->width - scale_obj->format->border_width;

    y_start = scale_obj->y + scale_obj->format->border_width;
    y_stop  = scale_obj->y + scale_obj->height - scale_obj->format->border_width;

    back_colour = scale_obj->format->fill_colour;

    switch(pattern)
    {
        case LIN_SCL_H_SCROLL:
            DrawHScroll256Colour(hw_area, x_start, x_stop, y_start, y_stop, period, act, inact, colour1, colour2, back_colour, scale);
            break;
        case LIN_SCL_H_PROG:
            DrawHProg256Colour(hw_area, x_start, x_stop, y_start, y_stop, period, act, inact, colour1, colour2, back_colour, scale);
            break;
        case LIN_SCL_V_SCROLL:
            DrawVScroll256Colour(hw_area, x_start, x_stop, y_start, y_stop, period, act, inact, colour1, colour2, back_colour, scale);
            break;
        case LIN_SCL_V_PROG:
            DrawVProg256Colour(hw_area, x_start, x_stop, y_start, y_stop, period, act, inact, colour1, colour2, back_colour, scale);
            break;
            
        default:
            break;
    }
    return(OK);
}
/***********************************************************************************************
 *
 * Function Name:   DrawHScroll256Colour
 * Description:     Called by DrawScale256Colour to draw a horizontal scroll bar in 256 colours. 
 *                  After ensuring that the scale will fit in the available width the 
 *                  line_buf is filled with the top row of pixels forming the scale. 
 *                  Firstly the scale is filled with inactive bars up to 1 period from scale,
 *                  the next period is filled with an active bar. If the objects' 
 *                  xstop is greater than 'scale' then the remaining section is filled with 
 *                  inactive bars. Once this line of pixels is completed DrawMultiRow() is 
 *                  called to draw the required number of pixels rows to form the complete 
 *                  scale object.
 *      
 *
 * Parameters:
 *      hw_area     : OSD hardware area tag
 *      x_start     : x co-ordinate pixel start position
 *      x_stop      : x co-ordinate pixel stop position
 *      y_start     : y co-ordinate pixel start position
 *      y_stop      : y co-ordinate pixel stop position
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 * Changes:
 * Returns:
 *      status      : OK
 *
 **********************************************************************************************/
static STATUS DrawHScroll256Colour(TAG hw_area, USHORT x_start, USHORT x_stop, USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale)
{
    USHORT x; /* y;*/
    UBYTE *lb;
    USHORT w; /* counter through mark or space */

    USHORT bar_active_space_width;
    USHORT bar_inactive_space_width;

    bar_active_space_width    = period - act;
    bar_inactive_space_width  = period - inact;

    AccessLineBuf();

    if(scale > x_stop-x_start) scale = x_stop-x_start;
    lb = line_buf;
    x = 0;
    if(scale >= period)
    {
        while(x <= scale-period) /* draw inactive bars */
        {
            for(w = 0; w < inact; w++)
            {
                *lb = colour1;
                lb++;
            }
            for(w = 0; w < bar_inactive_space_width; w++)
            {
                *lb = back_colour;
                lb++;
            }
            x += period;
        }
    }
    for(w = 0; w < act; w++) /* draw active bar */
    {
        *lb = colour2;
        lb++;
    }
    for(w = 0; w < bar_active_space_width; w++)
    {
        *lb = back_colour;
        lb++;
    }
    x += period;
    /* this may loop beyond the actual width, but HDI routine will only draw the correct amount */
    while(x < x_stop-x_start) /* draw inactive bars */
    {
        for(w = 0; w < inact; w++)
        {
            *lb = colour1;
            lb++;
        }
        for(w = 0; w < bar_inactive_space_width; w++)
        {
            *lb = back_colour;
            lb++;
        }
        x += period;
    }

    DrawMultiRow(hw_area, x_start, y_start, (USHORT)(x_stop-x_start), (USHORT)(y_stop-y_start), line_buf);
    ReleaseLineBuf();
    return(OK);
}
/***********************************************************************************************
 *
 * Function Name:   DrawHProg256Colour
 * Description:     Called by DrawScale256Colour to draw a horizontal progress bar. After 
 *                  ensuring that the scale will fit in the available width the line_buf is 
 *                  filled with the top row of pixels forming the scale. Firstly the left 
 *                  hand part of the progress bar (up to 'scale') is filled with active bars
 *                  and then the rest of the scale (up to x_stop) is filled with inactive 
 *                  bars. DrawMultiRow() is called to draw the required number of pixels 
 *                  rows to form the complete scale object.
 *      
 *
 * Parameters:      
 *      hw_area     : OSD hardware area tag
 *      x_start     : x co-ordinate pixel start position
 *      x_stop      : x co-ordinate pixel stop position
 *      y_start     : y co-ordinate pixel start position
 *      y_stop      : y co-ordinate pixel stop position
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 *
 * Changes:
 * Returns:         
 *      status      : OK
 *
 **********************************************************************************************/
static STATUS DrawHProg256Colour(TAG hw_area, USHORT x_start, USHORT x_stop, USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale)
{
    USHORT x; /* y; */
    UBYTE *lb;
    USHORT w; /* counter through mark or space */

    USHORT bar_active_space_width;
    USHORT bar_inactive_space_width;

    bar_active_space_width    = period - act;
    bar_inactive_space_width  = period - inact;

    AccessLineBuf();

    if(scale > x_stop-x_start) scale = x_stop-x_start;
    /* calculate line buffer for all rows */
    lb = line_buf;
    x = 0;
    while(x < scale) /* draw active bars */
    {
        for(w = 0; w < act; w++)
        {
            *lb = colour2;
            lb++;
        }
        for(w = 0; w < bar_active_space_width; w++)
        {
            *lb = back_colour;
            lb++;
        }
        x += period;
    }
    while(x < x_stop-x_start)
    {
        for(w = 0; w < inact; w++)  /* draw inactive bars */
        {
            *lb = colour1;
            lb++;
        }
        for(w = 0; w < bar_inactive_space_width; w++)
        {
            *lb = back_colour;
            lb++;
        }
        x += period;
    }
    DrawMultiRow(hw_area, x_start, y_start, (USHORT)(x_stop-x_start), (USHORT)(y_stop-y_start), line_buf);
    ReleaseLineBuf();
    return(OK);
}
/***********************************************************************************************
 *
 * Function Name:   DrawVScrollBar256Colour
 * Description:     This function is called by DrawScale16Colour to draw a Vertical version 
 *                  of the Scroll Bar. Drawing is done in the same way as for horizontal bars 
 *                  except that as only horizontal rows of pixels can be drawn to the OSD 
 *                  the drawing of a vertical bar requires multiple calls to HDIDrawOSDRow().
 *      
 *
 * Parameters:          
 *      hw_area     : OSD hardware area tag
 *      x_start     : x co-ordinate pixel start position
 *      x_stop      : x co-ordinate pixel stop position
 *      y_start     : y co-ordinate pixel start position
 *      y_stop      : y co-ordinate pixel stop position
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 
 *
 * Changes:
 * Returns:         
 *      status      : OK
 **********************************************************************************************/
static STATUS DrawVScroll256Colour(TAG hw_area, USHORT x_start, USHORT x_stop, USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale)
{
    USHORT x, y;
    UBYTE *lb;
    USHORT w; /* counter through mark or space */

    USHORT bar_active_space_width;
    USHORT bar_inactive_space_width;

    bar_active_space_width    = period - act;
    bar_inactive_space_width  = period - inact;

    AccessLineBuf();

    if(scale >= y_stop-y_start) scale = (y_stop-y_start)-1; /* Draw y = 0 to y_stop-y_start EXCLUSIVE */

    y = 0;

    if(scale >= period)
    {
        while(y <= scale-period)  /* draw inactive bands */
        {
            for(w = 0; w < inact; w++)
            {
                lb = line_buf;
                for(x = x_start; x < x_stop; x++)
                {
                    *lb = colour1;
                    lb++;
                }
                (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
                y++;
                if(y >= y_stop-y_start) break; /* do not allow inactive band to exceed object size */
            }
            for(w = 0; w < bar_inactive_space_width; w++)
            {
                if(y >= y_stop-y_start) break; /* do not allow inactive band to exceed object size */

                lb = line_buf;
                for(x = x_start; x < x_stop; x++)
                {
                    *lb = back_colour;
                    lb++;
                }
                (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
                y++;
            }
        }
    }

    /* -- Draw active band -- */

    for(w = 0; w < act; w++)  
    {
        lb = line_buf;
        for(x = x_start; x < x_stop; x++)
        {
            *lb = colour2;
            lb++;
        }
        (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
        y++;
        if(y >= y_stop-y_start) break; /* do not allow active band to exceed object size */
    }
    for(w = 0; w < bar_active_space_width; w++)
    {
        if(y >= y_stop-y_start) break; /* do not allow inactive band to exceed object size */

        lb = line_buf;
        for(x = x_start; x < x_stop; x++)
        {
            *lb = back_colour;
            lb++;
        }
        (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
        y++;
    }

    while(y < y_stop-y_start)  /* draw inactive bands */
    {
        for(w = 0; w < inact; w++)
        {
            lb = line_buf;
            for(x = x_start; x < x_stop; x++)
            {
                *lb = colour1;
                lb++;
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;
            if(y >= y_stop-y_start) break;
        }
        for(w = 0; w < bar_inactive_space_width; w++)
        {
            if(y >= y_stop-y_start) break;

            lb = line_buf;
            for(x = x_start; x < x_stop; x++)
            {
                *lb = back_colour;
                lb++;
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;
        }
    }
    ReleaseLineBuf();
    return(OK);
}
/***********************************************************************************************
 *
 * Function Name:   DrawVProgBar256Colour
 * Description:     This function is called by DrawScale16Colour to draw a Vertical version 
 *                  of the Progress Bar. Drawing is done in the same way as for horizontal bars 
 *                  except that as only horizontal rows of pixels can be drawn to the OSD 
 *                  the drawing of a vertical bar requires multiple calls to HDIDrawOSDRow().
 *      
 *      
 *
 * Parameters:          
 *      hw_area     : OSD hardware area tag
 *      x_start     : x co-ordinate pixel start position
 *      x_stop      : x co-ordinate pixel stop position
 *      y_start     : y co-ordinate pixel start position
 *      y_stop      : y co-ordinate pixel stop position
 *      colour1     : colour 1
 *      colour2     : colour 2
 *      period      : length between each section of scale
 *      act         : width of active parts
 *      inact       : width of inactive parts
 *      scale       : current position of scale
 *
 *
 * Changes:
 * Returns:         
 *      status      : OK
 **********************************************************************************************/
static STATUS DrawVProg256Colour(TAG hw_area, USHORT x_start, USHORT x_stop, USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, UBYTE colour1, UBYTE colour2, UBYTE back_colour, USHORT scale)
{
    USHORT x, y;
    UBYTE *lb;
    USHORT w; /* counter through mark or space */

    USHORT bar_active_space_width;
    USHORT bar_inactive_space_width;

    bar_active_space_width    = period - act;
    bar_inactive_space_width  = period - inact;

    AccessLineBuf();

    if (scale >= y_stop-y_start) scale = (y_stop-y_start)-1; /* Draw between y = 0 to y_stop-y_start exclusive */


    y = 0;

   /* --- Draw active bands --- */

    while(y < scale) /*  was <= this fixes bug at 0% */
    {
        for(w = 0; w < act; w++)
        {    
            lb = line_buf;
            for(x = x_start; x < x_stop; x++)
            {
                *lb = colour2;
                lb++;
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;
            if(y >= y_stop-y_start) break; /* boundary reached */
            
        }
        for(w = 0; w < bar_active_space_width; w++)
        {   
            if(y >= y_stop-y_start) break; /* boundary reached */
            
            lb = line_buf;
            for(x = x_start; x < x_stop; x++)
            {
                *lb = back_colour;
                lb++;
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;
        }
    }


    /* --- Draw inactive bands --- */

    while(y < y_stop-y_start)  
    {
        for(w = 0; w < inact; w++)
        {
            lb = line_buf;
            for(x = x_start; x < x_stop; x++)
            {
                *lb = colour1;
                lb++;
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;
            if(y >= y_stop-y_start) break; /* do not allow inactive band to exceed object size */
        }
        for(w = 0; w < bar_inactive_space_width; w++)
        {  
            if(y >= y_stop-y_start) break; /* limit may have been reached above  */
            lb = line_buf;
            for(x = x_start; x < x_stop; x++)
            {
                *lb = back_colour;
                lb++;
            }
            (void) HDIDrawOSDRow(hw_area, x_start, (USHORT)(y+y_start), line_buf, (USHORT)(x_stop-x_start));
            y++;

        }
    }
    ReleaseLineBuf();
    return(OK);
}

#endif /*ifdef TWOFIVESIX_COLOURS_USED*/

