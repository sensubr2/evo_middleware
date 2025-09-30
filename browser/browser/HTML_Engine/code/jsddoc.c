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
*  Task/Module Name    :  JavaScript DOM Document interface
*  File Name           :  jsddoc.c
*  Author              :  Will Gibson
*
*  Description         :  JavaScript interface for the DOM Document object.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.11.1.0  $$Author:   sujayb  $$Date:   Feb 09 2007 10:50:50  $
*
******************************************************************************/

#include "brow_cfg.h"

#ifdef JSDOM_SUPPORTED

#include <string.h>

#include "jsapi.h"
#include "jsobj.h"
#include "jsfun.h"
#include "type.h"
#include "apitype.h"
#include "api_ieng.h"
#include "apigui.h"
#include "apigui32.h"
#include "apiofs.h"
#include "frame.h"
#include "browser.h"
#include "brow_lib.h"
#include "javascr.h"
#include "jsdom.h"
#include "jsdnode.h"
#include "jsdnlist.h"
#include "page.h"
#include "jsddoc.h"


/* Maximum size of a DOM string */
#define DOM_STRING_MAX_LENGTH      (4096)

/* JS DOM Document object list */
typedef struct jsdom_doc_object_list
{
    JSObject *object;
    struct jsdom_doc_object_list *next;
} JSDOM_DOC_OBJECT_LIST;

/* Private data stored for each document object */
typedef struct jsdom_document_private
{
    JSDOM_CONTEXT *jsContext;   /* JS DOM context wrapper with text buffer */
    BOOLEAN bLocked;			/* Document lock status */
} JSDOM_DOCUMENT_PRIVATE;

/* List of all active JS DOM Document objects */
static JSDOM_DOC_OBJECT_LIST *f_documentObjectList = NULL;


static JSBool JSDOMDocConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSDOMDocFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSDOMGetDocProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSDOMSetDocLock(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSDOMLoadData(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSDOMDocGetElementsByTagName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSDOMGetElementByID(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static STATUS LoadDomData(DOM_CONTEXT *context, UBYTE *szDataPath);
static STATUS AddJSDomDocumentObject(JSObject *obj);
static STATUS RemoveJSDomDocumentObject(JSObject *obj);
static STATUS GetJSDomDocumentObject(DOM_CONTEXT *context, JSObject **obj);
static STATUS InvokeDomEventHandler(DOM_CONTEXT *context, UBYTE *szHandlerName);
static void FreeJSDomDocPrivate(JSDOM_DOCUMENT_PRIVATE *pdata);


/* Properties */
enum JSDOMDocTinyId
{
	JSDOM_PROP_DOCELEMENT   = -1,
    JSDOM_PROP_READYSTATE   = -2,
	JSDOM_PROP_LOCK         = -3,
	JSDOM_PROP_INTERNAL_MEM = -4,
	JSDOM_PROP_MODULE_MEM   = -5
};

static JSPropertySpec f_jsDOMDocProps[] =
{
    {"documentElement",	    JSDOM_PROP_DOCELEMENT,   JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetDocProperty, NULL},
    {"readyState",          JSDOM_PROP_READYSTATE,   JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetDocProperty, NULL},
	{"lock",                JSDOM_PROP_LOCK,         JSPROP_PERMANENT,                   JSDOMGetDocProperty, JSDOMSetDocLock},
	{"internalMemoryUsage", JSDOM_PROP_INTERNAL_MEM, JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetDocProperty, NULL},
	{"moduleMemoryUsage",   JSDOM_PROP_MODULE_MEM,   JSPROP_PERMANENT | JSPROP_READONLY, JSDOMGetDocProperty, NULL},
    {0}
};

/* Methods */
static JSFunctionSpec f_jsDOMDocMethods[] = {
    {"load",                 JSDOMLoadData,                1, 0, 0},
    {"getElementsByTagName", JSDOMDocGetElementsByTagName, 1, 0, 0},
    {"getElementByID",       JSDOMGetElementByID,          1, 0, 0},
    {0}
};

/* Class */
static JSClass f_jsDOMDocClass =
{
    "NDSDOM",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSDOMDocFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name : InitJSDOMDocClass
* Description   : Initialises the JS DOM Document class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSDOMDocClass(JSContext *cx, JSObject *obj)
{
    return JS_InitClass(cx,
                        obj, /* Object to create under within heirarchy */
                        NULL,
                        &f_jsDOMDocClass,
                        JSDOMDocConstruct, /* Constructor */
                        1,
                        f_jsDOMDocProps,
                        f_jsDOMDocMethods,
                        NULL,
                        NULL);
}

/*****************************************************************************
*
* Function Name : JSDOMDocConstruct
* Description   : Constructor for the JS DOM Document object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMDocConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    JSDOM_DOCUMENT_PRIVATE *pdata = NULL;
    BOOLEAN bError = TRUE;

    /* If this object is a member of the JS DOM Document class */
    if (JS_InstanceOf(cx, obj, &f_jsDOMDocClass, argv) && (argc <= 1))
    {
		pdata = BROWSER_malloc(sizeof(JSDOM_DOCUMENT_PRIVATE));

		if (pdata != NULL)
		{
			/* By default the Document is unlocked */
			pdata->bLocked = FALSE;

			pdata->jsContext = BROWSER_malloc(sizeof(JSDOM_CONTEXT));
			
			if (pdata->jsContext != NULL)
			{
				memset(pdata->jsContext, 0, sizeof(JSDOM_CONTEXT));

				/* If we have successfully created a DOM context */
				if (APIDomNew(&(pdata->jsContext->context)) == OK)
				{
                    /* Increment our context wrapper reference count */
                    pdata->jsContext->refCount++;

					/* Initialise the string buffer that will be used with this context */
					pdata->jsContext->buffer = BROWSER_malloc(DOM_STRING_MAX_LENGTH + 1);

					if (pdata->jsContext->buffer != NULL)
					{
						pdata->jsContext->bufferMaxLen = DOM_STRING_MAX_LENGTH;

						/* Store all private data for this object */
						JS_SetPrivate(cx, obj, pdata);

						/* Check for a source path argument to XML data */
						if ((argc == 1) && (JSVAL_IS_STRING(argv[0])))
						{
							/* Load the data */
							if (LoadDomData(pdata->jsContext->context,
								(UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]))) == OK)
							{
								bError = FALSE;
							}
						}
						else
						{
							bError = FALSE;
						}

						if (!bError)
						{
							/* Add this object to the list of known DOM Document objects */
							if (AddJSDomDocumentObject(obj) != OK)
							{
								bError = TRUE;
							}
						}
					}
					else
					{
						Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"JSDOMDocConstruct: pdata->jsContext->buffer");
					}
				}
				else
				{
#ifdef REPORT_WARNINGS
					Browser_ReportWarning("Failed to create DOM context.\n");
#endif
				}
			}
			else
			{
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"JSDOMDocConstruct: pdata->jsContext");
			}

			/* Clean up after error */
			if (bError)
			{
				FreeJSDomDocPrivate(pdata);
			}
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"JSDOMDocConstruct: pdata");
		}

        jsbSuccess = JS_TRUE;
    }
    return jsbSuccess;
}


/*****************************************************************************
*
* Function Name : JSDOMDocFinalizer
* Description   : Finalizer for the JS DOM Document object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : 
*
*****************************************************************************/
static void JSDOMDocFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSDOM_DOCUMENT_PRIVATE *pdata = JS_GetPrivate(cx, obj);

    /* Must have private data */
    if (pdata != NULL)
    {
		/* Free all private data */
		FreeJSDomDocPrivate(pdata);
		pdata = NULL;

        /* Remove the object from the list of known JS DOM Document objects */
        if (RemoveJSDomDocumentObject(obj) != OK)
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("Failed to remove entry for JS DOM Document object\n");
#endif
        }
    }
}


/*****************************************************************************
*********************              Properties              *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSDOMGetDocProperty
* Description   : Gets a property of the DOM Document object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMGetDocProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    /* Unless we are accessing a property that does not exist this routine
       will always return JS_TRUE */
    JSBool jsbSuccess = JS_TRUE;

    JSDOM_DOCUMENT_PRIVATE *pdata = NULL;
    DOM_NODE *docElement = NULL;
    JSObject *jsDocElement = NULL;
    DOM_LOAD_STATUS loadStatus;
	ULONG	memoryUse = 0;

    /* Initialise the return value */
    *vp = JSVAL_NULL;

    /* Check for a property ID */
    if (JSVAL_IS_INT(id))
    {
        /* Get the private data */
        pdata = JS_GetPrivate(cx, obj);

        /* We must have a context */
        if (pdata != NULL)
        {
			if (pdata->jsContext != NULL)
			{
				/* Get the required property */
				switch(JSVAL_TO_INT(id))
				{
					/* Document element */
					case JSDOM_PROP_DOCELEMENT:
						if (APIDomDocumentElement(pdata->jsContext->context, &docElement) == OK)
						{
							jsDocElement = CreateJSDOMNodeObject(cx, pdata->jsContext, docElement);

							if (jsDocElement)
							{
								*vp = OBJECT_TO_JSVAL(jsDocElement);
							}
						}
						break;

					/* Ready state */
					case JSDOM_PROP_READYSTATE:
						/* Get the load status */
						if (APIDomGetLoadStatus(pdata->jsContext->context, &loadStatus) == OK)
						{
							/* Convert enum value to JS value */
							*vp = INT_TO_JSVAL((int)loadStatus);
						}
						break;

					/* Lock */
					case JSDOM_PROP_LOCK:
						*vp = BOOLEAN_TO_JSVAL(pdata->bLocked);
						break;

					case JSDOM_PROP_INTERNAL_MEM:
						if (APIDomMemoryUsage(pdata->jsContext->context, &memoryUse, NULL) == OK)
						{
							*vp = INT_TO_JSVAL((int)memoryUse);
						}
						break;

					case JSDOM_PROP_MODULE_MEM:
						if (APIDomMemoryUsage( pdata->jsContext->context, NULL, &memoryUse) == OK)
						{
							*vp = INT_TO_JSVAL((int)memoryUse);
						}
						break;

					/* Unknown property */
					default:
						jsbSuccess = JS_FALSE;
						break;
				}
			}
        }
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSDOMSetDocLock
* Description   : Sets the Document lock property
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMSetDocLock(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSDOM_DOCUMENT_PRIVATE *pdata = NULL;
	STATUS status = ERROR;
	BOOLEAN bLock;

	/* Get the private data */
	pdata = JS_GetPrivate(cx, obj);

	/* We must have a context */
	if (pdata != NULL)
	{
		if (pdata->jsContext != NULL)
		{
			bLock = (BOOLEAN)JSVAL_TO_BOOLEAN(*vp);

			if (bLock)
			{
				status = APIDomLock(pdata->jsContext->context);
			}
			else
			{
				status = APIDomUnlock(pdata->jsContext->context);
			}

			if (status == OK)
			{
				pdata->bLocked = bLock;
			}
		}
	}
    return JS_TRUE;
}


/*****************************************************************************
*********************               Methods                *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : JSDOMLoadData
* Description   : load() method of the document object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMLoadData(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
    JSDOM_DOCUMENT_PRIVATE *pdata = NULL;
    BOOLEAN bSuccess = FALSE;

    /* Check for a source path argument to XML data */
    if ((argc == 1) && (JSVAL_IS_STRING(argv[0])))
    {
        /* Get the private data for this object */
        pdata = JS_GetPrivate(cx, obj);

        /* Must have a DOM context */
        if (pdata != NULL)
        {
			if (pdata->jsContext != NULL)
			{
				/* Attempt to load the data */
				if (LoadDomData(pdata->jsContext->context,
					(UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]))) == OK)
				{
					bSuccess = TRUE;
				}
				jsbSuccess = JS_TRUE;
			}
        }
    }

    /* Always return a value */
    *rval = BOOLEAN_TO_JSVAL(bSuccess);

	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSDOMDocGetElementsByTagName
* Description   : getElementsByTagName() method of the document object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMDocGetElementsByTagName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSDOM_DOCUMENT_PRIVATE *pdata = NULL;
    DOM_NODELIST *elements = NULL;
    JSObject *jsNodelist = NULL;

    /* Initialise the return value */
    *rval = JSVAL_NULL;

    /* Check for a tag name argument */
    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        /* Get the private data for this object */
        pdata = JS_GetPrivate(cx, obj);

        if (pdata != NULL)
        {
			if (pdata->jsContext != NULL)
			{
				/* Don't check the status as elements will not be modified on failure */
				if (APIDomGetElementsByTagName(pdata->jsContext->context,
					(UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])), &elements) == OK)
				{
					/* Create a JS Nodelist object with the elements */
					jsNodelist = CreateJSDOMNodeListObject(cx, pdata->jsContext, elements);

					if (jsNodelist)
					{
						/* Return the nodelist object */
						*rval = OBJECT_TO_JSVAL(jsNodelist);
					}
				}
				jsbSuccess = JS_TRUE;
			}
        }
    }
	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSDOMGetElementByID
* Description   : getElementByID() method of the document object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSDOMGetElementByID(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
	JSDOM_DOCUMENT_PRIVATE *pdata = NULL;
    DOM_NODE *element = NULL;
    JSObject *jsNode = NULL;

    /* Initialise the return value */
    *rval = JSVAL_NULL;

    /* Check for a single ID argument */
    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        /* Get the private data for this object */
        pdata = JS_GetPrivate(cx, obj);

        if (pdata != NULL)
        {
			if (pdata->jsContext != NULL)
			{
				/* Request the element */
				if (APIDomGetElementByID(pdata->jsContext->context,
					(UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])), &element) == OK)
				{
					/* Create a JS Node object with the element */
					jsNode = CreateJSDOMNodeObject(cx, pdata->jsContext, element);

					if (jsNode)
					{
						/* Return the node object */
						*rval = OBJECT_TO_JSVAL(jsNode);
					}
					else
					{
						*rval = JSVAL_NULL;
					}
				}
			}
            jsbSuccess = JS_TRUE;
        }
    }
    return jsbSuccess;
}


/*****************************************************************************
*********************           Utility functions          *******************
*****************************************************************************/

/*****************************************************************************
*
* Function Name : LoadDomData
* Description   : Loads bDOM data located at a given URI
*
* Parameters    : context    - DOM context to use for load
*                 szDataPage - URI of data to load
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS LoadDomData(DOM_CONTEXT *context, UBYTE *szDataPath)
{
    STATUS status = ERROR;
    UBYTE szFullPath[MAX_HREF + 1] = {0};
    FRAME *frame = GetCurrentJSFrame();

    /* Must have a path to the data to be loaded and a current frame */
    if ((szDataPath != NULL) && (frame != NULL))
    {
        if (*szDataPath != '\0')
        {
            /* Determine full path to data file */
            ResolveURL(frame, szDataPath, szFullPath);

            /* Load the data */
            if ((status = APIDomLoad(context, szFullPath)) != OK)
            {
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("Failed to load bDOM data, %s\n", szFullPath);
#endif
            }
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name : AddJSDomDocumentObject
* Description   : Adds a given DOM document to the JS DOM Document object list
*
* Parameters    : obj - JS DOM Document object
* Changes       : f_documentObjectList
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS AddJSDomDocumentObject(JSObject *obj)
{
    STATUS status = ERROR;
    JSDOM_DOC_OBJECT_LIST *entry = NULL;

    if (obj != NULL)
    {
        entry = BROWSER_malloc(sizeof(JSDOM_DOC_OBJECT_LIST));

        if (entry != NULL)
        {
            memset(entry, 0, sizeof(JSDOM_DOC_OBJECT_LIST));
            entry->object = obj;

            if (f_documentObjectList != NULL)
            {
                entry->next = f_documentObjectList;
                f_documentObjectList = entry;
            }
            else
            {
                f_documentObjectList = entry;
            }
            status = OK;
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"AddJSDOMDocumentObject: entry");
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name : RemoveJSDomDocumentObject
* Description   : Removes a JS DOM Document object entry from the JS DOM
*                 Document object list
*
* Parameters    : obj - object to identify the entry to be removed
* Changes       : f_documentObjectList
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS RemoveJSDomDocumentObject(JSObject *obj)
{
    STATUS status = ERROR;
    JSDOM_DOC_OBJECT_LIST *lastPtr = NULL;
    JSDOM_DOC_OBJECT_LIST *currentPtr = f_documentObjectList;

    if (obj != NULL)
    {
        while (currentPtr != NULL)
        {
            /* If we have found the entry to remove */
            if (currentPtr->object == obj)
            {
                if (lastPtr != NULL)
                {
                    lastPtr->next = currentPtr->next;
                }
                else
                {
                    f_documentObjectList = currentPtr->next;
                }
                BROWSER_free(currentPtr);
                currentPtr = NULL;

                status = OK;
                break;
            }
            lastPtr = currentPtr;
            currentPtr = currentPtr->next;
        }
    }

    return status;
}

/*****************************************************************************
*
* Function Name : GetJSDomDocumentObject
* Description   : Gets the JS DOM Document object that corresponds to a given
*                 DOM context by searching the JS DOM Document object list
*
* Parameters    : context - DOM context
*                 obj     - Pointer to a JS object for returning the doc obj
* Changes       : f_documentObjectList
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS GetJSDomDocumentObject(DOM_CONTEXT *context, JSObject **obj)
{
    STATUS status = ERROR;
    JSDOM_DOC_OBJECT_LIST *tmpPtr = f_documentObjectList;
	JSDOM_DOCUMENT_PRIVATE *pdata = NULL;

    if ((context != NULL) && (obj != NULL))
    {
        /* Search the list of document objects for a matching entry */
        while (tmpPtr != NULL)
        {
            if (tmpPtr->object != NULL)
            {
                pdata = JS_GetPrivate(g_JavascriptContext, tmpPtr->object);

				if (pdata != NULL)
				{
					if (pdata->jsContext != NULL)
					{
						if (pdata->jsContext->context == context)
						{
							*obj = tmpPtr->object;
							status = OK;
							break;
						}
					}
				}
            }
            tmpPtr = tmpPtr->next;
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name : InvokeDomEventHandler
* Description   : Invokes an event handler for a JS DOM Document object
*                 associated with a particular DOM context
*
* Parameters    : context       - DOM context
*                 szHandlerName - Event handler name (as property of object)
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS InvokeDomEventHandler(DOM_CONTEXT *context, UBYTE *szHandlerName)
{
    STATUS status = ERROR;
    FRAME *frame = GetCurrentFrame();
    JSObject *document = NULL;
    JSBool jsbSuccess = JS_FALSE;
    jsval handler = 0, rval = 0;    

    if ((context != NULL) && (szHandlerName != NULL))
    {
        if (*szHandlerName != '\0')
        {
            /* If there is an active JS DOM Document object associated with this context */
            if (GetJSDomDocumentObject(context, &document) == OK)
            {
                /* Attempt to get the event handler property of the document object */
                jsbSuccess = JS_GetProperty(g_JavascriptContext, document, (char *)szHandlerName, &handler);

                /* If we have retrieved the handler property and it is a
                   JS function then invoke it */
                if ((jsbSuccess == JS_TRUE) && JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
                {
                    CallJSFunctionValue(frame, g_JavascriptContext, document, handler, 0, NULL, &rval);
                }
            }
            status = OK;
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name : HandleJSDomDataReadyEvent
* Description   : Handles the EV_DOM_DATA_READY event for a given DOM context
*
* Parameters    : context - DOM context
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS HandleJSDomDataReadyEvent(DOM_CONTEXT *context)
{
    STATUS status = ERROR;

    if (context != NULL)
    {
        status = InvokeDomEventHandler(context, (UBYTE *)"ondataready");
    }
    return status;
}

/*****************************************************************************
*
* Function Name : HandleJSDomDataNotFoundEvent
* Description   : Handles the EV_DOM_DATA_NOT_FOUND event for a given DOM
*                 context
* Parameters    : context - DOM context
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS HandleJSDomDataNotFoundEvent(DOM_CONTEXT *context)
{
    STATUS status = ERROR;

    if (context != NULL)
    {
        status = InvokeDomEventHandler(context, (UBYTE *)"ondatanotfound");
    }
    return status;
}

/*****************************************************************************
*
* Function Name : HandleJSDomContentChangedEvent
* Description   : Handles the EV_DOM_CONTENT_CHANGED event for a given DOM
*                 context
*
* Parameters    : context - DOM context
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS HandleJSDomContentChangedEvent(DOM_CONTEXT *context)
{
    STATUS status = ERROR;

    if (context != NULL)
    {
        status = InvokeDomEventHandler(context, (UBYTE *)"oncontentchange");
    }
    return status;
}

/*****************************************************************************
*
* Function Name : HandleJSDomDocumentChangedEvent
* Description   : Handles the EV_DOM_DOCUMENT_CHANGED event for a given DOM
*                 context
*
* Parameters    : context - DOM context
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS HandleJSDomDocumentChangedEvent(DOM_CONTEXT *context)
{
    STATUS status = ERROR;

    if (context != NULL)
    {
        status = InvokeDomEventHandler(context, (UBYTE *)"ondocumentchange");
    }
    return status;
}

/*****************************************************************************
*
* Function Name : HandleJSDomOutOfMemoryEvent
* Description   : Handles the EV_DOM_OUT_OF_MEMORY event for a given DOM
*                 context
*
* Parameters    : context - DOM context
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS HandleJSDomOutOfMemoryEvent(DOM_CONTEXT *context)
{
    STATUS status = ERROR;

    if (context != NULL)
    {
        status = InvokeDomEventHandler(context, (UBYTE *)"onmemoryfailure");
    }
    return status;
}

/*****************************************************************************
*
* Function Name : FreeJSDomDocPrivate
* Description   : Frees private data
*
* Parameters    : JSDOM_DOCUMENT_PRIVATE *
* Changes       :
* Returns       : 
*
*****************************************************************************/
static void FreeJSDomDocPrivate(JSDOM_DOCUMENT_PRIVATE *pdata)
{
	if (pdata != NULL)
	{
		/* If we have a context wrapper */
		if (pdata->jsContext != NULL)
		{
            /* Free our context wrapper structure */
            FreeJSDomContextWrapper(pdata->jsContext);
		}

        /* Free the private data structure */
        BROWSER_free(pdata);
        pdata = NULL;
	}
}

/*****************************************************************************
*
* Function Name : FreeJSDomContextWrapper
* Description   : Decrements the reference count of a given JS DOM context
*                 wrapper. When the reference count hits zero the underlying
*                 DOM context is unloaded and the memory allocated to the
*                 context wrapper is freed.
*
* Parameters    : JSDOM_CONTEXT *
* Changes       :
* Returns       : 
*
*****************************************************************************/
void FreeJSDomContextWrapper(JSDOM_CONTEXT *wrapper)
{
    STATUS status;

    if (wrapper != NULL)
    {
        /* Decrement the reference count */
        wrapper->refCount--;

        /* If no other DOM objects are referencing this wrapper */
        if (wrapper->refCount == 0)
        {
            if (wrapper->context != NULL)
            {
                /* Unload the DOM context */
                status = APIDomUnload(wrapper->context);

                if (status != OK)
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("Failed to unload DOM context\n");
#endif
                }
            }

            /* Free the string buffer */
            if (wrapper->buffer != NULL)
            {
                BROWSER_free(wrapper->buffer);
            }

            /* Free the wrapper structure */
            BROWSER_free(wrapper);
        }
    }
}

#else /* JSDOM_SUPPORTED */

/* Keep the build machine happy */
int jsddoc_dummy = 0;

#endif /* JSDOM_SUPPORTED */
