/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name         :  NDS Browser
*  Task/Module Name     :  Javascript Master Application
*  File Name            :  jsmasterapp.c
*  Author               :  Briju
*
*  Description          :  This module implements the Javascript Master
*                          Application interface object
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   kavithap  $$Date:   Dec 26 2005 14:34:40  $
*
******************************************************************************/
#include "type.h"
#include "xtvtypes.h"
#include "apitype.h"
#include "jstypes.h"
#include <string.h>
#include "apigui.h"
#include "apiofs.h"

#include "jsobj.h"
#include "jsapi.h"
#include "frame.h"
#include "brow_lib.h"
#include "javascr.h"
#include "browser.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

#include "davinciapi.h"

#include "appmgr.h"

/*#define REPORT_WARNINGS*/
enum masterappstate_tinyid
{
    JSMASTERAPP_STATE_ACTIVE_FOCUSSED   = -1,
    JSMASTERAPP_STATE_ACTIVE_UNFOCUSSED = -2,
    JSMASTERAPP_STATE_HIDDEN            = -3,
    JSMASTERAPP_STATE_STOPPED           = -4
};


JSObject *JSMasterApp_CreateJSMasterAppObj(void);
void JSMasterApp_DestroyJSMasterAppObj(JSContext *cx, JSObject *appObj);

/* static methods */
static JSBool JSMasterApp_SendMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSMasterApp_GetAppState(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSMasterApp_GetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval);
static void JSMasterApp_Finalizer(JSContext *cx, JSObject *obj);


/* properties */
static JSPropertySpec f_jsMasterAppProperties[] = {
    {"APPLICATION_STATE_ACTIVE_FOCUSSED",     JSMASTERAPP_STATE_ACTIVE_FOCUSSED,   JSPROP_PERMANENT | JSPROP_READONLY, JSMasterApp_GetProperty, NULL},
    {"APPLICATION_STATE_ACTIVE_UNFOCUSSED",   JSMASTERAPP_STATE_ACTIVE_UNFOCUSSED, JSPROP_PERMANENT | JSPROP_READONLY, JSMasterApp_GetProperty, NULL},
    {"APPLICATION_STATE_HIDDEN",              JSMASTERAPP_STATE_HIDDEN,            JSPROP_PERMANENT | JSPROP_READONLY, JSMasterApp_GetProperty, NULL},
    {"APPLICATION_STATE_STOPPED",             JSMASTERAPP_STATE_STOPPED,           JSPROP_PERMANENT | JSPROP_READONLY, JSMasterApp_GetProperty, NULL},
    {0}
};


/* Instance methods */
static JSFunctionSpec f_jsMasterAppMethods[] = {
    {"sendMessage", JSMasterApp_SendMessage, 0, 0, 0},
    {"getAppState", JSMasterApp_GetAppState, 0, 0, 0},
    {0}
};

static JSClass jsMasterAppClass = {
    "MasterApplication",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSMasterApp_Finalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

static JSObject *f_masterappObj = NULL;


/*****************************************************************************
*
* Function Name :   JSMasterApp_Finalizer
* Description   :   Finalizer (destructor) for JS Master Application object.
*                   Called when the JS engine destroys the object.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Master Application object
*
* Changes       :
* Returns       :   none
*
*****************************************************************************/
static void JSMasterApp_Finalizer(JSContext *cx, JSObject *obj)
{
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("JSMasterApp_Finalizer: Master Application finalizer");
#endif
}

/*****************************************************************************
*
* Function Name :   JSMasterApp_CreateJSMasterAppObj
* Description   :   called by Application Manager object to get the Master
*                   Application object.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  parentObj  - Pointer to JavaScript Application Manager
*                                   object
*
* Changes       :
* Returns       :   master application object
*
*****************************************************************************/
JSObject *JSMasterApp_CreateJSMasterAppObj(void)
{
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSMasterApp_CreateJSMasterAppObj");
#endif

    if(NULL == f_masterappObj)
    {
        f_masterappObj = JS_NewObject(g_JavascriptContext, &jsMasterAppClass, NULL, NULL);
        if(f_masterappObj != NULL)
        {
            JS_AddRoot(g_JavascriptContext, &f_masterappObj);
            JS_DefineFunctions(g_JavascriptContext, f_masterappObj, f_jsMasterAppMethods);
            JS_DefineProperties(g_JavascriptContext, f_masterappObj, f_jsMasterAppProperties);
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSMasterApp_CreateJSMasterAppObj: master app object already present\n");
#endif
    }

    return f_masterappObj;

}

/*****************************************************************************
*
* Function Name :   JSMasterApp_DestroyJSMasterAppObj
* Description   :   called by Application Manager object for cleanup.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  appObj  - Pointer to JavaScript Master Application object
*
* Changes       :
* Returns       :   none
*
*****************************************************************************/
void JSMasterApp_DestroyJSMasterAppObj(JSContext *cx, JSObject *appObj)
{

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSMasterApp_DestroyJSMasterAppObj");
#endif
    if(appObj != f_masterappObj)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSMasterApp_DestroyJSMasterAppObj: ERROR!! invalid object to be destroyed \n");
#endif
    }
    else
    {
        JS_ClearScope(cx,f_masterappObj);
        JS_RemoveRoot(cx, &f_masterappObj);
        f_masterappObj = NULL;
    }
}

/*****************************************************************************
*
* Function Name :   JSMasterApp_SendMessage
* Description   :   called to send message to master application.
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Application object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSMasterApp_SendMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    APPMGR_APPLICATION_HANDLE overlay_application_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    ULONG message_length = 0;
    JSBool jsbRetVal = JS_TRUE;
    STATUS status = ERROR;

    UBYTE *pMessage = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("MasterApp_SendMessage");
#endif
    message_length = strlen((const char *)pMessage) + 1;

    if(OK == APPMGROverlayApplicationHandle(&overlay_application_handle))
    {
        status = APPMGRApplicationSendMessage(APPMGR_DEFAULT_EPG_APPLICATION_HANDLE,
                                              overlay_application_handle,
                                              pMessage,
                                              message_length);
        if (status != OK)
        {
            jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("MasterApp_SendMessage: Failed to send message");
#endif
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("MasterApp_SendMessage: failed to get application handle");
#endif
    }

    return jsbRetVal;
#else /* FEATURE_OVERLAY_APP */
    return JS_TRUE;

#endif /* FEATURE_OVERLAY_APP */

}

/*****************************************************************************
*
* Function Name :   JSMasterApp_GetAppState
* Description   :   called to get the master application state.
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Master Application object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSMasterApp_GetAppState(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    STATUS status = ERROR;
    APPMGR_APPLICATION_INFO application_info = {{0}, 0};
    APPMGR_APP_STATE app_state = APPMGR_APP_STATE_UNDEF;
    JSBool jsbRetVal = JS_TRUE;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSMasterApp_GetAppState");
#endif

    status = APPMGRGetApplicationInfo(APPMGR_DEFAULT_EPG_APPLICATION_HANDLE, &application_info);

    if (OK == status)
    {
        app_state = application_info.current_state;
        switch(app_state)
        {
            case APPMGR_APP_STATE_ACTIVE_FOCUSSED:
                *rval = INT_TO_JSVAL(JSMASTERAPP_STATE_ACTIVE_FOCUSSED);
            break;

            case APPMGR_APP_STATE_ACTIVE_UNFOCUSSED:
                *rval = INT_TO_JSVAL(JSMASTERAPP_STATE_ACTIVE_UNFOCUSSED);
            break;

            case APPMGR_APP_STATE_MINIMIZED:
                *rval = INT_TO_JSVAL(JSMASTERAPP_STATE_HIDDEN);
            break;

            case APPMGR_APP_STATE_DESTROYED:
                *rval = INT_TO_JSVAL(JSMASTERAPP_STATE_STOPPED);
            break;

            default:
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("JSMasterApp_GetAppState: invalid app state by APPMGR");
#endif
                break;
        }

    }
    else
    {
        jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSMasterApp_GetAppState: Failed to get master application info");
#endif
    }

    return jsbRetVal;
#else /* FEATURE_OVERLAY_APP */
     *rval = INT_TO_JSVAL(0);
    return JS_TRUE;
#endif

}

/*****************************************************************************
*
* Function Name :   JSMasterApp_GetProperty
* Description   :   Called when the javascript interpreter gets a property
*                   of the master application object
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Master Application object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSMasterApp_GetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    JSBool jsbRetVal=JS_TRUE;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSMasterApp_GetProperty");
#endif

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot)
        {
            case JSMASTERAPP_STATE_ACTIVE_FOCUSSED:
                *rval = INT_TO_JSVAL(APPMGR_APP_STATE_ACTIVE_FOCUSSED);
                break;

            case JSMASTERAPP_STATE_ACTIVE_UNFOCUSSED:
                *rval = INT_TO_JSVAL(APPMGR_APP_STATE_ACTIVE_UNFOCUSSED);
                break;

            case JSMASTERAPP_STATE_HIDDEN:
                *rval = INT_TO_JSVAL(APPMGR_APP_STATE_MINIMIZED);
                break;

            case JSMASTERAPP_STATE_STOPPED:
                *rval = INT_TO_JSVAL(APPMGR_APP_STATE_DESTROYED);
                break;
            default:
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("JSMasterApp_GetProperty:  invalid tiny id");
#endif
                jsbRetVal = JS_FALSE;
                break;
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSMasterApp_GetProperty:  JS value is not an int");
#endif
        jsbRetVal = JS_FALSE;
    }

    return jsbRetVal;
#else /* FEATURE_OVERLAY_APP */
	*rval = INT_TO_JSVAL(0);
	return JS_TRUE;
#endif /* FEATURE_OVERLAY_APP */
}
