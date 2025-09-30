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
*  File Name            :  jsofflineAppMsg.c
*  Author               :  Vinay M
*
*  Description          :  This module implements the Javascript Offline Application
*                               Message object.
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

static JSObject *f_jsofflineAppMsg = NULL;


static JSBool JSofflineAppMsgConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void    JSofflineAppMsgFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSOfflineAppMsg_ReadMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSOfflineAppMsg_ResetMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSOfflineAppMsg_DestroyMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSOfflineAppMsg_GetHeader(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);


/* Instance methods */
static JSFunctionSpec f_jsOfflineAppMsgMethods[] = {
    {"getMessageContent",   JSOfflineAppMsg_ReadMessage,0, 0, 0},
    {"replaceMessageContent", JSOfflineAppMsg_ResetMessage, 1, 0, 0},
    {"destroyMessage", JSOfflineAppMsg_DestroyMessage, 0, 0, 0},
    {"getOfflineApplicationMessageHeader", JSOfflineAppMsg_GetHeader, 0, 0, 0},
    {0}
};


static JSClass f_jsOfflineAppMsgClass = {
    "OfflineApplicationMessage",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSofflineAppMsgFinalizer,
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


static JSBool JSofflineAppMsgConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
#ifdef REPORT_WARNINGS
	Browser_ReportWarning("JS Offine AppMsg objects cannot be created using the \"new xxx()\" construct\n");
#endif
	return JS_FALSE;
}

JSObject *InitJSofflineAppMsgClass(JSContext *cx, JSObject *obj)
{
    f_jsofflineAppMsg = JS_InitClass(cx,
                                    obj, /* Object to create under within hierarchy */
                                    NULL,
                                    &f_jsOfflineAppMsgClass,
                                    JSofflineAppMsgConstruct, /* Constructor */
                                    0,
                                    NULL,
                                    f_jsOfflineAppMsgMethods,
                                    NULL,
                                    NULL);
    return f_jsofflineAppMsg;
}

/*****************************************************************************
*
* Function Name :   CreateJSOfflineAppMsgObject
* Description   :   called from jsappmgr to create a new object
* Arguments     : IN:  cx   - Pointer to JavaScript context
*
* Returns       :  pointer to OfflineApplicationMessage object
*
*****************************************************************************/
JSObject *CreateJSOfflineAppMsgObject(JSContext *cx)
{
    JSObject *jsofflinemsg = NULL;
    JSOFFLINE_APPMSG_PRIVATE* appmsg_pdata = NULL;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("CreateJSOfflineAppMsgObject \n");
#endif

    if (f_jsofflineAppMsg)
    {
	jsofflinemsg = JS_NewObject(cx, &f_jsOfflineAppMsgClass, f_jsofflineAppMsg, NULL);
	if(jsofflinemsg)
	{
          appmsg_pdata = BROWSER_malloc(sizeof(JSOFFLINE_APPMSG_PRIVATE));
          if(appmsg_pdata != NULL)
          {
           	 memset(appmsg_pdata, 0, sizeof(JSOFFLINE_APPMSG_PRIVATE));
          	 appmsg_pdata->js_offline_message_header = BROWSER_malloc(sizeof(JS_OFFLINE_MSG_HEADER));

               if(appmsg_pdata->js_offline_message_header)
               {
		     appmsg_pdata->js_offline_message_header->offline_message_header = BROWSER_malloc(sizeof(OFFLINE_MSG_HEADER));
		     appmsg_pdata->js_offline_message_header->ref_count = 1;
		     if(appmsg_pdata->js_offline_message_header->offline_message_header != NULL)
		     {
	                   memset(appmsg_pdata->js_offline_message_header->offline_message_header, 0, sizeof(OFFLINE_MSG_HEADER));

	                   appmsg_pdata->js_offline_message_header->offline_message_header->msg_priority 			= MSG_PRIORITY_LOW;
	                   appmsg_pdata->js_offline_message_header->offline_message_header->receiver_id  			= APP_ID_ALL;
	                   appmsg_pdata->js_offline_message_header->offline_message_header->sender_id              		= APP_ID_INVALID;
	                   appmsg_pdata->payload																	= NULL;
	                   appmsg_pdata->js_offline_message_header->offline_message_header->sender_data 			= NULL;
		     }
		     else
	            {
	                   Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSOfflineAppMsgObject: appmsg_pdata->js_offline_message_header->offline_message_header");
	            }
               }
               else
               {
                   Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"CreateJSOfflineAppMsgObject: appmsg_pdata->js_offline_message_header");
               }

           	 JS_SetPrivate(cx, jsofflinemsg, appmsg_pdata);

          }
          else
          {
            	 Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE*)"CreateJSAppMgrObject: BROWSER_malloc failed for JSAPPMGR_PRIVATE");
          }
	}
    }
    return jsofflinemsg;
}

/*****************************************************************************
*
* Function Name :   JSOfflineAllocatePayload
* Description   :   called from jsappmgr to allocate size of OfflineApplicationMessage payload
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                        IN:  obj  - Pointer to JavaScript ApplicationManager object
		            IN:  the size of message to be allocated
* Changes       :
*
* Returns:	JS_TRUE or JS_FALSE if there was a problem
*****************************************************************************/
JSBool JSOfflineAllocatePayload(JSContext *cx,JSObject* obj,ULONG msg_size)
{

    JSBool jsbSuccess = JS_FALSE;
    JSOFFLINE_APPMSG_PRIVATE* appmsg_pdata = NULL;

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSOfflineAllocatePayload \n");
#endif

    if (f_jsofflineAppMsg)
    {
        appmsg_pdata = JS_GetPrivate(cx, obj);
        if(appmsg_pdata->payload)
        {
            BROWSER_free(appmsg_pdata->payload);
            appmsg_pdata->payload = NULL;
        }
	 else
	 {
#ifdef REPORT_WARNINGS
            Browser_ReportWarning("JSOfflineAllocatePayload:  payload is NULL...will be allocated in this method...");
#endif
	 }
        appmsg_pdata->payload= BROWSER_malloc((size_t)(msg_size + 2));

        if(appmsg_pdata->payload)
        {
            memset(appmsg_pdata->payload, 0, (size_t)(msg_size + 2));
            jsbSuccess = JS_TRUE;
        }
        else
        {
            Browser_ReportError(ERROR_NO_MEMORY_LEFT, (UBYTE *)"JSOfflineAllocatePayload: pdata->offline_message");
        }

    }
	return jsbSuccess;
}


/*****************************************************************************
*
* Function Name :   JSofflineAppMsgFinalizer
* Description   :   Finalizer (destructor) for JS OfflineApplicationMessage objects.
*                   Called when the JS engine destroys the object.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                       IN:  obj  - Pointer to JavaScript OfflineApplicationMessage object
*
* Changes       :
* Returns       :   none
*
*****************************************************************************/
static void JSofflineAppMsgFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSOFFLINE_APPMSG_PRIVATE *pdata;
#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString("JSofflineAppMsgFinalizer \n");
#endif
    pdata = JS_GetPrivate(cx, obj);
    if (pdata != NULL)
    	{
		if(pdata->js_offline_message_header != NULL)
		{
			pdata->js_offline_message_header->ref_count--;

			if(pdata->js_offline_message_header->ref_count == 0)
			{
			 	if(pdata->js_offline_message_header->offline_message_header != NULL)
			 	{
				    if(pdata->js_offline_message_header->offline_message_header->sender_data != NULL)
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
		if(pdata->payload)
		{
			BROWSER_free(pdata->payload);
			pdata->payload = NULL;
		}
		BROWSER_free(pdata);

    	}

}

/*****************************************************************************
*
* Function Name :   JSOfflineAppMsg_ReadMessage
* Description   :   Called when the application wants to read the message payload.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                        IN:  obj - Pointer to JavaScript OfflineApplicationMessage object
*                        IN:  argc  - no of arguments 0
*                      OUT: rval  - Pointer to location of the message payload.
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSOfflineAppMsg_ReadMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
      JSBool jsbSuccess = JS_FALSE;
      JSOFFLINE_APPMSG_PRIVATE *pdata_appmsg;
#ifdef OUTPUT_DEBUG_INFO
      DEBUG_OutputDebugString("JSofflineAppMsgFinalizer \n");
#endif
      pdata_appmsg = JS_GetPrivate(cx, obj);
      if(pdata_appmsg->payload)
  	   *rval  = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)(pdata_appmsg->payload)));
      else
      	{
#ifdef REPORT_WARNINGS
	   Browser_ReportWarning("JSOfflineAppMsg_ReadMessage-> payload is NULL \n");
#endif
      	}
      jsbSuccess = JS_TRUE;
      return jsbSuccess;
}


/*****************************************************************************
*
* Function Name :   JSOfflineAppMsg_GetHeader
* Description   :   Called when the application wants to get the message header
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                        IN:  obj - Pointer to JavaScript OfflineApplicationMessage object
*                        IN:  argc  - no of arguments 0
*                      OUT: rval  - Pointer to header of the message.
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSOfflineAppMsg_GetHeader(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_FALSE;
	JSObject *jsOfflineheader = NULL;
	JSOFFHEADER_PRIVATE* pdata_header = NULL;
	JSOFFLINE_APPMSG_PRIVATE* pdata_appmsg = NULL;
#ifdef OUTPUT_DEBUG_INFO
       DEBUG_OutputDebugString("JSOfflineAppMsg_GetHeader \n");
#endif

	jsOfflineheader = CreateJSOfflineHeaderObject(cx);
	if(jsOfflineheader != NULL)
	{
		pdata_header = JS_GetPrivate(cx, jsOfflineheader);
		pdata_appmsg = JS_GetPrivate(cx, obj);
		pdata_header->js_offline_message_header = pdata_appmsg->js_offline_message_header;
		pdata_header->js_offline_message_header->ref_count++;
		pdata_header->offline_message_id = pdata_appmsg->offline_message_id;
		*rval = OBJECT_TO_JSVAL(jsOfflineheader);
		jsbSuccess = JS_TRUE;
	}
	else
	{
		*rval = OBJECT_TO_JSVAL((JSObject *)NULL);
	}
	return jsbSuccess;

}



/*****************************************************************************
*
* Function Name :   JSOfflineAppMsg_ResetMessage
* Description   :   Called when the application wants to reset the message payload.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                        IN:  obj - Pointer to JavaScript OfflineApplicationMessage object
*                        IN:  argc  - no of arguments 1
*			     IN:  argv[0] is the message payload string to be reset
*                 OUT: rval  - 0 if successful
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSOfflineAppMsg_ResetMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
      STATUS rc = ERROR;
      JSBool jsbSuccess = JS_FALSE;
      USHORT msg_id = 0;
      UBYTE* payload;
      JSOFFLINE_APPMSG_PRIVATE *pdata_appmsg;
#ifdef OUTPUT_DEBUG_INFO
      DEBUG_OutputDebugString("JSOfflineAppMsg_ResetMessage \n");
#endif
      pdata_appmsg = JS_GetPrivate(cx, obj);

      msg_id = pdata_appmsg->offline_message_id;
      payload = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

      if((argc == 1)&& (JSVAL_IS_STRING(argv[0])))
      {
          if(JSOfflineAllocatePayload(cx,obj,(ULONG)strlen((const char*)payload)))
          {
              rc = APIResetPayload(msg_id, payload, (ULONG)strlen((const char*)payload));
              *rval = INT_TO_JSVAL(rc);
              if(rc == OK)
              {
          	    pdata_appmsg->payload = payload;
          	    pdata_appmsg->js_offline_message_header->offline_message_header->msg_size = (ULONG)strlen((const char*)payload);
          	    jsbSuccess = JS_TRUE;
              }
              else
              {
#ifdef REPORT_WARNINGS
		    Browser_ReportWarning("JSOfflineAppMsg_ResetMessage-> failed to reset payload \n");
#endif
              }
          }
          else
      	   {
#ifdef REPORT_WARNINGS
      	        Browser_ReportWarning("JSOfflineAppMsg_ResetMessage-> couldnt allocate memory for payload \n");
#endif
          }
      }
      else
      {
#ifdef REPORT_WARNINGS
      	   Browser_ReportWarning("JSOfflineAppMsg_ResetMessage-> illegal arguments passed \n");
#endif
      }
      return jsbSuccess;
}

/*****************************************************************************
*
* Function Name :   JSOfflineAppMsg_DestroyMessage
* Description   :   Called when the application wants to destroy the message payload.
*
* Arguments     : IN:  cx  - Pointer to JavaScript context
*                        IN:  obj - Pointer to JavaScript OfflineApplicationMessage object
*                        IN:  argc  - no of arguments 0
*                        OUT: rval  - 0 if successful
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/

static JSBool JSOfflineAppMsg_DestroyMessage(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	STATUS rc = ERROR;
	JSBool jsbSuccess = JS_TRUE;
	SHORT msg_id = 0;
	JSOFFLINE_APPMSG_PRIVATE *pdata_appmsg;
#ifdef OUTPUT_DEBUG_INFO
       DEBUG_OutputDebugString("JSOfflineAppMsg_DestroyMessage \n");
#endif
	pdata_appmsg = JS_GetPrivate(cx, obj);
	msg_id = pdata_appmsg->offline_message_id;
	rc = APIDeleteOfflineMessage(msg_id);
	if(rc == OK)
	{
		*rval = INT_TO_JSVAL(rc);
		pdata_appmsg->js_offline_message_header->ref_count--;
		if(pdata_appmsg->js_offline_message_header->ref_count == 0)
		{
			if(pdata_appmsg->js_offline_message_header->offline_message_header)
			{
				if(pdata_appmsg->js_offline_message_header->offline_message_header->sender_data_size != 0)
				{
					BROWSER_free(pdata_appmsg->js_offline_message_header->offline_message_header->sender_data);
					pdata_appmsg->js_offline_message_header->offline_message_header->sender_data = NULL;
				}

				BROWSER_free(pdata_appmsg->js_offline_message_header->offline_message_header);
				pdata_appmsg->js_offline_message_header->offline_message_header = NULL;
			}
		       BROWSER_free(pdata_appmsg->js_offline_message_header);
			pdata_appmsg->js_offline_message_header = NULL;
		}
		else
		{
			pdata_appmsg->js_offline_message_header = NULL;
		}
		BROWSER_free(pdata_appmsg->payload);
		pdata_appmsg->payload = NULL;

	}
	else
	{
#ifdef REPORT_WARNINGS
	     Browser_ReportWarning("JSOfflineAppMsg_DestroyMessage-> failed to destory offline message--ERROR CODE IS %d \n",rc);
#endif
	}

	return jsbSuccess;
}



