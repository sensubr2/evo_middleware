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
*  Project Name			:  NDS Browser
*  Task/Module Name		:  Javascript Application Start Config
*  File Name				:  jsAppStrtConfig.c
*  Author               		:  Vinay Majety
*
*  Description          		:  This module implements the Javascript Application Start
*                               		   config object.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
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

#include "jsappstrtconfig.h"

static JSObject *f_jsAppStrtconfig = NULL;


static JSBool JSAppStrtConfigConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void    JSAppStrtConfigFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSAppStrtConfig_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSAppStrtConfig_GetUrl(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSAppStrtConfig_GetAppName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSAppStrtConfig_GetEngineType(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSAppStrtConfig_GetApplicationType(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSAppStrtConfig_SetURL(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,jsval *rval);
static JSBool JSAppStrtConfig_SetAppName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,jsval *rval);
static JSBool JSAppStrtConfig_SetEngineType(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,jsval *rval);
static JSBool JSAppStrtConfig_SetApplicationType(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,jsval *rval);

enum JSAppStrtConfigStaticTinyId
{
	JSAPPSTRTCONFIG_LEGACY_ENGINE 				= -1,
	JSAPPSTRTCONFIG_ADVANCED_ENGINE			= -2,
	JSAPPSTRTCONFIG_APPLICATION_TYPE_UNKNOWN	= -3,
	JSAPPSTRTCONFIG_APPLICATION_TYPE_HTML		= -4,
	JSAPPSTRTCONFIG_APPLICATION_TYPE_JAVA		= -5
};


/* Static properties */
static JSPropertySpec f_jsAppStrtConfigStaticProperties[] = {
    {"LEGACY_ENGINE",            		JSAPPSTRTCONFIG_LEGACY_ENGINE,         	 	JSPROP_PERMANENT | JSPROP_READONLY, JSAppStrtConfig_GetStaticProperty, NULL},
    {"ADVANCED_ENGINE",       		JSAPPSTRTCONFIG_ADVANCED_ENGINE,         		JSPROP_PERMANENT | JSPROP_READONLY, JSAppStrtConfig_GetStaticProperty, NULL},
    {"APPLICATION_TYPE_UNKNOWN",        	JSAPPSTRTCONFIG_APPLICATION_TYPE_UNKNOWN,       	JSPROP_PERMANENT | JSPROP_READONLY, JSAppStrtConfig_GetStaticProperty, NULL},
    {"APPLICATION_TYPE_HTML",        	JSAPPSTRTCONFIG_APPLICATION_TYPE_HTML,       	JSPROP_PERMANENT | JSPROP_READONLY, JSAppStrtConfig_GetStaticProperty, NULL},
    {"APPLICATION_TYPE_JAVA",       	JSAPPSTRTCONFIG_APPLICATION_TYPE_JAVA,        	JSPROP_PERMANENT | JSPROP_READONLY, JSAppStrtConfig_GetStaticProperty, NULL},
    {0}
};


static JSClass f_jsAppStrtConfigClass = {
    "AppStartConfig",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSAppStrtConfigFinalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};



/* Instance methods */
static JSFunctionSpec f_jsAppStrtConfigMethods[] = {
    {"getURL",   			JSAppStrtConfig_GetUrl,0, 0, 0},
    {"getAppName",   		JSAppStrtConfig_GetAppName,0, 0, 0},
    {"getEngineType",   		JSAppStrtConfig_GetEngineType,0, 0, 0},
    {"getApplicationType",   	JSAppStrtConfig_GetApplicationType,0, 0, 0},
    {"setURL",   			JSAppStrtConfig_SetURL,1, 0, 0},
    {"setAppName",   		JSAppStrtConfig_SetAppName,1, 0, 0},
    {"setEngineType",   		JSAppStrtConfig_SetEngineType,1, 0, 0},
    {"setApplicationType",   	JSAppStrtConfig_SetApplicationType,1, 0, 0},
    {0}
};

JSObject *InitAppStrtConfigClass(JSContext *cx, JSObject *obj)
{
    f_jsAppStrtconfig = JS_InitClass(cx,
                                    obj, /* Object to create under within heirarchy */
                                    NULL,
                                    &f_jsAppStrtConfigClass,
                                    JSAppStrtConfigConstruct, /* Constructor */
                                    0,
                                    NULL,
                                    f_jsAppStrtConfigMethods,
                                    f_jsAppStrtConfigStaticProperties,
                                    NULL);
    return f_jsAppStrtconfig;
}

/*****************************************************************************
*
* Function Name : JSAppStrtConfigConstruct
* Description   : Constructor for the AppStartConfig object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSAppStrtConfigConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSAPPSTRTCONFIG_PRIVATE *pdata = NULL;

#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfigConstruct \n");
#endif

	/* If this object is a member of the JS AppStrtConfig class */
	if (JS_InstanceOf(cx, obj, &f_jsAppStrtConfigClass, argv) && (argc == 0))
	{
		pdata = BROWSER_malloc(sizeof(JSAPPSTRTCONFIG_PRIVATE));
		if(pdata != NULL)
		{
			pdata->url 			= NULL;
			pdata->appName 		= NULL;
			pdata->engineType 	= LEGACY_ENGINE;
			pdata->applicationType	= APPLICATION_TYPE_UNKNOWN;
			jsbSuccess = JS_TRUE;
			JS_SetPrivate(cx, obj, pdata);
		}
		else
		{
			Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"JSAppStrtConfigConstruct: pdata");
		}
	}
	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSAppStrtConfigFinalizer
* Description   : Finalizer for the AppStrtConfig object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSAppStrtConfigFinalizer(JSContext *cx, JSObject *obj)
{
	/* Get the private data for this object */
	JSAPPSTRTCONFIG_PRIVATE *pdata = NULL;
#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfigFinalizer \n");
#endif
	pdata = JS_GetPrivate(cx, obj);
	if(pdata != NULL)
	{
		if(pdata->url != NULL)
		{
			BROWSER_free(pdata->url);
		}

		if(pdata->appName != NULL)
		{
			BROWSER_free(pdata->appName);
		}

		BROWSER_free(pdata);
	}
}


/*****************************************************************************
*
* Function Name :   JSAppStrtConfig_GetStaticProperty
* Description   :   Called when the application wants to read the static variable of AppStrtConfig object.
*
* Arguments     : 	IN:  cx  - Pointer to JavaScript context
*                 	     	IN:  obj - Pointer to JavaScript ApplicationManager object
*                 		IN:  id  - id of the property to be set
*                 		OUT: vp  - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSAppStrtConfig_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	JSBool jsbRetVal = JS_TRUE;
	jsint slot;
#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfig_GetStaticProperty \n");
#endif

	if (JSVAL_IS_INT(id))
	{
		slot = JSVAL_TO_INT(id);

		switch (slot)
		{
			case JSAPPSTRTCONFIG_LEGACY_ENGINE:
			*vp = INT_TO_JSVAL(LEGACY_ENGINE);
			break;

			case JSAPPSTRTCONFIG_ADVANCED_ENGINE:
			*vp = INT_TO_JSVAL(ADVANCED_ENGINE);
			break;

			case JSAPPSTRTCONFIG_APPLICATION_TYPE_UNKNOWN:
			*vp = INT_TO_JSVAL(APPLICATION_TYPE_UNKNOWN);
			break;

			case JSAPPSTRTCONFIG_APPLICATION_TYPE_HTML:
			*vp = INT_TO_JSVAL(APPLICATION_TYPE_HTML);
			break;

			case JSAPPSTRTCONFIG_APPLICATION_TYPE_JAVA:
			*vp = INT_TO_JSVAL(APPLICATION_TYPE_JAVA);
			break;


			default:
			*vp = JSVAL_VOID;
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSAppStrtConfig_GetStaticProperty: invalid static property");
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
*
* Function Name :   JSAppStrtConfig_GetUrl
* Description   :   	Get the url of the application to be launched as set by the caller application..
*
* Arguments     : 	IN:  cx  	- Pointer to JavaScript context
*                 	     	IN:  obj 	- Pointer to JavaScript ApplicationManager object
*                 		OUT: rval  	- Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSAppStrtConfig_GetUrl(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSAPPSTRTCONFIG_PRIVATE *pdata;
#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfig_GetUrl \n");
#endif
	pdata = JS_GetPrivate(cx, obj);
	if(pdata != NULL)
	{
		if(pdata->url)
		{
			*rval  = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata->url)));
		}
		else
		{
			*rval  = (jsval)NULL;
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSAppStrtConfig_GetUrl-> url is NULL \n");
#endif
		}
		jsbSuccess = JS_TRUE;
	}
	else
	{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSAppStrtConfig_GetUrl-> invalid object passsed \n");
#endif
	}
	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name :   JSAppStrtConfig_GetAppName
* Description   :   	Get the appName of the application to be launched as set by the caller application.
*				This is required in case if the application to be launched is Java.
* Arguments     : 	IN:  cx  	- Pointer to JavaScript context
*                 	     	IN:  obj 	- Pointer to JavaScript ApplicationManager object
*                 		OUT: rval  	- Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSAppStrtConfig_GetAppName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSAPPSTRTCONFIG_PRIVATE *pdata;
#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfig_GetAppName \n");
#endif
	pdata = JS_GetPrivate(cx, obj);

	if(pdata != NULL)
	{
		if(pdata->appName)
		{
			*rval  = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata->appName)));
		}
		else
		{
			*rval  = (jsval)NULL;
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSAppStrtConfig_GetAppName-> appName is NULL \n");
#endif
		}
		jsbSuccess = JS_TRUE;
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSAppStrtConfig_GetAppName-> invalid object passsed \n");
#endif
	}
	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name :   JSAppStrtConfig_GetEngineType
* Description   :   	Get the engine type that corresponds to the application.
*				This is required in case if the application to be launched is Java.
* Arguments     : 	IN:  cx  	- Pointer to JavaScript context
*                 	     	IN:  obj 	- Pointer to JavaScript ApplicationManager object
*                 		OUT: rval  	- Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSAppStrtConfig_GetEngineType(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSAPPSTRTCONFIG_PRIVATE *pdata;
#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfig_GetEngineType \n");
#endif
	pdata = JS_GetPrivate(cx, obj);
	if(pdata != NULL)
	{
		*rval  = INT_TO_JSVAL(pdata->engineType);
		jsbSuccess = JS_TRUE;
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSAppStrtConfig_GetEngineType-> invalid object passed \n");
#endif
	}
	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name :   JSAppStrtConfig_GetApplicationType
* Description   :   	Get the type of application as set by the caller application.
*				This is required in case if the application to be launched is Java.
* Arguments     : 	IN:  cx  	- Pointer to JavaScript context
*                 	     	IN:  obj 	- Pointer to JavaScript ApplicationManager object
*                 		OUT: rval  	- Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSAppStrtConfig_GetApplicationType(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSAPPSTRTCONFIG_PRIVATE *pdata;
#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfig_GetApplicationType \n");
#endif
	pdata = JS_GetPrivate(cx, obj);
	if(pdata != NULL)
	{
		*rval  = INT_TO_JSVAL(pdata->applicationType);
		jsbSuccess = JS_TRUE;
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSAppStrtConfig_GetApplicationType-> invalid object passed \n");
#endif
	}
	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name :   JSAppStrtConfig_SetURL
* Description   :   Sets the url of the application to be launched as set by the caller application.
*
* Arguments     : IN:  cx   	- Pointer to JavaScript context
*                 	     IN:  obj  	- Pointer to JavaScript ApplicationManager object
*                        IN:  argc  	- number of arguments -1
*                        IN:  argv  	- the URL of the app to be launched

*
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there is any issue.
*
*****************************************************************************/
static JSBool JSAppStrtConfig_SetURL(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSAPPSTRTCONFIG_PRIVATE *pdata;
	UBYTE* temp_url = NULL;
#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfig_SetURL \n");
#endif
	if(argc == 1)
	{
		pdata = JS_GetPrivate(cx, obj);
		if(pdata != NULL)
		{
			if(pdata->url != NULL)
			{
				BROWSER_free(pdata->url);
				pdata->url = NULL;
			}
			temp_url = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));
			pdata->url = 	BROWSER_malloc(strlen((char*)temp_url)+1);
			if(pdata->url != NULL)
			{
				strcpy((char*)pdata->url,(char*)temp_url);
				jsbSuccess = JS_TRUE;
			}
			else
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("JSAppStrtConfig_SetURL-> failed to allocate memory for URL \n");
#endif
			}
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSAppStrtConfig_SetURL-> invalid AppStartConfig object \n");
#endif
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSAppStrtConfig_SetURL-> invalid number of arguments passed \n");
#endif
	}
	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name :   JSAppStrtConfig_SetAppName
* Description   :   Sets the appName of the application to be launched as set by the caller application.
*			     This is required in case the application to be launched is of type java.
* Arguments     :	IN:  cx	- Pointer to JavaScript context
*                 	     	IN:  obj	- Pointer to JavaScript ApplicationManager object
*                        	IN:  argc	- number of arguments -1
*                        	IN:  argv	- the URL of the app to be launched
*
*
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there is any issue.
*
*****************************************************************************/
static JSBool JSAppStrtConfig_SetAppName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSAPPSTRTCONFIG_PRIVATE *pdata;
	UBYTE* temp_appName = NULL;
#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfig_SetAppName \n");
#endif
	if(argc == 1)
	{
		pdata = JS_GetPrivate(cx, obj);
		if(pdata != NULL)
		{
			if(pdata->appName != NULL)
			{
				BROWSER_free(pdata->appName);
				pdata->appName = NULL;
			}
			temp_appName = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));
			pdata->appName = 	BROWSER_malloc(strlen((char*)temp_appName)+1);
			if(pdata->appName != NULL)
			{
				strcpy((char*)pdata->appName,(char*)temp_appName);
				jsbSuccess = JS_TRUE;
			}
			else
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("JSAppStrtConfig_SetAppName -> failed to allocate memory for appName \n");
#endif
			}
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSAppStrtConfig_SetAppName -> invalid AppStrtConfig object passed \n");
#endif
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSAppStrtConfig_SetAppName-> invalid number of arguments passed \n");
#endif
	}

	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name :   JSAppStrtConfig_SetEngineType
* Description      :   Sets the engineType of the application to be launched.
*			       This is required in case the application to be launched is of type java.
* Arguments      :	IN:  cx	- Pointer to JavaScript context
*                 	     	IN:  obj	- Pointer to JavaScript ApplicationManager object
*                        	IN:  argc	- number of arguments -1
*                        	IN:  argv	- LEGACY_ENGINE/ADVANCED_ENGINE
*
*
* Changes         :
* Returns           :   JS_TRUE or JS_FALSE if there is any issue.
*
*****************************************************************************/
static JSBool JSAppStrtConfig_SetEngineType(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSAPPSTRTCONFIG_PRIVATE *pdata;
	jsint temp_engineType;
#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfig_SetEngineType \n");
#endif
	if(argc == 1)
	{
		pdata = JS_GetPrivate(cx, obj);
		temp_engineType = JSVAL_TO_INT(*argv);
		if(pdata != NULL)
		{
			if((temp_engineType == LEGACY_ENGINE)||(temp_engineType == ADVANCED_ENGINE))
			{
				pdata->engineType = JSVAL_TO_INT(*argv);
				jsbSuccess = JS_TRUE;
			}
			else
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("JSAppStrtConfig_SetEngineType-> invalid argument passed \n");
#endif
			}
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSAppStrtConfig_SetEngineType-> invalid AppStrtConfig object \n");
#endif
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSAppStrtConfig_SetEngineType-> invalid number of arguments passed \n");
#endif
	}

	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name :   JSAppStrtConfig_SetApplicationType
* Description   :   Sets the appType for the application.
*			     This is required in case the application to be launched is of type java.
* Arguments     :	IN:  cx	- Pointer to JavaScript context
*                 	     	IN:  obj	- Pointer to JavaScript ApplicationManager object
*                        	IN:  argc	- number of arguments -1
*                        	IN:  argv	- LEGACY_ENGINE/ADVANCED_ENGINE
*
*
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there is any issue.
*
*****************************************************************************/
static JSBool JSAppStrtConfig_SetApplicationType(JSContext *cx, JSObject *obj, uintN argc, jsval *argv,jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSAPPSTRTCONFIG_PRIVATE *pdata;
	jsint temp_appType;

#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("JSAppStrtConfig_SetApplicationType \n");
#endif
	if(argc == 1)
	{
		pdata = JS_GetPrivate(cx, obj);
		temp_appType = JSVAL_TO_INT(*argv);
		if(pdata != NULL)
		{
			if((temp_appType == APPLICATION_TYPE_HTML)||(temp_appType == APPLICATION_TYPE_JAVA))
			{
				pdata->applicationType = JSVAL_TO_INT(*argv);
				jsbSuccess = JS_TRUE;
			}
			else
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("JSAppStrtConfig_SetApplicationType-> invalid argument passed \n");
#endif
			}
		}
		else
		{
#ifdef REPORT_WARNINGS
			Browser_ReportWarning("JSAppStrtConfig_SetApplicationType-> invalid AppStrtConfig object \n");
#endif
		}
	}
	else
	{
#ifdef REPORT_WARNINGS
		Browser_ReportWarning("JSAppStrtConfig_SetApplicationType-> invalid number of arguments passed \n");
#endif
	}

	return jsbSuccess;
}

