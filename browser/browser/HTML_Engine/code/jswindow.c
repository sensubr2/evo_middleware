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
*  Task/Module Name    :  Javascript Window object
*  File Name           :  jswindow.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript window object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.77.1.1  $$Author:   avinashp  $$Date:   13 Mar 2007 19:27:44  $
*
******************************************************************************/

#include <time.h>
#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apiofs.h"
#include "apigui.h"
#include "apigui32.h"
#include "api_ieng.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#ifdef ALERT_BOX_SUPPORTED
#include "apiscrmn.h"
#include "apirtc.h"
#endif /* ALERT_BOX_SUPPORTED */

#include "jsapi.h"
#include "jsstr.h"  /* for the definition of the JSString structure */

#include "brow_lib.h"

#include "frame.h"
#include "browser.h"
#include "contobj.h"
#include "page.h"
#include "javascr.h"
#include "events.h"
#include "eventhdl.h"
#include "timer.h"

#ifdef ALERT_BOX_SUPPORTED
#include "bpalette.h"
#include "htmltext.h"
#include "htmltag.h"
#include "css.h"
#include "fontman.h"
#include "actobj.h"
#ifdef FORMS_INCLUDED
#include "form.h"
#endif
#include "table.h"
#include "htmlpars.h"

#endif /* ALERT_BOX_SUPPORTED */

/*jscript include:*/
#include "jsapi.h"
#include "jsobj.h"

#if defined(_WINDOWS) && !defined(ALERT_BOX_SUPPORTED)
  #define MessageBox MessageBoxA
  extern int _stdcall MessageBoxA( void *hWnd, const char *lpText, const char *lpCaption, unsigned int uType);
  #define MB_ICONEXCLAMATION          0x00000030L
  #define MB_OK                       0x00000000L
#endif

#ifdef ALERT_BOX_SUPPORTED

#define ALERT_BOX_MAX_CHARS_LINE	(100)
#define ALERT_BOX_MAX_LINES			(5)
#define ALERT_BOX_BORDER_WIDTH		(4)
#define ALERT_BOX_MARGIN_WIDTH		(6)
#define ALERT_OUTSIDE_MARGIN		(50)
#define ALERT_BOX_TITLE				"Javascript Alert"
#define ALERT_BOX_TIME_TICKS		(ALERT_BOX_TIME_SECS * NUMBER_OF_OS_TICKS_PER_SECOND)
#define ALERT_COUNTDOWN_CHAR_WIDTH  (20) /* Estimated width of alert countdown digit */

#ifdef JAVASCRIPT_ALERTBOX_OPTIMIZATION 
static ULONG AlertTimerId = 0;
#define ALERTBOX_TIMER_TIMEOUT_FOR_EVERY_SECOND (1000)
#endif /* JAVASCRIPT_ALERTBOX_OPTIMIZATION  */

#endif /* ALERT_BOX_SUPPORTED */

enum window_tinyid
{
	window_PROP_WINDOW		= -1,
	window_PROP_SELF		= -2,
	window_PROP_LOCATION	= -3,
    window_PROP_TOP         = -4,
    window_PROP_PARENT      = -5,
    window_PROP_NAME        = -6,
    window_PROP_DOCUMENT    = -7,
    window_PROP_FRAMES      = -8,
    window_PROP_LENGTH      = -9,
    window_PROP_NAVIGATOR   = -10,
    window_PROP_SCREEN      = -11,
#ifdef JSMODEM_SUPPORTED
	window_PROP_MODEM		= -13,
#endif
#ifdef JSVOD_SUPPORTED
	window_PROP_VOD			= -14,
#endif
        window_PROP_APPMGR      = -15,
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
        window_PROP_BLINK       = -16,
#endif
        window_PROP_HISTORY     = -12
};

static JSObject *f_proto_obj=NULL;

static JSBool window_getStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool window_getFrameNameProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);

static JSBool Alert(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool setTimeout(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool setInterval(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool clearTimeout(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static JSBool home(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static void AddJSWindowChildren(JSContext *cx, struct frame_t *frame);

#ifdef ALERT_BOX_SUPPORTED
static STATUS AlertBox(UBYTE *msg, USHORT window_timeout);

#ifdef JAVASCRIPT_ALERTBOX_OPTIMIZATION 
static void AlertBoxTimerCallback(ULONG timer_id, TAG user_data);
#endif /* JAVASCRIPT_ALERTBOX_OPTIMIZATION  */

#endif




static JSPropertySpec jsWindowStaticProperties[] = {
    {"window",		window_PROP_WINDOW,	    JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
    {"self",		window_PROP_SELF,	    JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
    {"top",	        window_PROP_TOP,	    JSPROP_PERMANENT,                       window_getStaticProperty, NULL},
    {"parent",	    window_PROP_PARENT,	    JSPROP_PERMANENT,                       window_getStaticProperty, NULL},
    {"name",        window_PROP_NAME,	    JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
    {"frames",      window_PROP_FRAMES,	    JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
    {"length",      window_PROP_LENGTH,	    JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
    {"document",    window_PROP_DOCUMENT,	JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
    {"navigator",   window_PROP_NAVIGATOR,	JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    {"blink",       window_PROP_BLINK,	    JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
#endif
    {"screen",      window_PROP_SCREEN,	    JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
    {"history",     window_PROP_HISTORY,	JSPROP_PERMANENT | JSPROP_READONLY,     window_getStaticProperty, NULL},
#ifdef JSMODEM_SUPPORTED
	{"modem",		window_PROP_MODEM,		JSPROP_PERMANENT | JSPROP_READONLY,		window_getStaticProperty, NULL},
#endif
#ifdef JSVOD_SUPPORTED
	{"VOD",			window_PROP_VOD,		JSPROP_PERMANENT | JSPROP_READONLY,		window_getStaticProperty, NULL},
#endif
    {"applicationmanager",		window_PROP_APPMGR,		JSPROP_PERMANENT | JSPROP_READONLY,		window_getStaticProperty, NULL},
    {0}
};

static JSPropertySpec jsWindowLocationProperty[] = {
    {"location",	window_PROP_LOCATION,	JSPROP_PERMANENT,                       window_getStaticProperty, win_doc_setLocation},
    {0}
};

/* NOTE: "escape" and "unescape" Window methods are now handled within
         the JS interpreter */
static JSFunctionSpec jsWindowStaticMethods[] = {
    {"alert",           Alert,         2, 0, 0},
    {"setTimeout",      setTimeout,    2, 0, 0},
    {"setInterval",     setInterval,   2, 0, 0},
    {"clearTimeout",    clearTimeout,  1, 0, 0},
    {"clearInterval",   clearTimeout,  1, 0, 0}, /* Use clearTimeout here because the code is the same */
    {"captureEvents",   captureEvents, 1, 0, 0},
    {"home",            home,          0, 0, 0},
    {"back",            goback,        0, 0, 0},
    {"routeEvent",      routeEvent,    1, 0, 0},
    {"releaseEvents",   releaseEvents, 1, 0, 0},
    {0}
};

static JSClass jsWindowClass = {
    "window",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   window_getStaticProperty
* Description   :   Called when the javascript interpreter gets a static property
*					of the window object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool window_getStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    FRAME *frame;
    JSBool jsbRetVal=JS_TRUE;

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            switch (slot)
            {
                case window_PROP_LOCATION:
                    if (frame->jsobjLocation)
                    {
                        *vp = OBJECT_TO_JSVAL(frame->jsobjLocation);
                    }
                    else
                    {
                        frame->jsobjLocation = CreateJSLocationObject(cx, frame);
                        if (frame->jsobjLocation)
                        {
                            JS_AddRoot(cx, &frame->jsobjLocation);
                            *vp = OBJECT_TO_JSVAL(frame->jsobjLocation);
                        }
                    }
                    break;
                case window_PROP_WINDOW:
                case window_PROP_SELF:
                    *vp = OBJECT_TO_JSVAL(frame->jsobjWindow);
                    break;
                case window_PROP_TOP:
                    if (g_TopFrame)
                    {
                        if (!g_TopFrame->jsobjWindow)
                        {
                            CreateJSWindowObject(g_JavascriptContext, g_TopFrame);
                        }
                        if (g_TopFrame->jsobjWindow)
                        {
                            *vp = OBJECT_TO_JSVAL(g_TopFrame->jsobjWindow);
                        }
                    }
                    break;
                case window_PROP_PARENT:
                    if (frame->parent && !frame->parent->jsobjWindow)
                    {
                        CreateJSWindowObject(g_JavascriptContext, frame->parent);
                    }
                    *vp = OBJECT_TO_JSVAL(frame->parent ? frame->parent->jsobjWindow : frame->jsobjWindow);
                    break;
                case window_PROP_NAME:
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)frame->szName));
                    break;
                case window_PROP_DOCUMENT:
                    if (!frame->jsobjDocument)
                    {
                        /* Create the document object first */
                        CreateJSDocumentObject(cx, frame);
                    }
                    *vp = OBJECT_TO_JSVAL(frame->jsobjDocument);
                    break;
                case window_PROP_FRAMES:
                    if (frame->jsobjFramesArray)
                    {
                        *vp = OBJECT_TO_JSVAL(frame->jsobjFramesArray);
                    }
                    else
                    {
                        frame->jsobjFramesArray = JS_NewArrayObject(cx, 0, NULL);
                        if (frame->jsobjFramesArray)
                        {
                            FRAME *pf = frame->child;
                            USHORT count=0;
                            /* From the Mozilla spidermonkey reference:
                                It is often better to call JS_NewArrayObject(cx, 0, NULL),
                                store the returned object in a GC root, and then populate
                                its elements with JS_SetElement or JS_DefineElement.
                                This avoids unrooted jsvals in vector from being subject
                                to garbage collection until the new object has been populated.
                            */
                            JS_AddRoot(cx, &frame->jsobjFramesArray);
                            while (pf)
                            {
                                if (!pf->jsobjWindow)
                                {
                                    CreateJSWindowObject(g_JavascriptContext, pf);
                                }
                                JS_DefineElement(cx, frame->jsobjFramesArray, (jsint)count,
                                    OBJECT_TO_JSVAL(pf->jsobjWindow),
                                    JS_PropertyStub, JS_PropertyStub, JSPROP_READONLY);

                                /* If the frame has a name than define it as a named
                                property within the array so that it can be referenced
                                in JS with .frames["myFrameName"] */
                                if (pf->szName != NULL)
                                {
                                    JS_DefineProperty(cx, frame->jsobjFramesArray, (char *)pf->szName,
                                        OBJECT_TO_JSVAL(pf->jsobjWindow),
                                        JS_PropertyStub, JS_PropertyStub,
                                        JSPROP_ENUMERATE | JSPROP_READONLY);
                                }

                                count++;
                                pf = pf->next;
                            }
                            *vp = OBJECT_TO_JSVAL(frame->jsobjFramesArray);
                        }
                    }
                    break;
                case window_PROP_LENGTH:
                    {
                        FRAME *pf=frame->child;
                        USHORT count=0;
                        while (pf)
                        {
                            count++;
                            pf=pf->next;
                        }
                        *vp = INT_TO_JSVAL(count);
                    }
                    break;
                case window_PROP_NAVIGATOR:
                    *vp = OBJECT_TO_JSVAL(GetJSNavigatorObject());
                    break;
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
                case window_PROP_BLINK:
                    *vp = OBJECT_TO_JSVAL(GetJSBlinkObject());
                    break;
#endif
                case window_PROP_SCREEN:
                    *vp = OBJECT_TO_JSVAL(GetJSScreenObject());
                    break;
                case window_PROP_HISTORY:
                    *vp = OBJECT_TO_JSVAL(GetJSHistoryObject());
                    break;
#ifdef JSMODEM_SUPPORTED
				case window_PROP_MODEM:
					*vp = OBJECT_TO_JSVAL(GetJSModemObject());
					break;
#endif
#ifdef JSVOD_SUPPORTED
				case window_PROP_VOD:
					*vp = OBJECT_TO_JSVAL(GetJSVODObject());
					break;
#endif
				case window_PROP_APPMGR:
					*vp = OBJECT_TO_JSVAL(GetJSAppMgrObject());
					break;
                default:
                    break;
            }
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   window_getFrameNameProperty
* Description   :   Called when the javascript interpreter gets a frame name property
*					of the window object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool window_getFrameNameProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    FRAME *frame;
    JSBool jsbRetVal=JS_TRUE;

    if (JSVAL_IS_STRING(id))
    {
        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            UBYTE *szName;
            JSString *jsstring = JS_ValueToString(cx, id);
            szName = (UBYTE *)JS_GetStringBytes(jsstring);
            if (szName && *szName)
            {
                FRAME *pf = frame->child;
                while (pf)
                {
                    if (pf->szName && !strcmp((char *)pf->szName, (char *)szName))
                    {
                        if (!pf->jsobjWindow)
                        {
                            CreateJSWindowObject(cx, pf);
                        }
                        *vp = OBJECT_TO_JSVAL(pf->jsobjWindow);
                        break; /* out of the while loop */
                    }
                    pf = pf->next;
                }
            }
        }
    }
    return (jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   Alert
* Description   :   Display an alert message to the user
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool Alert(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSString *str;
	USHORT window_timeout = ALERT_BOX_TIME_SECS;

	if (argc>=1)
	{
		str = JS_ValueToString(cx, argv[0]);

		if (!str)
		{
			return JS_FALSE;
		}

#ifdef REPORT_WARNINGS
		Browser_ReportWarning("Javascript Alert: %s\n", JS_GetStringBytes(str));
#endif

		if (argc>=2)
		{
			/* Allow 2nd parameter to switch off alert box if set to 0.
			 * Can be extended to pass the actual timout for the window in future
			 */
			if (JSVAL_IS_INT( argv[1] ))
			{
				window_timeout = (USHORT)JSVAL_TO_INT( argv[1] );
			}
		}

		if (window_timeout>0)
		{

#if defined INTERACTIVE_DEBUG_ENABLED
            InteractiveSendRs232Info((const char*)JS_GetStringBytes(str));
#endif

#if defined(_WINDOWS) && !defined(ALERT_BOX_SUPPORTED)
			MessageBox(NULL, JS_GetStringBytes(str), "Javascript Alert", MB_OK | MB_ICONEXCLAMATION);
#endif
#ifdef ALERT_BOX_SUPPORTED
			AlertBox((UBYTE *)JS_GetStringBytes(str), window_timeout);
#endif
		}
	}
	return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   home
* Description   :   Request that the Browser loads the home page
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool home(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    GoToHomePage();

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   setTimeout
* Description   :   Set a timeout for the current window
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool setTimeout(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal=JS_TRUE;
    FRAME *frame=NULL;
    USHORT timer_id;

    /* There are two forms of this method:
         (1) timerID = setTimeout(expression, msec)
         (2) timerID = setTimeout(function, msec, arg1, ..., argN)

      We will support only the first one for now...
    */

    if ((argc==2) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_NUMBER(argv[1]))
    {
        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            JSString *expression;
            int32 timeout;

            expression = JS_ValueToString(cx, argv[0]);
            if (expression)
            {
                if (JS_ValueToInt32(cx, argv[1], &timeout))
                {
                    timer_id = SetJSTimeout(frame, (UBYTE *)JS_GetStringBytes(expression), (ULONG)timeout, FALSE);
                    *rval = INT_TO_JSVAL(timer_id);
                }
            }
        }
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   setInterval
* Description   :   Set a repeating timeout for the current window
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool setInterval(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal=JS_TRUE;
    FRAME *frame=NULL;
    USHORT timer_id;

    /* There are two forms of this method:
         (1) timerID = setInterval(expression, msec)
         (2) timerID = setInterval(function, msec, arg1, ..., argN)

      We will support only the first one for now...
    */

    if ((argc==2) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_NUMBER(argv[1]))
    {
        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            JSString *expression;
            int32 timeout;

            expression = JS_ValueToString(cx, argv[0]);
            if (expression)
            {
                if (JS_ValueToInt32(cx, argv[1], &timeout))
                {
                    timer_id = SetJSTimeout(frame, (UBYTE *)JS_GetStringBytes(expression), (ULONG)timeout, TRUE);
                    *rval = INT_TO_JSVAL(timer_id);
                }
            }
        }
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   clearTimeout
* Description   :   Clear the timeout for the current window
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool clearTimeout(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal=JS_TRUE;
    FRAME *frame;
    USHORT timer_id;

    if ( argc==1 )
    {
        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            /* Convert the first argument to an unsigned 16 bit integer */
            if (JS_ValueToUint16(cx, argv[0], (uint16 *)&timer_id) == JS_TRUE)
            {
                ClearJSTimeout( frame, timer_id);
            }
        }
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   captureEvents
* Description   :   Add to the list of events which are handled by the window/document object
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
JSBool captureEvents(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal = JS_TRUE;
    FRAME *frame=NULL;

    if ((argc>=1) && JSVAL_IS_NUMBER(argv[0]))
    {
        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            int32 num;
            if (JS_ValueToInt32(cx, argv[0], &num))
            {
                /* Need to mask off the MSB bit as Javascript uses 31-bit ints */
                AddJavascriptCapturedEventToList(&frame->javascriptCapturedEvents, ((ULONG)num) & 0x7fffffff, NULL, NULL);
            }
        }
    }
    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name :   releaseEvents
* Description   :   Remove from the list of events which are handled by the window/document object
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
JSBool releaseEvents(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal = JS_TRUE;

    if ((argc>=1) && JSVAL_IS_NUMBER(argv[0]))
    {
        FRAME *frame=NULL;

        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            int32 num;
            if (JS_ValueToInt32(cx, argv[0], &num))
            {
                /* Need to mask off the MSB bit as Javascript uses 31-bit ints */
                RemoveJavascriptCapturedEventFromList(&frame->javascriptCapturedEvents, ((ULONG)num) & 0x7fffffff);
            }
        }
    }
    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name :   routeEvent
* Description   :   Route the event onto any remaining JavaScript event handlers
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
JSBool routeEvent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal = JS_TRUE;
    JSBool jsbReturnCode = JS_TRUE;

    /* Note: we don't _actually_ care what the parameter is, but it should be the Event object to be routed... */
    if ((argc==1) && JSVAL_IS_OBJECT(argv[0]))
    {
        FRAME *frame=NULL;

        frame = JS_GetPrivate(cx, obj);
        if (!frame)
        {
            jsbRetVal=JS_FALSE;
        }
        else
        {
            /* RouteEvent will use the last used event and payload if the params are NULL */
            /* RouteEvent will not check the given frame if bTryCurrentFrame=FALSE */
            jsbReturnCode = RouteEvent(cx, frame, FALSE, 0, NULL, NULL);
        }
    }

    *rval = BOOLEAN_TO_JSVAL(jsbReturnCode);

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name :   win_doc_setLocation
* Description   :   Called when the javascript interpreter sets the location property
*                   of the window/document object
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
JSBool win_doc_setLocation(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSString *str;
    FRAME *frame=NULL;

    str = JS_ValueToString(cx, *vp);

    if ((str != NULL) && (str->length <= MAX_HREF))
    {
        UBYTE newURL[MAX_HREF + 1];

        frame = JS_GetPrivate(cx, obj);
        if (frame)
        {
            ResolveURL(frame, (UBYTE *)JS_GetStringBytes(str), newURL);

            GoToNewPage(newURL, frame, NULL, TRUE);
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        /* Note that this will NOT catch all problems. In particular, ResolveURL will make the eventual URL longer... */
        /* The better fix is to change ResolveURL(), but this will require all uses to be fixed..TODO at some later date */
        /* str->chars is the URL in unicode (uint16* not a char*) */
        /* NOTE THAT WE FAIL SILENTLY on a set-top box!.. */
        Browser_ReportWarning("*** ERROR *** Cannot set location as new URL is too long (%d characters)! \n", str->length);
#endif
    }

    return (JS_TRUE);
}

/*****************************************************************************
*
* Function Name :   CreateJSWindowPrototype
* Description   :   Create the Javascript window prototype object
*
* Parameters    :
* Changes       :
* Returns       :   JS window proto object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSWindowPrototype(JSContext *cx)
{
    f_proto_obj = JS_NewObject(cx, &jsWindowClass, NULL, NULL);
    if (f_proto_obj)
    {
        /* Define the static properties/methods of the window object */
        JS_DefineFunctions(cx, f_proto_obj, jsWindowStaticMethods);
        JS_DefineProperties(cx, f_proto_obj, jsWindowStaticProperties);
        /* Define the window location property */
        JS_DefineProperties(cx, f_proto_obj, jsWindowLocationProperty);
    }
    return (f_proto_obj);
}

/*****************************************************************************
*
* Function Name :   CreateJSWindowObject
* Description   :   Create a new Javascript window object
*
* Parameters    :
* Changes       :
* Returns       :   JS window object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSWindowObject(JSContext *cx, FRAME *frame)
{
    JSObject *ret=NULL;

    if (f_proto_obj && frame)
    {
        frame->jsobjWindow = JS_NewObject(cx, &jsWindowClass, f_proto_obj, NULL);
        if (frame->jsobjWindow)
        {
            JS_AddRoot(cx, &frame->jsobjWindow);

            /* Save a pointer to the related frame in the private data of the object */
            JS_SetPrivate(cx, frame->jsobjWindow, frame);
            /* Define the window location property */
            JS_DefineProperties(cx, frame->jsobjWindow, jsWindowLocationProperty);

            if (frame && frame->child)
            {
                AddJSWindowChildren(cx, frame);
            }
            ret = (frame ? frame->jsobjWindow : NULL); /* to keep PCLINT quiet... */
        }
    }
    return (ret);
}

/*****************************************************************************
*
* Function Name :   AddJSWindowChildren
* Description   :   Adds child window objects (frames) to the current frame window object
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
static void AddJSWindowChildren(JSContext *cx, FRAME *frame)
{
    if (frame)
    {
        FRAME *child = frame->child;
        while (child)
        {
            AddJSWindowChild(cx, frame, child);
            child = child->next;
        }
    }
}

/*****************************************************************************
*
* Function Name :   AddJSWindowChild
* Description   :   Adds child window object (frame) to the given frame window object
*
* Parameters    :
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
void AddJSWindowChild(JSContext *cx, FRAME *parentframe, FRAME *childframe)
{
    if (parentframe && parentframe->jsobjWindow)
    {
        if (childframe->szName)
        {
            JS_DefineProperty(cx, parentframe->jsobjWindow, (char *)childframe->szName, JSVAL_VOID, window_getFrameNameProperty, NULL, JSPROP_PERMANENT | JSPROP_READONLY);
        }
    }
}

#ifdef ALERT_BOX_SUPPORTED

static STATUS AlertBox(UBYTE *msg, USHORT window_timeout)
{
    static UBYTE line_buf[(ALERT_BOX_MAX_CHARS_LINE*2)+2]; /* to allow for unicode string */
	FONT_FORMAT_TRUECOLOUR*pff=NULL;
	STATUS status;
	USHORT x, y;
	OSDOBJFORMAT_TRUECOLOUR box_format = {BDR_DROP_SDW1, 0, 0, ALERT_BOX_BORDER_WIDTH, 0};
	BOOLEAN bCharsLeft=TRUE;
    UBYTE *ptext = msg;
	UBYTE *pline_buf = line_buf;
	UBYTE lines=0;
	USHORT box_width = (USHORT)(g_ActiveScreenWidth - (ALERT_OUTSIDE_MARGIN * 2));
	USHORT box_height = 0; /* calculate later... */
	USHORT box_x = (USHORT)(g_LeftMargin + ((g_ActiveScreenWidth - box_width) / 2));
	USHORT box_y = 0; /* calculate later... */
	UBYTE line_spacing = 0; /* calculate later... */
    UBYTE *pAllocPreProcessedText=NULL;
    UBYTE *pAllocPostProcessedText=NULL;
	BROWSER_MODIFY_TEXT_BUFFER_FN PostModifyTextBufferFn = NULL;
	BROWSER_MODIFY_TEXT_BUFFER_FN PreModifyTextBufferFn = NULL;
	BOOLEAN bUnicodeText=FALSE;
	BOOLEAN bRedrawHourglass=FALSE;

    pff = GetCurrentFontFormat();
    if(!pff || !pff->core_font)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Failed to get font for AlertBox\n");
#endif
        return ERROR;
    }

	line_spacing = CalculateFontLineSpacing(pff);
	if (!line_spacing)
	{
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Failed to calculate AlertBox line_spacing\n");
#endif
        return ERROR;
    }

	box_height = (USHORT)(((ALERT_BOX_MAX_LINES+1) * line_spacing)
					+ (ALERT_BOX_BORDER_WIDTH*2) + (ALERT_BOX_MARGIN_WIDTH*2));
	if (!box_height)
	{
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Failed to calculate AlertBox height\n");
#endif
        return ERROR;
    }
	box_y = (USHORT)(g_TopMargin + ((g_ActiveScreenHeight - box_height) / 2));

    status = APIGetFreeOffscreenPosition(bg_area, box_width, box_height, &x, &y);
    if (status == OK)
    {
		/* CQ2218 - must hide the hourglass if it is shown while we copy the image */
		if (APPMGRIsHourGlassVisible())
		{
			if (APPMGRHideHourGlassArea(box_x, box_y, box_width, box_height)==OK)
			{
				bRedrawHourglass=TRUE;
			}
            else if (APPMGRHideHourGlassArea(x, y, box_width, box_height)==OK)
            {
                /* CQ8924 poss corruption if we don't check BOTH src & dest */
				bRedrawHourglass=TRUE;
			}

		}

		/* copy the screen image to the offscreen area */
		status = APICopyPixels(tarea, box_x, box_y,
								box_width, box_height,
								bg_area, x, y);

		if (status == OK)
		{
			ULONG counter_start_ticks=0;

			box_format.border_colour1=g_GreyColourIndex;
			box_format.border_colour2=g_BlackColourIndex;
			box_format.fill_colour=pff->bg_colour;

		
			status = APIDrawRectangleTrueColour(tarea, box_x, (USHORT)(box_x + box_width),
												box_y, (USHORT)(box_y + box_height),
												box_format.fill_colour);

			/* draw a rectangle for the alert box */
			status = APIDrawBorderTrueColour(tarea, box_x, (USHORT)(box_x + box_width),
											box_y, (USHORT)(box_y + box_height),
											&box_format);


			status = APIDrawTextFontTrueColour(tarea, (USHORT)(box_x + ALERT_BOX_BORDER_WIDTH + ALERT_BOX_MARGIN_WIDTH),
											(USHORT)(box_y + ALERT_BOX_BORDER_WIDTH + ALERT_BOX_MARGIN_WIDTH),
											(USHORT)(box_width - (2 * (ALERT_BOX_BORDER_WIDTH + ALERT_BOX_MARGIN_WIDTH))),
											line_spacing, (const UBYTE *)ALERT_BOX_TITLE, pff);

			APPMGRGetTextModifiers(GetCurrentCharset(), &PreModifyTextBufferFn, &PostModifyTextBufferFn);

            /* deal with character references in string */
            status = ProcessHTMLString(ptext);

			if (PreModifyTextBufferFn)
			{
				USHORT process_len=0;

				if (APIStrLen(ptext, &process_len)==OK)
				{
					process_len = (USHORT)((process_len * 2) + 2); /* just in case it turns into Unicode... */
					pAllocPreProcessedText = BROWSER_malloc(process_len);
					if (pAllocPreProcessedText)
					{
						PreModifyTextBufferFn(ptext, pAllocPreProcessedText, process_len, GetCurrentRTLText());
						ptext = pAllocPreProcessedText;
					}
				}
			}

			if (*ptext==DVB_UNICODE_PRE)
			{
				bUnicodeText = TRUE;
			}

			do
			{
				memset(line_buf, 0, sizeof(line_buf));
				pline_buf = line_buf;

				/* fits as many words as possible onto this line and update ptext for the next line */
				/* return 0 when all chars used up */

				if (bUnicodeText)
				{
                    /* CQ13966 WG : We are always at the start of a line when wrapping text within an alert box */
					bCharsLeft = BrowserWordFitUnicode((UBYTE **)&ptext, (UBYTE *)line_buf, (USHORT)sizeof(line_buf),
														(USHORT)(box_width-(2 * (ALERT_BOX_BORDER_WIDTH + ALERT_BOX_MARGIN_WIDTH))),
                                                        (UBYTE)WORDFIT_FLAG_STARTOFLINE,
														(const FONT_FORMAT_TRUECOLOUR*)pff);
					if (PostModifyTextBufferFn)
					{
						if (((line_buf[0]==DVB_UNICODE_PRE) && (line_buf[1] || line_buf[2])) || line_buf[0])
						{
							USHORT post_process_len = sizeof(line_buf);

							pAllocPostProcessedText = BROWSER_malloc(post_process_len);
							if (pAllocPostProcessedText)
							{
								PostModifyTextBufferFn(line_buf, pAllocPostProcessedText, post_process_len, GetCurrentRTLText());
								pline_buf = pAllocPostProcessedText;
							}
						}
					}
				}
				else
				{
                    /* CQ13966 WG : We are always at the start of a line when wrapping text within an alert box */
					bCharsLeft = BrowserWordFit((UBYTE **)&ptext, (UBYTE *)line_buf, (USHORT)sizeof(line_buf),
												(USHORT)(box_width-(2 * (ALERT_BOX_BORDER_WIDTH + ALERT_BOX_MARGIN_WIDTH))),
                                                (UBYTE)WORDFIT_FLAG_STARTOFLINE,
												(const FONT_FORMAT_TRUECOLOUR *)pff);
					if (PostModifyTextBufferFn)
					{
						if (((line_buf[0]==DVB_UNICODE_PRE) && (line_buf[1] || line_buf[2])) || line_buf[0])
						{
							USHORT post_process_len = sizeof(line_buf);

							pAllocPostProcessedText = BROWSER_malloc(post_process_len);
							if (pAllocPostProcessedText)
							{
								PostModifyTextBufferFn(line_buf, pAllocPostProcessedText, post_process_len, GetCurrentRTLText());
								pline_buf = pAllocPostProcessedText;
							}
						}
					}
				}

				if(((pline_buf[0]==DVB_UNICODE_PRE) && (pline_buf[1] || pline_buf[2])) || pline_buf[0])
				{

						status = APIDrawTextFontTrueColour(tarea, (USHORT)(box_x + ALERT_BOX_BORDER_WIDTH + ALERT_BOX_MARGIN_WIDTH),
													(USHORT)(box_y + line_spacing + ALERT_BOX_BORDER_WIDTH + ALERT_BOX_MARGIN_WIDTH + (line_spacing*lines)),
													(USHORT)(box_width-(2 * (ALERT_BOX_BORDER_WIDTH + ALERT_BOX_MARGIN_WIDTH))),
													line_spacing, (const UBYTE *)pline_buf, pff);
				}

				lines++;

				if (pAllocPostProcessedText)
				{
					BROWSER_free(pAllocPostProcessedText);
					pAllocPostProcessedText = NULL;
				}
			} while (bCharsLeft && (lines<ALERT_BOX_MAX_LINES));

			/* wait a while... */
			if (APIGetOSTime(&counter_start_ticks)==OK)
			{
				ULONG counter_end_ticks=0;
				ULONG counter_current_ticks=0;
                ULONG counter_start_secs;
				ULONG counter_secs;
				UBYTE counter_text[2];

                /* Force to single digit to cope with limitation below */
                if (window_timeout>9)
                {
                    counter_secs = 9;
                }
                else
                {
                    counter_secs = window_timeout;
                }
                if (window_timeout==0)
                {
                    counter_secs = ALERT_BOX_TIME_SECS;
                }

                /* Make a note of the start count */
                counter_start_secs = counter_secs;

				counter_current_ticks = counter_start_ticks;
				/* work out the OS time for the end of the wait period */
				counter_end_ticks = counter_start_ticks +  (counter_secs * NUMBER_OF_OS_TICKS_PER_SECOND);

				/* wait (decreasing the countdown each second) */
				do
				{
					if ((counter_end_ticks-counter_current_ticks) <= (counter_secs * NUMBER_OF_OS_TICKS_PER_SECOND))
					{
                        USHORT x_dim = (USHORT)(box_x + box_width - ALERT_BOX_BORDER_WIDTH - ALERT_BOX_MARGIN_WIDTH - ALERT_COUNTDOWN_CHAR_WIDTH);
                        USHORT y_dim = (USHORT)(box_y + ALERT_BOX_BORDER_WIDTH + ALERT_BOX_MARGIN_WIDTH);

						/* NB: This will only work if ALERT_BOX_TIME_SECS is single digit */
						counter_text[0] = (UBYTE)(counter_secs + '0');
						counter_text[1] = 0;

                        /* If this isn't the first countdown tick */
                        if (counter_secs != counter_start_secs)
                        {
						/* Clear any previous count down character first */
                            APIDrawRectangleTrueColour(tarea, x_dim, (USHORT)(x_dim + ALERT_COUNTDOWN_CHAR_WIDTH), y_dim, (USHORT)(y_dim + line_spacing), pff->bg_colour);

                        }

						status = APIDrawTextFontTrueColour(tarea,
                                                 x_dim,
                                                 y_dim,
                                                 ALERT_COUNTDOWN_CHAR_WIDTH,
                                                 line_spacing,
                                                 (const UBYTE *)counter_text,
                                                 pff);

						counter_secs--;
					}

#ifdef JAVASCRIPT_ALERTBOX_OPTIMIZATION 
                   status |= APISetTimerCallback(ALERTBOX_TIMER_TIMEOUT_FOR_EVERY_SECOND, NULL, AlertBoxTimerCallback, &AlertTimerId) ;
				   JavaScript_AlertBox_Sem_Pend();
#endif /* JAVASCRIPT_ALERTBOX_OPTIMIZATION  */
				   
					status = APIGetOSTime(&counter_current_ticks);
				} while ((status==OK) && (counter_current_ticks<counter_end_ticks));
			}

			/* copy the screen image to the offscreen area */
			status = APICopyPixels(bg_area, x, y,
									box_width, box_height,
									tarea, box_x, box_y);



			/* release the off screen area for future use */
            APIReleaseOffscreenPosition(bg_area, box_width, box_height, x, y);

			if (pAllocPreProcessedText)
			{
				BROWSER_free(pAllocPreProcessedText);
				pAllocPreProcessedText = NULL;
			}
		}

		/* CQ2218 - must hide the hourglass if it is shown while we copy the image */
		if (bRedrawHourglass)
		{
			Browser_ShowHourGlass(TRUE);
		}
	}

	return(status);
}

#ifdef JAVASCRIPT_ALERTBOX_OPTIMIZATION 
static void AlertBoxTimerCallback(ULONG timer_id, TAG user_data)
{
      JavaScript_AlertBox_Sem_Post() ;
}
#endif /* JAVASCRIPT_ALERTBOX_OPTIMIZATION  */

#endif /* ALERT_BOX_SUPPORTED */
