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
*  Task/Module Name     :  Javascript Application
*  File Name            :  jsapp.c
*  Author               :  Briju
*
*  Description          :  This module implements the Javascript Application
*                          interface object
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

enum appstate_tinyid
{
    JSAPP_STATE_ACTIVE_FOCUSSED   = -1,
    JSAPP_STATE_ACTIVE_UNFOCUSSED = -2,
    JSAPP_STATE_HIDDEN            = -3,
    JSAPP_STATE_STOPPED           = -4
};
JSObject *JSApp_CreateJSAppObj(void);
void JSApp_DestroyJSAppObj(JSContext *cx, JSObject *appObj);

/* static methods */
static JSBool JSApp_GetAppState(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSApp_HideApp(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSApp_TerminateApp(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSApp_GetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval);
static void JSApp_Finalizer(JSContext *cx, JSObject *obj);


/* properties */
static JSPropertySpec f_jsAppProperties[] = {
    {"APPLICATION_STATE_ACTIVE_FOCUSSED",   JSAPP_STATE_ACTIVE_FOCUSSED,   JSPROP_PERMANENT | JSPROP_READONLY, JSApp_GetProperty, NULL},
    {"APPLICATION_STATE_ACTIVE_UNFOCUSSED", JSAPP_STATE_ACTIVE_UNFOCUSSED, JSPROP_PERMANENT | JSPROP_READONLY, JSApp_GetProperty, NULL},
    {"APPLICATION_STATE_HIDDEN",            JSAPP_STATE_HIDDEN,            JSPROP_PERMANENT | JSPROP_READONLY, JSApp_GetProperty, NULL},
    {"APPLICATION_STATE_STOPPED",           JSAPP_STATE_STOPPED,           JSPROP_PERMANENT | JSPROP_READONLY, JSApp_GetProperty, NULL},
    {0}
};

/* Instance methods */
static JSFunctionSpec f_jsAppMethods[] = {
    {"getAppState",  JSApp_GetAppState,  0, 0, 0},
    {"hideApp",      JSApp_HideApp,      0, 0, 0},
    {"terminateApp", JSApp_TerminateApp, 0, 0, 0},
    {0}
};

static JSClass jsAppClass = {
    "Application",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSApp_Finalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

static JSObject *f_appObj = NULL;


/*****************************************************************************
*
* Function Name :   JSApp_Finalizer
* Description   :   Finalizer (destructor) for JS Application objects.
*                   Called when the JS engine destroys the object.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Application object
*
* Changes       :
* Returns       :   none
*
*****************************************************************************/
static void JSApp_Finalizer(JSContext *cx, JSObject *obj)
{
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("JSApp_Finalizer: Application finalizer - nothing to do here");
#endif
}

/*****************************************************************************
*
* Function Name :   JSApp_CreateJSAppObj
* Description   :   called by Application Manager object to get an Application
*                   object.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  parentObj  - Pointer to JavaScript Application Manager
*                                   object
*
* Changes       :
* Returns       :   application object
*
*****************************************************************************/
JSObject *JSApp_CreateJSAppObj(void)
{

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSApp_CreateJSAppObj");
#endif

    if(NULL == f_appObj)
    {
        f_appObj = JS_NewObject(g_JavascriptContext, &jsAppClass, NULL, NULL);
        if(f_appObj != NULL)
        {
            JS_AddRoot(g_JavascriptContext, &f_appObj);
            JS_DefineFunctions(g_JavascriptContext, f_appObj, f_jsAppMethods);
            JS_DefineProperties(g_JavascriptContext, f_appObj, f_jsAppProperties);
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSApp_CreateJSAppObj: app object already present\n");
#endif
    }

    return f_appObj;
}

/*****************************************************************************
*
* Function Name :   JSApp_DestroyJSAppObj
* Description   :   called by Application Manager object for cleanup.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  appObj  - Pointer to JavaScript Application object
*
* Changes       :
* Returns       :   none
*
*****************************************************************************/
void JSApp_DestroyJSAppObj(JSContext *cx, JSObject *appObj)
{

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSApp_DestroyJSAppObj");
#endif
    if(appObj != f_appObj)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSApp_DestroyJSAppObj: ERROR!! invalid object to be destroyed \n");
#endif
    }
    else
    {
        JS_ClearScope(cx,f_appObj);
        JS_RemoveRoot(cx, &f_appObj);
        f_appObj = NULL;
    }

}


/*****************************************************************************
*
* Function Name :   JSApp_GetAppState
* Description   :   called to get the application state.
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Application object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSApp_GetAppState(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    APPMGR_APPLICATION_HANDLE overlay_application_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    APPMGR_APP_STATE app_state = APPMGR_APP_STATE_UNDEF;
    STATUS status = ERROR;
    JSBool jsbRetVal = JS_TRUE;
    APPMGR_APPLICATION_INFO application_info = {{0}, 0};

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSApp_GetAppState");
#endif

    if(OK == APPMGROverlayApplicationHandle(&overlay_application_handle))
    {
        status = APPMGRGetApplicationInfo(overlay_application_handle, &application_info);
        if (OK == status)
        {
            app_state = application_info.current_state;
            switch(app_state)
            {
                case APPMGR_APP_STATE_ACTIVE_FOCUSSED:
                    *rval = INT_TO_JSVAL(JSAPP_STATE_ACTIVE_FOCUSSED);
                break;

                case APPMGR_APP_STATE_ACTIVE_UNFOCUSSED:
                    *rval = INT_TO_JSVAL(JSAPP_STATE_ACTIVE_UNFOCUSSED);
                break;

                case APPMGR_APP_STATE_MINIMIZED:
                    *rval = INT_TO_JSVAL(JSAPP_STATE_HIDDEN);
                break;

                case APPMGR_APP_STATE_DESTROYED:
                    *rval = INT_TO_JSVAL(JSAPP_STATE_STOPPED);
                break;

                default:
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSApp_GetAppState: invalid app state by APPMGR");
#endif
                    jsbRetVal = JS_FALSE;
                    break;
            }

        }
        else
        {
            jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSApp_GetAppState: Failed to get application info");
#endif
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSApp_GetAppState: failed to get application handle");
#endif
    }
    return jsbRetVal;
#else /* FEATURE_OVERLAY_APP */
	*rval = INT_TO_JSVAL(0);
	return JS_FALSE;
#endif /* FEATURE_OVERLAY_APP */

}

/*****************************************************************************
*
* Function Name :   JSApp_HideApp
* Description   :   called to hide the application.
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Application object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSApp_HideApp(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    APPMGR_APPLICATION_HANDLE overlay_application_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    STATUS status = ERROR;
    JSBool jsbRetVal = JS_TRUE;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSApp_HideApp");
#endif

    if(OK == APPMGROverlayApplicationHandle(&overlay_application_handle))
    {
        status = APPMGRMinimizeApplication(overlay_application_handle);
        if (status != OK)
        {
            jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSApp_HideApp: Failed to minimize application");
#endif
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSApp_HideApp: failed to get application handle");
#endif
    }

    return jsbRetVal;
#else /* FEATURE_OVERLAY_APP */
    return JS_TRUE;

#endif /* FEATURE_OVERLAY_APP */
}

/*****************************************************************************
*
* Function Name :   JSApp_TerminateApp
* Description   :   called to hide the application.
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Application object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSApp_TerminateApp(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    JSBool jsbRetVal = JS_TRUE;
    STATUS status = ERROR;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSApp_TerminateApp");
#endif

        status = APPMGRExitOverlayApplication();
        if(status != OK)
        {
            jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSApp_TerminateApp: Failed to terminate application");
#endif
        }

    return jsbRetVal;
#else /* FEATURE_OVERLAY_APP */
    return JS_TRUE;
#endif /* FEATURE_OVERLAY_APP */

}

/*****************************************************************************
*
* Function Name :   JSApp_GetProperty
* Description   :   Called when the javascript interpreter gets a property
*                   of the application object
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript Application object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSApp_GetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    JSBool jsbRetVal = JS_TRUE;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSApp_GetProperty");
#endif

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot)
        {
            case JSAPP_STATE_ACTIVE_FOCUSSED:
                *rval = INT_TO_JSVAL(APPMGR_APP_STATE_ACTIVE_FOCUSSED);
                break;

            case JSAPP_STATE_ACTIVE_UNFOCUSSED:
                *rval = INT_TO_JSVAL(APPMGR_APP_STATE_ACTIVE_UNFOCUSSED);
                break;

            case JSAPP_STATE_HIDDEN:
                *rval = INT_TO_JSVAL(APPMGR_APP_STATE_MINIMIZED);
                break;

            case JSAPP_STATE_STOPPED:
                *rval = INT_TO_JSVAL(APPMGR_APP_STATE_DESTROYED);
                break;

            default:
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("JSApp_GetProperty:  invalid tiny id");
#endif
                jsbRetVal = JS_FALSE;
                break;
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSApp_GetProperty:  JS value is not an int");
#endif
        jsbRetVal = JS_FALSE;
    }

    return jsbRetVal;
#else /* FEATURE_OVERLAY_APP */

	*rval = INT_TO_JSVAL(0);
	return JS_TRUE;
#endif /* FEATURE_OVERLAY_APP */
}
