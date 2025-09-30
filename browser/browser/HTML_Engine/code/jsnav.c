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
*  Task/Module Name    :  Javascript Navigator object
*  File Name           :  jsnav.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript navigator object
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
#include "apirtc.h"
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
#include "graphobj.h"
#include "javascr.h"
#include "contobj.h"
#include "bpalette.h"

#define TICK_TIME_IS_MS (10)

#define NAVIGATOR_APPNAME_STR               "NDS HTML Engine"
#define NAVIGATOR_APPCODENAME_STR           "NDS HTML Engine"
#define NAVIGATOR_USERAGENT_STR             "NDS HTML Engine"

#define OVERLAY_APP_STATE_CHANGE_PROP_NAME  "onOverlayAppStateChange"

#define ON_FINGERPRINT_NOTIFY_EV_PROP_NAME  ("onFingerprintNotify")

/* Name of event handler for notifying when palette is set */
#define ON_PALETTE_SET_EV_PROP_NAME         ("onPaletteSet")

static void   JSNavFinalizer(JSContext *cx, JSObject *obj);
static JSBool nav_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool setBrowserHomePage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool getISO639Language(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool getOSTimeMS(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static jsval GetJSStbIdentity(JSContext *cx);
static JSBool resetHourGlass(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
static JSBool JSNav_EnableSubtitles(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSNav_EnableFingerprints(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool EnableGO(GRAPHIC_OBJ_TYPE type, uintN argc, jsval *argv, jsval *rval);
/* Interface to the application to set the co-ordinates of Finger Printing Text */
static JSBool JSNav_SetFingerprintCoordinates(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
#endif /* SUBTITLE_FINGERPRINT_SUPPORTED */
static JSBool JSNav_MuteAudio(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSNav_MuteAudioResetOnAppExit(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSNav_SetPalette(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSNav_SetBgPlaneColor(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool NavPreload(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

#ifdef FEATURE_OVERLAY_APP
static JSBool nav_setProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);

static JSObject*    f_overlayEvObject = NULL;
static FRAME*       f_overlayEvFrame = NULL;
#endif /* FEATURE_OVERLAY_APP */

/* JamesW, layout of table is: JS func, local func, No. params, ignored, ignored */
static JSFunctionSpec jsNavigatorMethods[] = {
    {"setHomePage",                 setBrowserHomePage,         1, 0, 0},
    {"getISO639Language",           getISO639Language,          0, 0, 0},
    {"getOSTimeMS",                 getOSTimeMS,                0, 0, 0},
    {"resetHourGlass",              resetHourGlass,             0, 0, 0},
#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
    {"enableSubtitles",             JSNav_EnableSubtitles,      1, 0, 0},
    {"enableFingerprints",          JSNav_EnableFingerprints,   1, 0, 0},
    {"setFingerprintCoordinates",   JSNav_SetFingerprintCoordinates,   2, 0, 0},
#endif /* SUBTITLE_FINGERPRINT_SUPPORTED */
    {"mute",                        JSNav_MuteAudio,            1, 0, 0},
    {"muteAudioResetOnAppExit",     JSNav_MuteAudioResetOnAppExit,     2, 0, 0},
    {"setPalette",                  JSNav_SetPalette,           1, 0, 0},
    {"setBgPlaneColor",             JSNav_SetBgPlaneColor,      1, 0, 0},
    {"preload",                     NavPreload,                 1, 0, 0},
    {0}
};

enum nav_tinyid
{
    NAV_PROP_APPNAME        = -1,
    NAV_PROP_APPCODENAME    = -2,
    NAV_PROP_APPVERSION     = -3,
    NAV_PROP_USERAGENT      = -4,
#ifdef JSIVG_SUPPORTED
    NAV_PROP_STBIDENTITY    = -5,
    NAV_PROP_IVGVERSION     = -6
#else /* JSIVG_SUPPORTED */
    NAV_PROP_STBIDENTITY    = -5
#endif /* JSIVG_SUPPORTED */
#ifdef FEATURE_OVERLAY_APP
   /* Inserting comma here */   ,
   NAV_PROP_OVERLAY_STATE_ACTIVE_FOCUSSED   = -7,
   NAV_PROP_OVERLAY_STATE_ACTIVE_UNFOCUSSED = -8,
   NAV_PROP_OVERLAY_STATE_MINIMIZED         = -9,
   NAV_PROP_OVERLAY_STATE_CHANGE            = -10
#endif /* FEATURE_OVERLAY_APP */

};

static JSPropertySpec jsNavigatorProperties[] = {
    {"appName",         NAV_PROP_APPNAME,       JSPROP_PERMANENT | JSPROP_READONLY, nav_getProperty,    NULL},
    {"appCodeName",     NAV_PROP_APPCODENAME,   JSPROP_PERMANENT | JSPROP_READONLY, nav_getProperty,    NULL},
    {"appVersion",      NAV_PROP_APPVERSION,    JSPROP_PERMANENT | JSPROP_READONLY, nav_getProperty,    NULL},
    {"userAgent",       NAV_PROP_USERAGENT,     JSPROP_PERMANENT | JSPROP_READONLY, nav_getProperty,    NULL},
    {"stbIdentity",     NAV_PROP_STBIDENTITY,   JSPROP_PERMANENT | JSPROP_READONLY, nav_getProperty,    NULL},
#ifdef JSIVG_SUPPORTED
    {"ivgVersion",      NAV_PROP_IVGVERSION,    JSPROP_PERMANENT | JSPROP_READONLY, nav_getProperty,    NULL},
#endif /* JSIVG_SUPPORTED */
#ifdef FEATURE_OVERLAY_APP
    {"OVERLAYAPP_STATE_ACTIVE_FOCUSSED",    NAV_PROP_OVERLAY_STATE_ACTIVE_FOCUSSED,     JSPROP_PERMANENT | JSPROP_READONLY, nav_getProperty,    NULL},
    {"OVERLAYAPP_STATE_ACTIVE_UNFOCUSSED",  NAV_PROP_OVERLAY_STATE_ACTIVE_UNFOCUSSED,   JSPROP_PERMANENT | JSPROP_READONLY, nav_getProperty,    NULL},
    {"OVERLAYAPP_STATE_MINIMIZED",          NAV_PROP_OVERLAY_STATE_MINIMIZED,           JSPROP_PERMANENT | JSPROP_READONLY, nav_getProperty,    NULL},
    {OVERLAY_APP_STATE_CHANGE_PROP_NAME,    NAV_PROP_OVERLAY_STATE_CHANGE,              JSPROP_PERMANENT,                   NULL,               nav_setProperty},
#endif /* FEATURE_OVERLAY_APP */
    {0}
};

static JSClass navigator_class = {
    "NAVIGATOR",
    0,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSNavFinalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name :   JSNavFinalizer
* Description   :   Called when the navigator object is deleted
*
*
* Parameters    :
* Changes       :
* Returns       :   void
*
*****************************************************************************/
static void JSNavFinalizer(JSContext *cx, JSObject *obj)
{
#ifdef FEATURE_OVERLAY_APP
    f_overlayEvObject = NULL;
    f_overlayEvFrame = NULL;
#endif /* FEATURE_OVERLAY_APP */
}

/*****************************************************************************
*
* Function Name :   nav_getProperty
* Description   :   Called when the javascript interpreter gets a property
*                   of the navigator object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool nav_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal=JS_TRUE;

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot)
        {
            case NAV_PROP_APPNAME:
                *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, NAVIGATOR_APPNAME_STR));
                jsbRetVal = JS_TRUE;
                break;
            case NAV_PROP_APPCODENAME:
                *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, NAVIGATOR_APPCODENAME_STR));
                jsbRetVal = JS_TRUE;
                break;
            case NAV_PROP_APPVERSION:
                *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, Browser_GetVersion()));
                jsbRetVal = JS_TRUE;
                break;
            case NAV_PROP_USERAGENT:
                *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, NAVIGATOR_USERAGENT_STR));
                jsbRetVal = JS_TRUE;
                break;
            case NAV_PROP_STBIDENTITY:
                *vp = GetJSStbIdentity(cx);
                jsbRetVal = JS_TRUE;
                break;
#ifdef JSIVG_SUPPORTED
            case NAV_PROP_IVGVERSION:
                *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)JsGetIvgVersionString()));
                jsbRetVal = JS_TRUE;
                break;
#endif /* JSIVG_SUPPORTED */

#ifdef FEATURE_OVERLAY_APP
            case NAV_PROP_OVERLAY_STATE_ACTIVE_FOCUSSED:
                *vp = INT_TO_JSVAL(APPMGR_APP_STATE_ACTIVE_FOCUSSED);
                jsbRetVal = JS_TRUE;
                break;

            case NAV_PROP_OVERLAY_STATE_ACTIVE_UNFOCUSSED:
                *vp = INT_TO_JSVAL(APPMGR_APP_STATE_ACTIVE_UNFOCUSSED);
                jsbRetVal = JS_TRUE;
                break;

            case NAV_PROP_OVERLAY_STATE_MINIMIZED:
                *vp = INT_TO_JSVAL(APPMGR_APP_STATE_MINIMIZED);
                jsbRetVal = JS_TRUE;
                break;
#endif /* FEATURE_OVERLAY_APP */

            default:
                break;
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }

    return(jsbRetVal);
}

#ifdef FEATURE_OVERLAY_APP
/*****************************************************************************
*
* Function Name :   nav_setProperty
* Description   :   Called when the javascript interpreter sets a property
*                   of the navigator object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool nav_setProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch(slot)
        {
            case NAV_PROP_OVERLAY_STATE_CHANGE:
                if (JSVAL_IS_FUNCTION(g_JavascriptContext, *vp))
                {
                    f_overlayEvObject = obj;
                    f_overlayEvFrame = GetCurrentFrame();
                }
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

    return jsbRetVal;
}
#endif /* FEATURE_OVERLAY_APP */


/*****************************************************************************
*
* Function Name :   getISO639Language
* Description   :   get the application ISO639 language code
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool getISO639Language(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    ISO639 iso639_language;
    UBYTE iso639_string[4];

    if (Browser_GetISO639Language(&iso639_language)==OK)
    {
        iso639_string[0] = iso639_language.lang[0];
        iso639_string[1] = iso639_language.lang[1];
        iso639_string[2] = iso639_language.lang[2];
        iso639_string[3] = '\0';
        *rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)iso639_string));
    }
    else
    {
        *rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, "eng"));
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name : getOSTimeMS
* Description   : Gets the OS tick time in milliseconds
*
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE always
*
*****************************************************************************/
static JSBool getOSTimeMS(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    ULONG tick = 0;

    APIGetOSTime(&tick);

    *rval = INT_TO_JSVAL(JSVAL_INT_MAX & (tick * TICK_TIME_IS_MS));

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   setBrowserHomePage
* Description   :   Set the Browser home page
*
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool setBrowserHomePage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    *rval = BOOLEAN_TO_JSVAL(JS_TRUE);

    if ((argc>=1) && (JSVAL_IS_STRING(argv[0])))
    {
        SetHomePage((UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0])));
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   resetHourGlass
* Description   :   Reset HourGlass to STB default.
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE
*
*****************************************************************************/
static JSBool resetHourGlass(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS status = APPMGRRevertToDefaultHourGlass();

    *rval = (status==OK) ? JS_TRUE : JS_FALSE;

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name :   CreateJSNavigatorObject
* Description   :   Create the JavaScript navigator object
*
* Parameters    :
* Changes       :
* Returns       :   JS navigator object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSNavigatorObject(JSContext *cx, JSObject *obj)
{
    JSObject *nav_obj;

    nav_obj = JS_DefineObject(cx, obj, "NAVIGATOR", &navigator_class, NULL, 0);
    if (nav_obj)
    {
        JS_DefineProperties(cx, nav_obj, jsNavigatorProperties);
        JS_DefineFunctions(cx, nav_obj, jsNavigatorMethods);
    }

    return nav_obj;
}

/*****************************************************************************
*
* Function Name :   getJSStbIdentity
* Description   :   Format values from STB_IDENTITY into string for navigator.stbIdentity
*
* Parameters    :
* Changes       :
* Returns       :   pointer to id string AABBCC/999 <hw id>/<ird sw ver>
*
*****************************************************************************/
static jsval GetJSStbIdentity(JSContext *cx)
{
    jsval vp;
    STB_IDENTITY stb_identity;

    if (APIEnquireSTBIdentity(&stb_identity) == OK)
    {
        UBYTE id_str[22];
        APISprintf( 0, id_str, (const UBYTE *)"%02X%02X%02X/%03X/%08X",
                                                stb_identity.manufacturer_id,
                                                stb_identity.model_id,
                                                stb_identity.hardware_id,
                                                stb_identity.core_version,
                                                stb_identity.serial_no );

        vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)id_str));
    }
    else
    {
        vp = JSVAL_NULL;
    }
    return( vp );
}

#ifdef SUBTITLE_FINGERPRINT_SUPPORTED
/*****************************************************************************
*
* Function Name : JSNav_EnableSubtitles
* Description   : Enables/disables interactive subtitles
*
* Arguments     : IN  : cx   - Context
*                 IN  : obj  - Navigator object
*                 IN  : argc - Number of arguments
*                 IN  : argv - Arguments array
*                 OUT : rval - Return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSNav_EnableSubtitles(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = EnableGO(SUBTITLE, argc, argv, rval);

    return rc;
}

/*****************************************************************************
*
* Function Name : JSNav_EnableFingerprints
* Description   : Enables/disables interactive fingerprints
*
* Arguments     : IN  : cx   - Context
*                 IN  : obj  - Navigator object
*                 IN  : argc - Number of arguments
*                 IN  : argv - Arguments array
*                 OUT : rval - Return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSNav_EnableFingerprints(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = EnableGO(FINGERPRINT, argc, argv, rval);

    return rc;
}


/*****************************************************************************
*
* Function Name : JSNav_EnableFingerprints
* Description   : Enables/disables interactive fingerprints
*
* Arguments     : IN  : cx   - Context
*                 IN  : obj  - Navigator object
*                 IN  : argc - Number of arguments
*                 IN  : argv - Arguments array
*                 OUT : rval - Return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSNav_SetFingerprintCoordinates(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    USHORT u16FingerPrintX, u16FingerPrintY;

    /* Must have a two intiger arguments */
    if( (argc == 2) && (JSVAL_IS_INT(argv[0])) && (JSVAL_IS_INT(argv[1])) )
    {
        u16FingerPrintX = (USHORT)JSVAL_TO_INT(argv[0]);
        u16FingerPrintY = (USHORT)JSVAL_TO_INT(argv[1]);
        /*Set the user requested X and Y co-ordinates for Finger print.*/
        SetFingerPrintUserXY(u16FingerPrintX, u16FingerPrintY);
    }

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : EnableGO
* Description   : Enables/disables a given type of graphic objects
*
* Arguments     : IN  : type - Type of graphic object to enable/disable. The
*                              following types are supported: SUBTITLE,
*                              FINGERPRINT
*                 IN  : argc - Number of arguments
*                 IN  : argv - JavaScript arguments array
*                 OUT : rval - Return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool EnableGO(GRAPHIC_OBJ_TYPE type, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    /* Single boolean argument */
    if ((argc == 1) && JSVAL_IS_BOOLEAN(argv[0]))
    {
        STATUS status = EnableGraphicObjects(type, (BOOLEAN)JSVAL_TO_BOOLEAN(argv[0]));

        *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JavaScriptHandleFingerprintNotify
* Description   : Invokes the JS navigator event handler that handles
*                 fingerprint show/hide notifications
*
* Arguments     : IN: bShow - Boolean flag that indicates whether the
*                             fingerprint is being shown or hidden. Set to
*                             TRUE if being displayed or FALSE otherwise.
* Modifies      :
* Returns       :
*
*****************************************************************************/
void JavaScriptHandleFingerprintNotify(BOOLEAN bShow)
{
    JSObject *nav = GetJSNavigatorObject();

    if (nav != NULL)
    {
        jsval handler;
        JSBool jsbSuccess = JS_GetProperty(g_JavascriptContext,
                                           nav,
                                           ON_FINGERPRINT_NOTIFY_EV_PROP_NAME,
                                           &handler);
        if (jsbSuccess == JS_TRUE)
        {
            if (JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
            {
                jsval rc;
                jsval bShowing = BOOLEAN_TO_JSVAL(bShow);

                CallJSFunctionValue(NULL,
                                    g_JavascriptContext,
                                    nav,
                                    handler,
                                    1,
                                    &bShowing,
                                    &rc);
            }
        }
    }
}
#endif /* SUBTITLE_FINGERPRINT_SUPPORTED */

/*****************************************************************************
*
* Function Name : JSNav_MuteAudio
* Description   : Implementation of the navigator.mute() method. This allows
*                 the audio mute status to be set.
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
static JSBool JSNav_MuteAudio(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 1) && (JSVAL_IS_BOOLEAN(argv[0])))
    {
        BOOLEAN bMute = (BOOLEAN)JSVAL_TO_BOOLEAN(argv[0]);

#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Setting mute status (%s)\n", bMute ? "true" : "false");
#endif /* REPORT_WARNINGS */

        /* Set the mute status */
        APISetMuteStatus(bMute);
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSNav_MuteAudioResetOnAppExit
* Description   : Implementation of the navigator.muteReset() method. This allows
*                 the audio mute status to be set and restore mute status back to EPG state on app exit if required.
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
static JSBool JSNav_MuteAudioResetOnAppExit(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
      JSBool rc = JS_FALSE;
      STATUS  status      = ERROR;
      if ((argc == 2) && (JSVAL_IS_BOOLEAN(argv[0])) && (JSVAL_IS_BOOLEAN(argv[1])))
            {

            BOOLEAN bMute = (BOOLEAN)JSVAL_TO_BOOLEAN(argv[0]);
            BOOLEAN reset_on_exit = (BOOLEAN)JSVAL_TO_BOOLEAN(argv[1]);

            APPMGR_RESET_MUTE_STATUS reset_mute_status;
            reset_mute_status.bMute_value =bMute;
            reset_mute_status.reset_on_exit_value =reset_on_exit;

#if API < 40
      #ifdef REPORT_WARNINGS
             Browser_ReportWarning("Setting mute status (%s)\n", bMute ? "true" : "false");
      #endif /* REPORT_WARNINGS */
                        APISetMuteStatus((bMute == 1) ? TRUE : FALSE);
#else
      #ifdef REPORT_WARNINGS
            Browser_ReportWarning("Setting mute status (%s), Reset on iTV Exit (%s)\n", bMute ? "true" : "false",reset_on_exit? "true" : "false");
      #endif /* REPORT_WARNINGS */
	                 status =APPMGRInvokeOperation(APPMGR_CB_RESET_MUTE_ON_APP_EXIT,(void*)&reset_mute_status);

			   *rval = (status == OK) ? JSVAL_TRUE : JSVAL_FALSE;
			   rc = (status == OK) ? JS_TRUE : JS_FALSE;

#endif
            }

    	return rc;

  }


/*****************************************************************************
*
* Function Name : JSNav_SetPalette
* Description   : Implementation of the navigator.setPalette() method. This
*                 allows a 8BP palette to be loaded.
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
static JSBool JSNav_SetPalette(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    /* Must have a single string argument */
    if ((argc == 1) && (JSVAL_IS_STRING(argv[0])))
    {
        UBYTE *uri = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
        FRAME *frame = GetCurrentJSFrame();
        CONTENT_OBJ *content;

        /* Get an absolute URI for the palette file */
        ResolveURL(frame, uri, g_browserHrefBuffer);

        /* Request the palette file */
        content = RequestContentObject(g_browserHrefBuffer, CT_DOWNLOADEDPALETTE);

        /* Store a reference to the JS frame so that we can invoke the palette
           loaded event handler later with the correct JS script frame set */
        if (content != NULL)
        {
            content->frame = frame;
        }
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSNav_SetBgPlaneColor
* Description   : Implementation of the navigator.setBgPlaneColor() method.
*                 Sets the colour of the background plane.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript navigator object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly
*
*****************************************************************************/
static JSBool JSNav_SetBgPlaneColor(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;
    COLOUR_DEPTH colour_depth;

    /* Need a single colour string argument */
    if ((argc == 1) && (JSVAL_IS_STRING(argv[0])))
    {
        UBYTE *szColour = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
        OSDYUVCOLOUR yuv;
	 OSDRGBCOLOUR rgb;
	 ULONG Colourvalue;
        STATUS status;
        APIDavinci_GetColourDepth(&colour_depth);
        if(colour_depth==TWO_FIVE_SIX_COLOURS)
        {
			ColourStringToPaletteYUVEntry(szColour, &yuv);
        }
        else
    	{
		Colourvalue = ColourStringToTrueColour(szColour);
		rgb.r =(UBYTE) (Colourvalue >> 16) & 0xff;
		rgb.g =(UBYTE) (Colourvalue >> 8) & 0xff;
		rgb.b =(UBYTE) (Colourvalue) & 0xff;
	APIRgb2Yuv(&rgb, &yuv);
		}
        /* Set the background plane colour */
        status = APISetBackground(&yuv);

        /* Indicate success or failure to caller */
        *rval = BOOLEAN_TO_JSVAL((status == OK) ? JS_TRUE : JS_FALSE);
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : NavPreload
* Description   : Implementation of the navigator.preload() method. Preloads
*                 an OFS object.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript navigator object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if invoked correctly
*
*****************************************************************************/
static JSBool NavPreload(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    /* We need a single URI string argument */
    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        UBYTE *uri = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
        FRAME *frame = GetCurrentJSFrame();
        STATUS status;

        /* Get an absolute path */
        ResolveURL(frame, uri, g_browserHrefBuffer);

        /* Issue the preload request */
        status = APIOfsObjectPreload(g_browserHrefBuffer);

        *rval = (status == OK) ? BOOLEAN_TO_JSVAL(JS_TRUE) : BOOLEAN_TO_JSVAL(JS_FALSE);

#ifdef REPORT_WARNINGS
        Browser_ReportWarning("Pre-loading object (%s)\n", g_browserHrefBuffer);
#endif
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSNavigatorPaletteSet
* Description   : Invokes a Navigator event handler to notify an iApp that the
*                 palette has just been set.
*
* Arguments     : IN: frame - Pointer to the frame where the request to set
*                             the palette was made
* Modifies      :
* Returns       :
*
*****************************************************************************/
void JSNavigatorPaletteSet(FRAME *frame)
{
    JSObject *obj = GetJSNavigatorObject();
    JSBool success;
    jsval handler;
    jsval ret;

    if (obj != NULL)
    {
        /* Attempt to get the navigator event handler */
        success = JS_GetProperty(g_JavascriptContext, obj, ON_PALETTE_SET_EV_PROP_NAME, &handler);

        if (success == JS_TRUE)
        {
            /* Invoke the handler if valid */
            if (JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
            {
                CallJSFunctionValue(frame, g_JavascriptContext, obj, handler, 0, NULL, &ret);
            }
        }
    }
}

#ifdef FEATURE_OVERLAY_APP
/*****************************************************************************
*
* Function Name : JavaScriptHandleOverlayApplStateChange
* Description   : Invokes a Navigator event handler to notify an iApp that the
*                 Overlay Application state is changed
*
* Arguments     : IN: state - New State of the application
* Modifies      :
* Returns       : STATUS
*
*****************************************************************************/
STATUS JavaScriptHandleOverlayApplStateChange(ULONG state)
{
    JSBool jsbSuccess;
    jsval handler;
    jsval retVal;
    jsval argv[1];

    if (f_overlayEvObject != NULL)
    {
        jsbSuccess = JS_GetProperty(g_JavascriptContext, f_overlayEvObject,
            OVERLAY_APP_STATE_CHANGE_PROP_NAME, &handler);

        if (jsbSuccess == JS_TRUE)
        {
            /* If this property is a JS function */
            if (JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
            {
                argv[0] = INT_TO_JSVAL(state);

                /* Invoke the handler */
                CallJSFunctionValue(f_overlayEvFrame, g_JavascriptContext,
                    f_overlayEvObject, handler, 1, argv, &retVal);
            }
        }
    }

    return OK;
}
#endif /* FEATURE_OVERLAY_APP */

