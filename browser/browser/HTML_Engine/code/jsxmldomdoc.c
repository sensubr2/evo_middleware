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
*  Project Name		:  NDS Browser
*  Task/Module Name	:  Javascript Application Manager
*  File Name            	:  jsxmldomdoc.c
*  Author				:  Vinay M
*  Description			:  This module implements the Javascript XML DOM NODE object.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/


#include "brow_cfg.h"

#ifdef FEATURE_XMLDOM_PARSER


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
#include "page.h"

#include "contobj.h"
#include "ixml.h"
#include "api_xmldom.h"
#include "jsxmldom.h"



/* JS XML DOM Document object list */
typedef struct jsxmldom_doc_object_list
{
	JSObject *object;
	struct jsxmldom_doc_object_list *next;
} JSXMLDOM_DOC_OBJECT_LIST;


/* List of all active JS XML DOM Document objects */
static JSXMLDOM_DOC_OBJECT_LIST *f_documentObjectList = NULL;
static JSObject *f_jsXMLDOM = NULL;

#ifdef ENABLE_LP64_SUPPORT
STATUS XMLDOM_FileAcquired( CONTENT_OBJ *obj);
STATUS XMLDOM_FileNotAcquired( CONTENT_OBJ *obj);
#endif
static JSBool  JSXMLDOMDocConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void      JSXMLDOMDocFinalizer(JSContext *cx, JSObject *obj);
static JSBool  JSXMLDOMGetDocProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool  JSXMLDOMSetDocProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval);
static JSBool  JSXMLDOMDocGetElementsByTagName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool  JSXMLDOMLoadFile(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool  JSXMLDOMLoadStatus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static STATUS AddJSXMLDomDocumentObjectToList(JSObject *obj);
static STATUS RemoveJSXMLDomDocumentObjectFromList(JSObject *obj);
static JSXMLDOM_PRIVATE *FindObjectByContentObjFromList( CONTENT_OBJ *obj );

static JSBool JSXMLDOMDocGetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);

/* Properties */
enum JSXMLDOMDocTinyId
{
	JSXMLDOM_PROP_DOCELEMENT   = -1,
	JSXMLDOM_PROP_INTERNAL_MEM = -2,
	JSXMLDOM_PROP_LOAD_STATUS = -3
 };

/* Static properties */
enum JSXMLDOMDocStaticPropTinyId
{
	JSXMLDOMDOC_STATIC_ACQUIRED       					= -1,
	JSXMLDOMDOC_STATIC_NOT_ACQUIRED       			= -2,
	JSXMLDOMDOC_STATIC_LOADING_FAILED       			= -3
};

static JSPropertySpec f_jsXMLDOMDocProps[] =
{
	{"documentElement",	JSXMLDOM_PROP_DOCELEMENT,   JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetDocProperty, NULL},
	{"internalMemoryUsage", JSXMLDOM_PROP_INTERNAL_MEM, JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMGetDocProperty, NULL},
	{"loadStatus", JSXMLDOM_PROP_LOAD_STATUS, JSPROP_PERMANENT, NULL, JSXMLDOMSetDocProperty},
	{0}
};

/* Static properties */
static JSPropertySpec f_jsXMLDOMDocStaticProperties[] = {
    {"FILE_ACQUIRED",        	JSXMLDOMDOC_STATIC_ACQUIRED,	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMDocGetStaticProperty, NULL},
    {"FILE_NOT_ACQUIRED",	JSXMLDOMDOC_STATIC_NOT_ACQUIRED,	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMDocGetStaticProperty, NULL},
    {"FILE_LOADING_FAILED",       		JSXMLDOMDOC_STATIC_LOADING_FAILED,         	JSPROP_PERMANENT | JSPROP_READONLY, JSXMLDOMDocGetStaticProperty, NULL},
    {0}
};

/* Methods */
static JSFunctionSpec f_jsXMLDOMDocMethods[] =
{
	{"getElementsByTagName", JSXMLDOMDocGetElementsByTagName, 1, 0, 0},
	{"loadFile", JSXMLDOMLoadFile, 1, 0, 0},
	{"isLoaded", JSXMLDOMLoadStatus, 0, 0, 0},
	{0}
};

/* Class */
static JSClass f_jsXMLDOMDocClass =
{
	"XmlDomDocument",
	JSCLASS_HAS_PRIVATE,
	JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
	JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSXMLDOMDocFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/*****************************************************************************
*
* Function Name : InitJSXMLDOMDocClass
* Description   : Initialises the JS DOM Document class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSXMLDOMDocClass(JSContext *cx, JSObject *obj)
{
	f_jsXMLDOM = JS_InitClass(cx,
	                    obj, /* Object to create under within heirarchy */
	                    NULL,
	                    &f_jsXMLDOMDocClass,
	                    JSXMLDOMDocConstruct, /* Constructor */
	                    1,
	                    f_jsXMLDOMDocProps,
	                    f_jsXMLDOMDocMethods,
	                    f_jsXMLDOMDocStaticProperties,
	                    NULL);
	return f_jsXMLDOM;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMDocConstruct...constructor that is called with directly created by application...
* Description   : Constructor for the JS XML DOM Document object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMDocConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_PRIVATE *pdata = NULL;

	/* If this object is a member of the JS DOM Document class */
	if (JS_InstanceOf(cx, obj, &f_jsXMLDOMDocClass, argv) && (argc <= 1))
	{
		pdata = BROWSER_malloc(sizeof(JSXMLDOM_PRIVATE));
		if (pdata!= NULL)
		{
			memset(pdata, 0, sizeof(JSXMLDOM_PRIVATE));
			pdata->jsxmldomcntx = BROWSER_malloc(sizeof (JSXMLDomContext));

			if(pdata->jsxmldomcntx != NULL)
			{
				memset(pdata->jsxmldomcntx, 0, sizeof(JSXMLDomContext));
	                	pdata->jsxmldomcntx->docRefCount++;

				/* Store all private data for this object */
				JS_SetPrivate(cx, obj, pdata);
				if (AddJSXMLDomDocumentObjectToList(obj) != OK)
				{
					Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"JSXMLDOMDocConstruct: failed to add document object to list");
				}

			}
			else
			{
			    BROWSER_free(pdata);
				Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"JSXMLDOMDocConstruct: pdata->jsxmldomcntx");
			}

		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"JSXMLDOMDocConstruct: pdata");
		}

	    	jsbSuccess = JS_TRUE;
	}
	return jsbSuccess;
}


static STATUS XMLDOM_loaddata( JSXMLDOM_PRIVATE *pdata,UBYTE * data )
{
	JSBool jsbSuccess = JS_FALSE;
	STATUS status = ERROR;
	/* Must have a XML DOM context */
	if ((pdata != NULL)&&(data != NULL)&&(*data != '\0'))
	{
		if (pdata->jsxmldomcntx != NULL)
		{
			/* Load the data */
			status = APIXMLDomLoadData(&(pdata->jsxmldomcntx->docRef), data);
			if (status != OK)
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("XMLDOM_loaddata-> Failed to load XML DOM data.. \n");
#endif
			}
			else
			{
				jsbSuccess = JS_TRUE;
			}
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("XMLDOM_loaddata-> doc/context Invalid.. \n");
#endif
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("XMLDOM_loaddata-> pdata is NULL.. \n");
#endif

	}
	return jsbSuccess;
}



static STATUS InvokeXmlDomHandler(JSXMLDOM_PRIVATE *jxmldom,FILE_ACQUIRE_STATUS f_status)
{
	JSBool jsbJSReturn = JS_FALSE;
    	jsval Onloadhandler = 0;
    	jsval argv[1] = {0};
    	jsval retVal = 0;
	STATUS status = OK;

	if (jxmldom->onloadobj != NULL)
	{
		jsbJSReturn = JS_GetProperty(g_JavascriptContext,
		jxmldom->onloadobj,
		"loadStatus",
		&Onloadhandler);

		if (JS_TRUE == jsbJSReturn)
		{
			/* If this property is a JS function */
			if (JSVAL_IS_FUNCTION(g_JavascriptContext, Onloadhandler))
			{
				argv[0]  = INT_TO_JSVAL((jsval)f_status);
				/* Invoke the handler */
				CallJSFunctionValue(jxmldom->onloadFrame,
				g_JavascriptContext,
				jxmldom->onloadobj,
				Onloadhandler,
				1,
				argv,
				&retVal);
			}
			else
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("InvokeXmlDomHandler:  property not a JS function");
#endif
				status = NOT_OK;
			}
		}
		else
		{
			Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"InvokeXmlDomHandler:  JS_GetProperty failed");
			status = NOT_OK;
		}
	}
#ifdef REPORT_WARNINGS
	else
	{
		Browser_ReportWarning("InvokeXmlDomHandler: no OnLoad callback registered by application\n");
	}
#endif
	return status;
}


/*****************************************************************************
*
* Function Name 	: XMLDOM_FileAcquired
* Description   	: handler method that gets called when file acquired
*
* Parameters    	: CONTENT_OBJ *
* Changes       	:
* Returns       		: OK if successful, NOT_OK otherwise
*
*****************************************************************************/

STATUS XMLDOM_FileAcquired(CONTENT_OBJ *obj)
{
	JSXMLDOM_PRIVATE *jxmldom = NULL;
	STATUS ret = JS_FALSE;
	UBYTE *temp_data = NULL;
    	STATUS returnval = OK;

	jxmldom = FindObjectByContentObjFromList(obj);

	if((obj!=NULL)&&(obj->data != NULL))
	{
		if(jxmldom != NULL)
		{
			jxmldom->XML_load_status = JS_TRUE;
			temp_data = BROWSER_malloc((size_t)obj->size + 2);
			memcpy(temp_data, obj->data_ptr,(size_t) obj->size);
			temp_data[obj->size] = '\0';
			temp_data[obj->size + 1] = '\0';

			ret = XMLDOM_loaddata(jxmldom,temp_data);
			if(ret == JS_TRUE)
			{
				jxmldom->content_obj = NULL;
				BROWSER_free(temp_data);
				returnval = InvokeXmlDomHandler(jxmldom,FILE_ACQUIRED);
			}
			else
			{
				InvokeXmlDomHandler(jxmldom,FILE_LOADING_FAILED);
				BROWSER_free(temp_data);
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("XMLDOM_FileAcquired: Data acquired, but failed to load data into IXML objects\n");
#endif
				returnval = NOT_OK;
			}

			FreeContentObject(obj);
		}
		else
		{
			FreeContentObject( obj );
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("XMLDOM_FileAcquired: Content Object related information is invalid \n");
#endif
	}

	return returnval;
}

/*****************************************************************************
*
* Function Name 	: XMLDOM_FileNotAcquired...
* Description   	: handler method that gets called when file not acquired
*
* Parameters    	: CONTENT_OBJ *
* Changes       	:
* Returns       		: OK if successful, NOT_OK otherwise
*
*****************************************************************************/
STATUS XMLDOM_FileNotAcquired(CONTENT_OBJ *obj)
{
	JSXMLDOM_PRIVATE *jxmldom = NULL;
    	STATUS returnval = OK;

	jxmldom = FindObjectByContentObjFromList(obj);

	if(obj!=NULL)
	{
		if(jxmldom != NULL)
		{
			jxmldom->XML_load_status = JS_FALSE;
			FreeContentObject(obj);
			jxmldom->content_obj = NULL;
			returnval = InvokeXmlDomHandler(jxmldom,FILE_NOT_ACQUIRED);
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("XMLDOM_FileNotAcquired: Content Object is NULL \n");
#endif
	}

	return returnval;
}


/*****************************************************************************
*
* Function Name : FindObjectByContentObjFromList
* Description   : Searches a given XML DOM document from the JS XML DOM Document object list
*
* Parameters    : obj - JS DOM Document object
* Changes       : f_documentObjectList
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static JSXMLDOM_PRIVATE *FindObjectByContentObjFromList( CONTENT_OBJ *obj )
{
	JSXMLDOM_DOC_OBJECT_LIST *jxmldom = f_documentObjectList;
	JSXMLDOM_PRIVATE* pdata = NULL;
	while ( jxmldom )
	{
		pdata = JS_GetPrivate(g_JavascriptContext, jxmldom->object);
		if (pdata->content_obj == obj) return pdata;
		jxmldom = (JSXMLDOM_DOC_OBJECT_LIST *)jxmldom->next;
	}
	return NULL;
}


/*****************************************************************************
*
* Function Name : AddJSXMLDomDocumentObjectToList
* Description   : Adds a given XML DOM document to the JS XML DOM Document object list
*
* Parameters    : obj - JS DOM Document object
* Changes       : f_documentObjectList
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/

static STATUS AddJSXMLDomDocumentObjectToList(JSObject *obj)
{
	STATUS status = ERROR;
	JSXMLDOM_DOC_OBJECT_LIST *entry = NULL;

	if (obj != NULL)
	{
		entry = BROWSER_malloc(sizeof(JSXMLDOM_DOC_OBJECT_LIST));

		if (entry != NULL)
		{
			memset(entry, 0, sizeof(JSXMLDOM_DOC_OBJECT_LIST));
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
* Function Name : RemoveJSXMLDomDocumentObjectFromList
* Description   : Removes a JS XML DOM Document object entry from the JS DOM
*                 Document object list
*
* Parameters    : obj - object to identify the entry to be removed
* Changes       : f_documentObjectList
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
static STATUS RemoveJSXMLDomDocumentObjectFromList(JSObject *obj)
{
	STATUS status = ERROR;
	JSXMLDOM_DOC_OBJECT_LIST *lastPtr = NULL;
	JSXMLDOM_DOC_OBJECT_LIST *currentPtr = f_documentObjectList;

	if (obj != NULL)
	{
		while (currentPtr != NULL)
		{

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
*********************              Properties              *******************
*****************************************************************************/

/*****************************************************************************
* Function Name : JSXMLDOMSetDocProperty
* Description   : Sets the properties of the document class...
* Parameters    : JSContext *cx, JSObject *obj, jsval id, jsval *rval
* Returns       : JS_TRUE if successful, JS_FALSE if invalid property is passed...
*****************************************************************************/
static JSBool JSXMLDOMSetDocProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval)
{
	JSBool jsbRetVal = JS_TRUE;
	jsint slot = 0;
	JSXMLDOM_PRIVATE *pdata = NULL;

#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSXMLDOMSetDocProperty\n");
#endif

	if(NULL == (pdata = JS_GetPrivate(cx, obj)))
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSXMLDOMSetDocProperty: no XMLDOMDoc private data");
#endif
		jsbRetVal = JS_FALSE;
	}
	else
	{
		if (JSVAL_IS_INT(id))
		{
			slot = JSVAL_TO_INT(id);
			switch(slot)
			{
				case JSXMLDOM_PROP_LOAD_STATUS:
				if (JSVAL_IS_FUNCTION(g_JavascriptContext, *rval))
				{
					pdata->onloadobj	=	obj;
					pdata->onloadFrame  = GetCurrentFrame();
				}
				else
				{
#ifdef REPORT_WARNINGS
				    	Browser_ReportWarning("JSXMLDOMSetDocProperty:  JS value is not a function");
#endif
				}

				break;

				default:
#ifdef REPORT_WARNINGS
					Browser_ReportWarning("JSXMLDOMSetDocProperty:  invalid tiny id");
#endif
					jsbRetVal = JS_FALSE;
				break;
			}
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSXMLDOMSetDocProperty:  JS value is not an int");
#endif
			jsbRetVal = JS_FALSE;
		}
	}
	return jsbRetVal;
}


/*****************************************************************************
*
* Function Name : JSXMLDOMGetDocProperty
* Description   : Gets a property of the DOM Document object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMGetDocProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	/* Unless we are accessing a property that does not exist this routine
	will always return JS_TRUE */
	JSBool jsbSuccess = JS_TRUE;

	JSXMLDOM_PRIVATE *pdata = NULL;
	IXML_Node *docElement = NULL;
	JSObject *jsDocElement = NULL;
	ULONG	memoryUse = 0;

	*vp = JSVAL_NULL;

	if (JSVAL_IS_INT(id))
	{
		pdata = JS_GetPrivate(cx, obj);
		if (pdata != NULL)
		{
			if ((pdata->jsxmldomcntx != NULL) && (pdata->jsxmldomcntx->docRef!= NULL))
			{
				switch(JSVAL_TO_INT(id))
				{
					/* Document element */
					case JSXMLDOM_PROP_DOCELEMENT:
					if (APIXMLDomDocumentElement( pdata->jsxmldomcntx->docRef, &docElement ) == OK)
					{

						jsDocElement = CreateJSXMLDOMNodeObject(cx, pdata->jsxmldomcntx, docElement);
						if (jsDocElement)
						{
							*vp = OBJECT_TO_JSVAL(jsDocElement);
						}
					}
					else
					{
#ifdef REPORT_WARNINGS
						Browser_ReportWarning("JSXMLDOMGetDocProperty-> Failed to get document element...");
#endif
					}
					break;

					case JSXMLDOM_PROP_INTERNAL_MEM:
					if (APIXMLDomMemoryUsage(pdata->jsxmldomcntx->docRef,&memoryUse) == OK)
					{
						*vp = INT_TO_JSVAL((int)memoryUse);
					}
					else
					{
#ifdef REPORT_WARNINGS
						Browser_ReportWarning("JSXMLDOMGetDocProperty-> Failed to get internal memory usage...");
#endif
					}
					break;

					default:
						jsbSuccess = JS_FALSE;
					break;

				}
			}
			else
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("JSXMLDOMGetDocProperty-> Document context/Document reference  NULL, cannot retrieve the property...");
#endif
			}
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSXMLDOMGetDocProperty-> private data is NULL...");
#endif
		}
	}

	return jsbSuccess;
}


/*****************************************************************************
*
* Function Name :   JSXMLDOMDocGetStaticProperty
* Description   :   Called when the application wants to read the static variable of XML DOM object.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                 IN:  obj - Pointer to JavaScript ApplicationManager object
*                 IN:  id  - id of the property to be set
*                 OUT: vp  - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSXMLDOMDocGetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint slot;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSXMLDOMDocGetStaticProperty \n");
#endif

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            case JSXMLDOMDOC_STATIC_ACQUIRED:
                *vp = INT_TO_JSVAL(FILE_ACQUIRED);
                break;

            case JSXMLDOMDOC_STATIC_NOT_ACQUIRED:
                *vp = INT_TO_JSVAL(FILE_NOT_ACQUIRED);
                break;

            case JSXMLDOMDOC_STATIC_LOADING_FAILED:
                *vp = INT_TO_JSVAL(FILE_LOADING_FAILED);
                break;

            default:
                *vp = JSVAL_VOID;
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSXMLDOMDocGetStaticProperty: invalid static property");
#endif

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
*********************               Methods                *******************
*****************************************************************************/


/*****************************************************************************
*
* Function Name : JSXMLDOMLoadStatus
* Description   : JSXMLDOMLoadStatus() method of the document object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMLoadStatus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool ret = JS_TRUE;
	JSXMLDOM_PRIVATE *pdata = JS_GetPrivate(cx, obj);
	*rval = JSVAL_NULL;
	if(pdata != NULL)
	{
		*rval = INT_TO_JSVAL((int)pdata->XML_load_status);
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSXMLDOMLoadStatus-> private data is NULL..");
#endif
	}
	return ret;
}

/*****************************************************************************
*
* Function Name : JSXMLDOMLoadFile
* Description   : JSXMLDOMLoadFile() method of the document object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMLoadFile(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSString *str;
	JSBool ret = JS_FALSE;
	UBYTE newURL[MAX_HREF + 1] = {0};
	FRAME *frame;
	JSXMLDOM_PRIVATE *pdata = JS_GetPrivate(cx, obj);
	*rval = JSVAL_NULL;
	if((argc == 1)   &&  JSVAL_IS_STRING(argv[0])&&(pdata != NULL))
	{
		str = JS_ValueToString(cx, argv[0]);
		if(str)
		{
			frame = GetCurrentFrame();
			if(frame)
			{
				ResolveURL(frame, (UBYTE *)JS_GetStringBytes(str), newURL);
				if(((newURL[strlen((const char *)newURL) - 1] == 'l')||(newURL[strlen((const char *)newURL) - 1] == 'L'))
					&&((newURL[strlen((const char *)newURL) - 2] == 'm')||(newURL[strlen((const char *)newURL) - 2] == 'M'))
					&&((newURL[strlen((const char *)newURL) - 3] == 'x')||(newURL[strlen((const char *)newURL) - 3] == 'X')))
				{
					ret = JS_TRUE;
					pdata->content_obj = RequestContentObject(newURL, CT_XML_DATA_FILE );
				}
				else
				{
#ifdef REPORT_WARNINGS
					Browser_ReportWarning("JSXMLDOMLoadFile-> URL is NULL \n");
#endif
				}
			}
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSXMLDOMLoadFile-> Failed to convert string to JSVAL \n");
#endif
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSXMLDOMLoadFile-> Invalid arguments passed or private data is NULL\n");
#endif
	}

	return ret;
}


/*****************************************************************************
*
* Function Name : JSXMLDOMDocGetElementsByTagName
* Description   : JSXMLDOMDocGetElementsByTagName() method of the document object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSXMLDOMDocGetElementsByTagName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSXMLDOM_PRIVATE *pdata = NULL;
	IXML_NodeList *elements = NULL;
	JSObject *jsNodelist = NULL;

	*rval = JSVAL_NULL;
	if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
	{
		/* Get the private data for this object */
		pdata = JS_GetPrivate(cx, obj);

		if (pdata != NULL)
		{
			if(pdata->jsxmldomcntx != NULL)
			{

				if (APIXMLDomGetElementByTagName( pdata->jsxmldomcntx->docRef,
				(UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0])), &elements ) == OK)
				{
					/* Create a JS Nodelist object with the elements */
					jsNodelist = CreateJSXMLDOMNodeListObject(cx, pdata->jsxmldomcntx, elements);
					if (jsNodelist != NULL)
					{
						/* Return the nodelist object */
						*rval = OBJECT_TO_JSVAL(jsNodelist);
					}
				}

				jsbSuccess = JS_TRUE;
			}
			else
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("JSXMLDOMDocGetElementsByTagName-> jsxmldomcntx  is NULL  \n");
#endif
			}
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSXMLDOMDocGetElementsByTagName-> private data is NULL \n");
#endif
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSXMLDOMDocGetElementsByTagName-> Invalid arguments passed \n");
#endif
	}
	return jsbSuccess;
}


/*****************************************************************************
*
* Function Name : FreeJSXMLDomContextWrapper
* Description   : Decrements the reference count of a given JS DOM context
*                 wrapper. When the reference count hits zero the underlying
*                 DOM context is unloaded and the memory allocated to the
*                 context wrapper is freed.
*
* Parameters    : JSXMLDOM_PRIVATE *
* Changes       :
* Returns       :
*
*****************************************************************************/
 STATUS FreeJSXMLDomContextWrapper(JSXMLDomContext **wrapper)
{
	STATUS status = NOT_OK;
	if ((wrapper != NULL)&&(*wrapper != NULL))
	{
		(*wrapper)->docRefCount--;
		status = OK;
		if ((*wrapper)->docRefCount == 0)
		{
			/* Unload the DOM context */
			status = APIXMLDomUnLoadData((*wrapper)->docRef);
			if (status != OK)
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("FreeJSXMLDomContextWrapper-> Failed to unload DOM context\n");
#endif
			}

			BROWSER_free(*wrapper);
			*wrapper = NULL;
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("FreeJSXMLDomContextWrapper-> Wrapper is NULL \n");
#endif
	}

	return status;
}


/*****************************************************************************
*
* Function Name : JSXMLDOMDocFinalizer
* Description   : Finalizer for the JS DOM Document object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSXMLDOMDocFinalizer(JSContext *cx, JSObject *obj)
{
	STATUS status = OK;
	JSXMLDOM_PRIVATE *pdata = JS_GetPrivate(cx, obj);
	if (pdata != NULL)
	{
		status = FreeJSXMLDomContextWrapper(&(pdata->jsxmldomcntx));

 		if(pdata != NULL)
		{
			BROWSER_free(pdata);
			pdata = NULL;
		}
		if (RemoveJSXMLDomDocumentObjectFromList(obj) != OK)
		{
#ifdef REPORT_WARNINGS
		 	Browser_ReportWarning("JSXMLDOMDocFinalizer-> Failed to remove entry for JS DOM Document object\n");
#endif
		}
	}

}

#else /* FEATURE_XMLDOM_PARSER */

/* Keep the build machine happy */
int jsddoc_dummy = 0;

#endif /* FEATURE_XMLDOM_PARSER */

