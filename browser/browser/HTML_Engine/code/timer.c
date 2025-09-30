/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Multiple timer controller
*  File Name           :  timer.c
*  Author              :  Steve Taylor
*  Originated          :  Ben Ross
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.36  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:04  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apirtc.h"
#include "apiofs.h"
#include "api_ieng.h"
#include "jsapi.h"

#include "apievent.h"
#include "appmgrevent.h"

#include "brow_lib.h"
#include "contobj.h"
#include "frame.h"
#include "browser.h"
#include "events.h"
#include "javascr.h"
#include "timer.h"
#include "page.h"

#define TFLAG_REPEAT        (0x01)
#define TFLAG_DELETE        (0x02)
#define TFLAG_IGNORE        (0x04)

static BOOLEAN f_bUpdatingTimers = FALSE;

typedef struct _timer_data {
   struct _timer_data *next;
   void (*TimerCallbackFunction)(USHORT timer_id);
   ULONG ticks_remaining;
   ULONG ticks_between_updates;
   USHORT id;
   USHORT flags;
} TIMER_DATA;

#define NUM_OF_MILLISECONDS_PER_OS_TICK (10)

static TIMER_DATA *f_first_timer = NULL;
static TIMER_DATA *f_last_timer = NULL;
static BOOLEAN f_bAwaitingUpdateCall = FALSE;
static ULONG f_UpdateTicks = 0;
static USHORT f_next_id = 0;

static void RequestTimerUpdate(void);

typedef struct _js_timer_data {
   struct _js_timer_data *prev;
   struct _js_timer_data *next;
   FRAME *frame;
   UBYTE *script;
   USHORT id;
   BOOLEAN bRepeat;
} JS_TIMER_DATA;

static JS_TIMER_DATA *f_first_js_timer = NULL;

#ifdef FEATURE_OVERLAY_APP
static UBYTE f_timer_id = 0;
#endif

static void JSTimerCallback(USHORT timer_id);

typedef struct _httprefresh_timer_data {
   struct _httprefresh_timer_data *prev;
   struct _httprefresh_timer_data *next;
   FRAME *frame;
   UBYTE *url;
   USHORT id;
} HTTPREFRESH_TIMER_DATA;

static HTTPREFRESH_TIMER_DATA *f_first_httprefresh_timer = NULL;

static void HTTPRefreshTimerCallback(USHORT timer_id);
static void UpdateTimerList(void);


/*****************************************************************************
*
* Function Name : Timer_SetTimer
* Description   : Set a timeout handler
*
* Parameters    : timeout_ms: The timeout in milliseconds
*                 TimerCallbackFunction: A callback function (called on timeout)
*                 timer_id:  A pointer to store the timer ID
* Changes       : f_first_timer
*                 f_last_timer
* Returns       : STATUS
*
*****************************************************************************/
STATUS Timer_SetTimer(ULONG timeout_ms, void (*TimerCallbackFunction)(USHORT timer_id),
                      BOOLEAN bRepeat, USHORT *timer_id)
{
    STATUS status=OK;

    if (timeout_ms && TimerCallbackFunction && timer_id)
    {
        TIMER_DATA *new_timer;

        new_timer = BROWSER_malloc(sizeof(TIMER_DATA));
        if (new_timer)
        {
            new_timer->TimerCallbackFunction = TimerCallbackFunction;
            new_timer->ticks_remaining = (ULONG)(timeout_ms / NUM_OF_MILLISECONDS_PER_OS_TICK);
            new_timer->ticks_between_updates = new_timer->ticks_remaining;
            new_timer->id = f_next_id++;
            new_timer->flags = 0;
            new_timer->next = NULL;

            if (bRepeat)
            {
                new_timer->flags |= TFLAG_REPEAT;
            }

            /* Flag this timer to be ignored if we are within the timer update
               loop.  This will prevent the timer from being updated until the
               next alarm call. */
            if (f_bUpdatingTimers)
            {
                new_timer->flags |= TFLAG_IGNORE;
            }

            /* CQ9497 WG : Always add the new timer to the end of the timer list
               to ensure that each timer is updated in the order that it was created.
               Otherwise if there are two JS timers scheduled for update at the
               same time and one of the timers is clearing the other then the
               behaviour of the interactive application will be incorrect. */
            if (f_last_timer != NULL)
            {
                f_last_timer->next = new_timer;
            }
            else
            {
                f_first_timer = new_timer;
            }
            f_last_timer = new_timer;

            *timer_id = new_timer->id;

            if ( f_next_id == MAX_TIMER_ID )
            {
                f_next_id = 0;
            }

#ifdef OUTPUT_TIMER_INFO
    DEBUG_OutputDebugString("Timer_SetTimer(%d, 0x%x, %s, -> %d)\n",
                            timeout_ms, TimerCallbackFunction, (bRepeat?"TRUE":"FALSE"), *timer_id);

#endif
            /* Make sure that an alarm call is set */
            RequestTimerUpdate();
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"Timer_SetTimer: new_timer");
        }
    }

    return(status);
}

/*****************************************************************************
*
* Function Name : Timer_ClearTimer
* Description   : Clear a timeout handler
*
*
* Parameters    : The timer ID
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS Timer_ClearTimer(USHORT timer_id)
{
    STATUS status=OK;
    TIMER_DATA *timer = f_first_timer;

    while(timer != NULL)
    {
        if (timer->id == timer_id)
        {
            /* CQ9497 WG : Only mark the timer for deletion to avoid against
               JS code expicitly clearing a timeout whilst all timeouts are
               being updated by Timer_UpdateAll() */
            timer->flags |= TFLAG_DELETE;
            break;
        }
        timer = timer->next;
    }
    return(status);
}


#ifdef FEATURE_OVERLAY_APP
/*****************************************************************************
*
* Function Name : Timer_Expired
* Description   : Check if the event is meant for HTML Engine
*
*
* Parameters    : timer_id
* Changes       : 
* Returns       : STATUS
*
*****************************************************************************/
STATUS Timer_Expired(UBYTE timer_id)
{
    STATUS ret_status = STATUS_DEFER_DEFAULT;

    if (timer_id == f_timer_id)
    {
        Timer_UpdateAll();
        ret_status = OK;
    }

    return ret_status;
}
#endif /* FEATURE_OVERLAY_APP */

/*****************************************************************************
*
* Function Name : Timer_UpdateAll
* Description   : Update all the timers
*
*
* Parameters    :
* Changes       : f_bUpdatingTimers
* Returns       :
*
*****************************************************************************/
void Timer_UpdateAll(void)
{
    TIMER_DATA *timer = f_first_timer;
    ULONG update_ticks = f_UpdateTicks;


    if (f_bAwaitingUpdateCall)
    {
        /* Flag that we are currently within the timer update loop.  This will prevent any newly
           created timers from being processed in this cycle - as they will be added to the end
           of the timers list. */
        f_bUpdatingTimers = TRUE;

        while (timer)
        {
            /* Only update this timer if it has NOT been marked for deletion or ignoring */
            if (!(timer->flags & TFLAG_DELETE) && !(timer->flags & TFLAG_IGNORE))
            {
                if (timer->ticks_remaining <= update_ticks)

                {
#ifdef OUTPUT_TIMER_INFO
                    DEBUG_OutputDebugString("Timer_UpdateAll: Servicing timer ID %d (%d ms)\n", timer->id, (timer->ticks_between_updates * NUM_OF_MILLISECONDS_PER_OS_TICK));
#endif
                    /* clear timer here if not repeat */
                    if (timer->flags & TFLAG_REPEAT)
                    {
                        timer->ticks_remaining = timer->ticks_between_updates;
                    }
                    else
                    {
                        timer->flags |= TFLAG_DELETE;
                    }
                    /* If we refresh the next timer update here, it avoids the processing time of the callback */
                    RequestTimerUpdate();

                    if (timer->TimerCallbackFunction)
                    {
                        (*timer->TimerCallbackFunction)(timer->id);
                    }
                }
                else
                {
                    timer->ticks_remaining -= update_ticks;
                }
            }
            timer = timer->next;
        }

        /* Reset the update flag */
        f_bUpdatingTimers = FALSE;
    }
    /* Free memory allocated for any timers marked for deletion and remove
       any flags set for ignoring newly created timers */
    UpdateTimerList();

    RequestTimerUpdate();
}

/*****************************************************************************
*
* Function Name : Timer_DestroyAll
* Description   : Destroy all the timers
*
*
* Parameters    :
* Changes       : f_first_timer
*                 f_last_timer
* Returns       :
*
*****************************************************************************/
void Timer_DestroyAll(void)
{
    TIMER_DATA *next;

    while (f_first_timer)
    {
        next = f_first_timer->next;
        BROWSER_free(f_first_timer);
        f_first_timer = next;
    }
    f_last_timer = NULL;

    f_bAwaitingUpdateCall = FALSE;
}

/* Find the shortest update time for all the timers and set an alarm call */
static void RequestTimerUpdate(void)
{
    TIMER_DATA *timer = f_first_timer;
    ULONG ticks=(ULONG)-1;
    BOOLEAN bUpdateRequired=FALSE;

    f_bAwaitingUpdateCall = FALSE;

    while (timer)
    {
        if (timer->ticks_remaining < ticks)
        {
            ticks = timer->ticks_remaining;
            bUpdateRequired = TRUE;
        }
        timer=timer->next;
    }
    if (bUpdateRequired)
    {
        if ((!f_bAwaitingUpdateCall) || (f_bAwaitingUpdateCall && (f_UpdateTicks > ticks)))
        {
            f_UpdateTicks = ticks;

            APPMGRSetAlarmCall(Browser_GetAlarmClientHandle(), ticks);

#ifdef OUTPUT_TIMER_INFO
            DEBUG_OutputDebugString("RequestTimerUpdate: Called APPMGRSetAlarmCall(%d)\n", f_UpdateTicks);
#endif
        }
        f_bAwaitingUpdateCall = TRUE;
    }
    else
    {
        f_bAwaitingUpdateCall = FALSE;
        f_UpdateTicks = 0;
    }
#ifdef OUTPUT_TIMER_INFO
    DEBUG_OutputDebugString("RequestTimerUpdate: f_bAwaitingUpdateCall=%s, f_UpdateTicks=%d\n",
                            (f_bAwaitingUpdateCall?"TRUE":"FALSE"),f_UpdateTicks);
#endif
}


/*****************************************************************************
*
* Function Name : SetJSTimeout
* Description   : Set the javascript timeout handler
*
*
* Parameters    : The frame, the javascript function, the timeout in ms and whether it repeats
* Changes       :
* Returns       :
*
*****************************************************************************/
USHORT SetJSTimeout(FRAME *jsframe, UBYTE *szScript, ULONG value, BOOLEAN bRepeat)
{
    USHORT return_id = INVALID_TIMER_ID;
    JS_TIMER_DATA *new_js_timer;

    if(jsframe && szScript)
    {
#ifdef OUTPUT_TIMER_INFO
        DEBUG_OutputDebugString("SetJSTimeout(%s, %s, %d, %s)\n",
                                jsframe->szSrc, szScript, value, (bRepeat?"TRUE":"FALSE"));
#endif
        new_js_timer = BROWSER_malloc( sizeof( JS_TIMER_DATA ));

        if ( new_js_timer != NULL )
        {
            new_js_timer->script = BROWSER_malloc( strlen((char *)szScript) + 1 );
            if ( new_js_timer->script != NULL )
            {
                strcpy( (char *)new_js_timer->script, (char *)szScript );
                new_js_timer->frame = jsframe;
                new_js_timer->bRepeat = bRepeat;

                /* Start a timer */
                Timer_SetTimer(value, JSTimerCallback, bRepeat, &new_js_timer->id);
                return_id = new_js_timer->id;

                jsframe->bHasJSTimeout = TRUE;

                /* Insert the new timer at the start of the list */
                new_js_timer->prev = NULL;
                new_js_timer->next = f_first_js_timer;
                if (f_first_js_timer)
                {
                    f_first_js_timer->prev = new_js_timer;
                }
                f_first_js_timer = new_js_timer;
            }
            else
            {
                BROWSER_free( new_js_timer );
                new_js_timer = NULL;
            }
        }
    }

    return return_id;
}

/*****************************************************************************
*
* Function Name : ClearJSTimeout
* Description   : Clear the javascript timeout handler
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void ClearJSTimeout(FRAME *jsframe, USHORT timer_id)
{
    JS_TIMER_DATA *ptimer = f_first_js_timer;
    JS_TIMER_DATA *free;

    while(ptimer)
    {
        if ((jsframe == ptimer->frame) && ((timer_id == ptimer->id) || (timer_id == CLEAR_ALL_TIMERS_FOR_FRAME)))
        {
            /* relink the list around the soon-to-be-removed element */
            if (ptimer->prev)
            {
                ptimer->prev->next = ptimer->next;
            }
            if (ptimer->next)
            {
                ptimer->next->prev = ptimer->prev;
            }
            if (f_first_js_timer == ptimer)
            {
                f_first_js_timer = ptimer->next;
            }
            Timer_ClearTimer(ptimer->id);
            free = ptimer;
            ptimer = ptimer->next;
            BROWSER_free( free->script );
            free->script = NULL;
            BROWSER_free( free );
            free = NULL;
        }
        else
        {
            ptimer = ptimer->next;
        }
    }
}

static void JSTimerCallback(USHORT timer_id)
{
    JS_TIMER_DATA *js_timer = f_first_js_timer;
    JS_TIMER_DATA *free;
    JSObject *jsobjWindow;
    UBYTE *szSrc, *script;
    FRAME *frame;
    BOOLEAN bRepeat;
    jsval rval;

    while (js_timer)
    {
        if (js_timer->id == timer_id)
        {
            jsobjWindow = js_timer->frame->jsobjWindow;
            szSrc = js_timer->frame->szSrc;
            script = js_timer->script;
            frame = js_timer->frame;
            bRepeat = js_timer->bRepeat;

            if (!js_timer->bRepeat)
            {
                js_timer->script = NULL;
                /* relink the list around the soon-to-be-removed element */
                if (js_timer->prev)
                {
                    js_timer->prev->next = js_timer->next;
                }
                if (js_timer->next)
                {
                    js_timer->next->prev = js_timer->prev;
                }
                if (f_first_js_timer == js_timer)
                {
                    f_first_js_timer = js_timer->next;
                }
                free = js_timer;
                BROWSER_free( free );
                free = NULL;
            }

            if (!jsobjWindow)
            {
                CreateJSWindowObject(g_JavascriptContext, frame);
            }
            ExecuteJavaScriptSource( frame, szSrc, jsobjWindow, script, &rval);

            if (!bRepeat)
            {
                BROWSER_free( script );
                script = NULL;
            }

            js_timer = NULL;
            break; /* out of the while loop */
        }

        js_timer = js_timer->next;
    }
}

/*****************************************************************************
*
* Function Name : Timer_RemoveAllJS
* Description   : Clear all of the javascript timeout handlers
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void Timer_RemoveAllJS(void)
{
    JS_TIMER_DATA *ptimer = f_first_js_timer;
    JS_TIMER_DATA *next;

    while (ptimer)
    {
        next = ptimer->next;

        Timer_ClearTimer(ptimer->id);
        BROWSER_free( ptimer->script );
        ptimer->script = NULL;
        ptimer->frame->bHasJSTimeout=FALSE;
        BROWSER_free( ptimer );

        ptimer = next;
    }
    f_first_js_timer = NULL;
}

/*****************************************************************************
*
* Function Name : SetHTTPRefreshTimeout
* Description   : Set the HTTP refresh timeout handler
*
*
* Parameters    : The frame, the timeout in seconds and the url to navigate to
* Changes       :
* Returns       :
*
*****************************************************************************/
USHORT SetHTTPRefreshTimeout(FRAME *frame, ULONG value, UBYTE *szURL)
{
    USHORT return_id = INVALID_TIMER_ID;
    HTTPREFRESH_TIMER_DATA *new_httprefresh_timer=NULL;

    if(frame && szURL)
    {
#ifdef OUTPUT_TIMER_INFO
        DEBUG_OutputDebugString("SetHTTPRefreshTimeout(%s, %d, %s)\n",
                                frame->szSrc, value, szURL);
#endif
        new_httprefresh_timer = BROWSER_malloc( sizeof( HTTPREFRESH_TIMER_DATA ));

        if ( new_httprefresh_timer != NULL )
        {
            new_httprefresh_timer->url = BROWSER_malloc( strlen((char *)szURL) + 1 );
            if ( new_httprefresh_timer->url != NULL )
            {
                strcpy( (char *)new_httprefresh_timer->url, (char *)szURL );
                new_httprefresh_timer->frame = frame;

                /* Start a timer (value here was in seconds) */
                Timer_SetTimer((value*1000), HTTPRefreshTimerCallback, FALSE, &new_httprefresh_timer->id);
                return_id = new_httprefresh_timer->id;

                frame->bHasHTTPRefreshTimeout = TRUE;

                /* Insert the new timer at the start of the list */
                new_httprefresh_timer->prev = NULL;
                new_httprefresh_timer->next = f_first_httprefresh_timer;
                if (f_first_httprefresh_timer)
                {
                    f_first_httprefresh_timer->prev = new_httprefresh_timer;
                }
                f_first_httprefresh_timer = new_httprefresh_timer;
            }
            else
            {
                BROWSER_free( new_httprefresh_timer );
                new_httprefresh_timer = NULL;
            }
        }
    }

    return return_id;
}

/*****************************************************************************
*
* Function Name : ClearHTTPRefreshTimeout
* Description   : Clear the HTTP Refresh timeout handler
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void ClearHTTPRefreshTimeout(FRAME *frame, USHORT timer_id)
{
    HTTPREFRESH_TIMER_DATA *ptimer = f_first_httprefresh_timer;
    HTTPREFRESH_TIMER_DATA *freeTimer;

    while(ptimer)
    {
        if ((frame == ptimer->frame) && ((timer_id == ptimer->id) || (timer_id == CLEAR_ALL_TIMERS_FOR_FRAME)))
        {
            /* relink the list around the soon-to-be-removed element */
            if (ptimer->prev)
            {
                ptimer->prev->next = ptimer->next;
            }
            if (ptimer->next)
            {
                ptimer->next->prev = ptimer->prev;
            }
            if (f_first_httprefresh_timer == ptimer)
            {
                f_first_httprefresh_timer = ptimer->next;
            }
            Timer_ClearTimer(ptimer->id);
            freeTimer = ptimer;
            ptimer = ptimer->next;
            BROWSER_free( freeTimer->url );
            freeTimer->url = NULL;
            BROWSER_free( freeTimer );
            freeTimer = NULL;
        }
        else
        {
            ptimer = ptimer->next;
        }
    }
}

static void HTTPRefreshTimerCallback(USHORT timer_id)
{
    HTTPREFRESH_TIMER_DATA *httprefresh_timer = f_first_httprefresh_timer;
    HTTPREFRESH_TIMER_DATA *prev = NULL;
    HTTPREFRESH_TIMER_DATA *freeTimer;
    UBYTE *szURL;
    FRAME *frame;
    UBYTE newURL[MAX_HREF + 1];

    while (httprefresh_timer)
    {
        if (httprefresh_timer->id == timer_id)
        {
            szURL = httprefresh_timer->url;
            frame = httprefresh_timer->frame;

            httprefresh_timer->url= NULL;
            /* relink the list around the soon-to-be-removed element */
            if (prev)
            {
                prev->next = httprefresh_timer->next;
            }
            if (f_first_httprefresh_timer == httprefresh_timer)
            {
                f_first_httprefresh_timer = httprefresh_timer->next;
            }
            freeTimer = httprefresh_timer;
            BROWSER_free( freeTimer );
            freeTimer = NULL;

            ResolveURL(frame, szURL, newURL);
            GoToNewPage(newURL, frame, NULL, TRUE);

            BROWSER_free( szURL );
            szURL = NULL;

            httprefresh_timer = NULL;
            break; /* out of the while loop */
        }
        prev = httprefresh_timer;
        httprefresh_timer = httprefresh_timer->next;
    }
}

/*****************************************************************************
*
* Function Name : Timer_RemoveAllHTTPRefresh
* Description   : Clear all of the HTTP refresh timeout handlers
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void Timer_RemoveAllHTTPRefresh(void)
{
    HTTPREFRESH_TIMER_DATA *ptimer = f_first_httprefresh_timer;
    HTTPREFRESH_TIMER_DATA *next;

    while (ptimer)
    {
        next = ptimer->next;

        Timer_ClearTimer(ptimer->id);
        BROWSER_free( ptimer->url );
        ptimer->url = NULL;
        ptimer->frame->bHasHTTPRefreshTimeout=FALSE;
        BROWSER_free( ptimer );

        ptimer = next;
    }
    f_first_httprefresh_timer = NULL;
}

/*****************************************************************************
*
* Function Name : UpdateTimerList
* Description   : Updates entries within the global timer list. This involves
*                 deleting any entries that have marked for deletion and
*                 removing any flags set for ignoring newly created timers.
*
* Parameters    :
* Changes       : f_first_timer
*                 f_last_timer
* Returns       :
*
*****************************************************************************/
static void UpdateTimerList(void)
{
    TIMER_DATA *timer = f_first_timer;
    TIMER_DATA *prev = NULL;
    TIMER_DATA *next;

    while (timer != NULL)
    {
        /* Store a pointer to the next timer */
        next = timer->next;

        /* If this timer has been marked for deletion */
        if (timer->flags & TFLAG_DELETE)
        {
            /* Update the reference to the first timer if we are about to delete it */
            if (timer == f_first_timer)
            {
                f_first_timer = next;

                /* Flag that we are no longer awaiting an update call if there are no
                   more timers left to update */
                if (f_first_timer == NULL)
                {
                    f_bAwaitingUpdateCall = FALSE;
                }
            }
            /* Update the next pointer for any previous timer */
            else if (prev != NULL)
            {
                prev->next = next;
            }

            /* Update the last timer */
            if (timer == f_last_timer)
            {
                f_last_timer = prev;
            }
            BROWSER_free(timer);
        }
        else
        {
            /* Remove ignore flag if set */
            if (timer->flags & TFLAG_IGNORE)
            {
                timer->flags ^= TFLAG_IGNORE;
            }

            prev = timer;
        }

        /* Use the stored next timer pointer as we may have deleted the current timer */
        timer = next;
    }
}
