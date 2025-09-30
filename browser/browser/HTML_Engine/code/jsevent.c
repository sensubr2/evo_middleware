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
*  Task/Module Name    :  Javascript Event object
*  File Name           :  jsevent.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript Event object
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.23  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:02  $
*
******************************************************************************/

#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"

#include "jsapi.h"

#include "frame.h"
#include "browser.h"

/* JScript includes: */
#include "jsobj.h"

#include "events.h"
#include "javascr.h"
#include "jsevent.h"

static JSObject *jsEventProto=NULL;

static JSBool Event(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool event_GetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSPropertySpec *CreateStaticEventProperties(JSContext *cx);

static UBYTE numEvents=0;

enum event_tinyid 
{
    EVENT_PROP_TYPE     = -1,
    EVENT_PROP_WHICH    = -2
};

static JSPropertySpec event_properties[] = {
    {"type",	EVENT_PROP_TYPE,    JSPROP_READONLY | JSPROP_PERMANENT, NULL, NULL},
    {"which",	EVENT_PROP_WHICH,   JSPROP_READONLY | JSPROP_PERMANENT, NULL, NULL},
    {0}
};

static JSClass jsEventClass = {
    "Event",
    0,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   event_GetProperty
* Description   :   Called when the javascript interpreter gets a property
*                   of the JS Event object
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool event_GetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    ULONG ulMaskedEvent=0;
    int32 counter;

    if (JSVAL_IS_INT(id))
    {
        if (JS_ValueToInt32(cx, id, &counter))
        {
            /* Sanity check the given parameter */
            if (counter<numEvents)
            {
                ulMaskedEvent = MASK_EVENT(jsEvents[counter].uint32Event, jsEvents[counter].uint32EventMask);
            }
        }
    }

    *vp = INT_TO_JSVAL(ulMaskedEvent & 0x7fffffff);

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   CreateStaticEventProperties
* Description   :   Create a property list of all the static properties in the Event object
*                   (e.g. Event.CLICK)
* Parameters    :   
* Changes       :
* Returns       :   
*
*****************************************************************************/
static JSPropertySpec *CreateStaticEventProperties(JSContext *cx)
{
    JSPropertySpec *staticproperties=NULL;
    UBYTE counter=0;
    BROWSER_EVENT_HANDLER *h;

    numEvents=0;
    h = jsEvents;
    while (h && h->szUppercaseEventName && (h->BrowserHandler || h->CreateJSEventObj))
    {
        numEvents++;
        h++;
    }

    if (numEvents)
    {
        staticproperties = JS_malloc(cx, ((numEvents + 1) * sizeof(JSPropertySpec)));
        if (staticproperties)
        {
            h = jsEvents;
            while (h && h->szUppercaseEventName && (h->BrowserHandler || h->CreateJSEventObj))
            {
                staticproperties[counter].name = (char *)h->szUppercaseEventName;
                staticproperties[counter].tinyid = (int8)counter;
                staticproperties[counter].flags = JSPROP_READONLY;
                staticproperties[counter].getter = event_GetProperty;
                staticproperties[counter].setter = NULL;

                counter++;
                h++;
            }
            /* The last element of the array must be zeroed */
            memset(&staticproperties[numEvents], 0, sizeof(JSPropertySpec));
        }
    }

    return staticproperties;
}

/*****************************************************************************
*
* Function Name :   CreateEventObject
* Description   :   Create a default JS Event object for the given event
*                   The event handler must add the event-specific properties
*
* Parameters    :   
* Changes       :
* Returns       :   JS Event object, or NULL on error
*
*****************************************************************************/
JSObject *CreateEventObject(JSContext *cx, JSObject *obj, ULONG event, BROWSER_EVENT_HANDLER *handler)
{
    JSObject *jsEventObj;
    JSObject *constructor;
    jsval rval;

    /* Create a new Event object... */
    jsEventObj = JS_NewObject(cx, &jsEventClass, jsEventProto, NULL);
    /* ... call its constructor to initialise the properties */
    constructor = JS_GetConstructor(cx, jsEventProto);
    if (constructor)
    {
        CallJSFunctionValue(NULL, cx, jsEventObj, OBJECT_TO_JSVAL(constructor), 0, NULL, &rval);
    }

    if (jsEventObj)
    {
        UBYTE *szLowercaseEventName;

        szLowercaseEventName = BROWSER_malloc(strlen((char *)handler->szUppercaseEventName)+1);
        if (szLowercaseEventName)
        {
            const UBYTE *p;
            UBYTE *q;
            p = handler->szUppercaseEventName;
            q = szLowercaseEventName;
            while (*p)
            {
                *q++ = (UBYTE)tolower(*p++);
            }
            *q = '\0';

            /* Set the Event.type property to be the name of the event */
            JS_DefineProperty(cx, jsEventObj, "type", STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)szLowercaseEventName)), NULL, NULL, JSPROP_READONLY | JSPROP_PERMANENT);

            BROWSER_free(szLowercaseEventName);
        }

        /* Set the Event.which property to be the eventID */
        JS_DefineProperty(cx, jsEventObj, "which", INT_TO_JSVAL(event & 0x7fffffff), NULL, NULL, JSPROP_READONLY | JSPROP_PERMANENT);
    }

    return jsEventObj;
}

/*****************************************************************************
*
* Function Name :   Event
* Description   :   Creates a new Event object
*                   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool Event(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbRetVal=JS_TRUE;

    if (!JS_InstanceOf(cx, obj, &jsEventClass, argv))
    {
        /* constructor call should follow 'new', but this one didn't */
        jsbRetVal=JS_FALSE;
    }
    else
    {
        /* define the properties of the object (as undefined...) */
        JS_DefineProperties(cx, obj, event_properties);
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   InitJSEventClass
* Description   :   Initialise the Event object class
*                   
*					
*
* Parameters    :   
* Changes       :
* Returns       :   JS Event prototype object or NULL on error
*
*****************************************************************************/
JSObject *InitJSEventClass(JSContext *cx, JSObject *obj)
{
    JSPropertySpec *staticproperties;
        
    staticproperties = CreateStaticEventProperties(cx);

    jsEventProto = JS_InitClass(cx, obj, NULL, &jsEventClass, Event, 0,
		                        NULL, NULL, staticproperties, NULL);

    if (staticproperties)
    {
        JS_free(cx, staticproperties);
    }

    return (jsEventProto);
}

