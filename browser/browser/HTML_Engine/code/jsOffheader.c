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
*  File Name            :  jsOffheader.c
*  Author               :  Vinay M
*
*  Description          :  This module implements the Javascript Offline Application
*                               header object.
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

#include "api_ieng.h"
#include "jsofflinemsg.h"

static JSObject *f_jsofflineMsgHeader = NULL;


static JSBool JSOffheaderConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void    JSOffheaderFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSOffheader_setProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval);
static JSBool JSOffheader_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSOffheader_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);

#define INVALID_MSG_ID		0xFFFF


/* Properties */
enum JSOffHeaderTinyId
{
    JSOFFHEADER_PROP_MSG_PRIORITY       					= -1,
    JSOFFHEADER_PROP_SENDER_ID 						= -2,
    JSOFFHEADER_PROP_RECEIVER_ID       					= -3,
    JSOFFHEADER_PROP_SENDER_APP						= -4,
    JSOFFHEADER_PROP_RECEIVER_APP						= -5,
    JSOFFHEADER_PROP_MSG_NAME						= -6,
    JSOFFHEADER_PROP_CLIENT_ADD_HEADER_DATA		= -7
};

enum JSOffHeaderStaticTinyId
{
    JSOFFHEADER_STATICPROP_LOW     		= -1,
    JSOFFHEADER_STATICPROP_MEDIUM      = -2,
    JSOFFHEADER_STATICPROP_HIGH       	= -3,
    JSOFFHEADER_STATICPROP_INVALID	= -4,
    JSOFFHEADER_STATICPROP_ITV	       = -5,
    JSOFFHEADER_STATICPROP_EPG		= -6,
    JSOFFHEADER_STATICPROP_ALL		= -7
 };


/* instance properties */
static JSPropertySpec f_jsOffheaderProperties[] = {
    {"priority",	    					JSOFFHEADER_PROP_MSG_PRIORITY,				JSPROP_ENUMERATE,JSOffheader_getProperty,JSOffheader_setProperty},
    {"senderId",	    				JSOFFHEADER_PROP_SENDER_ID,				JSPROP_ENUMERATE,JSOffheader_getProperty,NULL},
    {"receiverId",		       		JSOFFHEADER_PROP_RECEIVER_ID,				JSPROP_ENUMERATE,JSOffheader_getProperty,JSOffheader_setProperty},
    {"senderAppName",				JSOFFHEADER_PROP_SENDER_APP,				JSPROP_ENUMERATE,JSOffheader_getProperty,JSOffheader_setProperty},
    {"receiverAppName",				JSOFFHEADER_PROP_RECEIVER_APP,				JSPROP_ENUMERATE,JSOffheader_getProperty,JSOffheader_setProperty},
    {"msgName",		       		JSOFFHEADER_PROP_MSG_NAME,					JSPROP_ENUMERATE,JSOffheader_getProperty,JSOffheader_setProperty},
    {"clientAdditionalHeaderData",		JSOFFHEADER_PROP_CLIENT_ADD_HEADER_DATA,	JSPROP_ENUMERATE,JSOffheader_getProperty,JSOffheader_setProperty},
    {0}
};

/* Static properties */
static JSPropertySpec f_jsOffheaderStaticProperties[] = {
    {"LOW",            JSOFFHEADER_STATICPROP_LOW,         	 JSPROP_PERMANENT | JSPROP_READONLY, JSOffheader_GetStaticProperty, NULL},
    {"MEDIUM",       JSOFFHEADER_STATICPROP_MEDIUM,         JSPROP_PERMANENT | JSPROP_READONLY, JSOffheader_GetStaticProperty, NULL},
    {"HIGH",            JSOFFHEADER_STATICPROP_HIGH,       	 JSPROP_PERMANENT | JSPROP_READONLY, JSOffheader_GetStaticProperty, NULL},
    {"INVALID",       JSOFFHEADER_STATICPROP_INVALID,        JSPROP_PERMANENT | JSPROP_READONLY, JSOffheader_GetStaticProperty, NULL},
    {"ITV",              JSOFFHEADER_STATICPROP_ITV,               JSPROP_PERMANENT | JSPROP_READONLY, JSOffheader_GetStaticProperty, NULL},
    {"EPG",      	JSOFFHEADER_STATICPROP_EPG,      		 JSPROP_PERMANENT | JSPROP_READONLY, JSOffheader_GetStaticProperty, NULL},
    {"ALL", 		JSOFFHEADER_STATICPROP_ALL, 		 JSPROP_PERMANENT | JSPROP_READONLY, JSOffheader_GetStaticProperty, NULL},
    {0}
};


static JSClass f_jsOffheaderClass = {
    "OfflineApplicationMessageHeader",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSOffheaderFinalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


JSObject *InitJSOffheaderClass(JSContext *cx, JSObject *obj)
{
    f_jsofflineMsgHeader = JS_InitClass(cx,
                                    obj, /* Object to create under within heirarchy */
                                    NULL,
                                    &f_jsOffheaderClass,
                                    JSOffheaderConstruct, /* Constructor */
                                    0,
                                    f_jsOffheaderProperties,
                                    NULL,
                                    f_jsOffheaderStaticProperties,
                                    NULL);
    return f_jsofflineMsgHeader;
}

/*****************************************************************************
*
* Function Name : JSOffheaderConstruct
* Description   : Constructor for the OfflineApplicationMessageHeader object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/

static JSBool JSOffheaderConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    JSOFFHEADER_PRIVATE *pdata = NULL;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSOffheaderConstruct \n");
#endif

    /* If this object is a member of the JS Offheader class */
    if (JS_InstanceOf(cx, obj, &f_jsOffheaderClass, argv) && (argc == 0))
    {
         pdata = BROWSER_malloc(sizeof(JSOFFHEADER_PRIVATE));

         if(pdata)
         {
             pdata->js_offline_message_header = BROWSER_malloc(sizeof(JS_OFFLINE_MSG_HEADER));

             if(pdata->js_offline_message_header)
             	{
		    pdata->js_offline_message_header->offline_message_header = BROWSER_malloc(sizeof(OFFLINE_MSG_HEADER));

		    if(pdata->js_offline_message_header->offline_message_header)
		    {
				memset(pdata->js_offline_message_header->offline_message_header, 0, sizeof(OFFLINE_MSG_HEADER));

		              pdata->js_offline_message_header->offline_message_header->msg_priority 		= MSG_PRIORITY_LOW;
		              pdata->js_offline_message_header->offline_message_header->receiver_id  		= APP_ID_ALL;
		              pdata->js_offline_message_header->offline_message_header->sender_id        	= APP_ID_ITV;
		              pdata->js_offline_message_header->offline_message_header->sender_data = NULL;
				pdata->js_offline_message_header->ref_count = 1;
			       pdata->offline_message_id = INVALID_MSG_ID;
		              /* Store all private data for this object */
		              JS_SetPrivate(cx, obj, pdata);
		              jsbSuccess = JS_TRUE;
		    }
		    else
		    {
			       Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"pdata->js_offline_message_header->offline_message_header");
		    }

             	}
              else
             	{
             	    Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"pdata->js_offline_message_header");
             	}
         }
         else
         {
              Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"JSOffheaderConstruct: pdata");
         }
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name :   CreateJSOfflineHeaderObject
* Description   :   called from jsofflineappmsg to create a new object
* Arguments     : IN:  cx   - Pointer to JavaScript context
*
* Returns       :  pointer to OfflineApplicationMessageHeader object
*
*****************************************************************************/
JSObject* CreateJSOfflineHeaderObject(JSContext *cx)
{
    JSObject *jsofflineheader = NULL;
    JSOFFHEADER_PRIVATE* pdata = NULL;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("CreateJSOfflineHeaderObject \n");
#endif

    if (f_jsofflineMsgHeader)
    {
	jsofflineheader = JS_NewObject(cx, &f_jsOffheaderClass, f_jsofflineMsgHeader, NULL);
	if(jsofflineheader)
	{
          pdata = BROWSER_malloc(sizeof(JSOFFHEADER_PRIVATE));

	  if(pdata)
         {
		    pdata->offline_message_id = INVALID_MSG_ID;
         }
         else
         {
              Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSOfflineHeaderObject: pdata");
         }
         JS_SetPrivate(cx, jsofflineheader, pdata);

       }
	else
	{
          Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateJSAppMgrObject: BROWSER_malloc failed for JSAPPMGR_PRIVATE");
	}
    }
    return jsofflineheader;
    }




/*****************************************************************************
*
* Function Name : JSOffheaderFinalizer
* Description   : Finalizer for the OfflineApplicationMessageHeader object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/

static void JSOffheaderFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSOFFHEADER_PRIVATE *pdata;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSOffheaderFinalizer \n");
#endif
    pdata = JS_GetPrivate(cx, obj);
    if(pdata != NULL)
    {
	 if(pdata->js_offline_message_header != NULL)
	 {
		pdata->js_offline_message_header->ref_count--;
		if(pdata->js_offline_message_header->ref_count == 0)
		{
			if(pdata->js_offline_message_header->offline_message_header != NULL)
			{
				if(pdata->js_offline_message_header->offline_message_header->sender_data_size != 0)
				{
					BROWSER_free(pdata->js_offline_message_header->offline_message_header->sender_data);
					pdata->js_offline_message_header->offline_message_header->sender_data = NULL;
				}

				BROWSER_free(pdata->js_offline_message_header->offline_message_header);
				pdata->js_offline_message_header->offline_message_header = NULL;
			}

			BROWSER_free(pdata->js_offline_message_header);
			pdata->js_offline_message_header = NULL;
		}

	 }

	 BROWSER_free(pdata);
    }
}


/*****************************************************************************
*
* Function Name :   JSOffheader_setProperty
* Description   :   Called when the application wants to set the property of OfflineApplicationMessageHeader object.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                 IN:  obj - Pointer to JavaScript ApplicationManager object
*                 IN:  id  - id of the property to be set
*                 OUT: rval  - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSOffheader_setProperty(JSContext *cx, JSObject *obj, jsval id, jsval *rval)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint input_val;
    UBYTE* app_name;
    STATUS rc = OK;
    JSOFFHEADER_PRIVATE* offheader_pdata;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSOffheader_setProperty \n");
#endif
    offheader_pdata = JS_GetPrivate(cx, obj);
    if (JSVAL_IS_INT(id) && (offheader_pdata != NULL) )
    {
        switch(JSVAL_TO_INT(id))
        {

            case JSOFFHEADER_PROP_MSG_PRIORITY:
                if (JSVAL_IS_INT(*rval))
                {
			input_val = JSVAL_TO_INT(*rval);
			offheader_pdata->js_offline_message_header->offline_message_header->msg_priority = input_val;
			if(offheader_pdata->offline_message_id != INVALID_MSG_ID)
			{
				rc = APIResetHeader(offheader_pdata->offline_message_id,offheader_pdata->js_offline_message_header->offline_message_header);
				if(rc != OK)
				{
#ifdef REPORT_WARNINGS
                    			Browser_ReportWarning("JSOffheader_setProperty:  failed in JSOFFHEADER_PROP_MSG_PRIORITY with retirn code rc = %d",rc);
#endif
				}
			}
                }
                else
                {
		      jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSOffheader_setProperty:  JS value is not an integer");
#endif
                }

                break;

            case JSOFFHEADER_PROP_RECEIVER_ID:
                if (JSVAL_IS_INT(*rval))
                {
			input_val = JSVAL_TO_INT(*rval);
			offheader_pdata->js_offline_message_header->offline_message_header->receiver_id = input_val;
			if(offheader_pdata->offline_message_id != INVALID_MSG_ID)
			{
				rc = APIResetHeader(offheader_pdata->offline_message_id,offheader_pdata->js_offline_message_header->offline_message_header);
				{
#ifdef REPORT_WARNINGS
                    			Browser_ReportWarning("JSOffheader_setProperty:  failed in JSOFFHEADER_PROP_RECEIVER_ID with retirn code rc = %d",rc);
#endif
				}
			}
                }
                else
                {
		      jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSOffheader_setProperty:  JS value is not an integer");
#endif
                }

                break;

            case JSOFFHEADER_PROP_RECEIVER_APP:
               if (JSVAL_IS_STRING(*rval))
                {
                     app_name = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(*rval));
			memset(offheader_pdata->js_offline_message_header->offline_message_header->receiver_app_name, 0, MAX_NAME_STR_LEN);
			if(strlen((const char*)app_name) < (MAX_NAME_STR_LEN-1))
			{
		 	   memcpy(offheader_pdata->js_offline_message_header->offline_message_header->receiver_app_name,app_name,strlen((const char*)app_name));
			   offheader_pdata->js_offline_message_header->offline_message_header->receiver_app_name[strlen((const char*)app_name)+1] = '\0';
			}
			else
			{
			   app_name[MAX_NAME_STR_LEN - 1] = '\0';
			   memcpy(offheader_pdata->js_offline_message_header->offline_message_header->receiver_app_name,app_name,MAX_NAME_STR_LEN);
			}

			if(offheader_pdata->offline_message_id != INVALID_MSG_ID)
			{
				rc = APIResetHeader(offheader_pdata->offline_message_id,offheader_pdata->js_offline_message_header->offline_message_header);
				{
#ifdef REPORT_WARNINGS
                    			Browser_ReportWarning("JSOffheader_setProperty:  failed in JSOFFHEADER_PROP_RECEIVER_APP with retirn code rc = %d",rc);
#endif
				}
			}
                }
                else
                {
  		      jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSOffheader_setProperty:  JS value is invalid");
#endif
                }
                break;

            case JSOFFHEADER_PROP_SENDER_APP:
               if (JSVAL_IS_STRING(*rval))
                {
                     app_name = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(*rval));
			memset(offheader_pdata->js_offline_message_header->offline_message_header->sender_app_name, 0, MAX_NAME_STR_LEN);
			if(strlen((const char*)app_name) < (MAX_NAME_STR_LEN-1))
			{
			   memcpy(offheader_pdata->js_offline_message_header->offline_message_header->sender_app_name,app_name,strlen((const char*)app_name));
			   offheader_pdata->js_offline_message_header->offline_message_header->sender_app_name[strlen((const char*)app_name)+1] = '\0';
			}
			else
			{
			   app_name[MAX_NAME_STR_LEN - 1] = '\0';
			   memcpy(offheader_pdata->js_offline_message_header->offline_message_header->sender_app_name,app_name,MAX_NAME_STR_LEN);
			}

			if(offheader_pdata->offline_message_id != INVALID_MSG_ID)
			{
				rc = APIResetHeader(offheader_pdata->offline_message_id,offheader_pdata->js_offline_message_header->offline_message_header);
				{
#ifdef REPORT_WARNINGS
                    			Browser_ReportWarning("JSOffheader_setProperty:  failed in JSOFFHEADER_PROP_SENDER_APP with retirn code rc = %d",rc);
#endif
				}
			}

                }
                else
                {
		      jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSOffheader_setProperty:  JS value is invalid");
#endif
                }
                break;

            case JSOFFHEADER_PROP_MSG_NAME:
              if (JSVAL_IS_STRING(*rval))
                {
                	app_name = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(*rval));
			memset(offheader_pdata->js_offline_message_header->offline_message_header->msg_name, 0, MAX_NAME_STR_LEN);
			if(strlen((const char*)app_name) < (MAX_NAME_STR_LEN-1))
			{
			   memcpy(offheader_pdata->js_offline_message_header->offline_message_header->msg_name,app_name,strlen((const char*)app_name));
 			   offheader_pdata->js_offline_message_header->offline_message_header->sender_app_name[strlen((const char*)app_name)+1] = '\0';
			}
		       else
			{
			   app_name[MAX_NAME_STR_LEN - 1] = '\0';
			   memcpy(offheader_pdata->js_offline_message_header->offline_message_header->sender_app_name,app_name,MAX_NAME_STR_LEN);
			}

			if(offheader_pdata->offline_message_id != INVALID_MSG_ID)
			{
				rc = APIResetHeader(offheader_pdata->offline_message_id,offheader_pdata->js_offline_message_header->offline_message_header);
				{
#ifdef REPORT_WARNINGS
                    			Browser_ReportWarning("JSOffheader_setProperty:  failed in JSOFFHEADER_PROP_MSG_NAME with retirn code rc = %d",rc);
#endif
				}
			}
                }
                else
                {
		      jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSOffheader_setProperty:  JS value is invalid");
#endif
                }
                break;

            case JSOFFHEADER_PROP_CLIENT_ADD_HEADER_DATA:
              if (JSVAL_IS_STRING(*rval))
                {
            		app_name = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(*rval));
            		if(app_name != NULL)
            		{
			    if(offheader_pdata->js_offline_message_header->offline_message_header->sender_data != NULL)
			    {
				BROWSER_free(offheader_pdata->js_offline_message_header->offline_message_header->sender_data);
			    }
            		    offheader_pdata->js_offline_message_header->offline_message_header->sender_data = BROWSER_malloc(strlen((const char*)app_name) + 2);
            		    offheader_pdata->js_offline_message_header->offline_message_header->sender_data_size = (ULONG)strlen((const char*)app_name);
			    memcpy(offheader_pdata->js_offline_message_header->offline_message_header->sender_data,app_name,strlen((const char*)app_name));
			    offheader_pdata->js_offline_message_header->offline_message_header->sender_data[strlen((const char*)app_name)] = '\0';
			    offheader_pdata->js_offline_message_header->offline_message_header->sender_data[strlen((const char*)app_name) + 1] = '\0';
			}

			if(offheader_pdata->offline_message_id != INVALID_MSG_ID)
			{
				rc = APIResetHeader(offheader_pdata->offline_message_id,offheader_pdata->js_offline_message_header->offline_message_header);
				{
#ifdef REPORT_WARNINGS
                    			Browser_ReportWarning("JSOffheader_setProperty:  failed in JSOFFHEADER_PROP_CLIENT_ADD_HEADER_DATA with retirn code rc = %d",rc);
#endif
				}
			}
                }
                else
                {
		      jsbRetVal = JS_FALSE;
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning("JSOffheader_setProperty:  JS value is invalid");
#endif
                }

                break;

            default:
#ifdef REPORT_WARNINGS
                Browser_ReportWarning("JSOffheader_setProperty:  invalid tiny id");
#endif
                jsbRetVal = JS_FALSE;
                break;
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSOffheader_setProperty:  JS value is not an int");
#endif
        jsbRetVal = JS_FALSE;
    }

    return jsbRetVal;
}
/*****************************************************************************
*
* Function Name :   JSOffheader_getProperty
* Description   :   Called when the application wants to read the properties of OfflineApplicationMessageHeader object.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                 IN:  obj - Pointer to JavaScript ApplicationManager object
*                 IN:  id  - id of the property to be set
*                 OUT: vp  - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSOffheader_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint slot;
    JSOFFHEADER_PRIVATE* offheader_pdata = NULL;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSOffheader_getProperty \n");
#endif

    offheader_pdata = JS_GetPrivate(cx, obj);
    if ((JSVAL_IS_INT(id))&&(offheader_pdata != NULL))
    {
        slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            case JSOFFHEADER_PROP_MSG_PRIORITY:
                *vp = INT_TO_JSVAL(offheader_pdata->js_offline_message_header->offline_message_header->msg_priority);
                break;

            case JSOFFHEADER_PROP_SENDER_ID:
                *vp = INT_TO_JSVAL(offheader_pdata->js_offline_message_header->offline_message_header->sender_id);
                break;

            case JSOFFHEADER_PROP_RECEIVER_ID:
                *vp = INT_TO_JSVAL(offheader_pdata->js_offline_message_header->offline_message_header->receiver_id);
                break;

            case JSOFFHEADER_PROP_SENDER_APP:
		  *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(offheader_pdata->js_offline_message_header->offline_message_header->sender_app_name)));
                break;

            case JSOFFHEADER_PROP_RECEIVER_APP:
		  *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(offheader_pdata->js_offline_message_header->offline_message_header->receiver_app_name)));
	                break;

            case JSOFFHEADER_PROP_MSG_NAME:
		  *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(offheader_pdata->js_offline_message_header->offline_message_header->msg_name)));
                break;

            case JSOFFHEADER_PROP_CLIENT_ADD_HEADER_DATA:
		  *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(offheader_pdata->js_offline_message_header->offline_message_header->sender_data)));
                break;

            default:
                *vp = JSVAL_VOID;
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSOffheader_getProperty: invalid  property");
#endif

                break;
        }
    }
    else
    {
#ifdef REPORT_WARNINGS
        Browser_ReportWarning("JSOffheader_getProperty: illegal parameter passed/null header queried");
#endif
        jsbRetVal = JS_FALSE;
    }

    return jsbRetVal;
}


/*****************************************************************************
*
* Function Name :   JSOffheader_GetStaticProperty
* Description   :   Called when the application wants to read the static variable of OfflineApplicationMessageHeader object.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                 IN:  obj - Pointer to JavaScript ApplicationManager object
*                 IN:  id  - id of the property to be set
*                 OUT: vp  - Pointer to location to store return value
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSOffheader_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint slot;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSOffheader_GetStaticProperty \n");
#endif

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            case JSOFFHEADER_STATICPROP_LOW:
                *vp = INT_TO_JSVAL(MSG_PRIORITY_LOW);
                break;

            case JSOFFHEADER_STATICPROP_MEDIUM:
                *vp = INT_TO_JSVAL(MSG_PRIORITY_MEDIUM);
                break;

            case JSOFFHEADER_STATICPROP_HIGH:
                *vp = INT_TO_JSVAL(MSG_PRIORITY_HIGH);
                break;

            case JSOFFHEADER_STATICPROP_INVALID:
                *vp = INT_TO_JSVAL(APP_ID_INVALID);
                break;

            case JSOFFHEADER_STATICPROP_ITV:
                *vp = INT_TO_JSVAL(APP_ID_ITV);
                break;

            case JSOFFHEADER_STATICPROP_EPG:
                *vp = INT_TO_JSVAL(APP_ID_EPG);
                break;

            case JSOFFHEADER_STATICPROP_ALL:
                *vp = INT_TO_JSVAL(APP_ID_ALL);
                break;

            default:
                *vp = JSVAL_VOID;
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSOffheader_GetStaticProperty: invalid static property");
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



