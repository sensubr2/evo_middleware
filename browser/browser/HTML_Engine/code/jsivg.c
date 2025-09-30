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
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript iVG object family
*  File Name           :  jsivg.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript iVG object family
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.14  $$Author:   kavithap  $$Date:   Dec 26 2005 14:34:40  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#ifdef JSIVG_SUPPORTED

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apiofs.h"
#include "apilog.h"
#include "brow_lib.h"
#include "api_ieng.h"

/* iVG interface header */
#include "n3t309.h"

/*jscript include:*/
#include "jsapi.h"
#include "jsstr.h"
#include "jsobj.h"
#include "jsfun.h"

#include "frame.h"
#include "browser.h"
#include "page.h"
#include "javascr.h"
#include "jsivg.h"


/* iVG */

#ifdef DIRECTV
/* iVG version string */
#define IVG_VERSION_STR                 ("6.2")
#else /* !DIRECTV*/
/* iVG version string */
#define IVG_VERSION_STR                 ("5.0")
#endif /*DIRECTV*/

/* Name of iVG property that handles CA status events */
#define ON_CA_STATUS_EV_PROP_NAME       ("onCaStatusEvent")

/* Name of iVG property that handles CA config change events */
#define ON_CA_CONFIG_CHANGE_PROP_NAME   ("onCaConfigChange")

/* Maximum length of AMS log data */
#define MAX_LENGTH_AMS_LOG_DATA         (8)

/* iVG object that has the active onCaStatusEvent handler defined */
static JSObject *f_onCaStatusEvObject = NULL;

/* Frame where the active onCaStatusEvent handler was setup */
static FRAME *f_onCaStatusEvFrame = NULL;

/* iVG object that has the active onCaConfigChange handler defined */
static JSObject *f_onCaConfigChangeObject = NULL;

/* Frame where the active onCaConfigChange handler was setup */
static FRAME *f_onCaConfigChangeFrame = NULL;

typedef struct tagJSiVGPrivate
{
    JSObject *jsobjUserProfile;
    JSObject *jsobjBmail;
} JSIVG_PRIVATE_DATA;

enum jsivg_tinyid
{
    JSIVG_PROP_USERPROFILE           = -1,
    JSIVG_PROP_BMAIL                 = -2,
    JSIVG_PROP_ONCASTATUSEVENT       = -3,
    JSIVG_PROP_ONCACONFIGCHANGEEVENT = -4
};

static JSBool JSiVG_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVG_setProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVG_WriteAmsLog(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSiVGFinalizer(JSContext *cx, JSObject *obj);
static void JSiVG_SetObjEvHandlerRef(JSObject *obj, jsval evHandler, JSObject **objectRef, FRAME **frameRef);

static JSPropertySpec f_jsiVGProperties[] = {
    {"UserProfile",                 JSIVG_PROP_USERPROFILE,           JSPROP_PERMANENT | JSPROP_READONLY, JSiVG_getProperty, NULL},
#ifndef DIRECTV
    {"Bmail",                       JSIVG_PROP_BMAIL,                 JSPROP_PERMANENT | JSPROP_READONLY, JSiVG_getProperty, NULL},
#endif /*DIRECTV*/
    {ON_CA_STATUS_EV_PROP_NAME,     JSIVG_PROP_ONCASTATUSEVENT,       JSPROP_PERMANENT,                   NULL,              JSiVG_setProperty},
    {ON_CA_CONFIG_CHANGE_PROP_NAME, JSIVG_PROP_ONCACONFIGCHANGEEVENT, JSPROP_PERMANENT,                   NULL,              JSiVG_setProperty},
    {0}
};

static JSFunctionSpec f_jsiVGStaticMethods[] = {
    {"writeAMSLog", JSiVG_WriteAmsLog, 3, 0, 0},
    {0}
};


static JSClass f_jsivg_class = {
    "iVG",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSiVGFinalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name : JsGetIvgVersionString
* Description   : Gets the current iVG version string. This indicates the
*                 level of iVG that is currently supported by the HTML Engine.
*
* Arguments     :
* Modifies      :
* Returns       : Version string
*
*****************************************************************************/
UBYTE *JsGetIvgVersionString(void)
{
    return (UBYTE *)IVG_VERSION_STR;
}


/*****************************************************************************
*
* Function Name :   JSiVG_getProperty
* Description   :   Called when the javascript interpreter gets a property
*                   of the iVG object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSiVG_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal=JS_TRUE;
    JSIVG_PRIVATE_DATA *private_data;
    int ivg_status;
    unsigned char is_supported[10];
    int length = 10;

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot)
        {
            case JSIVG_PROP_USERPROFILE:

                ivg_status = iVG_GetIvgCapabilities(IVG_INDIVIDUALIZATION_SUPPORT, &length, is_supported);

                if ((ivg_status == IVG_STATUS_OK) || (ivg_status == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE))
                {
                    /* Only return this property if individualisation is supported */
                    if (is_supported[0] == IVG_SUPPORTED)
                    {
                        /* Get the private data for this object */
                        private_data = JS_GetPrivate(cx, obj);
                        if (private_data)
                        {
                            if (!private_data->jsobjUserProfile)
                            {
                                /* create the iVG.UserProfile object */
                                private_data->jsobjUserProfile = CreateJSiVGUserProfileClass(cx, obj);

                                if (private_data->jsobjUserProfile)
                                {
                                    JS_SetPrivate(cx, obj, private_data);
                                    JS_DefineProperty(  cx, obj, "UserProfile",
                                                        OBJECT_TO_JSVAL(private_data->jsobjUserProfile),
                                                        NULL, NULL, JSPROP_PERMANENT | JSPROP_READONLY);
                                }
                            }
                            *vp = OBJECT_TO_JSVAL(private_data->jsobjUserProfile);
                        }
                    }
#ifdef REPORT_WARNINGS
                    else
                    {
                        Browser_ReportWarning("JavaScript Individualisation is not supported (iVG.UserProfile property unavailable)\n");
                    }
#endif
                }
                break;

#ifndef DIRECTV
            case JSIVG_PROP_BMAIL:
                ivg_status = iVG_GetIvgCapabilities(IVG_BMAIL_SUPPORT, &length, is_supported);

                if ((ivg_status == IVG_STATUS_OK) || (ivg_status == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE))
                {
                    /* Only return this property if Bmail is supported */
                    if (is_supported[0] == IVG_SUPPORTED)
                    {
                        /* Get the private data for this object */
                        private_data = JS_GetPrivate(cx, obj);
                        if (private_data != NULL)
                        {
                            if (private_data->jsobjBmail == NULL)
                            {
                                /* create the iVG.Bmail object */
                                private_data->jsobjBmail = CreateJSiVGBmailClass(cx, obj);

                                if (private_data->jsobjBmail != NULL)
                                {
                                    JS_SetPrivate(cx, obj, private_data);
                                    JS_DefineProperty(  cx, obj, "Bmail",
                                                        OBJECT_TO_JSVAL(private_data->jsobjBmail),
                                                        NULL, NULL, JSPROP_PERMANENT | JSPROP_READONLY);
                                }
                            }
                            *vp = OBJECT_TO_JSVAL(private_data->jsobjBmail);
                        }
                    }
#ifdef REPORT_WARNINGS
                    else
                    {
                        Browser_ReportWarning("JavaScript Bmail is not supported (iVG.Bmail property unavailable)\n");
                    }
#endif
                }
                break;
#endif /*!DIRECTV*/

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
* Function Name : JSiVG_setProperty
* Description   : Called when the javascript interpreter sets a property of
*                 the iVG object
*
* Parameters    :
* Changes       : f_onCaStatusEvHndl
*                 f_onCaStatusEvHndlFrame
* Returns       : JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
JSBool JSiVG_setProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch(slot)
        {
            case JSIVG_PROP_ONCASTATUSEVENT:
                JSiVG_SetObjEvHandlerRef(obj, *vp, &f_onCaStatusEvObject, &f_onCaStatusEvFrame);
                break;
            case JSIVG_PROP_ONCACONFIGCHANGEEVENT:
                JSiVG_SetObjEvHandlerRef(obj, *vp, &f_onCaConfigChangeObject, &f_onCaConfigChangeFrame);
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

/*****************************************************************************
*
* Function Name : JSiVG_WriteAmsLog
* Description   : Native implementation of the writeAMSLog() static method
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVG_WriteAmsLog(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbRetVal = JS_FALSE;
    STATUS status;
    UBYTE buffer[MAX_LENGTH_AMS_LOG_DATA];
    JSObject *dataObject;
    jsuint dataLength;
    jsval jsValue;
    jsint element;
    jsint appId = -1;
    jsint flags = 0;
    jsint i;

    /* Initialise the return value */
    *rval = BOOLEAN_TO_JSVAL(JS_FALSE);

    if ((argc == 3) &&
        JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_OBJECT(argv[2]))
    {
        appId = JSVAL_TO_INT(argv[0]);
        flags = JSVAL_TO_INT(argv[1]);
        dataObject = JSVAL_TO_OBJECT(argv[2]);

        /* Check whether the application ID and flags arguments are in range
           and check that we have been passed an array object */
        if (!(appId & 0xFFFF0000) &&
            !(flags & 0xFFFFFF00) &&
            (JS_IsArrayObject(cx, dataObject) == JS_TRUE))
        {
            if (JS_GetArrayLength(cx, dataObject, &dataLength) == JS_TRUE)
            {
                jsbRetVal = JS_TRUE;

                if (dataLength > MAX_LENGTH_AMS_LOG_DATA)
                {
                    dataLength = MAX_LENGTH_AMS_LOG_DATA;
                }

                /* Check whether each element of the array object is in range */
                for (i = 0; i < (jsint)dataLength; i++)
                {
                    if (JS_GetElement(cx, dataObject, i, &jsValue) == JS_TRUE)
                    {
                        element = JSVAL_TO_INT(jsValue);

                        if (element & 0xFFFFFF00)
                        {
                            jsbRetVal = JS_FALSE;
                            break;
                        }
                        buffer[i] = (UBYTE)element;
                    }
                }
            }
        }
    }

    /* If we have been provided with valid arguments */
    if (jsbRetVal == JS_TRUE)
    {
        /* Log the interactive event */
        status = APILogInteractiveEvent((USHORT)appId, (UBYTE)flags, buffer, (UBYTE)dataLength, (TAG)NULL);

        if (status == OK)
        {
            /* Indicate success with the return value */
            *rval = BOOLEAN_TO_JSVAL(JS_TRUE);
        }
    }
#ifdef REPORT_WARNINGS
    else
    {
        Browser_ReportWarning("Invalid parameters passed to iVG.writeAMSLog()\n");
    }
#endif

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : InitJSiVGClass
* Description   : Initialises the JS iVG class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSiVGClass(JSContext *cx, JSObject *obj)
{
    static JSObject *iVGobjProto = NULL;

    iVGobjProto = JS_InitClass(cx,
                        obj, /* Object to create under within hierarchy */
                        NULL,
                        &f_jsivg_class,
                        JSiVGConstruct, /* Constructor */
                        1,
                        f_jsiVGProperties, /* properties */
                        NULL, /* methods */
                        NULL,
                        f_jsiVGStaticMethods);

    if (iVGobjProto)
    {
        /* Initialise the iVG.UserProfile class */
        InitJSiVGUserProfileClass(cx, obj);

#ifndef DIRECTV
        /* Initialise the iVG.Bmail class  */
        InitJSiVGBmailClass(cx, obj);
#endif /*DIRECTV*/
    }
    return(iVGobjProto);
}

/*****************************************************************************
*
* Function Name : JSiVGConstruct
* Description   : Constructor for the JS iVG object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;

    /* If this object is a member of the JS iVG class */
    if (JS_InstanceOf(cx, obj, &f_jsivg_class, argv) && (argc == 0))
    {
        JSIVG_PRIVATE_DATA *private_data = JS_malloc(cx, sizeof(JSIVG_PRIVATE_DATA));
        if (private_data)
        {
            memset(private_data, 0, sizeof(JSIVG_PRIVATE_DATA));

            /* Save a pointer to the current frame in the private data of the object */
            JS_SetPrivate(cx, obj, private_data);

            jsbSuccess = JS_TRUE;
        }
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSiVGFinalizer
* Description   : Finalizer for the JS iVG object
*
* Parameters    : JSContext *, JSObject *
* Changes       : f_onCaStatusHandlerObj
* Returns       :
*
*****************************************************************************/
static void JSiVGFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSIVG_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    if (private_data)
    {
        if (private_data->jsobjUserProfile != NULL)
        {
            JS_ClearScope(cx, private_data->jsobjUserProfile);
        }
        if (private_data->jsobjBmail != NULL)
        {
            JS_ClearScope(cx, private_data->jsobjBmail);
        }
        JS_free(cx, private_data);
    }

    /* Reset any static event handler details if this object is the active
       handler object */
    if (obj == f_onCaStatusEvObject)
    {
        f_onCaStatusEvObject = NULL;
        f_onCaStatusEvFrame = NULL;
    }
    if (obj == f_onCaConfigChangeObject)
    {
        f_onCaConfigChangeObject = NULL;
        f_onCaConfigChangeFrame = NULL;
    }
}

/*****************************************************************************
*
* Function Name : JSiVG_SetObjEvHandlerRef
* Description   : Sets up a static event handler for a given object i.e. only
*                 one event handler of this type can be set for multiple
*                 objects. Called by the event handler property setter.
*
* Parameters    : IN:     obj       - Object to set event handler for.
*                 IN:     evHandler - Event handler to set.
*                 IN/OUT: objectRef - Object that currently has this event
*                                     handler set (only one object can). This
*                                     will be set to the object provided if
*                                     the event handler is a valid JS function.
*                                     This must never be set to NULL.
*                 OUT:    frameRef  - Current frame associated with the event
*                                     handler. This will be set only if the
*                                     event handler is successfully set. This
*                                     must never be set to NULL.
*
* Returns       :
*
*****************************************************************************/
static void JSiVG_SetObjEvHandlerRef(JSObject *obj,
                                     jsval evHandler,
                                     JSObject **objectRef,
                                     FRAME **frameRef)
{
    /* If the handler we are setting is a JS function */
    if (JSVAL_IS_FUNCTION(g_JavascriptContext, evHandler))
    {
        /* Store a reference to this object and the current frame */
        *objectRef = obj;
        *frameRef  = GetCurrentFrame();
    }
    /* Otherwise if this handler is NOT a JS function but the object provided
       matches the object that currently has this event handler set */
    else if (*objectRef == obj)
    {
        /* Clear all references for this event handler */
        *objectRef = NULL;
        *frameRef = NULL;
    }
}

#ifdef DIRECTV
/*****************************************************************************
*
* Function Name : JavaScriptHandleIvgCaStatus
* Description   : Called to handle a EV_CA_IVG_STATUS event
*
* Parameters    : handle - Request handle associated with the event
* Changes       :
* Returns       : OK always
*
*****************************************************************************/
STATUS JavaScriptHandleIvgCaStatus(ULONG handle)
{
#ifdef JSIVGCS_SUPPORTED
    STATUS status;
    JSBool jsbSuccess;
    jsval handler;
    jsval argv[1];
    jsval retVal;

    /* Check whether this request handle is related to a CA status query */
    status = APIClearCaQueryHandle(handle);

    if (status == OK)
    {
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("iVG CA Status event received for query: handle = %d\n", handle);
#endif
        /* Signal that a response to a query has been received */
        SignalJsCaStatusQueryResponse();

        /* If we have an iVG object with the onCaStatusEvent handler defined */
        if (f_onCaStatusEvObject != NULL)
        {
            /* Attempt to get its onCaStatusEvent property */
            jsbSuccess = JS_GetProperty(g_JavascriptContext, f_onCaStatusEvObject,
                ON_CA_STATUS_EV_PROP_NAME, &handler);

            if (jsbSuccess == JS_TRUE)
            {
                /* If this property is a JS function */
                if (JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
                {
                    /* Setup the request handle argument */
                    argv[0] = INT_TO_JSVAL(handle);

                    /* Invoke the handler */
                    CallJSFunctionValue(f_onCaStatusEvFrame, g_JavascriptContext,
                        f_onCaStatusEvObject, handler, 1, argv, &retVal);
                }
            }
        }
    }
#ifdef OUTPUT_DEBUG_INFO
    else
    {
        DEBUG_OutputDebugString("iVG CA Status event received for current event: handle = %d\n", handle);
    }
#endif /* OUTPUT_DEBUG_INFO */
#endif /* JSIVGCS_SUPPORTED */
    return OK;
}
#else /* DIRECTV */
/*****************************************************************************
*
* Function Name : JavaScriptHandleIvgCaStatus
* Description   : Called by the application to handle a IVG_EV_CA_STATUS event
*
* Parameters    : handle - Request handle associated with the event
* Changes       :
* Returns       : OK                   - event handled successfully
*                 STATUS_DEFER_DEFAULT - event NOT handled
*
*****************************************************************************/
STATUS JavaScriptHandleIvgCaStatus(ULONG handle)
{
    STATUS rc = STATUS_DEFER_DEFAULT;
    JSBool jsbSuccess;
    jsval handler;
    jsval argv[1];
    jsval retVal;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("iVG CA Status event received: handle = %d\n", handle);
#endif

    /* If we have an iVG object with the onCaStatusEvent handler defined */
    if (f_onCaStatusEvObject != NULL)
    {
        SignalJsCaStatusQueryResponse();

        /* Attempt to get its onCaStatusEvent property */
        jsbSuccess = JS_GetProperty(g_JavascriptContext, f_onCaStatusEvObject,
            ON_CA_STATUS_EV_PROP_NAME, &handler);

        if (jsbSuccess == JS_TRUE)
        {
            /* If this property is a JS function */
            if (JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
            {
                /* Setup the request handle argument */
                argv[0] = INT_TO_JSVAL(handle);

                jsbSuccess = CallJSFunctionValue(f_onCaStatusEvFrame, g_JavascriptContext,
                    f_onCaStatusEvObject, handler, 1, argv, &retVal);

                if (jsbSuccess == JS_TRUE)
                {
                    /* If event handled OK */
                    if (JSVAL_TO_BOOLEAN(retVal))
                    {
                        rc = OK;
                    }
                }
            }
        }
    }

    /* If this event was not handled */
    if (rc != OK)
    {
        /* Check to see whether the request handle is associated with a
           CA status query */
        STATUS status = APIClearCaQueryHandle(handle);

        /* If so then flag this event as being handled to prevent the EPG
           from getting the event. This will prevent the EPG from shutting
           down interactive if the event indicated a CA problem. */
        if (status == OK)
        {
            rc = OK;
        }
    }
    return rc;
}
#endif /* DIRECTV */

/*****************************************************************************
*
* Function Name : JavaScriptHandleIvgCaConfigChange
* Description   : Called to handle a EV_IVG_CONFIG_CHANGE event
*
* Arguments     :
* Modifies      :
* Returns       : OK always
*
*****************************************************************************/
STATUS JavaScriptHandleIvgCaConfigChange(void)
{
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("iVG CA Configuration Change...\n");
#endif

    /* If we have an iVG object with the onCaConfigChange handler defined */
    if (f_onCaConfigChangeObject != NULL)
    {
        JSBool jsbSuccess;
        jsval handler;

        /* Attempt to get its onCaConfigChange property */
        jsbSuccess = JS_GetProperty(g_JavascriptContext, f_onCaConfigChangeObject,
            ON_CA_CONFIG_CHANGE_PROP_NAME, &handler);

        if (jsbSuccess == JS_TRUE)
        {
            /* If this property is a JS function */
            if (JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
            {
                jsval argv;
                jsval rval;

                /* Invoke the event handler */
                CallJSFunctionValue(f_onCaConfigChangeFrame, g_JavascriptContext,
                    f_onCaConfigChangeObject, handler, 0, &argv, &rval);
            }
        }
    }
    return OK;
}

#ifdef OUTPUT_DEBUG_INFO
/*****************************************************************************
*
* Function Name : DebugiVGErrorCodeString
* Description   : Converts an iVG status code into a suitable string
*                 representation
*
* Parameters    : code - iVG status code
* Changes       :
* Returns       : String representation of error code
*
*****************************************************************************/
char *DebugiVGErrorCodeString(int code)
{
    char *p;

    switch(code)
    {
        case IVG_STATUS_OK:
            p = "IVG_STATUS_OK";
            break;
        case IVG_STATUS_ACTION_FAILED:
            p = "IVG_STATUS_ACTION_FAILED";
            break;
        case IVG_STATUS_INVALID_PARAMETERS:
            p = "IVG_STATUS_INVALID_PARAMETERS";
            break;
        case IVG_STATUS_INSUFFICIENT_BUFFER_SIZE:
            p = "IVG_STATUS_INSUFFICIENT_BUFFER_SIZE";
            break;
        case IVG_STATUS_INFO_NOT_AVAILABLE:
            p = "IVG_STATUS_INFO_NOT_AVAILABLE";
            break;
        case IVG_STATUS_ACCESS_DENIED:
            p = "IVG_STATUS_ACCESS_DENIED";
            break;
        case IVG_STATUS_INVALID_PIN:
            p = "IVG_STATUS_INVALID_PIN";
            break;
        case IVG_INVALID_MAIL_MESSAGE_NUMBER:
            p = "IVG_INVALID_MAIL_MESSAGE_NUMBER";
            break;
        case IVG_INSUFFICIENT_BUFFER:
            p = "IVG_INSUFFICIENT_BUFFER";
            break;
        case IVG_INVALID_EMAIL_STATUS_HANDLE:
            p = "IVG_INVALID_EMAIL_STATUS_HANDLE";
            break;
        case IVG_UNDELETABLE_EMAIL:
            p = "IVG_UNDELETABLE_EMAIL";
            break;
        case IVG_BMAIL_DATABASE_LOCKED:
            p = "IVG_BMAIL_DATABASE_LOCKED";
            break;
        case IVG_STATUS_INVALID_USER_ID:
            p = "IVG_STATUS_INVALID_USER_ID";
            break;
        case IVG_STATUS_INVALID_FLAGS:
            p = "IVG_STATUS_INVALID_FLAGS";
            break;
        case IVG_STATUS_NO_CONFIG_OBJECT:
            p = "IVG_STATUS_NO_CONFIG_OBJECT:";
            break;
        case IVG_STATUS_DATA_NOT_FOUND:
            p = "IVG_STATUS_DATA_NOT_FOUND";
            break;
        case IVG_STATUS_AMBIGUOUS_URI:
            p = "IVG_STATUS_AMBIGUOUS_URI";
        default:
            p = "Unknown status code";
            break;
    }
    return(p);
}
#endif /* OUTPUT_DEBUG_INFO */

#else /* JSIVG_SUPPORTED */

/* Keep the build machine happy */
static int jsivg_dummy = 0;

#endif /* JSIVG_SUPPORTED */

