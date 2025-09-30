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
*  Task/Module Name    :  Javascript screen object
*  File Name           :  jsscreen.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript screen object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   gibsonw  $$Date:   Oct 26 2004 16:27:04  $
*
******************************************************************************/

#include <time.h>

#include "brow_cfg.h"

#include "type.h"
#include "apitype.h"

/*jscript include:*/
#include "jsapi.h"
#include "jsstr.h"

#include "frame.h"
#include "browser.h"
#include "javascr.h"

#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apigui.h"
#include "appmgr.h"

#if API >= 40
#include "apihdtv.h"
#endif

static JSBool screen_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool screen_getStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSgetUserPrefDisplayResolution(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

enum screen_tinyid
{
    SCREEN_PROP_AVAILHEIGHT     = -1,
    SCREEN_PROP_AVAILWIDTH      = -2,
    JSRESOLUTION_ERROR        = -3,
    JSRESOLUTION_SD_NTSC       = -4,
    JSRESOLUTION_SD_PAL      = -5,
    JSRESOLUTION_HD_720p      = -6,
    JSRESOLUTION_HD_1080i     = -7,
    JSRESOLUTION_HD_1080p	= -8
};

static JSPropertySpec jsScreenProperties[] = {
    {"availHeight",         SCREEN_PROP_AVAILHEIGHT,    JSPROP_PERMANENT | JSPROP_READONLY, screen_getProperty,    NULL},
    {"availWidth",          SCREEN_PROP_AVAILWIDTH,     JSPROP_PERMANENT | JSPROP_READONLY, screen_getProperty,    NULL},
    {0}
};

static JSPropertySpec jsScreenStaticProperties[] = {
    {"RESOLUTION_ERROR",            JSRESOLUTION_ERROR,         JSPROP_PERMANENT | JSPROP_READONLY, screen_getStaticProperty,    NULL},
    {"RESOLUTION_SD_NTSC",          JSRESOLUTION_SD_NTSC,       JSPROP_PERMANENT | JSPROP_READONLY, screen_getStaticProperty,    NULL},
    {"RESOLUTION_SD_PAL",           JSRESOLUTION_SD_PAL,        JSPROP_PERMANENT | JSPROP_READONLY, screen_getStaticProperty,    NULL},
    {"RESOLUTION_HD_720p",          JSRESOLUTION_HD_720p,       JSPROP_PERMANENT | JSPROP_READONLY, screen_getStaticProperty,    NULL},
    {"RESOLUTION_HD_1080i",         JSRESOLUTION_HD_1080i,      JSPROP_PERMANENT | JSPROP_READONLY, screen_getStaticProperty,    NULL},
    {"RESOLUTION_HD_1080p",         JSRESOLUTION_HD_1080p,      JSPROP_PERMANENT | JSPROP_READONLY, screen_getStaticProperty,    NULL},
    {0}
};

/* Instance methods */
static JSFunctionSpec jsScreenInstanceMethods[] = {
    {"getUserPrefDisplayResolution",         JSgetUserPrefDisplayResolution,            0, 0, 0},
    {0}
};

static JSClass screen_class = {
    "SCREEN",
    0,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JS_FinalizeStub,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name :   screen_getStaticProperty
* Description   :   Called when the javascript interpreter gets a property
*                   of the screen object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool screen_getStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal    =   JS_TRUE;

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot)
        {
            case JSRESOLUTION_ERROR:
                *vp = INT_TO_JSVAL(APPMGR_RESOLUTION_ERROR);
                break;
            case JSRESOLUTION_SD_NTSC:
                *vp = INT_TO_JSVAL(APPMGR_RESOLUTION_SD_NTSC);
                break;
            case JSRESOLUTION_SD_PAL:
                *vp = INT_TO_JSVAL(APPMGR_RESOLUTION_SD_PAL);
                break;
            case JSRESOLUTION_HD_720p:
                *vp = INT_TO_JSVAL(APPMGR_RESOLUTION_HD_720p);
                break;
            case JSRESOLUTION_HD_1080i:
                *vp = INT_TO_JSVAL(APPMGR_RESOLUTION_HD_1080i);
                break;
            case JSRESOLUTION_HD_1080p:
                *vp = INT_TO_JSVAL(APPMGR_RESOLUTION_HD_1080p);
                break;
            default:
                jsbRetVal = JS_FALSE;
                break;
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
* Function Name :   screen_getProperty
* Description   :   Called when the javascript interpreter gets a property
*                   of the screen object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool screen_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal    =   JS_TRUE;

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot)
        {
            case SCREEN_PROP_AVAILHEIGHT:
                *vp = INT_TO_JSVAL(g_ActiveScreenHeight);
                break;
            case SCREEN_PROP_AVAILWIDTH:
                *vp = INT_TO_JSVAL(g_ActiveScreenWidth);
                break;
            default:
                jsbRetVal = JS_FALSE;
                break;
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
* Function Name :   JSgetUserPrefDisplayResolution
* Description   :   Get the Current User Preferred Display resolution
*
*
* Parameters    : JSContext *,  JSObject *,  uintN ,  jsval *,  jsval *
* Returns       :   JS_TRUE  is returned.
*
*****************************************************************************/
static JSBool JSgetUserPrefDisplayResolution(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    int     currentDispResolution        = APPMGR_RESOLUTION_ERROR;
    STATUS  retstatus                    = ERROR;

    retstatus = APPMGRInvokeOperation(APPMGR_CB_GET_USER_PREF_DISPLAY_RESOLUTION , (void*)&currentDispResolution);

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("SD-HD:JSgetUserPrefDisplayResolution -> currentDispResolution = %d \n", currentDispResolution);
#endif
    if(retstatus == OK)
    {
        *rval = INT_TO_JSVAL(currentDispResolution) ;
    }
    else
    {
        *rval = INT_TO_JSVAL(APPMGR_RESOLUTION_ERROR) ;
    }
    
    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   CreateJSScreenObject
* Description   :   Create the JavaScript screen object
*
* Parameters    :
* Changes       :
* Returns       :   JS navigator object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSScreenObject(JSContext *cx, JSObject *obj)
{
    JSObject *screen_obj;

    screen_obj = JS_DefineObject(cx, obj, "SCREEN", &screen_class, NULL, 0);
    if (screen_obj)
    {
        JS_DefineProperties(cx, screen_obj, jsScreenProperties);
        JS_DefineProperties(cx, screen_obj, jsScreenStaticProperties);
        JS_DefineFunctions(cx, screen_obj, jsScreenInstanceMethods);
    }

    return screen_obj;
}


