/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 3.x
*  Task/Module Name    : GFX
*  File Name           : marquee.c
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
*  Description         : Marquee API
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   janakiramr  $$Date:   May 25 2007 16:40:26  $
*
******************************************************************************/
#include <string.h>
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "ucos.h"
#include "coretask.h"
#include "apigui.h"
#include "apirtc.h"
#include "rtc.h"
#include "apigfx.h"
#include "api_cmm.h"
#include "davinciintraheader.h"
#include "gfxevent.h"
#include "davinciapi.h"
#include "legacygraphics.h"
#include "guicfg.h"
#include "osdobj.h"
#include "apiscrmn.h"   /* Merge 20070509 Needed? */

#include "davinciheap.h"

/************

  Notes:

  1)    This code scales input timer values (in Ms) to an internal
        form used by the core timers. (See the value below for the
        define MS_TO_TICK_RATIO).

        Eventually it is expected that the timer code will be changed to work
        in milliseconds rather than "ticks". At this point this code will need
        to be changed to remove the scaling.

 ***********/

 extern STATUS TimerSetTimer( UBYTE *timer_id, ULONG delay, OS_EVENT *pevent,
                              UBYTE dest_id, UBYTE source_id, ULONG msg_ev );

/* TRUECOLOUR MARQUEE */
typedef struct TEXT_MARQUEE
{
    struct TEXT_MARQUEE *previous;    /* previous marquee */
    struct TEXT_MARQUEE *next;        /* next marquee */

    ULONG       unique_tag;         /* An ID unique to this marquee */
    ULONG       group_tag;          /* A group ID value */

    hDavinciCanvas osd;
    hDavinciCanvas canvas;

    int32_t     pos_x;              /* Where to draw marquee */
    int32_t     pos_y;
    int32_t     width;
    int32_t     height;
    int32_t     canvas_width;
    int32_t     border;             /* width of any border */
    USHORT      tick_delay;         /* Current ticks to next update */
    USHORT      tick_delay_reload;  /* Ticks between updates */
    int         scroll_step;        /* How much do we scroll by */
    int         scroll_offset;      /* current pixel position */

    UBYTE       marquee_mode;

    FONT_FORMAT_TRUECOLOUR font_format;
    /* Look and Feel of the marquee Text */
} TEXT_MARQUEE;
/* ------------------------------------------------------------------------ */

/* Conversion ratio between client Ms value, and our timer tick rate */
#define MS_TO_TICK_RATIO    (40)

/* Highest possible number for a timer delay. Dependant on size/type
   of f_marquee_timer_delay */
#define MAX_TIMER_DELAY     (0x07FFFFFFF)

/* ------------------------------------------------------------------------ */

void MarqueeTimer( void );
void marqTimerExpiryCallBack(ULONG timerId, TAG userData);
/* ------------------------------------------------------------------------ */

/* Semaphore for protection of marquee list */
static OS_EVENT                     *f_marquee_semaphore = NULL;

/* List of marquee objects */
static TEXT_MARQUEE                 *f_marquee_list =   NULL;

/* Tick time used for the last trigger of the MarqueeTimer() handler. */
static ULONG                        f_marquee_timer_delay = 1;

/* Marquee Timer running flag */
static BOOLEAN                      f_marquee_timer_running = FALSE;

ULONG marqUserData = 0;
/* ------------------------------------------------------------------------ */

/*******************************************************************************
 *
 *  Function Name : MarqueeInitialiseSemaphore
 *  Description   : Initialises the marquee semaphore
 *  Parameters    : None
 *  Returns       : nothing
 *
 ******************************************************************************/
static void MarqueeInitialiseSemaphore( void )
{
    if ( f_marquee_semaphore == NULL )
    {
        f_marquee_semaphore = OSSemCreate(1);
    }
}

/*******************************************************************************
 *
 *  Function Name : MarqueeStartListUpdate
 *  Description   : Acquires the marquee semaphore in preparation for updating
 *                  the list of marquee objects
 *  Parameters    : None
 *  Returns       : nothing
 *
 ******************************************************************************/
static void MarqueeStartListUpdate( void )
{
    UBYTE   err;
    MarqueeInitialiseSemaphore();
    OSSemPend( f_marquee_semaphore, 0, &err );
}

/*******************************************************************************
 *
 *  Function Name : MarqueeEndListUpdate
 *  Description   : Releases the marquee semaphore.  This should be called
 *                  once updates are complete on the list of marquee objects.
 *  Parameters    : None
 *  Returns       : nothing
 *
 ******************************************************************************/
static void MarqueeEndListUpdate( void )
{
    OSSemPost( f_marquee_semaphore );
}

/*******************************************************************************
 *
 *  Function Name : MarqueeSetText
 *  Description   : Setup the text descriptions for a marquee based on a given
 *                : line of text. Detects double-byte-characters etc, stores
 *                : character encoding field for later use. etc.
 *  Parameters    : t   -   Marquee structure pointer
 *                : text    Text string to associate with marquee.
 *  Returns       : nothing
 *
 ******************************************************************************/

static STATUS MarqueeSetText(TEXT_MARQUEE *t, UBYTE *text)
{
    uint32_t bg = t->font_format.bg_colour;
    uint32_t fg = t->font_format.fg_colour;
    LGDavinciFont *font;
    uint16_t *text16 = NULL;
    DAVINCI_DECL;
    DBG((CVR_API, MOD_LGC, "MarqueeSetText"));
    /* Add text if requested */
    if (text != NULL)
    {
        font = LGFindFont(t->font_format.core_font,
                          t->font_format.point_size);
        text16 = LGExpandText(text);
        if(font == NULL) core_status = ERROR;

        if ( text16 == NULL ) core_status = ERROR;
        
        DAVINCI(daVinci3_FontStringWidth(LGClientID, font->font, text16,
                                    &t->canvas_width));
        DAVINCI(daVinci3_CreateCanvas(LGClientID, "DYNAMIC_MEMORY", 0, 0,
                                 t->canvas_width, t->height, &t->canvas));

        /* Fill the bitmap with bg_colour and draw top and bottom borders */
        DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, t->canvas, bg));
        DAVINCI(daVinci3_FillRect(LGClientID, t->canvas, 0, 0, t->canvas_width,
                             t->height));
        DAVINCI(daVinci3_SetBrushColorARGB(LGClientID, t->canvas, fg));
        DAVINCI(daVinci3_FillRect(LGClientID, t->canvas, 0, 0, t->canvas_width,
                             t->border));
        DAVINCI(daVinci3_FillRect(LGClientID, t->canvas, 0, t->height - t->border,
                             t->canvas_width, t->border));
        DAVINCI(daVinci3_SetFont(LGClientID, t->canvas, font->font));
        DAVINCI(daVinci3_SetTextColorARGB(LGClientID, t->canvas, fg));
        DAVINCI(daVinci3_SetTextMode(LGClientID, t->canvas,
                                TEXTMODE_TRANSPARENT));
        DAVINCI(daVinci3_DrawText(LGClientID, t->canvas, text16, 0, t->border));

        /* If scrolling towards the right, start text and *end* of string */
        if (t->marquee_mode & MARQUEE_MODE_RIGHT)
        {
            t->scroll_offset = t->canvas_width;
        }
        else
        {
            t->scroll_offset = -t->width;
        }

		if ( text16 != NULL )
		{
			daVinciHEAP_free ( text16 );
		}
    }

    DBG((CVR_API, MOD_LGC, "MarqueeSetText - status:0x%0X", CORE_STATUS));
    return CORE_STATUS;
}

/*******************************************************************************
 *
 *  Function Name : MarqueeDestroyObject
 *  Description   : Unlink a marquee object from the internal list and free
 *                : resources.
 *  Parameters    : m   -   Marquee structure pointer
 *  Returns       : nothing
 *
 ******************************************************************************/

static void MarqueeDestroyObject(TEXT_MARQUEE *m)
{
    if (m != NULL)
    {
        if (m->previous != NULL)
        {
            m->previous->next = m->next;
        }
        if (m->next != NULL)
        {
            m->next->previous = m->previous;
        }
        if (f_marquee_list == m)
        {
            f_marquee_list = m->next;
        }

        if (m->canvas != NULL)
        {
            daVinci3_DestroyCanvas(LGClientID, &m->canvas);
        }
        daVinciHEAP_free(m);
    }
}

/*******************************************************************************
 *
 *  Function Name : MarqueeCreate
 *  Description   : Create a new marquee structure.
 *  Parameters    : text        text to associate with marquee.
 *                : ff          Font format describing the "look" of the
 *                :             marquee text.
 *                : scrollStep  Number of pixels the marquee will "move" by each
 *                :             update.
 *                : mode        Marquee display mode. Currently only supports
 *                :             SCROLLING.
 *                : tickDelay   Time between marquee updates.
 *                : border      Pixel width of border (0 is valid, disabled)
 *                : osdRender   OSD Area to display the marquee on.
 *                : x,y,w,h     Position and Size of marquee on screen.
 *                : groupid     Group ID to associate with marquee.
 *                :
 *  Returns       : Newly created and ready marquee structure, or NULL on error.
 *
 ******************************************************************************/

static TEXT_MARQUEE *MarqueeCreate(UBYTE *text, FONT_FORMAT_TRUECOLOUR *ff,
                                   USHORT scroll_step, UBYTE mode,
                                   USHORT tick_delay, USHORT border,
                                   TAG osd_render, USHORT x, USHORT y,
                                   USHORT w, USHORT h, ULONG group_id)
{
    TEXT_MARQUEE *rc = daVinciHEAP_allocate(sizeof(TEXT_MARQUEE),DAVINCI_HEAP_USER_LEGACY);
    LGDavinciArea *da = (LGDavinciArea *)LGGetAreaPointer (osd_render);
    hDavinciCanvas hcanvas = (hDavinciCanvas)LGGetCanvas(osd_render);
    DAVINCI_DECL;
    DAVINCI_CHECK_POINTER(da);
    DAVINCI_CHECK_POINTER(hcanvas);
    if (rc != NULL)
    {
        if(davinci_rc != ERR_DAVINCI_OK)
        {
            daVinciHEAP_free(rc);
            return NULL;
        }
        memset(rc, 0, sizeof(TEXT_MARQUEE));        /* Zero all fields */

        rc->unique_tag = (ULONG)rc; /* As good a way as any for a unique id */
        rc->group_tag = group_id;
        rc->font_format = *ff;
        rc->osd = hcanvas;

        rc->marquee_mode = mode;

        rc->tick_delay_reload = tick_delay;
        if (rc->tick_delay_reload == 0)
        {
            rc->tick_delay_reload = 1;  /* Fastest possible, 1 tick */
        }
        rc->tick_delay = rc->tick_delay_reload; /* init timer */

        rc->pos_x = x;
        rc->pos_y = y;
        rc->height = h;
        rc->width = w;
        rc->border = border;
        rc->scroll_step = scroll_step;
        rc->scroll_offset = 0;

        if (MarqueeSetText(rc, text) != OK)
        {
            MarqueeDestroyObject(rc);
            rc = NULL;
        }
    }

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : MarqueeDisplay
 *  Description   : Render the marquee to selected screen.
 *  Parameters    : m           Marquee descriptor.
 *  Returns       : An API status code.
 *
 ******************************************************************************/

static STATUS MarqueeDisplay(TEXT_MARQUEE *m)
{
    uint32_t bg = m->font_format.bg_colour;

    daVinci3_Blit(LGClientID, m->osd, m->pos_x, m->pos_y,
                  m->pos_x + m->width - 1, m->pos_y + m->height - 1,
                  m->canvas, m->scroll_offset, 0,
                  m->scroll_offset + m->width - 1, m->height - 1,
                  0, BLITMODE_NO_TRANSPARENT);
    daVinci3_SetBrushColorARGB(LGClientID, m->osd, bg);
    if(m->scroll_offset < 0)
    {
        daVinci3_FillRect(LGClientID, m->osd, m->pos_x, m->pos_y,
                          -m->scroll_offset, m->height);

		daVinci3_FillRect(LGClientID, m->osd,
                          m->pos_x - m->scroll_offset + m->canvas_width,
                          m->pos_y,
                          m->width + m->scroll_offset - m->canvas_width,
                          m->height);
    }
    else if(m->width + m->scroll_offset > m->canvas_width)
    {
        daVinci3_FillRect(LGClientID, m->osd,
                          m->pos_x - m->scroll_offset + m->canvas_width,
                          m->pos_y,
                          m->width + m->scroll_offset - m->canvas_width,
                          m->height);
    }

    return OK;
}

/*******************************************************************************
 *
 *  Function Name : MarqueeUpdate
 *  Description   : Update the marquee. Scroll as required, appending characters
 *                : as required. Any visible changes are rendered.
 *  Parameters    : m           Marquee descriptor.
 *  Returns       : An API status code.
 *
 ******************************************************************************/

static STATUS MarqueeUpdate( TEXT_MARQUEE *m )
{
    STATUS  rc  =   ERROR;

    if (m->tick_delay > f_marquee_timer_delay)
    {
        m->tick_delay-=(USHORT)f_marquee_timer_delay;
        return OK;
    }

    m->tick_delay = m->tick_delay_reload;

    if(m->marquee_mode & MARQUEE_MODE_RIGHT)
    {
        m->scroll_offset -= m->scroll_step;
        if(m->scroll_offset < -m->width)
        {
            m->scroll_offset = m->canvas_width;
        }
    }
    else
    {
        m->scroll_offset += m->scroll_step;
        if(m->scroll_offset > m->canvas_width)
        {
            m->scroll_offset = -m->width;
        }
    }

    rc = MarqueeDisplay(m);

    return rc;
}



/* ------------------------------------------------------------------------ */

/*******************************************************************************
 *
 *  Function Name : APIMarqueeCreateTueuColour
 *  Description   : Attempt to construct a marquee with the given parameters, and
 *                : if successful add to the internal list ready for updates.
 *  Parameters    : osdRender       Area TAG for screen display
 *                : x,y,w,h         Position and size of marquee on screen.
 *                : text            Text to scroll.
 *                : ff              Fontformat describing marquee text.
 *                : scrollStep      Number of pixels to "update" by.
 *                : mode            Marquee display mode bitmask.
 *                : tickDelay       Ms between updates.
 *                : border          Pixel width of any border to apply.
 *                : groupId         Id to associate for group deletion.
 *                : id              Pointer to return result, giving unique id for
 *                :                 this marquee if successfully created.
 *  Returns       : An API status code.
 *
 ******************************************************************************/

STATUS APIMarqueeCreateTrueColour( TAG osd_render, USHORT x, USHORT y, USHORT w, USHORT h,
                         UBYTE *text, FONT_FORMAT_TRUECOLOUR *ff,
                         USHORT scroll_step, UBYTE mode, USHORT tick_delay,
                         USHORT border,
                         ULONG group_id, ULONG *id)
{
    STATUS rc = ERROR;
    TEXT_MARQUEE *t = NULL;
    DAVINCI_DECL;
    DAVINCI_CHECK_AREA_TAG(osd_render);
    DAVINCI_CHECK_POINTER(ff);
    DAVINCI_CHECK_POINTER(text);
    DAVINCI_CHECK_POINTER(id);
    if( w == 0 || h == 0)
        davinci_rc = ERR_DAVINCI_BADPARAM;
    if(davinci_rc != ERR_DAVINCI_OK )
        return CORE_STATUS;
    t = MarqueeCreate( text, ff, scroll_step, mode, (USHORT)(tick_delay/MS_TO_TICK_RATIO), border, osd_render, x, y, w, h, group_id );

    if (t != NULL)
    {
        *id = (ULONG)t;

        MarqueeStartListUpdate();

        t->next = f_marquee_list;
        if ( t->next != NULL )
        {
            t->next->previous = t;
        }
        f_marquee_list = t;

        MarqueeEndListUpdate();

        rc = OK;

        if (f_marquee_timer_running == FALSE)
        {
            MarqueeTimer();
        }

    } else {
        rc = ERROR;
    }

    return rc;
}

/* ------------------------------------------------------------------------ */

/*******************************************************************************
 *
 *  Function Name : APIMarqueeCreate
 *  Description   : Attempt to construct a marquee with the given parameters, and
 *                : if successful add to the internal list ready for updates.
 *  Parameters    : osdRender       Area TAG for screen display
 *                : x,y,w,h         Position and size of marquee on screen.
 *                : text            Text to scroll.
 *                : ff              Fontformat describing marquee text.
 *                : scrollStep      Number of pixels to "update" by.
 *                : mode            Marquee display mode bitmask.
 *                : tickDelay       Ms between updates.
 *                : border          Pixel width of any border to apply.
 *                : groupId         Id to associate for group deletion.
 *                : id              Pointer to return result, giving unique id for
 *                :                 this marquee if successfully created.
 *  Returns       : An API status code.
 *
 ******************************************************************************/

STATUS APIMarqueeCreate( TAG osd_render, USHORT x, USHORT y, USHORT w, USHORT h,
                         UBYTE *text, FONT_FORMAT *ff,
                         USHORT scroll_step, UBYTE mode, USHORT tick_delay,
                         USHORT border,
                         ULONG group_id, ULONG *id)
{
    FONT_FORMAT_TRUECOLOUR fftc;
    if (ff == NULL) return ERROR;
    convertFontFormat(ff, &fftc);
    return APIMarqueeCreateTrueColour( osd_render, x, y, w, h, text, &fftc, scroll_step, mode, tick_delay, border, group_id, id);
}

/*******************************************************************************
 *
 *  Function Name : APIMarqueeDestroy
 *  Description   : Search the active list for a marquee with the given unique
 *                : ID and delete it.
 *  Parameters    : id              Unique ID of the marquee to remove.
 *  Returns       : OK, or ERROR if the ID was not recognized.
 *
 ******************************************************************************/

STATUS APIMarqueeDestroy( ULONG id )
{
    STATUS rc = ERROR;
    TEXT_MARQUEE *t = f_marquee_list;

    MarqueeStartListUpdate();

    while ( t != NULL )
    {
        if ( t->unique_tag == id )
        {
            MarqueeDestroyObject( t );
            rc = OK;
            break;
        }
        t = t->next;
    }

    MarqueeEndListUpdate();

    return rc;
}

/*******************************************************************************
 *
 *  Function Name : APIMarqueeDestroyGroup
 *  Description   : Walk the active list and delete any marquee which
 *                : has the given group ID.
 *  Parameters    : group_id            Group ID of the marquee(s) to remove.
 *  Returns       : OK
 *
 ******************************************************************************/

STATUS APIMarqueeDestroyGroup( ULONG group_id )
{
    TEXT_MARQUEE *t = f_marquee_list;
    TEXT_MARQUEE *n = NULL;

    MarqueeStartListUpdate();

    while ( t!= NULL )
    {
        n = t->next;
        if ( t->group_tag == group_id )
        {
            MarqueeDestroyObject( t );
        }
        t = n;
    }

    MarqueeEndListUpdate();

    return OK;
}

/* ------------------------------------------------------------------------ */

/*******************************************************************************
 *
 *  Function Name : MarqueeTimer
 *  Description   : Event handler for the marquee tick event. Walks the list of
 *                : active marquee's. Update any which are still "alive".
 *                : At the end of the walk,
 *                : if there are still any active marquee's, run a timer to come
 *                : back here again for the next update.
 *  Parameters    : None.
 *  Returns       : Nothing.
 *
 ******************************************************************************/

void MarqueeTimer( void )
{
    static ULONG    marquee_timer_id;

    TEXT_MARQUEE *t = NULL;

    MarqueeStartListUpdate();

    t = f_marquee_list;

    /* Update marquees. */
    while ( t!= NULL )
    {
        MarqueeUpdate( t );
        t = t->next;
    }

    /* If we still have active marquee's, we need to retrigger the timer */

    if ( f_marquee_list == NULL )
    {
        f_marquee_timer_running = FALSE;
    }
    else
    {
        /* Walk list of marquee's looking for the shortest delay for a scroll */

        f_marquee_timer_delay = MAX_TIMER_DELAY;
        t = f_marquee_list;
        while ( t!=NULL )
        {
            if ( t->tick_delay < f_marquee_timer_delay )
            {
                f_marquee_timer_delay = t->tick_delay;
            }
            t = t->next;
        }

        /* Set timer for longest delay possible to trigger first
           active marquee */

        f_marquee_timer_running = TRUE;
#if 0		
        TimerSetTimer(&marquee_timer_id,
                      f_marquee_timer_delay,
                      GFX_EV_QUEUE, GFX_TASK, GFX_TASK,
                      GFX_EV_MARQUEE_TIMER);
#else
        /* When TimerSetTimer was called time needs to be provided in Ticks,
           APISetTimerCallback takes time in milli seconds , hence convert the 
           time in ticks to milliseconds 
           1 tick is 40 millisec */
        APISetTimerCallback((f_marquee_timer_delay * MS_TO_TICK_RATIO),
                           (TAG)&marqUserData,
                           marqTimerExpiryCallBack,
                           &marquee_timer_id);
#endif
    }

    MarqueeEndListUpdate();
}


void marqTimerExpiryCallBack(ULONG timerId, TAG userData)
{
    OS_STATUS osStatus = OS_NO_ERR;
    if((osStatus = OSQPostPayload(GFX_EV_QUEUE, GFX_EV_MARQUEE_TIMER, NULL, 0)) != OS_NO_ERR)
    {
        DBG((CVR_ERR, MOD_LGC, "MarqueeSetText: GFX_EV_MARQUEE_TIMER posting failed OS_Status - %d\n",osStatus));
    }
    
}

