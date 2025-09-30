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
*  Task/Module Name    :  Javascript Blink class
*  File Name           :  jsblink.c
*  Author              :  Thiyagarajan
*
*  Description         :  This class provides interfaces to control blink browser, also
*                         provides interface to check the network connectivity.
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.50.2.2  $$Author:   sujayb  $$Date:   Mar 14 2007 21:07:16  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apitype.h"
#include "apigui.h"
#include "apigui32.h"

#include "apisienq.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apigfx.h"
#include "api_dvci.h"
#include "jsapi.h"

#include "appmgr.h"

#include "frame.h"
#include "browser.h"
#include "page.h"

#include "brow_lib.h"

/*jscript include:*/
#include "jsapi.h"
#include "jsstr.h"
#include "jsobj.h"
#include "jsfun.h"

#include "api_ieng.h"
#include "apisienq.h"
#include "appmgr.h"
#include "states.h"
#include "graphobj.h"
#include "javascr.h"
#include "contobj.h"
#include "bpalette.h"

extern STATUS ENGAPIGetIPConnectionStatus(_out_ ULONG *ip_connection_status);

static void   JSBlinkFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSBlinkLoadInteractiveApp(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSBlinkGetNetworkStatus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

/* JamesW, layout of table is: JS func, local func, No. params, ignored, ignored */
static JSFunctionSpec jsBlinkMethods[] = {
    {"loadInteractiveApp",          JSBlinkLoadInteractiveApp,   1, 0, 0},
    {"nwStatus",                    JSBlinkGetNetworkStatus,     0, 0, 0},
    {0}
};

static JSClass Blink = {
    "BLINK",
    0,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSBlinkFinalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   CreateJSBlinkObject
* Description   :   Constructor Blink class.
*
* Parameters    :   JSContext, JSObject
* Changes       :
* Returns       :   JS Blink object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSBlinkObject(JSContext *cx, JSObject *obj)
{
    JSObject *blinkObj = NULL;

    blinkObj = JS_DefineObject(cx, obj, "BLINK", &Blink, NULL, 0);
    if (blinkObj)
    {
        JS_DefineFunctions(cx, blinkObj, jsBlinkMethods);
    }

    return blinkObj;
}


/*****************************************************************************
*
* Function Name :   JSBlinkFinalizer
* Description   :   Destructor Blink class
*
*
* Parameters    : JSContext,JSObject
* Changes       :
* Returns       :   void
*
*****************************************************************************/
static void JSBlinkFinalizer(JSContext *cx, JSObject *obj)
{
}

/*****************************************************************************
*
* Function Name : JSBlink_LoadInteractiveApp
* Description   : Loads interactive application through blink browser using CMAF.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript document object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly
*
*****************************************************************************/
static JSBool JSBlinkLoadInteractiveApp(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_FALSE;

    if ((argc == 1) && (JSVAL_IS_STRING(argv[0])))
    {
        UBYTE *uri = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
        STATUS status = ERROR;


#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
       status = ENGAPIAppStateExecuteInteractiveApp(uri);
#endif
       *rval = (status == OK) ? BOOLEAN_TO_JSVAL(JS_TRUE) : BOOLEAN_TO_JSVAL(JS_FALSE);
       rc = JS_TRUE;
    }
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("JSBlink_LoadInteractiveApp status (%s)\n", (rc == JS_TRUE) ? "true" : "false");
#endif

    return rc;
}


/*****************************************************************************
*
* Function Name : JSBlink_getNetworkStatus
* Description   : Checks network status, returns true if connected.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript document object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly
*
*****************************************************************************/
static JSBool JSBlinkGetNetworkStatus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS status = ERROR;
    ULONG ipConnectionStatus = 0;

    status = ENGAPIGetIPConnectionStatus(&(ipConnectionStatus));

    *rval = ((status == OK) && (ipConnectionStatus == IP_STATUS_SUCCESS))? BOOLEAN_TO_JSVAL(JS_TRUE) : BOOLEAN_TO_JSVAL(JS_FALSE);
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("JSBlink_getNetworkStatus status (%s)\n", (ipConnectionStatus == IP_STATUS_SUCCESS) ? "CONNECTED" : "NOT CONNECTED");
#endif

    return JS_TRUE;
}
