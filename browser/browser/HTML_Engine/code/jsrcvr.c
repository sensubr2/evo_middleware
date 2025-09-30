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
*  Task/Module Name    :  Javascript ATVEF Receiver object
*  File Name           :  jsrcvr.c
*  Author              :  Will Gibson
*
*  Description         :  This module implements the Javascript Receiver
*                         object that is used to handle ATVEF triggers
*                      :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#include "type.h"
#include "apitype.h"
#include "apigui.h"
#include "apiofs.h"		/* #include'd for brow_lib.h */

/* JS includes */
#include "jsapi.h"

#include "brow_cfg.h"
#include "brow_lib.h"
#include "frame.h"
#include "browser.h"
#include "javascr.h"


#ifdef ATVEF_TRIGGERS_SUPPORTED

/* *************************************************************** */
/* ***************   METHODS AND PROPERTIES   ******************** */
/* *************************************************************** */

#define ATVEF_CONTENT_LEVEL "1.0"

static void ReceiverFinalizer(JSContext *cx, JSObject *obj);

/* Prototypes for getting and setting properties */
static JSBool GetReceiverProp(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool SetReceiverProp(JSContext *cx, JSObject *obj, jsval id, jsval *vp);

/* Stored details for a receiver object */
typedef struct atvef_receiver_private
{
    FRAME *frame;
	BOOLEAN enabled;
    BOOLEAN releasable;
} ATVEF_RECEIVER_PRIVATE;

/* Current JS receiver object */
static JSObject *f_currentReceiverObj = NULL;

/* Property IDs */
enum RECEIVER_TINYID 
{
    RCVR_PROP_ENABLED       = -1,
    RCVR_PROP_SOURCE_ID     = -2,
    RCVR_PROP_RELEASABLE    = -3,
    RCVR_PROP_BACK_CHANNEL  = -4,
    RCVR_PROP_CONTENT_LEVEL = -5
};

/* Properties */
static JSPropertySpec f_jsReceiverProps[] =
{
    {"enabled",	     RCVR_PROP_ENABLED,       JSPROP_PERMANENT,                   GetReceiverProp, SetReceiverProp},
    {"sourceId",	 RCVR_PROP_SOURCE_ID,     JSPROP_PERMANENT | JSPROP_READONLY, GetReceiverProp, NULL},
    {"releasable",   RCVR_PROP_RELEASABLE,    JSPROP_PERMANENT,                   GetReceiverProp, SetReceiverProp},
    {"backChannel",  RCVR_PROP_BACK_CHANNEL,  JSPROP_PERMANENT | JSPROP_READONLY, GetReceiverProp, NULL},
    {"contentLevel", RCVR_PROP_CONTENT_LEVEL, JSPROP_PERMANENT | JSPROP_READONLY, GetReceiverProp, NULL},
    {0}
};

/* Object class definition */
static JSClass f_jsReceiverClass = {
    "RECEIVER", 
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   ReceiverFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name : ReceiverFinalizer
* Description   : Finalizer (destructor) for the JS receiver object.  Called
*                 when the JS engine destroys a receiver object.
*
* Parameters    : JSContext *, JSObject *
* Changes       : f_currentReceiverObj
* Returns       :
*
*****************************************************************************/
void ReceiverFinalizer(JSContext *cx, JSObject *obj)
{
    ATVEF_RECEIVER_PRIVATE *privateData = JS_GetPrivate(cx, obj);

    /* Free private data */
    if (privateData)
    {
        BROWSER_free(privateData);
        privateData = NULL;
    }

    /* Just a sanity check... should always by true */
    if (obj == f_currentReceiverObj)
    {
        f_currentReceiverObj = NULL;
    }
}


/*****************************************************************************
*
* Function Name : GetReceiverProp
* Description   : Gets a property of the receiver object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if the property value was obtained OK otherwise
*                 JS_FALSE
*
*****************************************************************************/
JSBool GetReceiverProp(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbSuccess = JS_FALSE;
    jsint slot = 0;

    /* Get private data associated with the receiver object */
    ATVEF_RECEIVER_PRIVATE *privateData = JS_GetPrivate(cx, obj);

    /* Must have a valid object property slot ID and private data */
    if (JSVAL_IS_INT(id) && privateData)
    {
        slot = JSVAL_TO_INT(id);

        switch (slot) 
        {
            /* Enabled */
            case RCVR_PROP_ENABLED:

                *vp = BOOLEAN_TO_JSVAL(privateData->enabled);
                break;

            /* Source ID */
            case RCVR_PROP_SOURCE_ID:

                /* We do not support UUIDs or announcements so always return
                   a NULL string */
                *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, NULL));
                break;

            /* Releasable */
            case RCVR_PROP_RELEASABLE:

                *vp = BOOLEAN_TO_JSVAL(privateData->releasable);
                break;

            /* Status of return path */
            case RCVR_PROP_BACK_CHANNEL:

                /* We cannot determine the state of the back channel so always
                   return a status of "permanent" i.e. we are permanently
                   connected to the Internet */
                *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, "permanent"));
                break;

            /* Content level string */
            case RCVR_PROP_CONTENT_LEVEL:

                *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, ATVEF_CONTENT_LEVEL));
                break;

            default:
                break;
        }
        jsbSuccess = JS_TRUE;   
    }

    return jsbSuccess;
}


/*****************************************************************************
*
* Function Name : SetReceiverProp
* Description   : Sets a property of the receiver object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval * 
* Changes       :
* Returns       : JS_TRUE if the property was set OK otherwise JS_FALSE
*
*****************************************************************************/
JSBool SetReceiverProp(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbSuccess = JS_FALSE;
    jsint slot = 0;
    
    /* Get private data associated with the receiver object */
    ATVEF_RECEIVER_PRIVATE *privateData = JS_GetPrivate(cx, obj);

    /* Must have a valid object property slot ID and private data */
    if (JSVAL_IS_INT(id) && privateData)
    {
        slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            /* Enabled */
            case RCVR_PROP_ENABLED:
                privateData->enabled = (BOOLEAN)JSVAL_TO_BOOLEAN(*vp);
                break;

            /* Releasable */
            case RCVR_PROP_RELEASABLE:
                privateData->releasable = (BOOLEAN)JSVAL_TO_BOOLEAN(*vp);
                break;

            default:
                break;
        }
        jsbSuccess = JS_TRUE;
    }

    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : CreateJSReceiverObject
* Description   : Creates the JavaScript receiver object
*
* Parameters    : JSContext *, JSObject *  
* Changes       :
* Returns       : JS receiver object or NULL on error
*
*****************************************************************************/
JSObject *CreateJSReceiverObject(JSContext *cx, FRAME *frame, UBYTE *szName)
{
    JSObject *receiverObj = NULL;
    ATVEF_RECEIVER_PRIVATE *receiverPrivate = NULL;

    /* Need a frame and a name */
    if (frame && szName)
    {
        /* Only create a receiver object if we don't already have one */
        if (!f_currentReceiverObj)
        {
            /* Create the JS window object for this frame if required */
            if (!frame->jsobjWindow)
            {
                CreateJSWindowObject(g_JavascriptContext, frame);
            }

            /* Must have a JS window object */
            if (frame->jsobjWindow)
            {
                /* Now create a structure to hold private data for this
                   receiver object */
                receiverPrivate = BROWSER_malloc(sizeof(ATVEF_RECEIVER_PRIVATE));

                if (receiverPrivate)
                {
                    /* Create a receiver object for the window object in the current frame */
                    receiverObj = JS_DefineObject(cx, frame->jsobjWindow, (char *)szName,
                        &f_jsReceiverClass, NULL, 0);

                    if (receiverObj)
                    {
                        /* Setup the object properties */
                        JS_DefineProperties(cx, receiverObj, f_jsReceiverProps);

                        /* Setup the private data */
                        receiverPrivate->frame = frame;

                        /* ...defaults for the receiver object */
                        receiverPrivate->enabled = TRUE;
                        receiverPrivate->releasable = FALSE;

                        /* Store the private data */
                        JS_SetPrivate(cx, receiverObj, receiverPrivate);

                        /* Save a reference to the current receiver object */
                        f_currentReceiverObj = receiverObj;
                    }
                    /* Some kind of serious problem with the JS engine
                       ....so clean up */
                    else
                    {
                        BROWSER_free(receiverPrivate);
                        receiverPrivate = NULL;
                    }
                }
                else
                {
                    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateJSReceiverObject: f_currentReceiver");
                }
            }
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("Unable to create ATVEF receiver object.  Limited to one per page/frameset.");
        }
#endif
    }

    return receiverObj;
}


/*****************************************************************************
*
* Function Name : GetJSReceiverObjFrame
* Description   : Determines the frame containing the current JS Receiver
*                 object
*
* Parameters    : 
* Changes       :
* Returns       : FRAME *
*
*****************************************************************************/
FRAME *GetJSReceiverObjFrame(void)
{
    FRAME *frame = NULL;
    ATVEF_RECEIVER_PRIVATE *privateData = NULL;

    if (f_currentReceiverObj)
    {
        privateData = JS_GetPrivate(g_JavascriptContext, f_currentReceiverObj);

        if (privateData)
        {
            frame = privateData->frame;
        }
    }

    return frame;
}


/*****************************************************************************
*
* Function Name : IsJSReceiverEnabled
* Description   : Determines whether the current JS receiver object is enabled
*
*                 NOTE: This routine should NOT be called if no JS receiver
*                 object exists
*
* Parameters    : 
* Changes       :
* Returns       : BOOLEAN - TRUE if the receiver is enabled; FALSE otherwise
*
*****************************************************************************/
BOOLEAN IsJSReceiverEnabled(void)
{
    BOOLEAN bIsEnabled = FALSE;
    ATVEF_RECEIVER_PRIVATE *privateData = NULL;

    if (f_currentReceiverObj)
    {
        privateData = JS_GetPrivate(g_JavascriptContext, f_currentReceiverObj);

        if (privateData)
        {
            bIsEnabled = privateData->enabled;
        }
    }

    return bIsEnabled;
}


/*****************************************************************************
*
* Function Name : IsJSReceiverReleasable
* Description   : Determines whether the current JS receiver object is
*                 releasable
*
*                 NOTE: This routine should NOT be called if no JS receiver
*                 object exists
*
* Parameters    : 
* Changes       :
* Returns       : BOOLEAN - TRUE if the receiver is releasable; FALSE
*                           otherwise
*
*****************************************************************************/
BOOLEAN IsJSReceiverReleasable(void)
{
    BOOLEAN bIsReleasable = FALSE;
    ATVEF_RECEIVER_PRIVATE *privateData = NULL;

    if (f_currentReceiverObj)
    {
        privateData = JS_GetPrivate(g_JavascriptContext, f_currentReceiverObj);

        if (privateData)
        {
            bIsReleasable = privateData->releasable;
        }
    }

    return bIsReleasable;
}
#else
/* Avoid Compilation warnings*/
void dummy_jsrcvr(void);
void dummy_jsrcvr() {}
#endif /* ATVEF_TRIGGERS_SUPPORTED*/


