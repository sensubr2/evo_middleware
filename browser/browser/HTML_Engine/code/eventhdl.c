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
*  Task/Module Name    :  Javascript Event Handler
*  File Name           :  eventhdl.c
*  Author              :  Steve Taylor
*
*  Description         :  This module handles Core events which may be passed
*                      :  to the HTML/Javascript 'applications'
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.61  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:26:58  $
*
******************************************************************************/

#include <string.h>
#include <ctype.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "apiofs.h"

#include "jstypes.h"
#include "jsarena.h"
#ifdef DEBUG
#include "jsutil.h" /* for JS_ASSERT macro */
#endif
#include "jsapi.h"

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "page.h"
#include "javascr.h"
#include "actobj.h"
#include "events.h"
#include "eventhdl.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif

/* Javascript include files: */
#include "jsapi.h"
#include "jsfun.h"
#include "jsobj.h"

typedef struct _tagCountedCapturedJSEventsList
{
    BROWSER_EVENT_HANDLER *eventhandler;
    UBYTE count;
    struct _tagCountedCapturedJSEventsList *next;
} COUNTED_CAPTURED_JS_EVENTS;
static COUNTED_CAPTURED_JS_EVENTS *f_CountedCapturedJSEvents = NULL;

static BROWSER_EVENT_HANDLER *LookupEvent(ULONG ulMaskedEventID);
static BOOLEAN IsEventInCountedCapturedEvents(ULONG ulEventID);
static BOOLEAN IsEventCaptured(JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents, BROWSER_EVENT_HANDLER *eventhandler);
static JSBool CallJavascriptEventHandler(FRAME *frame, JSContext *cx, JSObject *jsobj,
										 ULONG ulEvent, BROWSER_EVENT_HANDLER *h, void *payload);
static JSBool CallJSEventHandlerFunction(FRAME *frame, JSContext *cx, JSObject *jsobj, JSFunction *jsfun,
										 ULONG ulEvent, BROWSER_EVENT_HANDLER *h, void *payload);

/*****************************************************************************
*
* Function Name :   FireJavascriptEvent
* Description   :   Send the Javascript event to the standard event handler routine.
*					(If the event is handled by Javascript)
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS FireJavascriptEvent(ULONG event, void *payload)
{
    STATUS status=STATUS_DEFER_DEFAULT;

    /* Check that the event is current handled by Javascript */
    if (IsEventInCountedCapturedEvents(event))
    {
        /* Send the event */
        status = JavascriptEventHandler(event, payload);
    }
    return(status);
}

/*****************************************************************************
*
* Function Name :   JavascriptEventHandler
* Description   :   Handle the event and pass it onto the relevant Javascript
*					event handler. If there are no handlers, call the default browser event
*                   handler (if there is one)
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS JavascriptEventHandler(ULONG event, void *payload)
{
    BROWSER_EVENT_HANDLER *h;
    STATUS status;
    STATUS ret_status = STATUS_DEFER_DEFAULT;
    FRAME *currentframe = NULL;
    ACTOBJ *activeObj = NULL;
    BOOLEAN bEventIsInCountedCapturedEvents = FALSE;
#ifdef FORMS_INCLUDED
    JSObject *form_js_object = GetActiveFormJSObject( );
#endif

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("JavascriptEventHandler: IN");
#endif

    /* Change the FP Select key to the IR Select key (since this is treated as a CLICK anyway) */
    if (event==EV_FP_KEY_SELECT)
    {
        event = EV_IR_KEY_SELECT;
    }

    h = jsEvents;
    while (h && h->szUppercaseEventName[0])
    {
        /* Special case - don't allow SELECT key to match KEYPRESS as it is treated as a CLICK... */
        if (((event & h->uint32EventMask) == h->uint32Event)
            && !((event == EV_IR_KEY_SELECT) && (h->uint32Event == EV_KEY)))
        {
            /* found handler */
            if (!currentframe)
            {
                currentframe = GetCurrentFrame();
            }
            bEventIsInCountedCapturedEvents = IsEventInCountedCapturedEvents(h->uint32Event);
            status = OK; /* Don't need to check further down event list if it is ordered correctly */

            /* only try and send event to JS objects if it has been captured in a frame somewhere */
            if ( ((h->bSendToAll && g_TopFrame)
                    || (!h->bSendToAll))
                && bEventIsInCountedCapturedEvents)
            {
                JSBool jsbRet;
                FRAME *targetframe=(h->bSendToAll ? g_TopFrame : currentframe);

                if (targetframe)
                {
                    /* pass the event onto Javascript - starting in the Top Frame */
                    jsbRet = RouteEvent(g_JavascriptContext, targetframe, TRUE, event, h, payload);
                    if (jsbRet==JS_FALSE)
                    {
                        /* The event has been handled */
                        if (h->bAllowOverrideDefaultHandler)
                        {
                            /* Over riding of the default handler is allowed, so finish processing this event */
                            ret_status = OK;
                        }
                        else
                        {
                            /* Over riding of this event is not allowed, so pass the event back to the default handler */
                            ret_status = STATUS_DEFER_DEFAULT;
                        }
                        break;                  /* from while loop */
                    }
                }
            }

#ifdef FORMS_INCLUDED
            /* Try for any form event handlers in the currently active form */
            /* only try and send event to JS objects if it has been captured in a frame somewhere */
            if (( form_js_object != NULL ) && bEventIsInCountedCapturedEvents)
            {
                JSBool jsbRet;
                jsbRet = CallJavascriptEventHandler(GetActiveFormFrame(), g_JavascriptContext, form_js_object, event, h, payload);
                if (jsbRet==JS_FALSE)
                {
                    /* The event has been handled */
                    if (h->bAllowOverrideDefaultHandler)
                    {
                        /* Over riding of the default handler is allowed, so finish processing this event */
                        ret_status = OK;
                    }
                    else
                    {
                        /* Over riding of this event is not allowed, so pass the event back to the default handler */
                        ret_status = STATUS_DEFER_DEFAULT;
                    }
                    break; /* from while loop */
                }
            }
#endif  /* FORMS_INCLUDED */
            activeObj = GetActiveObj();
            /* Try a Javascript event handler in the current active object */
            /* if the Javascript event handler is to be run before the browser event handler */
            /* only try and send event to JS objects if it has been captured in a frame somewhere */
            if ((activeObj != NULL) && (activeObj->jsObject != NULL) &&
                bEventIsInCountedCapturedEvents &&
                !FLAGSET(activeObj->flags, AOFLAG_CALL_BROWSER_EVENT_HANDLER_FIRST))
            {
                JSBool jsbRet;
                jsbRet = CallJavascriptEventHandler(activeObj->frame, g_JavascriptContext, activeObj->jsObject, event, h, payload);
                if (jsbRet==JS_FALSE)
                {
                    /* The event has been handled */
                    if (h->bAllowOverrideDefaultHandler)
                    {
                        /* Over riding of the default handler is allowed, so finish processing this event */
                        ret_status = OK;
                    }
                    else
                    {
                        /* Over riding of this event is not allowed, so pass the event back to the default handler */
                        ret_status = STATUS_DEFER_DEFAULT;
                    }
                    break; /* from while loop */
                }
            }

            if (h->BrowserHandler)
            {
                status = (h->BrowserHandler)(event, h->uint32EventMask, payload); /* pass the event onto the Browser */
                ret_status = status;
            }

            activeObj = GetActiveObj();
            /* Try a Javascript event handler in the current active object */
            /* if the Javascript event handler is to be run after the browser event handler */
            /* only try and send event to JS objects if it has been captured in a frame somewhere */
            if ((activeObj != NULL) && (activeObj->jsObject != NULL) &&
                bEventIsInCountedCapturedEvents &&
                FLAGSET(activeObj->flags, AOFLAG_CALL_BROWSER_EVENT_HANDLER_FIRST))
            {
                JSBool jsbRet;
                jsbRet = CallJavascriptEventHandler(activeObj->frame, g_JavascriptContext, activeObj->jsObject, event, h, payload);
                if (jsbRet==JS_FALSE)
                {
                    /* The event has been handled */
                    if (h->bAllowOverrideDefaultHandler)
                    {
                        /* Over riding of the default handler is allowed, so finish processing this event */
                        ret_status = OK;
                    }
                    else
                    {
                        /* Over riding of this event is not allowed, so pass the event back to the default handler */
                        ret_status = STATUS_DEFER_DEFAULT;
                    }
                    break; /* from while loop */
                }
            }

            if (status == STATUS_DEFER_DEFAULT)
            {
                break; /* from while loop */
            }
            else if (status == STATUS_CONTINUE)
            {
                h++; /* continue in loop */
            }
            else
            {
                break; /* from while loop */
            }
        }
        else
        {
            h++; /* try next handler */
        }
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("JavascriptEventHandler: OUT");
#endif

    return (ret_status);
}


/*****************************************************************************
*
* Function Name :   CallJavascriptEventHandler
* Description   :   Lookup and call the event handler in the given JS object
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool CallJavascriptEventHandler(FRAME *frame, JSContext *cx, JSObject *jsobj,
										 ULONG ulEvent, BROWSER_EVENT_HANDLER *h, void *payload)
{
    UBYTE *szEventName;
    jsval vp;
    JSBool retval;
    JSBool jsbReturnCode=JS_TRUE;
    JSFunction *jsfun;

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("CallJavascriptEventHandler: IN");
#endif

    /* Map the API key events to standard ASCII key codes */
    if ((ulEvent & EV_IR_KEY_NUMBER_MASK) == EV_IR_KEY_NUMBER)
    {
        ulEvent = (ulEvent - EV_IR_KEY_ZERO) + '0';
    }
    else if ((ulEvent & EV_FP_KEY_NUMBER_MASK) == EV_FP_KEY_NUMBER)
    {
        ulEvent = (ulEvent - EV_FP_KEY_ZERO) + '0';
    }
    else if (((ulEvent >= EV_IR_KEYBOARD_KEY_001) && (ulEvent <= EV_IR_KEYBOARD_KEY_193))
             || (ulEvent == EV_IR_KEYBOARD_KEY_SPACE))
    {
        APPMGRTranslateKeyboardKey(ulEvent, &ulEvent);
    }

    szEventName = (UBYTE *)BROWSER_malloc(strlen((char *)(h->szUppercaseEventName))+3);
    if (szEventName)
    {
        const UBYTE *p;
        UBYTE *q;
        strcpy((char *)szEventName, "on");
        p = h->szUppercaseEventName;
        q = szEventName + 2;
        while (*p)
        {
            *q++ = (UBYTE)tolower(*p++);
        }
        *q = '\0';

        retval = JS_GetProperty(cx, jsobj, (char *)szEventName, &vp);
        if ((retval==JS_TRUE) && JSVAL_IS_FUNCTION(cx, vp))
        {
            jsfun = JS_ValueToFunction(cx, vp);
            if (jsfun)
            {
                jsbReturnCode = CallJSEventHandlerFunction(frame, cx, jsobj, jsfun, ulEvent, h, payload);
            }
        }

        BROWSER_free(szEventName);
    }
    else
    {
        Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CallJavascriptEventHandler: szEventName");
    }

#ifdef OUTPUT_PROFILE_TIMING
    DEBUG_OutputProfileTiming("CallJavascriptEventHandler: OUT");
#endif

    return jsbReturnCode;
}

/*****************************************************************************
*
* Function Name :   CallJSEventHandlerFunction
* Description   :   Call the given event handler function in the JS object
*                   with an Event object as the parameter
*
* Parameters    :
* Changes       :
* Returns       :   TRUE if the script executed OK, or if there was no handler script
*                   FALSE if the script returned JS_FALSE
*
*****************************************************************************/
static JSBool CallJSEventHandlerFunction(FRAME *frame, JSContext *cx, JSObject *jsobj, JSFunction *jsfun,
										 ULONG ulEvent, BROWSER_EVENT_HANDLER *h, void *payload)
{
   JSBool jsbReturnCode=JS_TRUE;
   static JSObject *eventObj=NULL;

   if (h->CreateJSEventObj)
   {
      eventObj = (h->CreateJSEventObj)(cx, jsobj, ulEvent, h, payload); /* Create the Javascript Event object */
      if (eventObj)
      {
         jsval argv[1];
         jsval rval;

         JS_AddRoot(cx, &eventObj);
         argv[0]=OBJECT_TO_JSVAL(eventObj);
         CallJSFunction(frame, cx, jsobj, jsfun, 1, argv, &rval);
         if (JSVAL_TO_BOOLEAN(rval) == JS_FALSE)
         {
            jsbReturnCode=JS_FALSE;          /* The event has been handled OK by JS */
         }
         else
         {
            jsbReturnCode=JS_TRUE;    /* JS function returning true means 'pass on the event to other handlers' */
         }
      }
	  JS_ClearScope(cx, eventObj);
      JS_RemoveRoot(cx, &eventObj);
   }
   return jsbReturnCode;
}

/*****************************************************************************
*
* Function Name :   ClearJavascriptCapturedEventsList
* Description   :   Clear the list of Javascript captured events
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
void ClearJavascriptCapturedEventsList(JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents)
{
    COUNTED_CAPTURED_JS_EVENTS *previous_counted_captured_js_events = NULL;
    COUNTED_CAPTURED_JS_EVENTS *counted_captured_js_events = f_CountedCapturedJSEvents;
    COUNTED_CAPTURED_JS_EVENTS *tmp = NULL;

    if (javascriptCapturedEvents)
    {
        JAVASCRIPT_CAPTURED_EVENTS *next;

        while (javascriptCapturedEvents)
        {
            next = javascriptCapturedEvents->next;
            if (javascriptCapturedEvents->szTempScript)
            {
                BROWSER_free(javascriptCapturedEvents->szTempScript);
                javascriptCapturedEvents->szTempScript = NULL;
            }
            while (counted_captured_js_events)
            {
                if (counted_captured_js_events->eventhandler == javascriptCapturedEvents->handled_event)
                {
                    /* found the event */
                    counted_captured_js_events->count--;
                    if (counted_captured_js_events->count==0)
                    {
                        /* remove the event from the saved list */
                        if (previous_counted_captured_js_events)
                        {
                            previous_counted_captured_js_events->next = counted_captured_js_events->next;
                        }
                        if (f_CountedCapturedJSEvents==counted_captured_js_events)
                        {
                            f_CountedCapturedJSEvents = counted_captured_js_events->next;
                        }
						tmp = counted_captured_js_events->next;
                        BROWSER_free(counted_captured_js_events);
						counted_captured_js_events = tmp;
                    }
                    break; /* out of the while loop */
                }
                previous_counted_captured_js_events = counted_captured_js_events;
                counted_captured_js_events = counted_captured_js_events->next;
            }
            BROWSER_free(javascriptCapturedEvents);
            javascriptCapturedEvents = next;
        }
    }
}

/*****************************************************************************
*
* Function Name :   AddBrowserCapturedEventToList
* Description   :   If the given eventName is valid, adds a new JAVASCRIPT_CAPTURED_EVENTS
*                   object to the pJavascriptCapturedEvents list
*
*
* Parameters    :   szEventName = uppercase event name (must be specified in events.c)
*
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
STATUS AddBrowserCapturedEventToList(UBYTE *szEventName, UBYTE *szScript, JAVASCRIPT_CAPTURED_EVENTS **pJavascriptCapturedEvents)
{
    BROWSER_EVENT_HANDLER *h;
    STATUS status = NOT_OK;

    if (szEventName && *szEventName && strlen((char *)szEventName)>2)
    {
        /* Search through the event handler list to find a match of the given event name */
        h = jsEvents;
        while (h && h->szUppercaseEventName && (h->BrowserHandler || h->CreateJSEventObj))
        {
            if ( !strcmp((char *)h->szUppercaseEventName, (char *)&szEventName[2]))
            {
                /* found event */
                status = AddJavascriptCapturedEventToList(pJavascriptCapturedEvents, 0, h, szScript);
                break; /* from the while loop */
            }
            h++;
        }
    }
    return (status);
}

/*****************************************************************************
*
* Function Name :   AddJavascriptCapturedEventToList
* Description   :   Add a new event to the list of Javascript captured events for the frame
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS AddJavascriptCapturedEventToList(JAVASCRIPT_CAPTURED_EVENTS **pJavascriptCapturedEvents, ULONG ulMaskedEventID, BROWSER_EVENT_HANDLER *browserEventHandler, UBYTE *szScript)
{
    COUNTED_CAPTURED_JS_EVENTS *counted_captured_js_events = f_CountedCapturedJSEvents;
    JAVASCRIPT_CAPTURED_EVENTS *event_ptr;
    BROWSER_EVENT_HANDLER *handled_event = browserEventHandler;

    if (!browserEventHandler)
    {
        /* Find the event id and event mask for the event name */
        handled_event = LookupEvent(ulMaskedEventID);
        if (!handled_event)
        {
            return ERROR;
        }
    }

    event_ptr = *pJavascriptCapturedEvents;

    if (event_ptr)
    {
        /* scan through the list to the end - dropping out if the event is already there */
        while (event_ptr)
        {
            if ((event_ptr->handled_event) == handled_event)
            {
                /* the event is already in the list */
                break; /* from the while loop */
            }
            event_ptr=event_ptr->next;
        }
    }

    /* If event_ptr is still not NULL, then the event must already be in the list */
    if (!event_ptr)
    {
        event_ptr = BROWSER_malloc(sizeof(JAVASCRIPT_CAPTURED_EVENTS));
        if (event_ptr)
        {
            JAVASCRIPT_CAPTURED_EVENTS *temp;

            event_ptr->handled_event = handled_event;
            if (szScript && *szScript)
            {
                event_ptr->szTempScript = BROWSER_malloc(strlen((char *)szScript)+1);
                if (event_ptr->szTempScript)
                {
                    strcpy((char *)event_ptr->szTempScript, (char *)szScript);
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddJavascriptCapturedEventToList: event_ptr->szTempScript");
                }
            }
            else
            {
                event_ptr->szTempScript = NULL;
            }

            /* insert the captured event at the start of the list */
            temp = *pJavascriptCapturedEvents;
            *pJavascriptCapturedEvents = event_ptr;
            event_ptr->next = temp;

            /* insert (or increment) the event into the counted captured events list */
            while (counted_captured_js_events)
            {
                if (counted_captured_js_events->eventhandler == event_ptr->handled_event)
                {
                    /* found the event */
                    counted_captured_js_events->count++;
                    break; /* out of the while loop */
                }
                counted_captured_js_events = counted_captured_js_events->next;
            }
            if (!counted_captured_js_events)
            {
                /* didn't find the event in the list - create a new entry */
                counted_captured_js_events = BROWSER_malloc(sizeof(COUNTED_CAPTURED_JS_EVENTS));
                if (counted_captured_js_events)
                {
                    counted_captured_js_events->eventhandler = event_ptr->handled_event;
                    counted_captured_js_events->count=1;
                    counted_captured_js_events->next = f_CountedCapturedJSEvents;
                    f_CountedCapturedJSEvents = counted_captured_js_events;
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddJavascriptCapturedEventToList: counted_captured_js_events");
                }
            }
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"AddJavascriptCapturedEventToList: event_ptr");
        }
    }

    return OK;
}

/*****************************************************************************
*
* Function Name :   RemoveJavascriptCapturedEventFromList
* Description   :   Remove an event from the list of Javascript captured events
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS RemoveJavascriptCapturedEventFromList(JAVASCRIPT_CAPTURED_EVENTS **pJavascriptCapturedEvents, ULONG ulMaskedEventID)
{
    JAVASCRIPT_CAPTURED_EVENTS *event_ptr;
    JAVASCRIPT_CAPTURED_EVENTS *previous_event_ptr=NULL;
    BROWSER_EVENT_HANDLER *handled_event;

    /* Find the event id and event mask for the event name */
    handled_event = LookupEvent(ulMaskedEventID);
    if (!handled_event)
    {
        return ERROR;
    }

    event_ptr = *pJavascriptCapturedEvents;

    if (event_ptr)
    {
        /* scan through the list to the end - dropping out if the event is there */
        while (event_ptr)
        {
            if ((event_ptr->handled_event) == handled_event)
            {
                /* the event is in the list */
                break; /* from the while loop */
            }
            previous_event_ptr = event_ptr;
            event_ptr=event_ptr->next;
        }
    }

    /* If event_ptr is not NULL, then the event must be in the list */
    if (event_ptr)
    {
        if (previous_event_ptr)
        {
            /* then the found event is not at the start of the list */
            previous_event_ptr->next = event_ptr->next;
        }
        else
        {
            /* the found event is at the start of the list */
            *pJavascriptCapturedEvents = event_ptr->next;
        }
        BROWSER_free(event_ptr);
    }

    return OK;
}

/*****************************************************************************
*
* Function Name :   LookupEvent
* Description   :   Find the event handled structure for the given masked event
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static BROWSER_EVENT_HANDLER *LookupEvent(ULONG ulMaskedEvent)
{
    BROWSER_EVENT_HANDLER *h;
    BOOLEAN bFoundEvent=FALSE;

    /* Search through the event handler list to find a match of the given masked event */
    h = jsEvents;
    while (h && h->szUppercaseEventName[0] && (h->BrowserHandler || h->CreateJSEventObj))
    {
        if ( (h->uint32Event | (~h->uint32EventMask)) == ulMaskedEvent)
        {
            /* found event */
            bFoundEvent=TRUE;
            break; /* from the while loop */
        }
        h++;
    }

    return (bFoundEvent ? h : NULL);
}

/*****************************************************************************
*
* Function Name :   IsEventCaptured
* Description   :   Check if the event is captured in the given list of captured events
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static BOOLEAN IsEventCaptured(JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents, BROWSER_EVENT_HANDLER *eventhandler)
{
    BOOLEAN bRetVal = FALSE;
    JAVASCRIPT_CAPTURED_EVENTS *event_ptr = javascriptCapturedEvents;

    while (event_ptr)
    {
        if ((event_ptr->handled_event) == eventhandler)
        {
            /* found the event in the captured event list */
            bRetVal = TRUE;
            break; /* out of the while loop */
        }
        event_ptr = event_ptr->next;
    }

    return bRetVal;
}

/*****************************************************************************
*
* Function Name :   IsEventInCountedCapturedEvents
* Description   :   Check if the event is captured in the internal list of counted captured events
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static BOOLEAN IsEventInCountedCapturedEvents(ULONG ulEventID)
{
    BOOLEAN bRetVal = FALSE;
    COUNTED_CAPTURED_JS_EVENTS *counted_captured_js_events = f_CountedCapturedJSEvents;

    while (counted_captured_js_events)
    {
        if (counted_captured_js_events->eventhandler->uint32Event == ulEventID)
        {
            /* found the event in the captured event list */
            bRetVal = TRUE;
            break; /* out of the while loop */
        }
        counted_captured_js_events = counted_captured_js_events->next;
    }

    return bRetVal;
}

/*****************************************************************************
*
* Function Name :   RouteEvent
* Description   :   Route the event to the first window starting from the given
*                   frame, which has captured the event.
*                   If the BROWSER_EVENT_HANDLER and payload parameters are NULL,
*                   the last used values are substituted.
*                   It will not check the given frame if bTryCurrentFrame=FALSE
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
JSBool RouteEvent(JSContext *cx, FRAME *StartFrame, BOOLEAN bTryCurrentFrame, ULONG ulEvent, BROWSER_EVENT_HANDLER *h, void *payload)
{
    JSBool jsbRet=JS_TRUE;
    static void *lastPayload=NULL;
    static BROWSER_EVENT_HANDLER *lastEventHandler=NULL;
    static ULONG lastEvent=0;

    if (StartFrame)
    {
        if (h)
        {
            lastEventHandler = h;
        }
        if (payload)
        {
            lastPayload = payload;
        }
        if (ulEvent)
        {
            lastEvent = ulEvent;
        }

        if (lastEventHandler && lastEvent)
        {
            if ((bTryCurrentFrame) && StartFrame->javascriptCapturedEvents && (IsEventCaptured(StartFrame->javascriptCapturedEvents, h)))
            {
                /* call JS event handler */
                if (StartFrame->jsobjWindow)
                {
                    jsbRet = CallJavascriptEventHandler(StartFrame, cx, StartFrame->jsobjWindow, lastEvent, lastEventHandler, lastPayload); /* pass the event onto Javascript */
                }
            }
            else if (lastEventHandler->bSendToAll)
            {
                /* Perform a depth-first search of the frames tree */
                if (StartFrame->child)
                {
                    jsbRet = RouteEvent(cx, StartFrame->child, TRUE, lastEvent, lastEventHandler, lastPayload);
                }
                if ((jsbRet == JS_TRUE) && (StartFrame->next))
                {
                    jsbRet = RouteEvent(cx, StartFrame->next, TRUE, lastEvent, lastEventHandler, lastPayload);
                }
            }
            else if (!bTryCurrentFrame)
            {
                /* Route the event to all frames above the current frame in the branch */
                if (StartFrame->parent)
                {
                    jsbRet = RouteEvent(cx, StartFrame->parent, TRUE, lastEvent, lastEventHandler, lastPayload);
                }
            }
        }
    }

    return jsbRet;
}


/*****************************************************************************
*
* Function Name :   CompileBrowserCapturedEvents
* Description   :   "Compile" the list of event handler scripts into Javascript functions
*                   and free the temporary storage of the script text
*
* Parameters    :
*
* Changes       :
* Returns       :
*
*****************************************************************************/
STATUS CompileBrowserCapturedEvents(JSContext *cx, JSObject *jsObject, JAVASCRIPT_CAPTURED_EVENTS *javascriptCapturedEvents)
{
    JAVASCRIPT_CAPTURED_EVENTS *p_event = javascriptCapturedEvents;
    char *argnames[1];
    argnames[0]="event";

    if (cx && jsObject)
    {
        /* loop through the saved onXXX events and add them as properties of the JS object */
        while (p_event && p_event->szTempScript)
        {
            UBYTE *szEventName = BROWSER_malloc(strlen((char *)p_event->handled_event->szUppercaseEventName)+3);
            if (szEventName)
            {
                const UBYTE *p;
                UBYTE *q;
                strcpy((char *)szEventName, "on");
                p = p_event->handled_event->szUppercaseEventName;
                q = szEventName + 2;
                while (*p)
                {
                    *q++ = (UBYTE)tolower(*p++);
                }
                *q='\0';
                JS_CompileFunction(cx, jsObject, (const char *)szEventName,
		                                    1, (const char **)argnames,
		                                    (const char *)p_event->szTempScript, (size_t)strlen((char *)p_event->szTempScript),
		                                    (const char *)NULL, (uintN)0);
                BROWSER_free(p_event->szTempScript);
                p_event->szTempScript = NULL;

                BROWSER_free(szEventName);
            }
            else
            {
                Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CompileBrowserCapturedEvents: szEventName");
            }
            p_event=p_event->next;
        }
    }

    return TRUE;
}


