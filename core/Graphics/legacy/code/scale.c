/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    da Vinci 3
*  Task/Module Name    :    GUI/GFX
*  File Name           :
*  Author              :    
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
*  $Revision:   1.3  $$Author:   janakiramr  $$Date:   May 30 2007 18:14:44  $
*
******************************************************************************/

#include "type.h" 
#include "apitype.h"
#include "apigui.h"

#include "osdobj32.h"
#include "davinciapi.h"
#include "legacygraphics.h"

#define GET_OO(t, n) t *oo = n; \
        if(oo == NULL) \
        {\
            DBG((CVR_ERR, MOD_DV3, "Macro  - status:0x%0XGET_OO, ERROR")); \
            return ERROR;\
        }

STATUS LGDrawScaleObj(TAG tag, enum DR_OPT option);
STATUS LGDrawScaleTrueColour(OSDOBJ *in_scale_obj, ULONG colour1, ULONG colour2, 
            enum LIN_SCL pattern, USHORT period, USHORT act, USHORT inact, 
            USHORT scale);
extern STATUS LGDrawFillRect(hDavinciCanvas canvas , USHORT x1, USHORT y1, USHORT w, USHORT h, ULONG argb);
static STATUS DrawHScroll(TAG area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, 
            USHORT period, USHORT act, USHORT inact, 
            ULONG colour1, ULONG colour2, ULONG back_colour, USHORT scale);
static STATUS DrawHProg(TAG area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, 
            USHORT period, USHORT act, USHORT inact, 
            ULONG colour1, ULONG colour2, ULONG back_colour, USHORT scale);
static STATUS DrawVScroll(TAG area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, 
            USHORT period, USHORT act, USHORT inact, 
            ULONG colour1, ULONG colour2, ULONG back_colour, USHORT scale);
static STATUS DrawVProg(TAG area, USHORT x1, USHORT x2, USHORT y1, USHORT y2, 
            USHORT period, USHORT act, USHORT inact, 
            ULONG colour1, ULONG colour2, ULONG back_colour, USHORT scale);

STATUS LGDrawScaleObj(TAG tag, enum DR_OPT option)
{
    OSDOBJ_SCALE *o;

    o = (OSDOBJ_SCALE *)tag;

    if((option == DR_FG_ONLY) || (option == DR_ALL))
    {
        LGDrawScaleTrueColour((OSDOBJ*)o, o->colour1, o->colour2, o->pattern, 
            o->period, o->act_mark_wid, o->inact_mark_wid, o->scale);
    }
    return(OK);
}






STATUS LGDrawScaleTrueColour(OSDOBJ *in_scale_obj, ULONG colour1, ULONG colour2, 
    enum LIN_SCL pattern, USHORT period, USHORT act, USHORT inact, USHORT scale)
{
    USHORT x_start, x_stop;
    USHORT y_start, y_stop;
    ULONG back_colour;
    OSDOBJ_SCALE * scale_obj = (OSDOBJ_SCALE * )in_scale_obj;
    TAG area_tag;
    area_tag  = (void *)(scale_obj->area);

    x_start = scale_obj->x + scale_obj->format.border_width;
    x_stop  = scale_obj->x + scale_obj->w - scale_obj->format.border_width;

    y_start = scale_obj->y + scale_obj->format.border_width;
    y_stop  = scale_obj->y + scale_obj->h - scale_obj->format.border_width;

    back_colour = scale_obj->format.fill_colour;

    switch(pattern)
    {
        case LIN_SCL_H_SCROLL:
            DrawHScroll(area_tag, x_start, x_stop, y_start, y_stop, period, 
                act, inact, colour1, colour2, back_colour, scale);
            break;
        case LIN_SCL_H_PROG:
            DrawHProg(area_tag, x_start, x_stop, y_start, y_stop, period, 
                act, inact, colour1, colour2, back_colour, scale);
            break;
        case LIN_SCL_V_SCROLL:
            DrawVScroll(area_tag, x_start, x_stop, y_start, y_stop, period, 
                act, inact, colour1, colour2, back_colour, scale);
            break;
        case LIN_SCL_V_PROG:
            DrawVProg(area_tag, x_start, x_stop, y_start, y_stop, period, 
                act, inact, colour1, colour2, back_colour, scale);
            break;
            
        default:
            return (ERROR);
            break;
    }
    return(OK);
}


/***********************************************************************************************
 *
 * Function Name:   DrawHScroll
 * Description:     Called by LGDrawScaleTrueColour to draw a horizontal scroll bar in true colour. 
 *                  After ensuring that the scale will fit in the available width the 
 *                  line_buf is filled with the top row of pixels forming the scale. 
 *                  Firstly the scale is filled with inactive bars up to 1 period from scale,
 *                  the next period is filled with an active bar. If the objects' 
 *                  xstop is greater than 'scale' then the remaining section is filled with 
 *                  inactive bars. 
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
static STATUS DrawHScroll(TAG hw_area, USHORT x_start, USHORT x_stop, 
    USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, 
    ULONG colour1, ULONG colour2, ULONG back_colour, USHORT scale)
{
    USHORT x; 
    hDavinciCanvas canvas =NULL;
    DAVINCI_DECL;

    canvas = (hDavinciCanvas )LGGetCanvas(hw_area);
    if(scale > x_stop-x_start) scale = x_stop-x_start;
    x = 0;
    /* Draw Background */

    DAVINCI(LGDrawFillRect(canvas, x_start, y_start, (USHORT)(x_stop-x_start), (USHORT)(y_stop - y_start), back_colour));

    if(scale >= period)
    {
        while(x <= scale-period) /* draw inactive bars */
        {
            DAVINCI(LGDrawFillRect(canvas, (USHORT)(x + x_start), y_start,inact, (USHORT) (y_stop - y_start), colour1));
            x += period;
        }
    }
    
    /* Draw Active Bar */
    DAVINCI(LGDrawFillRect(canvas, (USHORT)(x + x_start), y_start, act, (USHORT)(y_stop - y_start), colour2));
    x += period;
    
    while(x < x_stop-x_start) /* draw inactive bars */
    {
        DAVINCI(LGDrawFillRect(canvas, (USHORT)(x + x_start), y_start, inact, (USHORT)(y_stop - y_start), colour1));
        x += period;
    }
    return(CORE_STATUS);
}


static STATUS DrawHProg(TAG hw_area, USHORT x_start, USHORT x_stop, 
    USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, 
    ULONG colour1, ULONG colour2, ULONG back_colour, USHORT scale)
{
    USHORT x; 
    DAVINCI_DECL;
    hDavinciCanvas canvas = (hDavinciCanvas )LGGetCanvas(hw_area);
    if(scale > x_stop-x_start) 
        scale = x_stop-x_start;
    x = 0;
    /* Draw background */
    DAVINCI(LGDrawFillRect(canvas, x_start, y_start, (USHORT)(x_stop-x_start), (USHORT)(y_stop - y_start), back_colour));
    while(x < scale) /* draw active bars */
    {
        DAVINCI(LGDrawFillRect(canvas, (USHORT)(x + x_start), y_start, act, (USHORT)(y_stop - y_start), colour2));
        x += period;
    }
    /* Draw inactive Bars */
    while(x < x_stop-x_start)
    {
        DAVINCI(LGDrawFillRect(canvas, (USHORT)(x + x_start), y_start, inact, (USHORT)(y_stop - y_start), colour1));
        x += period;
    }
    return(CORE_STATUS);
}


static STATUS DrawVScroll(TAG hw_area, USHORT x_start, USHORT x_stop, 
        USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact, 
        ULONG colour1, ULONG colour2, ULONG back_colour, USHORT scale)
{
    USHORT y;
	DAVINCI_DECL;
    hDavinciCanvas canvas = (hDavinciCanvas )LGGetCanvas(hw_area);

    if(scale >= y_stop-y_start) 
        scale = (y_stop-y_start)-1; /* Draw y = 0 to y_stop-y_start EXCLUSIVE */

    y = 0;
    DAVINCI(LGDrawFillRect(canvas, x_start, y_start,(USHORT)(x_stop-x_start), (USHORT)(y_stop - y_start), back_colour));

    if(scale >= period)
    {   
        /* draw inactive bands */
        while(y <= scale-period) 
        {
            if(y+inact > scale)
                break;
            DAVINCI(LGDrawFillRect(canvas, x_start, (USHORT)(y + y_start), (USHORT)(x_stop-x_start), inact, colour1));
            y += period;
        }
    }
    
    /* Draw Active Band */
    DAVINCI(LGDrawFillRect(canvas, x_start, (USHORT)(y + y_start), (USHORT)(x_stop-x_start),  act, colour2));
    y += period;

    /* draw inactive bands */
    while(y < y_stop-y_start)  
    {
        if((y + y_start)+inact > y_stop)
            break;
        /* Draw Inactive Band */
        DAVINCI(LGDrawFillRect(canvas, x_start, (USHORT)(y + y_start), (USHORT)(x_stop-x_start),  inact, colour1));
        y += period;

    }
    return(CORE_STATUS);
}

static STATUS DrawVProg(TAG hw_area, USHORT x_start, USHORT x_stop, 
        USHORT y_start, USHORT y_stop, USHORT period, USHORT act, USHORT inact,
        ULONG colour1, ULONG colour2, ULONG back_colour, USHORT scale)
{
    USHORT  y;
	/*  USHORT w;  counter through mark or space */
    USHORT bar_active_space_width;
    USHORT bar_inactive_space_width;
	DAVINCI_DECL;
    hDavinciCanvas canvas = (hDavinciCanvas )LGGetCanvas(hw_area);
    bar_active_space_width    = period - act;
    bar_inactive_space_width  = period - inact;

    if (scale >= y_stop-y_start) 
        scale = (y_stop-y_start)-1; /* Draw between y = 0 to y_stop-y_start 
                                        exclusive */
    y = 0;
    DAVINCI(LGDrawFillRect(canvas, x_start, y_start, (x_stop-x_start), (y_stop - y_start), back_colour));
   /* --- Draw active bands --- */
    while(y <= scale) 
    {
        if(y + act > scale)
        {
            break;
        }
        /* Draw Active Band */
        DAVINCI(LGDrawFillRect(canvas, x_start, (y + y_start), (x_stop-x_start),act, colour2));
        y+= period;
    }

    /* --- Draw inactive bands --- */
    while(y < y_stop-y_start -inact)  
    {
        if(y+inact > y_stop)
            break;
        DAVINCI(LGDrawFillRect(canvas, x_start, (y + y_start), (x_stop-x_start),  inact, colour1));
        y += period;
    }
    return(CORE_STATUS);
}

STATUS APISetScale(TAG tag, USHORT scale)
{
    GET_OO(OSDOBJ, tag);
    
    if(oo->gen.type != OSDOBJ_TYPE_LINEAR_SCALE && 
        oo->gen.type != OSDOBJ_TYPE_LINEAR_SCALE_TRUECOLOUR) return(ERROR);

    oo->scale.scale = scale;
    return(OK);
}

STATUS APISetScalePercent(TAG tag, USHORT scale_percent)
{
    OSDOBJ_SCALE * scale_obj =(OSDOBJ_SCALE *) tag;

    GET_OO(OSDOBJ, tag);
    if( (oo->gen.type != OSDOBJ_TYPE_LINEAR_SCALE) && 
        (oo->gen.type != OSDOBJ_TYPE_LINEAR_SCALE_TRUECOLOUR)) 
        return(ERROR);

    if ((scale_obj->pattern == LIN_SCL_V_SCROLL) || 
        (scale_obj->pattern == LIN_SCL_V_PROG))
    {
      scale_obj->scale = (SHORT) 
      (((ULONG)scale_percent * 
        (ULONG)(scale_obj->h - (2*scale_obj->format.border_width))) / 100L);
    }
    else  /* A Horizontal bar is displayed */
    {
      scale_obj->scale = (SHORT) 
      (((ULONG)scale_percent * 
      (ULONG)(scale_obj->w - (2*scale_obj->format.border_width))) / 100L);
    }
    return(OK);
}

STATUS APIGetScale(TAG tag, USHORT *scale)
{
    OSDOBJ_SCALE * scale_obj =(OSDOBJ_SCALE *) tag;
    GET_OO(OSDOBJ, tag);
    if((oo->gen.type != OSDOBJ_TYPE_LINEAR_SCALE) && 
       (oo->gen.type != OSDOBJ_TYPE_LINEAR_SCALE_TRUECOLOUR) )
        return(ERROR);

    *scale = scale_obj->scale; 
    return(OK);
}



