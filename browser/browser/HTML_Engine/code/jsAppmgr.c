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
*  Task/Module Name     :  Javascript Application Manager
*  File Name            :  jsappmgr.c
*  Author               :  Briju
*
*  Description          :  This module implements the Javascript Application
*                          Manager interface object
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
#include "jsfun.h"
#include "frame.h"
#include "brow_lib.h"
#include "javascr.h"
#include "browser.h"
#include "page.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

#include "davinciapi.h"

#include "appmgr.h"
#include "api_ieng.h"
#include "jsofflinemsg.h"
#include "jsappstrtconfig.h"
#include "apiinit.h"		/* This is required for the APISetMarkerEvent() */

static JSObject *f_jsAppMgrObj = NULL;


/* methods */
JSObject *CreateJSAppMgrObject(JSContext *cx, JSObject *obj);
void JSAppMgr_DestroyAppMgrObj(void);
#ifdef FEATURE_OVERLAY_APP
STATUS JSAppMgr_HandleOverlayApplStateChange(ULONG state);
STATUS JSAppMgr_HandleOverlayAppMessage(APPMGR_APP_MESSAGE_DATA* message);
#endif /* FEATURE_OVERLAY_APP */


/* static methods */
static JSBool JSAppMgr_GetMasterApplication(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSAppMgr_GetApplication(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSAppMgr_SetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval);
static void JSAppMgr_Finalizer(JSContext *cx, JSObject *obj);

/* methods related to offline comm */
static JSBool JSAppMgr_SendOfflineMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSAppMgr_ReadOfflineMessages(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSAppMgr_ShowDocument(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSAppMgr_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);



/* externs */
extern JSObject *JSMasterApp_CreateJSMasterAppObj(void);
extern void JSMasterApp_DestroyJSMasterAppObj(JSContext *cx, JSObject *appObj);
extern JSObject *JSApp_CreateJSAppObj(void);
extern void JSApp_DestroyJSAppObj(JSContext *cx, JSObject *appObj);

static STATUS showdoc(UBYTE* jsurl,int jsEngineType,int jsApplicationType,UBYTE* appName);


typedef struct jsappmgr_private
{
    JSObject*  jsMasterAppObj;
    JSObject*  jsAppObj;
    JSObject*  jsStateChangeEvObject;
    JSObject*  jsMessageRecvEvObject;
    FRAME*     StateChangeEvFrame;
    FRAME*     MessageRecvEvFrame;
}JSAPPMGR_PRIVATE;

typedef enum
{
    ERROR_LIST_FULL = 1,
    ERROR_MSG_NOT_FOUND = 2,
    ERROR_INVALID_MSG_ID = 3,
    ERROR_INVALID_ARGUMENTS = 4,
    ERROR_MSG_LIST_EMPTY = 5,
    ERROR_NO_MEMORY = 6
}ERROR_TYPE;

typedef enum
{
    A_NONE  = 0,
    A_EPG   = 1,
    A_ITV   = 2
} APPLICATION_TYPE;

enum appmgrproperty_tinyid
{
    JSAPPMGR_OVERLAY_STATE_CHANGE    = -1,
    JSAPPMGR_OVERLAY_MESSAGE_RECIEVE = -2
};

enum appmgrstaticproperty_tinyid
{
    JSAPPMGR_STATIC_ALL_MESSAGES   			= 100,
    JSAPPMGR_STATIC_PRIORITY 					= 101,
    JSAPPMGR_STATIC_SENDER_ID    				= 102,
    JSAPPMGR_STATIC_RECEIVER_ID 				= 103,
    JSAPPMGR_STATIC_SENDER_APP_NAME   		= 104,
    JSAPPMGR_STATIC_RECEIVER_APP_NAME 		= 105,
    JSAPPMGR_STATIC_MESSAGE_NAME   			= 106,
    JSAPPMGR_STATIC_EPG					       = 107,
    JSAPPMGR_STATIC_ITV  						= 108,
    JSAPPMGR_STATIC_ERR_LIST_FULL  			= 109,
    JSAPPMGR_STATIC_ERR_MSG_NOT_FOUND 		= 110,
    JSAPPMGR_STATIC_ERR_INVALID_MSG_ID 		= 111,
    JSAPPMGR_STATIC_ERR_INVALID_ARGUMENTS 	= 112,
    JSAPPMGR_STATIC_ERR_MSG_LIST_EMPTY     	= 113,
    JSAPPMGR_STATIC_ERR_NO_MEMORY			= 114
};

/* Instance methods */
static JSFunctionSpec f_jsAppMgrMethods[] = {
    {"getMasterApp",   JSAppMgr_GetMasterApplication, 0, 0, 0},
    {"getApplication", JSAppMgr_GetApplication,       0, 0, 0},
    {"sendOfflineMessage", JSAppMgr_SendOfflineMessage,2, 0, 0},
    {"readOfflineMessages", JSAppMgr_ReadOfflineMessages, 2, 0, 0},
    {"showDocument", JSAppMgr_ShowDocument, 1, 0, 0},
    {0}
};

/* instance properties */
static JSPropertySpec f_jsAppMgrProperties[] = {
    {"onApplicationStateChange", JSAPPMGR_OVERLAY_STATE_CHANGE,    JSPROP_PERMANENT, NULL, JSAppMgr_SetProperty},
    {"onReceiveMessage",         JSAPPMGR_OVERLAY_MESSAGE_RECIEVE, JSPROP_PERMANENT, NULL, JSAppMgr_SetProperty},
    {0}
};

static JSPropertySpec f_jsAppMgrStaticProperties[] = {
    {"ALL_MESSAGES",                     JSAPPMGR_STATIC_ALL_MESSAGES,                   		JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"PRIORITY",                              JSAPPMGR_STATIC_PRIORITY,                         		JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"SENDER_ID",                           JSAPPMGR_STATIC_SENDER_ID,                         	JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"RECEIVER_ID",                        JSAPPMGR_STATIC_RECEIVER_ID,                         	JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"SENDER_APP_NAME",               JSAPPMGR_STATIC_SENDER_APP_NAME,                     JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"RECEIVER_APP_NAME",            JSAPPMGR_STATIC_RECEIVER_APP_NAME,                  JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"MESSAGE_NAME",                    JSAPPMGR_STATIC_MESSAGE_NAME,                          JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"EPG_APP",				    JSAPPMGR_STATIC_EPG,      						JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"ITV_APP",				    JSAPPMGR_STATIC_ITV,      						JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"ERR_LIST_FULL",			    JSAPPMGR_STATIC_ERR_LIST_FULL,      			JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"ERR_MSG_NOT_FOUND",	    JSAPPMGR_STATIC_ERR_MSG_NOT_FOUND,      		JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"ERR_INVALID_MSG_ID",	    JSAPPMGR_STATIC_ERR_INVALID_MSG_ID,      		JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"ERR_INVALID_ARGUMENTS",	    JSAPPMGR_STATIC_ERR_INVALID_ARGUMENTS,      	JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"ERR_MSG_LIST_EMPTY",	    JSAPPMGR_STATIC_ERR_MSG_LIST_EMPTY,      		JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {"ERR_NO_MEMORY",		    JSAPPMGR_STATIC_ERR_NO_MEMORY,      			JSPROP_PERMANENT|JSPROP_READONLY, JSAppMgr_GetStaticProperty, NULL},
    {0}
    };



static JSClass jsAppmgrClass = {
    "ApplicationManager",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSAppMgr_Finalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name :   CreateJSAppMgrObject
* Description   :   called from application to create a new object
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript ApplicationManager object
* Changes       :
* Returns       :  pointer to ApplicationManager object
*
*****************************************************************************/
JSObject *CreateJSAppMgrObject(JSContext *cx, JSObject *obj)
{
    JSAPPMGR_PRIVATE* appmgr_pdata = NULL;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("CreateJSAppMgrObject \n");
#endif
    f_jsAppMgrObj = JS_DefineObject(cx, obj, "ApplicationManager", &jsAppmgrClass, NULL, 0);
    if (f_jsAppMgrObj != NULL)
    {

        JS_AddRoot(cx, &f_jsAppMgrObj);
        JS_DefineProperties(cx, f_jsAppMgrObj, f_jsAppMgrProperties);
        JS_DefineFunctions(cx, f_jsAppMgrObj, f_jsAppMgrMethods);
	 JS_DefineProperties(cx, f_jsAppMgrObj, f_jsAppMgrStaticProperties);

        appmgr_pdata = BROWSER_malloc(sizeof(JSAPPMGR_PRIVATE));
        if(appmgr_pdata != NULL)
        {
            memset(appmgr_pdata, 0, sizeof(JSAPPMGR_PRIVATE));
            JS_SetPrivate(cx, f_jsAppMgrObj, appmgr_pdata);
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateJSAppMgrObject: BROWSER_malloc failed for JSAPPMGR_PRIVATE");
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("CreateJSAppMgrObject: App manager instance creation failed \n");
#endif
    }
    return f_jsAppMgrObj;
}


/*****************************************************************************
*
* Function Name :   JSAppMgr_DestroyAppMgrObj
* Description   :   called when browser is shutting down to enable GC
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript ApplicationManager object
*
* Changes       :
* Returns       :   none
*
*****************************************************************************/
void JSAppMgr_DestroyAppMgrObj(void)
{
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSAppMgr_DestroyAppMgrObj\n");
#endif

    if(f_jsAppMgrObj != NULL)
    {
        /* Remove all properties associated with an object. */
        JS_ClearScope(g_JavascriptContext,f_jsAppMgrObj);
        /* allow to be GCed */
        JS_RemoveRoot(g_JavascriptContext, &f_jsAppMgrObj);
    }
}

/*****************************************************************************
*
* Function Name :   JSAppMgr_Finalizer
* Description   :   Finalizer (destructor) for JS ApplicationManager objects.
*                   Called when the JS engine destroys the object.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript ApplicationManager object
*
* Changes       :
* Returns       :   none
*
*****************************************************************************/
static void JSAppMgr_Finalizer(JSContext *cx, JSObject *obj)
{
    JSAPPMGR_PRIVATE* appmgr_pdata = JS_GetPrivate(cx, obj);

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSAppMgr_Finalizer\n");
#endif
    if(appmgr_pdata != NULL)
    {
        if(appmgr_pdata->jsAppObj != NULL)
        {
            JSApp_DestroyJSAppObj(cx, appmgr_pdata->jsAppObj);
        }
        if(appmgr_pdata->jsMasterAppObj != NULL)
        {
            JSMasterApp_DestroyJSMasterAppObj(cx, appmgr_pdata->jsMasterAppObj);
        }
        BROWSER_free(appmgr_pdata);
        appmgr_pdata = NULL;
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSAppMgr_Finalizer: no appmgr private data \n");
#endif
    }

    f_jsAppMgrObj = NULL;

}

/*****************************************************************************
*
* Function Name :   JSAppMgr_GetMasterApplication
* Description   :   creates a MasterApplication object and returns to
*                   application.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript ApplicationManager object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSAppMgr_GetMasterApplication(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    JSObject *jsobjMasterApp = NULL;
    JSBool jsbRetVal = JS_TRUE;
    JSAPPMGR_PRIVATE* appmgr_pdata = NULL;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSAppMgr_GetMasterApplication \n");
#endif

    if((appmgr_pdata = JS_GetPrivate(cx, obj)) != NULL)
    {
        if(NULL == appmgr_pdata->jsMasterAppObj)
        {
            /* create a masterapp object */
            jsobjMasterApp = JSMasterApp_CreateJSMasterAppObj();
            if(jsobjMasterApp != NULL)
            {
                appmgr_pdata->jsMasterAppObj = jsobjMasterApp;
                *rval = OBJECT_TO_JSVAL(jsobjMasterApp);
            }
            else
            {
                jsbRetVal = JS_FALSE;
                Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"JSAppMgr_GetMasterApplication: master app object creation failed");
            }
        }
        else
        {
#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString("JSAppMgr_GetMasterApplication: master app object already present \n");
            *rval = OBJECT_TO_JSVAL(appmgr_pdata->jsMasterAppObj);
#endif
        }

    }
    else
    {
        jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSAppMgr_GetMasterApplication: no appmgr private data \n");
#endif
    }
 return jsbRetVal;

#else /* FEATURE_OVERLAY_APP*/
	*rval = OBJECT_TO_JSVAL((JSObject*)NULL);
	return JS_TRUE;
#endif /* FEATURE_OVERLAY_APP*/
}

/*****************************************************************************
*
* Function Name :   JSAppMgr_GetApplication
* Description   :   creates an Application object and returns to
*                   application.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript ApplicationManager object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSAppMgr_GetApplication(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    JSObject *jsobjApp = NULL;
    JSBool jsbRetVal = JS_TRUE;
    JSAPPMGR_PRIVATE* appmgr_pdata = NULL;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString(" JSAppMgr_GetApplication \n");
#endif

    if((appmgr_pdata = JS_GetPrivate(cx, obj)) != NULL)
        {
            if(NULL == appmgr_pdata->jsAppObj)
            {
                /* create an app object */
                jsobjApp = JSApp_CreateJSAppObj();
                if(jsobjApp != NULL)
                {
                    appmgr_pdata->jsAppObj = jsobjApp;
                    *rval = OBJECT_TO_JSVAL(jsobjApp);
                }
                else
                {
                    jsbRetVal = JS_FALSE;
                    Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"JSAppMgr_GetApplication: app object creation failed");
                }
            }
            else
            {
#ifdef OUTPUT_DEBUG_INFO
                DEBUG_OutputDebugString("JSAppMgr_GetApplication:  app object already present \n");
                *rval = OBJECT_TO_JSVAL(appmgr_pdata->jsAppObj);
#endif
            }

        }
        else
        {
            jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSAppMgr_GetApplication: no appmgr private data \n");
#endif
        }

        return jsbRetVal;
#else /* FEATURE_OVERLAY_APP*/

	*rval = OBJECT_TO_JSVAL((JSObject*)NULL);
	return JS_TRUE;

#endif /* FEATURE_OVERLAY_APP*/
}

/*****************************************************************************
*
* Function Name :   JSAppMgr_SendOfflineMessage
* Description   :   called by an application explicitely to send an offline message
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 	     IN:  obj  - Pointer to JavaScript ApplicationManager object
*                        IN:  argc  - number of arguments -2
*                        IN:  argv  - argv[0] is offlication application message header,argv[1] is the actual message payload
*			    OUT:0 if message sending successful , 1 if ERR_LIST_FULL, 2 if ERR_MSG_NOT_FOUND
				3 if ERR_INVALID_MSG_ID, 4 if ERR_INVALID_ARGUMENTS, 5 if ERR_MSG_LIST_EMPTY,
				6 if ERR_NO_MEMORY
*
* Changes       :
* Returns       :   JS_TRUE of JS_FALSE if there is any issue.
*
*****************************************************************************/
static JSBool JSAppMgr_SendOfflineMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS status = ERROR;
    JSBool jsbRetVal = JS_FALSE;
    JSOFFHEADER_PRIVATE* offheader_pdata = NULL;
    UBYTE* payload;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString(" JSAppMgr_SendOfflineMessage \n");
#endif
	/* 1st argument is header n second is payload */
	if((argc == 2)&&(JSVAL_IS_OBJECT(argv[0]))&&(JSVAL_IS_STRING(argv[1]))&&(!JSVAL_IS_NULL(argv[1])))
	{

	   offheader_pdata = JS_GetPrivate(cx, JSVAL_TO_OBJECT(argv[0]));
	   payload = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[1]));
	   offheader_pdata->js_offline_message_header->offline_message_header->msg_size	= (ULONG)strlen((const char*)payload);

          status = APISendOfflineMessage(offheader_pdata->js_offline_message_header->offline_message_header,payload);
	   jsbRetVal = JS_TRUE;
	   *rval = INT_TO_JSVAL(status);
	   if(status != OK)
	   	{
			switch(status)
			{
				case ERR_LIST_FULL:
					*rval = INT_TO_JSVAL(ERROR_LIST_FULL);
					break;
				case ERR_MSG_NOT_FOUND:
					*rval = INT_TO_JSVAL(ERROR_MSG_NOT_FOUND);
					break;
				case ERR_INVALID_MSG_ID:
					*rval = INT_TO_JSVAL(ERROR_INVALID_MSG_ID);
					break;
				case ERR_INVALID_ARGUMENTS:
					*rval = INT_TO_JSVAL(ERROR_INVALID_ARGUMENTS);
					break;
				case ERR_MSG_LIST_EMPTY	:
					*rval = INT_TO_JSVAL(ERROR_MSG_LIST_EMPTY);
					break;
				case ERR_NO_MEMORY:
					*rval = INT_TO_JSVAL(ERROR_NO_MEMORY);
					break;

               		default:
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("Unsupported Error occured in sending offline message\n");
#endif
                     		break;

			}
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSAppMgr_SendOfflineMessage: failed to send offline message with ERROR CODE %d \n",status);
#endif

	       }

	}
	else
	{
#ifdef OUTPUT_DEBUG_INFO
   	    DEBUG_OutputDebugString("Invalid arguments passed\n");
#endif
           jsbRetVal = JS_FALSE;
	}

       return jsbRetVal;

}


static STATUS showdoc(UBYTE* jsurl,int jsEngineType,int jsApplicationType,UBYTE* appName)
{
	STATUS rc = OK;
	if(jsurl != NULL)
	{
		g_iTvURL = BROWSER_malloc(strlen((char *)jsurl)+1);
		if (g_iTvURL != NULL)
		{
			strcpy ((char *)g_iTvURL, (char *)jsurl);
		}

		js_engine_type = jsEngineType;
		js_application_type = jsApplicationType;

		if( (appName != NULL) && (jsApplicationType== APPLICATION_TYPE_JAVA) )
		{
			js_appName = BROWSER_malloc(strlen((char *)appName)+1);
			if(js_appName != NULL)
			{
				strcpy ((char *)js_appName, (char *)appName);
			}
		}

		if(APPMGRIsEngineAvailableForApp(jsApplicationType,jsEngineType) == FALSE)
		{
#ifdef OUTPUT_DEBUG_INFO
			DEBUG_OutputDebugString("Incompatible arguments passed \n");
#endif
			BROWSER_free(g_iTvURL);
			g_iTvURL = NULL;
			if(js_appName != NULL)
			{
				BROWSER_free(js_appName);
				js_appName = NULL;
			}
			rc = ERROR;
		}
		else
		{
			APISetMarkerEvent(MARKER_START_ITV_ENGINE);
		}
	}
	else
	{
		rc = ERROR;
#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("Invalid url passed, cannot launch the app \n");
#endif

	}

	return rc;
}


/*****************************************************************************
*
* Function Name :   JSAppMgr_ShowDocument
* Description   :   called by an application explicitely to launch an application.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 	     IN:  obj  - Pointer to JavaScript ApplicationManager object
*                        IN:  argc  - number of arguments -1 to 3
*                        IN:  argv  - argv[0] is search filter,argv[1] & argv[2] are search values
*			    OUT: array of offline application message objects
*
* Changes       :
* Returns       :   JS_TRUE of JS_FALSE if there is some issue.
*
*****************************************************************************/
static JSBool JSAppMgr_ShowDocument(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{

    JSBool jsbRetVal = JS_TRUE;
    STATUS rc = OK;
    JSAPPSTRTCONFIG_PRIVATE* pdata = NULL;
    if((argc == 1)&&(JSVAL_IS_OBJECT(argv[0])))
    {
		pdata = JS_GetPrivate(cx, JSVAL_TO_OBJECT(argv[0]));
		rc = showdoc(pdata->url,pdata->engineType,pdata->applicationType,pdata->appName);
		/* get string bytes allocates memory */

		if(rc != OK)
		{
#ifdef OUTPUT_DEBUG_INFO
			DEBUG_OutputDebugString("Failed to launch App with given start configuration\n");
#endif
			jsbRetVal = JS_FALSE;
		}
    }
   else
    {
#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("Invalid arguments passed\n");
#endif
		jsbRetVal = JS_FALSE;
    }

   return jsbRetVal;

}


/*****************************************************************************
*
* Function Name :   JSAppMgr_ReadOfflineMessages
* Description   :   called by an application explicitely to read offline messages
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 	     IN:  obj  - Pointer to JavaScript ApplicationManager object
*                        IN:  argc  - number of arguments -1 to 3
*                        IN:  argv  - argv[0] is search filter,argv[1] & argv[2] are search values
*			    OUT: array of offline application message objects
*
* Changes       :
* Returns       :   JS_TRUE of JS_FALSE if there is some issue.
*
*****************************************************************************/
static JSBool JSAppMgr_ReadOfflineMessages(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS rc = ERROR;
    USHORT i = 0;
    ULONG msg_size = 0;
    ULONG sender_data_size = 0;
    JSBool jsbRetVal = JS_TRUE;
    USHORT msg_Ids[MAX_NUMBER_OFFLINE_MESSAGES];
    USHORT num_msgs = 0;
    STATUS status = ERROR;
    jsval vp;
    JSObject *jsOfflineMessageArray = NULL;
    JSObject *jsOfflineMessage = NULL;
    JSOFFLINE_APPMSG_PRIVATE* offlineappmsg_pdata;
	for(i=0;i<MAX_NUMBER_OFFLINE_MESSAGES;i++)
	{
		msg_Ids[i] = MAX_NUMBER_OFFLINE_MESSAGES;
	}
	/* arguments -- filter type, filter value, filter value.. */

    	if((argc > 0)&&(argc <= 2))
	{
          switch(JSVAL_TO_INT(argv[0]))
          {
               case JSAPPMGR_STATIC_ALL_MESSAGES:
               case JSAPPMGR_STATIC_PRIORITY:
               case JSAPPMGR_STATIC_SENDER_ID:
               case JSAPPMGR_STATIC_RECEIVER_ID:
               	status = APIReadOfflineMessages(JSVAL_TO_INT(argv[0]),(USHORT)JSVAL_TO_INT(argv[1]), msg_Ids, &num_msgs);
               	break;
               case JSAPPMGR_STATIC_SENDER_APP_NAME:
               case JSAPPMGR_STATIC_RECEIVER_APP_NAME:
               case JSAPPMGR_STATIC_MESSAGE_NAME:
               	status = APIReadOfflineMessagesWithNames(JSVAL_TO_INT(argv[0]),(UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[1])),msg_Ids,&num_msgs);
               	break;
               default:
#ifdef OUTPUT_DEBUG_INFO
			DEBUG_OutputDebugString("Unsupported filter type \n");
#endif
                     break;
          }

	  if(status == OK)
         {
         	jsOfflineMessageArray = (JSObject*)JS_NewArrayObject(cx, 0, NULL);
         	JS_AddRoot(cx, &jsOfflineMessageArray);

         	for(i = 0; i < num_msgs; i++)
         	{

         	    jsOfflineMessage = CreateJSOfflineAppMsgObject(cx);
		    if(jsOfflineMessage != NULL)
		    {
         		offlineappmsg_pdata = JS_GetPrivate(cx, jsOfflineMessage);
			rc = APIGetMsgPayloadSize(msg_Ids[i],&msg_size);
         		if(OK == rc)
                     {
                        rc = APIGetClientAdditionalHeaderData(msg_Ids[i], &sender_data_size);
                        if((sender_data_size > 0)&&(rc == OK))
                        {
                            offlineappmsg_pdata->js_offline_message_header->offline_message_header->sender_data = BROWSER_malloc((size_t)(sender_data_size + 2));
                            memset(offlineappmsg_pdata->js_offline_message_header->offline_message_header->sender_data, 0 , (size_t)(sender_data_size + 2));
                        }
			   if(rc != OK)
			   {
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("JSAppMgr_ReadOfflineMessages: failed to get sender data size with error code %d \n",rc);
#endif
			   }
			   rc = JSOfflineAllocatePayload(cx,jsOfflineMessage,msg_size);
                        if(rc == JS_TRUE)
                        {
                        	rc = APIReadOfflineMessage(msg_Ids[i], offlineappmsg_pdata->payload, offlineappmsg_pdata->js_offline_message_header->offline_message_header);
				if( rc == OK)
				{
                               offlineappmsg_pdata->offline_message_id = msg_Ids[i];
                               vp = OBJECT_TO_JSVAL(jsOfflineMessage);
                               JS_SetElement(cx, jsOfflineMessageArray, i, &vp);
                               jsbRetVal = JS_TRUE;
				}
				else
				{
#ifdef REPORT_WARNINGS
				   Browser_ReportWarning("JSAppMgr_ReadOfflineMessages: failed to read offline message with error code %d\n",rc);
#endif

				}
                        }
                        else
                        {
#ifdef REPORT_WARNINGS
				Browser_ReportWarning("JSAppMgr_ReadOfflineMessages: failed to allocate payload with error code %d\n",rc);
#endif
                        	jsbRetVal = JS_FALSE;
                        	break;
                        }
                     }
         		else
                     {
#ifdef REPORT_WARNINGS
			    Browser_ReportWarning("JSAppMgr_ReadOfflineMessages: failed to get payload size with ERROR CODE %d\n",rc);
#endif
                         jsbRetVal = JS_FALSE;
                         break;
                      }
         	    }
		    else
		    {
			    Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"JSAppMgr_ReadOfflineMessages:  failed to create application message object");
			    jsbRetVal = JS_FALSE;
			    break;
		    }
         	  }

         	*rval = OBJECT_TO_JSVAL(jsOfflineMessageArray);
              JS_RemoveRoot(cx, &jsOfflineMessageArray);

         }
        else
	 {
#ifdef REPORT_WARNINGS
    Browser_ReportWarning("JSAppMgr_ReadOfflineMessages: failed to read offline messages with ERROR CODE %d\n",status);
#endif
    *rval = OBJECT_TO_JSVAL((JSObject *)NULL);
	 }
	}
	else
	{
#ifdef OUTPUT_DEBUG_INFO
	  DEBUG_OutputDebugString("Invalid arguments passed\n");
#endif
	  jsbRetVal = JS_FALSE;
	}
return jsbRetVal;

}


#ifdef FEATURE_OVERLAY_APP

/*****************************************************************************
*
* Function Name :   JSAppMgr_HandleOverlayApplStateChange
* Description   :   called by browser to invoke the application callback
*                   for state change
*
* Arguments     : IN:  state   - new state of the application
* Changes       :
* Returns       :   OK or NOT_OK if there was a problem
*
*****************************************************************************/
STATUS JSAppMgr_HandleOverlayApplStateChange(ULONG state)
{
    JSBool jsbJSReturn = JS_FALSE;
    jsval statechangehandler = 0;
    jsval retVal = 0;
    jsval argv[1] = {0};
    STATUS returnval = OK;
    JSAPPMGR_PRIVATE* appmgr_pdata = NULL;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSAppMgr_HandleOverlayApplStateChange: %d\n", state);
#endif

    if(/*(NULL == f_jsCnxt) || */(NULL == f_jsAppMgrObj))
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSAppMgr_HandleOverlayApplStateChange: no appmgr object instantiated yet\n");
#endif
    }
    else if(NULL == (appmgr_pdata = JS_GetPrivate(g_JavascriptContext, f_jsAppMgrObj)))
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSAppMgr_HandleOverlayApplStateChange: no appmgr private data");
#endif
        returnval = NOT_OK;
    }
    else
    {
        if (appmgr_pdata->jsStateChangeEvObject != NULL)
        {
            jsbJSReturn = JS_GetProperty(g_JavascriptContext,
                                        appmgr_pdata->jsStateChangeEvObject,
                                        "onApplicationStateChange",
                                        &statechangehandler);

            if (JS_TRUE == jsbJSReturn)
            {
                /* If this property is a JS function */
                if (JSVAL_IS_FUNCTION(g_JavascriptContext, statechangehandler))
                {
                    argv[0] = INT_TO_JSVAL(state);

                    /* Invoke the handler */
                    CallJSFunctionValue(appmgr_pdata->StateChangeEvFrame,
                                        g_JavascriptContext,
                                        appmgr_pdata->jsStateChangeEvObject,
                                        statechangehandler,
                                        1,
                                        argv,
                                        &retVal);
                }
                else
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSAppMgr_HandleOverlayApplStateChange:  property not a JS function");
#endif
                    returnval = NOT_OK;
                }
            }
            else
            {
                Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"JSAppMgr_HandleOverlayApplStateChange:  JS_GetProperty failed");
                returnval = NOT_OK;
            }
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("JSAppMgr_HandleOverlayApplStateChange: no state change callback registered by application\n");
        }
#endif
    }
    return returnval;

}

/*****************************************************************************
*
* Function Name :   JSAppMgr_HandleOverlayAppMessage
* Description   :   called by browser to invoke the application callback
*                   for send message
*
* Arguments     :   IN:  message   - message to be sent to application
* Changes       :
* Returns       :   OK or NOT_OK if there was a problem
*
*****************************************************************************/
STATUS JSAppMgr_HandleOverlayAppMessage(APPMGR_APP_MESSAGE_DATA* message)
{
    JSBool jsbJSReturn = JS_FALSE;
    jsval messagerecvhandler = 0;
    jsval retVal = 0;
    jsval argv[1] = {0};
    STATUS returnval = OK;
    JSAPPMGR_PRIVATE* appmgr_pdata = NULL;
    JSString* jsMessagePayload = NULL;
    APPMGR_APPLICATION_HANDLE overlay_application_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSAppMgr_HandleOverlayAppMessage \n");
#endif

    APPMGROverlayApplicationHandle(&overlay_application_handle);

    if(/*(NULL == f_jsCnxt) ||*/ (NULL == f_jsAppMgrObj))
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSAppMgr_HandleOverlayAppMessage: no appmgr object instantiated yet\n");
#endif
    }
    else if(NULL == (appmgr_pdata = JS_GetPrivate(g_JavascriptContext, f_jsAppMgrObj)))
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSAppMgr_HandleOverlayAppMessage: no appmgr private data");
#endif
        returnval = NOT_OK;
    }
    else if(overlay_application_handle != message->application_handle)
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSAppMgr_HandleOverlayAppMessage: invalid message id");
#endif
        returnval = NOT_OK;
    }
    else
    {
        if (appmgr_pdata->jsMessageRecvEvObject != NULL)
        {
            jsbJSReturn = JS_GetProperty(g_JavascriptContext,
                                        appmgr_pdata->jsMessageRecvEvObject,
                                        "onReceiveMessage",
                                        &messagerecvhandler);

            if (JS_TRUE == jsbJSReturn)
            {
                /* If this property is a JS function */
                if (JSVAL_IS_FUNCTION(g_JavascriptContext, messagerecvhandler))
                {
                    jsMessagePayload = JS_NewStringCopyZ(g_JavascriptContext, (char *)(message->message_payload));

                    argv[0] = STRING_TO_JSVAL(jsMessagePayload);

                    /* Invoke the handler */
                    CallJSFunctionValue(appmgr_pdata->MessageRecvEvFrame,
                                        g_JavascriptContext,
                                        appmgr_pdata->jsMessageRecvEvObject,
                                        messagerecvhandler,
                                        1,
                                        argv,
                                        &retVal);
                }
                else
                {
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSAppMgr_HandleOverlayAppMessage:  property not a JS function");
#endif
                    returnval = NOT_OK;
                }
            }
            else
            {
                Browser_ReportError(ERROR_JAVASCRIPT, (UBYTE*)"JSAppMgr_HandleOverlayAppMessage:  JS_GetProperty failed");
                returnval = NOT_OK;
            }
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("JSAppMgr_HandleOverlayAppMessage: no message recv callback registered by application\n");
        }
#endif
    }
    return returnval;

}

#endif  /*FEATURE_OVERLAY_APP*/

/*****************************************************************************
*
* Function Name :   JSAppMgr_SetProperty
* Description   :   Called when the javascript interpreter sets a property of
*                   app mgr object.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                 IN:  obj - Pointer to JavaScript ApplicationManager object
*                 IN:  id  - id of the property to be set
*                 OUT: rval  - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSAppMgr_SetProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval)
{
#ifdef FEATURE_OVERLAY_APP
    JSBool jsbRetVal = JS_TRUE;
    jsint slot = 0;
    JSAPPMGR_PRIVATE* appmgr_pdata = NULL;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSAppMgr_SetProperty\n");
#endif

    if(NULL == (appmgr_pdata = JS_GetPrivate(cx, obj)))
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSAppMgr_SetProperty: no appmgr private data");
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
                case JSAPPMGR_OVERLAY_STATE_CHANGE:
                    if (JSVAL_IS_FUNCTION(g_JavascriptContext, *rval))
                    {
                        appmgr_pdata->jsStateChangeEvObject = obj;
                        appmgr_pdata->StateChangeEvFrame = GetCurrentFrame();
                    }
                    else
                    {
#ifdef REPORT_WARNINGS
                        Browser_ReportWarning("JSAppMgr_SetProperty:  JS value is not a function");
#endif
                    }

                    break;

                case JSAPPMGR_OVERLAY_MESSAGE_RECIEVE:
                    if (JSVAL_IS_FUNCTION(g_JavascriptContext, *rval))
                    {
                        appmgr_pdata->jsMessageRecvEvObject = obj;
                        appmgr_pdata->MessageRecvEvFrame = GetCurrentFrame();
                    }
                    else
                    {
#ifdef REPORT_WARNINGS
                        Browser_ReportWarning("JSAppMgr_SetProperty:  JS value is not a function");
#endif
                    }

                    break;

                default:
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSAppMgr_SetProperty:  invalid tiny id");
#endif
                    jsbRetVal = JS_FALSE;
                    break;
            }
        }
        else
        {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSAppMgr_SetProperty:  JS value is not an int");
#endif
            jsbRetVal = JS_FALSE;
        }
    }
    return jsbRetVal;
#else /* FEATURE_OVERLAY_APP*/
    return JS_TRUE;

#endif /* FEATURE_OVERLAY_APP*/
}


/*****************************************************************************
*
* Function Name :   JSAppMgr_GetStaticProperty
* Description   :   Called when the application wants to read the static variable of Application Manager object.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                 IN:  obj - Pointer to JavaScript ApplicationManager object
*                 IN:  id  - id of the property to be set
*                 OUT: vp  - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSAppMgr_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    *vp = JSVAL_NULL;
    if(JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch(slot)
        {
		case    JSAPPMGR_STATIC_ALL_MESSAGES:
          		  *vp = INT_TO_JSVAL(ALL_MSGS);
			   break;
		case    JSAPPMGR_STATIC_PRIORITY:
          		  *vp = INT_TO_JSVAL(MSG_PRIORITY);
			   break;
		case    JSAPPMGR_STATIC_SENDER_ID:
          		  *vp = INT_TO_JSVAL(SENDER_ID);
			   break;
		case    JSAPPMGR_STATIC_RECEIVER_ID:
          		  *vp = INT_TO_JSVAL(RECEIVER_ID);
			   break;
		case    JSAPPMGR_STATIC_SENDER_APP_NAME:
          		  *vp = INT_TO_JSVAL(SENDER_APP_NAME);
			   break;
		case    JSAPPMGR_STATIC_RECEIVER_APP_NAME:
          		  *vp = INT_TO_JSVAL(RECEIVER_APP_NAME);
			   break;
		case    JSAPPMGR_STATIC_MESSAGE_NAME:
          		  *vp = INT_TO_JSVAL(MESSAGE_NAME);
			   break;
		case JSAPPMGR_STATIC_EPG:
          		  *vp = INT_TO_JSVAL(APP_ID_EPG);
		     	   break;
		case JSAPPMGR_STATIC_ITV:
          		  *vp = INT_TO_JSVAL(APP_ID_ITV);
			   break;
		case JSAPPMGR_STATIC_ERR_LIST_FULL:
			  *vp = INT_TO_JSVAL(ERROR_LIST_FULL);
			   break;
		case JSAPPMGR_STATIC_ERR_MSG_NOT_FOUND:
                        *vp = INT_TO_JSVAL(ERROR_MSG_NOT_FOUND);
                        break;
		case JSAPPMGR_STATIC_ERR_INVALID_MSG_ID:
                        *vp = INT_TO_JSVAL(ERROR_INVALID_MSG_ID);
                        break;
		case JSAPPMGR_STATIC_ERR_INVALID_ARGUMENTS:
                        *vp = INT_TO_JSVAL(ERROR_INVALID_ARGUMENTS);
                        break;
		case JSAPPMGR_STATIC_ERR_MSG_LIST_EMPTY:
                        *vp = INT_TO_JSVAL(ERROR_MSG_LIST_EMPTY);
                        break;
		case JSAPPMGR_STATIC_ERR_NO_MEMORY:
                        *vp = INT_TO_JSVAL(ERROR_NO_MEMORY);
                        break;

        }
    }

    return JS_TRUE;
}










