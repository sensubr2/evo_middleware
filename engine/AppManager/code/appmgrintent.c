/*****************************************************************************
*  Copyright (c) 2013  : Cisco Systems Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Application Manager
*  Task/Module Name    :
*  File Name           :  appmgrintent.c
*  Author              :  sarathkumars
*  Originated          :
*
*  Description         : Web intent Implementation
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:    $$Date:    $
*
****************************************************************************/

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>
#ifdef FEATURE_CMAF
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "applog.h"
#include "apiofs.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_dlist.h"

#include "applist.h"
#include "appmgr_client_internal.h"

#include "appmgrintent.h"

#include "apitype.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_json_int.h"
#include "systemutil_json.h"
#include "vws_common.h"
#include "vws_json.h"
#include "vws_context.h"
#include "apirtc.h"

#define APPMGR_INTENT_LIST_SIZE (MAX_ALLOWED_INTERNAL_QUEUE_SIZE >> 1)
#define TIME_OUT_IN_SECONDS 10
#define TIME_OUT_IN_TICKS (TIME_OUT_IN_SECONDS *  100) /*approximate*/
#define APPMGR_INTENT_EVENT_SIZE (100)

typedef enum
{
	FOUND_AND_CONTINUE = -1,
	FOUND_AND_BREAK = 0,
	NOT_FOUND_AND_CONTINUE = 1
}COMPARE_STATUS;

typedef enum
{
	INTENT_STATE_REQUESTED,
	INTENT_STATE_PENDING,
	INTENT_STATE_ZOMBIE
}INTENT_STATE;

typedef STATUS (*JSONCreator) (VWS_JSON_Context_t *json_context, void *intent);
typedef struct
{
	INTENT_STATE state;
	INTENT_STATUS status;
	ULONG handle;
	Intent *intent ;    
	ApplicationInfo *receiver; 
	void *extradata; 
	UBYTE *result;
	ULONG timestamp;
	JSONCreator payload_creator;	
	APPMGRWebIntentResponseListener callback;
}APPMGRWebIntents;

typedef COMPARE_STATUS (*compareFunc) (void *dataleft, void *dataright);

static SYSTEMUTIL_DLIST_List_t f_pending_intents_list = NULL;
static APPMGRWebIntentRequestListener f_intentlistener_html = NULL;
static APPMGRWebIntentRequestListener f_intentlistener_java = NULL;
static BOOLEAN f_enable_intent_notification = FALSE;
static ULONG f_listitemhandle = 0;


extern SYSTEMUTIL_CTX_Context f_appmgr_ctx;
extern STATUS APPMGR_ListFindApplicationGeneric(SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t compare, void *data, ULONG *appHandle, ApplicationInfo **listAppInfo);

static STATUS AppMgrPostIntentNotification(APPMGRWebIntents *appmgrintent);
static STATUS AppMgrPostWebIntentRequest(ULONG event, void* payload);
static STATUS AppMgrPostWebIntentResult(ULONG event, void* payload);
static STATUS AppMgrCleanupIntentList(ULONG event,  void* payload);


static STATUS APPMGRIntentList_Add(APPMGRWebIntents *intent, ULONG *handle);
static STATUS APPMGRIntentList_Remove( SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t compare, void *data, APPMGRWebIntents **intent);
static STATUS APPMGRIntentList_GetIntents(compareFunc compare, void *data, APPMGRWebIntents **intents, ULONG *nintens);
static STATUS APPMGRIntentList_GetNumberOfItems(ULONG *nitems);


static APPMGR_WI_STATUS  AppMgrWebIntent_create(Intent *intent, void *extradata, APPMGRWebIntentResponseListener callback, APPMGRWebIntents **intent_out);
static STATUS AppMgrWebIntent_destroy(APPMGRWebIntents *appmgrintent);
static STATUS clone_intent(Intent *mother, Intent **cloned_intent);
static void delete_intent( Intent *intent);

static STATUS createJSONForIntentRequest(VWS_JSON_Context_t* json_resp, APPMGRWebIntents *intent);
static STATUS createJSONFromIntent(VWS_JSON_Context_t *json_resp, Intent *intent);
static STATUS createJsonErrorPayload_timeOut(VWS_JSON_Context_t *json_resp, APPMGRWebIntents *intent);
static STATUS createJsonErrorPayload_deadApp(VWS_JSON_Context_t *json_resp, APPMGRWebIntents *intent);


static BOOLEAN is_alive(ApplicationInfo *appinfo);
static BOOLEAN isSlotAvailable(void);
static STATUS MarkIntents(compareFunc filter, void *filter_data, JSONCreator json_creator);
static STATUS ReapZombieIntents(void);


static int32_t find_app_using_intents(const void *listitem, const void *data );
static int32_t find_live_app_using_intents( const void *listitem, const void *servicename );
static COMPARE_STATUS find_intents_using_handle(void *dataleft, void *data);
static COMPARE_STATUS find_requested_intents_for_html(void *dataleft, void *data);
static COMPARE_STATUS find_time_expired_intents(void *dataleft, void *data);
static COMPARE_STATUS find_intents_for_deadapps(void *dataleft, void *data);
static COMPARE_STATUS find_zombie_intents(void *dataleft, void *data);
static void append_intent_response_metadata(UBYTE *result_data, APPMGRWebIntents * appmgrintent);


static STATUS getCurrentTime(ULONG *time);




#define APPMGR_INTENT_MEM_ALLOC_FN  APIMalloc
#define APPMGR_INTENT_MEM_FREE_FN APIFree

#define get_intent_listitem_handle() (++f_listitemhandle ? f_listitemhandle : f_listitemhandle++)
#define APPMGR_INTENT_ALLOCATE(size) 	APPMGR_INTENT_MEM_ALLOC_FN(size)
#define APPMGR_INTENT_FREE(ptr) 		if(ptr){APPMGR_INTENT_MEM_FREE_FN(ptr);ptr = NULL;} 

#ifndef APPMGR_DBG
#define APPMGR_DBG(params) 
#endif

#ifndef APPMGR_ENTRY_DBG
#define APPMGR_ENTRY_DBG(params) 
#endif

#ifndef APPMGR_EXIT_DBG
#define APPMGR_EXIT_DBG(params) 
#endif
#define APPMGR_INTENT_LOG(params)



void APPMGRDeleteIntent(Intent *intent)
{
	if(intent)
	{
		APPMGR_INTENT_FREE(intent->intentAction);
		APPMGR_INTENT_FREE(intent->intentType);
		APPMGR_INTENT_FREE(intent->intentData);
	}
	APPMGR_INTENT_FREE(intent);
}

APPMGR_WI_STATUS APPMGRConvertApplicationMessageToWIResponse(UBYTE *data , ULONG *handle , UBYTE **response , INTENT_STATUS *status)
{
	APPMGR_WI_STATUS ret = APPMGR_WI_STATUS_ERROR;
	SYSTEMUTIL_CTX_Context ctx;
	SYSTEMUTIL_JSON_Item  rootJsonItem;
	SYSTEMUTIL_JSON_Item  json_item;
	UBYTE *str = NULL;
	ULONG hndl = 0;
	UBYTE *resp = NULL;
	INTENT_STATUS stat; 
	do
	{
		if(!handle || !response || !data || !status)
		{
			EPGE_ERROR_DBG(("failed Invalid Args"));
			break;
		}
		*response = NULL;
		if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&ctx, (SYSTEMUTIL_CTX_AllocMemFunc)APPMGR_INTENT_MEM_ALLOC_FN,
					(SYSTEMUTIL_CTX_FreeMemFunc) APPMGR_INTENT_MEM_FREE_FN,NULL,NULL)))
		{
			EPGE_ERROR_DBG(("failed to create the context."));
			break;
		}
		if(!(rootJsonItem = SYSTEMUTIL_JSON_Parse((char *)data, ctx)))
		{
			EPGE_ERROR_DBG(("Parsing error from JSON"));
			break;
		}
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_FIELD_WEBINTENT_HANDLE)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: couldnt find intent action"));
			break;
		}
		hndl = SYSTEMUTIL_JSON_Item_GetUInt32(json_item);
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_FIELD_WEBINTENT_STATUS)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: couldnt find intent action"));
			break;
		}
		stat = SYSTEMUTIL_JSON_Item_GetUInt32(json_item);
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_FIELD_INTENT_RESPONSE)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: couldnt find intent response"));
			break;
		}
		if((str = SYSTEMUTIL_JSON_PrintUnformatted(json_item,ctx)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: Invalid value for %s \n", JSON_FIELD_INTENT_RESPONSE));
			break;
		}
		CloneString((char **)&resp, (char *)str);
		APPMGR_INTENT_FREE(str);
		if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Item_Delete(rootJsonItem)))
		{
			EPGE_ERROR_DBG(("Failed to free JSON object"));
			break;
		}
		if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextDestroy(ctx)))
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse : failed to destroy the context."));
			break;
		}
		*handle = hndl;
		*response = resp;
		*status = stat;
		ret = APPMGR_WI_STATUS_OK;
	}while(0);
	if(ret == APPMGR_WI_STATUS_ERROR)
	{
		APPMGR_INTENT_FREE(resp);
	}
	return ret;
}
APPMGR_WI_STATUS APPMGRConvertApplicationMessageToWIRequest(UBYTE* data, Intent **intent_in)
{
	APPMGR_WI_STATUS status = APPMGR_WI_STATUS_ERROR;
	SYSTEMUTIL_CTX_Context ctx;
	SYSTEMUTIL_JSON_Item  rootJsonItem;
	SYSTEMUTIL_JSON_Item  json_item;
	Intent *intent = NULL;
	UBYTE *str = NULL;
	do
	{
		if(!data || !intent_in)
		{
			EPGE_ERROR_DBG(("failed Invalid Args"));
			break;
		}
		*intent_in = NULL;
		if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&ctx, (SYSTEMUTIL_CTX_AllocMemFunc)APPMGR_INTENT_MEM_ALLOC_FN,
					(SYSTEMUTIL_CTX_FreeMemFunc) APPMGR_INTENT_MEM_FREE_FN,NULL,NULL)))
		{
			EPGE_ERROR_DBG(("failed to create the context."));
			break;
		}
		if(!(rootJsonItem = SYSTEMUTIL_JSON_Parse((char *)data, ctx)))
		{
			EPGE_ERROR_DBG(("Parsing error from JSON"));
			break;
		}
		intent = (Intent *) APPMGR_INTENT_ALLOCATE(sizeof(Intent));
		if(!intent)
		{
			EPGE_ERROR_DBG(("Memory failure"));
			break;
		}
		memset(intent, 0 , sizeof(Intent));
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_FIELD_INTENT_ACTION)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: couldnt find intent action"));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: Invalid value for %s \n", JSON_FIELD_INTENT_ACTION));
			break;
		}
		CloneString((char **)&intent->intentAction, (char *)str);
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_FIELD_INTENT_TYPE)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: couldnt find intent type"));
			break;
		}
		if ((str = (UBYTE*)SYSTEMUTIL_JSON_Item_GetString(json_item)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: Invalid value for %s \n", JSON_FIELD_INTENT_TYPE));
			break;
		}
		CloneString((char **)&intent->intentType, (char *)str);
		if ((json_item = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_FIELD_INTENT_DATA)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: couldnt find intent data"));
			break;
		}
		if((str = SYSTEMUTIL_JSON_PrintUnformatted(json_item,ctx)) == NULL)
		{
			EPGE_ERROR_DBG(("APPMGRConvertApplicationMessageToWIResponse: Invalid value for %s \n", JSON_FIELD_INTENT_DATA));
			break;
		}
		CloneString((char **)&intent->intentData, (char *)str);
		APPMGR_INTENT_FREE(str);
		if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_JSON_Item_Delete(rootJsonItem)))
		{
			EPGE_ERROR_DBG(("Failed to free JSON object"));
			break;
		}
		if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextDestroy(ctx)))
		{
			EPGE_ERROR_DBG(("failed to destroy the context."));
			break;
		}
		status = APPMGR_WI_STATUS_OK;
		*intent_in = intent;
	}while(0);
	if(status == APPMGR_WI_STATUS_ERROR)
	{
		APPMGRDeleteIntent(intent);
	}
	return status;
}

APPMGR_WI_STATUS APPMGRWebIntent_Init(void)
{
	APPMGR_WI_STATUS ret = APPMGR_WI_STATUS_ERROR;
	APPMGR_ENTRY_DBG( ( "APPMGRWebIntent_Init: start"));
	if(f_appmgr_ctx && !f_pending_intents_list)
	{
		if ( SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Create( &f_pending_intents_list, f_appmgr_ctx, APPMGR_INTENT_LIST_SIZE ) )
		{
			APPMGRRegisterForEventNotify(APPMGR_EV_WEBINTENT_SEND, AppMgrPostWebIntentRequest);
			APPMGRRegisterForEventNotify(APPMGR_EV_WEBINTENT_SEND_RESULT, AppMgrPostWebIntentResult);
			APPMGRRegisterForEventNotify(APPMGR_EV_WEBINTENT_CLEANUP_LIST, AppMgrCleanupIntentList);
			ret = APPMGR_WI_STATUS_OK;
		}
		else
		{
			APPMGR_DBG( ( "APPMGRWebIntent_Init: Intent List creation Failed"));
		}
	}
	APPMGR_EXIT_DBG( ( "APPMGRWebIntent_Init: Ends[%d]", ret));
	return ret;
}



APPMGR_WI_STATUS APPMGRRegisterWebIntentListener(APPMGRWebIntentRequestListener listener)
{
	f_intentlistener_html = listener;
	return APPMGR_WI_STATUS_OK;
}

APPMGR_WI_STATUS APPMGRRegisterWebIntentListenerForVMEngine(APPMGRWebIntentRequestListener listener)
{
	f_intentlistener_java = listener;
	return APPMGR_WI_STATUS_OK;
}


APPMGR_WI_STATUS APPMGRRemoveWebIntentListener(void)
{
	f_intentlistener_html = NULL;
	return APPMGR_WI_STATUS_OK;
}

APPMGR_WI_STATUS APPMGRRemoveWebIntentListenerForVMEngine(void)
{
	f_intentlistener_java = NULL;
	return APPMGR_WI_STATUS_OK;
}

APPMGR_WI_STATUS APPMGREnableIntentNotification(BOOLEAN arg)
{
	APPMGRWebIntents *array[APPMGR_LIST_MAX_PENDING_INTENTS] = {0};
	ULONG nintents = 0;
	APPMGR_WI_STATUS stat = APPMGR_WI_STATUS_OK;
	ULONG i = 0;

	APPMGR_ENTRY_DBG( ( "APPMGREnableIntentNotificationforHTMLEngine: Start"));
	f_enable_intent_notification = arg;
	if(f_enable_intent_notification == TRUE)
	{
		APPMGR_DBG( ( "APPMGREnableIntentNotificationforHTMLEngine: Enabling notification"));
		if(APPMGRIntentList_GetIntents(find_requested_intents_for_html, NULL, (APPMGRWebIntents **)(&array), &nintents) == OK && nintents > 0)
		{
			for(;i < nintents; i ++)
			{
				APPMGR_DBG(("APPMGREnableIntentNotificationforHTMLEngine: Sending notifcation for intent = %p\n", array[i]));
		        	if (APPMGRPostSelfEvent(APPMGR_EV_WEBINTENT_SEND, (void *)&(array[i]), sizeof(APPMGRWebIntents *)) != OK)
				{
					stat = APPMGR_WI_STATUS_ERROR;
				}
			}
		}
	}
	APPMGR_EXIT_DBG( ( "APPMGREnableIntentNotificationforHTMLEngine: Ends[%d]", stat));
	return stat;
}


APPMGR_WI_STATUS APPMGRSendWebIntent(Intent *intent, void *extradata, APPMGRWebIntentResponseListener callback)
{
	APPMGRWebIntents* appmgrintent = NULL;
	APPMGR_WI_STATUS status = APPMGR_WI_STATUS_ERROR;
	ULONG handle = 0;

	APPMGR_ENTRY_DBG( ( "APPMGRSendWebIntent: start = Callback = %p", callback));
	do
	{
		if(isSlotAvailable() == FALSE)
		{
			APPMGR_DBG( ( "APPMGRSendWebIntent: Queue Full"));
			status = APPMGR_WI_STATUS_QUEUEFULL;
			break;
		}
		if((status = AppMgrWebIntent_create(intent, extradata, callback, &appmgrintent)) != APPMGR_WI_STATUS_OK)
		{
			APPMGR_DBG( ( "APPMGRSendWebIntent: Couldnt create appmgrWebIntent"));
			break;
		}
		if (APPMGRIntentList_Add(appmgrintent, &handle) != OK)
		{
			APPMGR_DBG( ( "APPMGRSendWebIntent: Adding to the list failed"));
			break;
		}
		if(is_alive(appmgrintent->receiver) == FALSE)
		{
			APPMGR_DBG( ( "APPMGRSendWebIntent: Application is not alive"));
			status = APPMGR_WI_STATUS_APP_NOT_ALIVE;
			break;
		}
		if(APPMGRPostSelfEvent(APPMGR_EV_WEBINTENT_SEND, &appmgrintent, sizeof(APPMGRWebIntents *)) != OK)
		{
			APPMGR_DBG( ( "APPMGRSendWebIntent: Posting notificatino failed..Removing %u ", handle));
			APPMGRIntentList_Remove((SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) find_intents_using_handle, &handle, &appmgrintent);
			break;
		}
		status = APPMGR_WI_STATUS_OK;
	}while(0);
	
	if(status != APPMGR_WI_STATUS_OK)
	{
		AppMgrWebIntent_destroy(appmgrintent);
	}

	APPMGR_EXIT_DBG( ( "APPMGRSendWebIntent: Ends[%d]", status));
	return status;
}

APPMGR_WI_STATUS APPMGRSendWebIntentResponse(UBYTE *result, ULONG intent_handle, INTENT_STATUS status)
{
	APPMGR_WI_STATUS ret = APPMGR_WI_STATUS_ERROR;
	APPMGRWebIntents *appmgrintent = NULL;
	APPMGR_ENTRY_DBG(("APPMGRSendWebIntentResponse: Start")); 
	do
	{
		if(!result || (intent_handle == INVALID_INTENT_LIST_HANDLE))
		{
			APPMGR_DBG(("APPMGRSendWebIntentResponse: NULL params"));
			ret = APPMGR_WI_STATUS_PARAM_ERROR;
			break;
		}
		if(APPMGRIntentList_Remove((SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) find_intents_using_handle, &intent_handle, &appmgrintent) != OK)
		{
			APPMGR_DBG(("APPMGRSendWebIntentResponse: Couldnt remove intent from the list"));
			break;
		}
        append_intent_response_metadata(result, appmgrintent);
		appmgrintent->status = status;
		APPMGR_DBG(("APPMGRSendWebIntentResponse: Posting result data = %s handle = %u status = %d \n", result, intent_handle, status));
		if (APPMGRPostSelfEvent(APPMGR_EV_WEBINTENT_SEND_RESULT, (void *)&(appmgrintent), sizeof(APPMGRWebIntents *))!= OK)		
		{
			APPMGR_DBG(("APPMGRSendWebIntentResponse: Posting event failed"));
		}
		ret = APPMGR_WI_STATUS_OK;
	}while(0);
	APPMGR_EXIT_DBG(("APPMGRSendWebIntentResponse: Ends [%d]", ret));
	return ret;
}


static STATUS AppMgrCleanupIntentList(ULONG event,  void* payload)
{
	APPMGR_DBG(("AppMgrCleanupIntentList : Received notification for further cleanp"));
	APPMGRWebIntentCleanup();
	return OK;
}


/*
 * This function removes all the timed out and invalid intents from the pending queue. The sender will be notified
 * with an intent response with a proper message , when it s removed fromt the queue.
 * */

APPMGR_WI_STATUS  APPMGRWebIntentCleanup()
{
#ifdef FEATURE_OVERLAY_APP	
	APPMGR_APPLICATION_INFO ctx;
	ApplicationInfo appinfo;
#endif	
	ULONG current_time = 0;

	if(getCurrentTime(&current_time) == OK)
	{
		APPMGR_DBG(("APPMGRWebIntentCleanup : Cleaning up time expired intents"));
		MarkIntents(find_time_expired_intents, &current_time, (JSONCreator)createJsonErrorPayload_timeOut);

	}
#ifdef FEATURE_OVERLAY_APP	
	do
	{
		memset(&ctx, 0 , sizeof(APPMGR_APPLICATION_INFO));
		memset(&appinfo, 0 , sizeof(ApplicationInfo));

		if(APPMGRGetOverlayApplicationInfo(&ctx)!= OK /*Fails if overlay state is UNDEFINED*/
		|| ctx.current_state == APPMGR_APP_STATE_DESTROYED)
		{
			APPMGR_DBG(("APPMGRWebIntentCleanup :Current app is not PAIT based or no app is alive. Deleting all the intents except for EPG"));
			appinfo.appID = DEFAULT_EPG_APP_ID;
			appinfo.providerID= DEFAULT_EPG_PROVIDER_ID;
		}
		else
		{
			APPMGR_DBG(("APPMGRWebIntentCleanup : Current app is PAIT based"));
			appinfo.appID = ctx.application_id;
			appinfo.providerID= ctx.provider_id;
		}
		MarkIntents(find_intents_for_deadapps,&appinfo, (JSONCreator)createJsonErrorPayload_deadApp);
	}while(0);
#endif
	ReapZombieIntents();
	return OK;
}
/*
  To retrieve intent details using intent handle during "on Intent" Notifaction.
  The caller is expected to have received the intent_handle and required memory
  size before invoking this API. Clean up intent_handle and its asssociated
  buffers would happen only on intent response processing or on time out.
 */
APPMGR_WI_STATUS APPMGRGetIntentDataUsingHandle(ULONG intent_handle, UBYTE *json_string, ULONG buffer_length)
{
	APPMGR_WI_STATUS ret = APPMGR_WI_STATUS_ERROR;
	STATUS stat = ERROR;
	APPMGRWebIntents *appmgrintent = NULL;
	VWS_JSON_Context_t json_resp = {0};
	ULONG nintents = 0;

	do
	{
		if(!json_string)
		{
			APPMGR_DBG( ( "APPMGRGetIntentDataUsingHandle: Invalid args"));
			break;
		}
		stat = APPMGRIntentList_GetIntents(find_intents_using_handle, &intent_handle, (APPMGRWebIntents **)(&appmgrintent), &nintents);
		if(nintents <= 0)
		{
			APPMGR_DBG( ( "APPMGRGetIntentDataUsingHandle: intent_handle[%d] not found in list",intent_handle));
			break;
		}
		if(!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_resp)))
		{
			APPMGR_DBG( ( "APPMGRGetIntentDataUsingHandle: Couldnt create JSON context"));
			break;
		}
		if(createJSONForIntentRequest(&json_resp, appmgrintent) != OK)
		{
			APPMGR_DBG( ( "APPMGRGetIntentDataUsingHandle: Couldnt create JSON string"));
			VWS_JSON_Context_Term(&json_resp);
			break;
		}
		if(json_resp.offset >= buffer_length)
		{
			APPMGR_DBG( ( "APPMGRGetIntentDataUsingHandle: buffer not enough json_length[%d] buffer_length[%d] ",json_resp.offset, buffer_length));
			VWS_JSON_Context_Term(&json_resp);
			break;
		}
		memcpy(json_string, json_resp.buffer, json_resp.offset);
		json_string[json_resp.offset] = '\0';
		ret = APPMGR_WI_STATUS_OK;
		VWS_JSON_Context_Term(&json_resp);
	}while(0);
	return ret;
}
/*Creates a JSON request string and invokes the engine call back
* in param : appmgrintent -->intent to be served
*/
static STATUS AppMgrPostIntentNotification(APPMGRWebIntents *appmgrintent)
{
	STATUS stat = ERROR;
	VWS_JSON_Context_t json_resp = {0};
	UBYTE json_buf[APPMGR_INTENT_EVENT_SIZE] = {0};
	
	APPMGR_ENTRY_DBG(("AppMgrPostIntentNotification: Start [%p]", appmgrintent));

	do
	{
		if(!appmgrintent)
		{
			APPMGR_DBG( ( "AppMgrPostIntentNotification: Invalid args"));
			break;
		}
		if(!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_resp)))
		{
			APPMGR_DBG( ( "AppMgrPostIntentNotification: Couldnt create JSON context"));
			break;
		}
		if(createJSONForIntentRequest(&json_resp, appmgrintent) != OK)
		{
			APPMGR_DBG( ( "AppMgrPostIntentNotification: Couldnt create JSON string"));
			VWS_JSON_Context_Term(&json_resp);
			break;
		}

			if(appmgrintent->receiver->type== APPTYPE_JAVA && f_intentlistener_java)
			{
				APPMGR_DBG( ( "AppMgrPostIntentNotification: Launching Java Callback json = %s", json_resp.buffer));
				stat = f_intentlistener_java((UBYTE *)json_resp.buffer, strlen(json_resp.buffer)+1);
				appmgrintent->state = INTENT_STATE_PENDING;
			}
			else if(appmgrintent->receiver->type == APPTYPE_HTML && f_intentlistener_html && f_enable_intent_notification == TRUE)
			{
				APPMGR_DBG( ( "AppMgrPostIntentNotification: Launching HTML Callback json = %s", json_resp.buffer));
				sprintf((char*)json_buf,"{\"%s\":%ld,\"%s\":%d}",JSON_FIELD_WEBINTENT_HANDLE, appmgrintent->handle, JSON_FIELD_WEBINTENT_SIZE, json_resp.offset);
				APPMGR_DBG(("Constructed smaller Intent msg [%s]\n", json_buf));
				stat = f_intentlistener_html((UBYTE *)json_buf, strlen((const char*)json_buf)+1);
				appmgrintent->state = INTENT_STATE_PENDING;
			}
			else if(appmgrintent->receiver->type == APPTYPE_HTML && f_intentlistener_html && f_enable_intent_notification == FALSE)
			{
				APPMGR_DBG( ( "AppMgrPostIntentNotification: HTML Application is not alive.Will be notified when set to TRUE"));
				stat = OK;
			}
			else
			{
				APPMGR_DBG( ( "AppMgrPostIntentNotification : Couldnt find a callback to invoke"));
				
			}
		VWS_JSON_Context_Term(&json_resp);
	}while(0);
	
	APPMGR_EXIT_DBG(("AppMgrPostIntentNotification: Ends"));
	return stat;
}


/*Invoked after the a self post : Web intent request*/
static STATUS AppMgrPostWebIntentRequest(ULONG event,  void* payload)
{
	AppMgrPostIntentNotification(*((APPMGRWebIntents **)payload));
	return OK;
}

/*Invoked after the a self post : Web intent result*/
static STATUS AppMgrPostWebIntentResult(ULONG event, void* payload)
{
	STATUS status = ERROR;
	APPMGRWebIntents *appmgrintent = NULL;
	APPMGR_ENTRY_DBG( ( "AppMgrPostWebIntentResult: Start"));
	do
	{
		if(!payload || !(appmgrintent = *((APPMGRWebIntents **)payload)))
		{
			APPMGR_DBG( ( "AppMgrPostWebIntentResult : Payload is null"));
			break;
		}
		if(!(appmgrintent->callback))
		{
			APPMGR_DBG( ( "AppMgrPostWebIntentResult : Callback is null"));
			/*fall through. appmgrintent needs to be deleted*/
		}
		else
		{
			APPMGR_DBG( ( "AppMgrPostWebIntentResult: result = %s status = %d extradata = %p Posted from %s", appmgrintent->result, appmgrintent->status, appmgrintent->extradata, (appmgrintent->receiver->type == APPTYPE_HTML) ? "HTML" : "JAVA"));
			status = appmgrintent->callback(appmgrintent->result, appmgrintent->status, appmgrintent->extradata);
		}
		AppMgrWebIntent_destroy(appmgrintent);
	}while(0);
	APPMGR_EXIT_DBG( ( "AppMgrPostWebIntentResult: Ends [%d]", status));
	return status;
}


/*Add a new intent request to the pending list. Will be removed once the intent is served
 *in param : intent --> Requested intent by the app
 *out param : handle -->handle to the list node. 
*/
static STATUS APPMGRIntentList_Add(APPMGRWebIntents *intent, ULONG *handle)
{
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
	STATUS ret = ERROR;

	APPMGR_ENTRY_DBG( ( "APPMGRIntent_AddIntent: Start"));
	do
	{
		if(!intent && !handle)
		{
			APPMGR_DBG( ( "APPMGRIntent_AddIntent: NULL Params"));
			break;
		}

		if((intent->handle = get_intent_listitem_handle()) == INVALID_INTENT_LIST_HANDLE)
		{
			APPMGR_DBG( ( "APPMGRIntent_AddIntent : Couldnt create a handle for the node"));
			break;
		}
		
		if(! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_NodeCreate( &node, f_appmgr_ctx, intent)))
		{
			APPMGR_DBG( ( "APPMGRIntent_AddIntent: Couldnt create Node"));
			break;
		}
		if( ! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Append( f_pending_intents_list, node ) ))
		{
			APPMGR_DBG( ( "Failed to add node for intent  " ) );
			SYSTEMUTIL_DLIST_NodeDestroy( node );
			break;
		}
		ret = OK;
	}while(0);

	APPMGR_EXIT_DBG( ( "APPMGRIntent_AddIntent: Ends[%d]", ret));
	return ret;
}


/*REmove and intent from the list
* in param: compare --> a function which defines the condition to search
* in param: data --> pointe to the data to be compared with
* out param: intent --> intent found
*/
static STATUS APPMGRIntentList_Remove( SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t compare, void *data, APPMGRWebIntents **intent)
{
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
	STATUS stat = ERROR;

	APPMGR_ENTRY_DBG(("APPMGRIntentList_Remove: Start"));

	do
	{
		if(!intent)
		{
			APPMGR_DBG(("invalid parameter(s)."));
			break;
		}
		else if((node = SYSTEMUTIL_DLIST_Find( f_pending_intents_list, data, compare )) == NULL)
		{
			APPMGR_DBG(("Failed to get Node from the list"));
			break;
		}
		else if((*intent = SYSTEMUTIL_DLIST_NodeGet( node )) == NULL)
		{
			APPMGR_DBG(("Invalid intent to be freed"));
			break;
		}
		else if(! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Remove( f_pending_intents_list, node )))
		{
			APPMGR_DBG(("Failed to remove Node from the list"));
			break;
		}
		else if(! SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_NodeDestroy( node )))
		{
			APPMGR_DBG( ( "Failed to destory the node " ) );
            /* Adding the removed node back to list as destory failed */
            SYSTEMUTIL_DLIST_Append( f_pending_intents_list, node);
			break;
		}
		else
		{
			stat = OK;
		}
	}while(0);
	APPMGR_EXIT_DBG(("APPMGRIntentList_Remove: Ends [%d]", (int)stat));
	return stat;
}


/*Get a list of intent for which the suppied compare function returns a true
* in param: compare --> a function which defines the condition to search
* in param: data --> pointe to the data to be compared with
* out param: intents --> list of intents found
* out params: nintens --> number of intents found
*/
static STATUS APPMGRIntentList_GetIntents(compareFunc compare, void *data, APPMGRWebIntents **intents, ULONG *nintens)
{
	SYSTEMUTIL_DLIST_ListNode_t node = NULL;
	APPMGRWebIntents *item = NULL;
	COMPARE_STATUS ret = NOT_FOUND_AND_CONTINUE;
	STATUS stat = OK;

	APPMGR_ENTRY_DBG(("APPMGRIntentList_GetIntents: start "));
	node = SYSTEMUTIL_DLIST_First(f_pending_intents_list);
	*intents = 0;
	while(node)
	{
		item = (APPMGRWebIntents *)SYSTEMUTIL_DLIST_NodeGet( node );
		if(item)
		{
			ret = compare(item, data);
			if(ret == FOUND_AND_BREAK)
			{
				*intents = item;
				*nintens = 1;
				break;
			}
			else if(ret == FOUND_AND_CONTINUE)
			{
				intents[(*nintens) ++] = item;
			}
			node = SYSTEMUTIL_DLIST_Next( f_pending_intents_list, node);
		}
	}
		APPMGR_EXIT_DBG(("APPMGRIntentList_GetIntents: Ends[%d]", stat));
	return stat;
}

/*Returns the  number of items in the queue*/
static STATUS APPMGRIntentList_GetNumberOfItems(ULONG *nitems)
{
	STATUS status = ERROR;
	if(nitems)
	{
		if( SYSTEM_STATUS_IS_OK( SYSTEMUTIL_DLIST_Count( f_pending_intents_list, (SYSTEMUTIL_DLIST_Count_t *) nitems ) ) )
		{
			status = OK;
			APPMGR_DBG(("APPMGRIntentList_GetNumberOfItems: Number of Items = %u \n", *nitems));
		}
	}
	
	return status;
}

/*Function to get the current system time*/
static STATUS getCurrentTime(ULONG *ticks)
{
	return  APIGetOSTime(ticks);

}

/*Search for the application to find an application which can serve the intent. 
* Once found create an AppMGRWebinten structure and add it into the pending list
* in param: intent --> intent request by the app
* in param : extradata--> any extra data. See the description of APPMGRSendWebIntent
* in param : callback --> See the description of APPMGRSendWebIntent

* out param: intent_out --> created APPMGRWebIntents structure
*/
static APPMGR_WI_STATUS  AppMgrWebIntent_create(Intent *intent, void *extradata, APPMGRWebIntentResponseListener callback, APPMGRWebIntents **intent_out)
{
	ULONG apphandle = 0;
	ApplicationInfo *appinfo = NULL;
	APPMGRWebIntents *appmgrintent = NULL;
	ULONG curr_time = 0;
	APPMGR_WI_STATUS status = APPMGR_WI_STATUS_ERROR;

	APPMGR_ENTRY_DBG(("AppMgrWebIntent_create: Start"));
	do
	{
		if( !intent || !intent->intentAction || !callback || !intent_out)
		{
			APPMGR_DBG(("AppMgrWebIntent_create: Invalid params "));
			status = APPMGR_WI_STATUS_PARAM_ERROR;
			break;
		}
		if(APPMGR_ListFindApplicationGeneric( find_live_app_using_intents, intent, &apphandle, &appinfo)!= OK
		|| appinfo == NULL)
		{
			if(APPMGR_ListFindApplicationGeneric( find_app_using_intents, intent, &apphandle, &appinfo)!= OK
			|| appinfo == NULL)
			{
				APPMGR_DBG(("AppMgrWebIntent_create: Couldnt find an intent "));
				status = APPMGR_WI_STATUS_UNSUPPORTED_INTENT;
			}
			else
			{
				APPMGR_DBG(("AppMgrWebIntent_create:Intent found.but app not alive "));
				status = APPMGR_WI_STATUS_APP_NOT_ALIVE;
			}
			break;
		}

		appmgrintent = (APPMGRWebIntents *) APPMGR_INTENT_ALLOCATE(sizeof(APPMGRWebIntents));
		if(!appmgrintent)
		{
			APPMGR_DBG(("AppMgrWebIntent_create: Mem allocation failed."));
			status = APPMGR_WI_STATUS_MEM_ERROR;
			break;
		}
		memset(appmgrintent, 0, sizeof(APPMGRWebIntents));
		if(clone_intent(intent, &(appmgrintent->intent))!= OK )
		{
			APPMGR_DBG(("AppMgrWebIntent_create: Cloning web intents failed."));
			status = APPMGR_WI_STATUS_MEM_ERROR;
			break;
		}

		if(getCurrentTime(&curr_time) != OK)
		{
			APPMGR_DBG(("AppMgrWebIntent_create: Couldnt get system time."));
			break;
		}
		appmgrintent->receiver = appinfo;
		appmgrintent->callback = callback;
		appmgrintent->extradata = extradata;
		appmgrintent->timestamp = curr_time;
		appmgrintent->state = INTENT_STATE_REQUESTED;
		*intent_out =  appmgrintent;
		status = APPMGR_WI_STATUS_OK;
	}while(0);
	if(status != APPMGR_WI_STATUS_OK)		
	{
		AppMgrWebIntent_destroy(appmgrintent);
		*intent_out = NULL;
	}
	APPMGR_EXIT_DBG(("AppMgrWebIntent_create : Ends [%d]", status));
	return status;
		
}

static STATUS AppMgrWebIntent_destroy(APPMGRWebIntents *appmgrintent)
{
	APPMGR_ENTRY_DBG(("AppMgrWebIntent_destroy : starts"));

	if(appmgrintent)
	{
		delete_intent(appmgrintent->intent);
		APPMGR_INTENT_FREE(appmgrintent->result);
		APPMGR_INTENT_FREE(appmgrintent);
	}
	APPMGR_ENTRY_DBG(("AppMgrWebIntent_destroy : ends"));
	return OK;
}


static STATUS clone_intent(Intent *mother, Intent **cloned_intent)
{
	Intent *intent = NULL;
	STATUS stat = ERROR;
	
	if(mother && cloned_intent)
	{
		intent = (Intent *) APPMGR_INTENT_ALLOCATE(sizeof(Intent));
		if(intent)
		{
			memset(intent, 0 , sizeof(Intent));
			CloneString((char **)&intent->intentAction, (char *)mother->intentAction);
			CloneString((char **)&intent->intentType, (char *)mother->intentType);
			CloneString((char **)&intent->intentData, (char *)mother->intentData);
			*cloned_intent = intent;
			stat = OK;
		}
		
	}
	return stat;
}


static void delete_intent( Intent *intent)
{
	if(intent)
	{
		
		APPMGR_INTENT_FREE(intent->intentAction);
		APPMGR_INTENT_FREE(intent->intentType);
		APPMGR_INTENT_FREE(intent->intentData);
		APPMGR_INTENT_FREE(intent);
	}
}


/*Create a JSON representation of the given intent
 *in out param : json_resp -->Json context created
 *in param: intent-->intent whose json be created
*/
static STATUS createJSONFromIntent(VWS_JSON_Context_t *json_resp, Intent *intent)
{
	char *str = NULL;
	STATUS status = ERROR;
	
	APPMGR_ENTRY_DBG(("createJSONFromIntent : Start"));
	do
	{
		if(!intent || !json_resp)
		{
			APPMGR_DBG(("createJSONFromIntent : invalid params"));
			break;
		}
		if(VWS_STATUS_OK != VWS_JSON_AddItem(json_resp, JSON_FIELD_INTENT))
		{
			APPMGR_DBG(("VWS_JSON_AddItem failed !!"));
			break;
		}
		if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
		{
			APPMGR_DBG(("VWS_JSON_StartObject failed !!"));
			break;
		}
		str = "";
		if(intent->intentAction)
		{
			str = (char *)intent->intentAction;
		}
		if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_INTENT_ACTION, str)))
		{
			APPMGR_DBG(("Error while setting JSON_FIELD_INTENT_ACTION !!"));
			break;
		}
		str = "";
		if(intent->intentType)
		{
			str =(char *) intent->intentType;
		}
		if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_INTENT_TYPE, str)))
		{
			APPMGR_DBG(("Error while setting JSON_FIELD_INTENT_TYPE !!"));
			break;
		}
		str = "";
		if(intent->intentData)
		{
			str = (char *)intent->intentData;
		}
		if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_INTENT_DATA, str)))
		{
			APPMGR_DBG(("Error while setting JSON_FIELD_INTENT_DATA !!"));
			break;
		}
		
		if(VWS_STATUS_OK !=VWS_JSON_EndObject(json_resp))
		{
			APPMGR_DBG(("VWS_JSON_EndObject failed !!"));
		}
		status = OK;
	}while(0);
	APPMGR_EXIT_DBG(("createJSONFromIntent : Ends[%d]", status));
	return status;
}



static STATUS createJSONForIntentRequest(VWS_JSON_Context_t* json_resp, APPMGRWebIntents *intent)
{
	STATUS stat = ERROR;
	APPMGR_ENTRY_DBG(("createJSONForIntentRequest: Start"));
	do
	{
		if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
		{
			APPMGR_DBG(("createJSONForIntentRequest: VWS_JSON_StartObject failed !!"));
			break;
		}
		if( VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(json_resp,JSON_FIELD_WEBINTENT_HANDLE,intent->handle))
		{
			APPMGR_DBG(("createJSONForIntentRequest: VWS_Format_Uint32_Property_To_JSON failed !!"));
			break;
		}
		if(createJSONFromIntent(json_resp, intent->intent) != OK)
		{
			APPMGR_DBG(("createJSONForIntentRequest: createJSONFromIntent"));
			break;
		}
		if(VWS_STATUS_OK!= VWS_JSON_EndObject(json_resp))
		{
			APPMGR_DBG(("createJSONForIntentRequest: VWS_JSON_EndObject failed !!"));
			break;
		}
		stat = OK;
	}while(0);
	APPMGR_EXIT_DBG(("createJSONForIntentRequest: Ends[%d]", stat));
	return stat;
}

/*creates a JSON payload for a timeout response*/
static STATUS createJsonErrorPayload_timeOut(VWS_JSON_Context_t *json_resp, APPMGRWebIntents *intent)
{
    STATUS stat = ERROR;
    APPMGR_ENTRY_DBG(("createJsonErrorPayload_timeOut: Start"));
    do
    {
        if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
        {
            APPMGR_DBG(("createJsonErrorPayload_timeOut: VWS_JSON_StartObject failed !!"));
            break;
        }
        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_ERROR_CODE, APPMGR_INTENT_FAILURE_REASON_TIMEOUT_ERROR_CODE)))
        {
            APPMGR_DBG(("createJsonErrorPayload_timeOut: Error while setting JSON_FIELD_ERROR_CODE !!"));
            break;
        }
        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_ERROR_DESC, APPMGR_INTENT_FAILURE_REASON_TIMEOUT)))
        {
            APPMGR_DBG(("createJsonErrorPayload_timeOut: Error while setting JSON_FIELD_ERROR_DESC !!"));
            break;
        }
        if(VWS_STATUS_OK!= VWS_JSON_EndObject(json_resp))
        {
            APPMGR_DBG(("createJsonErrorPayload_timeOut: VWS_JSON_EndObject failed !!"));
            break;
        }
        stat = OK;
    }while(0);
    APPMGR_EXIT_DBG(("createJsonErrorPayload_timeOut: Ends[%d]", stat));

    return stat;
}

/*creates a JSON payload for a deadapp response*/
static STATUS createJsonErrorPayload_deadApp(VWS_JSON_Context_t *json_resp, APPMGRWebIntents *intent)
{
    STATUS stat = ERROR;
    APPMGR_ENTRY_DBG(("createJsonErrorPayload_deadApp: Start"));
    do
    {
        if(VWS_STATUS_OK != VWS_JSON_StartObject(json_resp))
        {
            APPMGR_DBG(("createJsonErrorPayload_deadApp: VWS_JSON_StartObject failed !!"));
            break;
        }
        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_ERROR_CODE, APPMGR_INTENT_FAILURE_REASON_DEADAPP_ERROR_CODE)))
        {
            APPMGR_DBG(("createJsonErrorPayload_timeOut: Error while setting JSON_FIELD_ERROR_CODE !!"));
            break;
        }
        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(json_resp, JSON_FIELD_ERROR_DESC, APPMGR_INTENT_FAILURE_REASON_DEADAPP)))
        {
            APPMGR_DBG(("createJsonErrorPayload_deadApp: Error while setting JSON_FIELD_ERROR_DESC !!"));
            break;
        }
        if(VWS_STATUS_OK!= VWS_JSON_EndObject(json_resp))
        {
            APPMGR_DBG(("createJsonErrorPayload_deadApp: VWS_JSON_EndObject failed !!"));
            break;
        }
        stat = OK;
    }while(0);
    APPMGR_EXIT_DBG(("createJsonErrorPayload_deadApp: Ends[%d]", stat));

return stat;
}


/*
 *checks if the given application is alive or not
 *in param: appInfo --> appinfo of the application
*/
static BOOLEAN is_alive(ApplicationInfo *appinfo)
{

#ifdef FEATURE_OVERLAY_APP
	APPMGR_APPLICATION_INFO ctx;
#endif
	BOOLEAN ret = FALSE;
	if((DEFAULT_EPG_APP_ID == appinfo->appID) && (DEFAULT_EPG_PROVIDER_ID == appinfo->providerID) && (APPTYPE_JAVA == appinfo->type))
	{
		APPMGR_DBG(("is_alive: target Master EPG App alive"));
		ret = TRUE;
	}
#ifdef FEATURE_OVERLAY_APP	
	else
	{
		memset(&ctx, 0 , sizeof(APPMGR_APPLICATION_INFO));
		if(APPMGRGetOverlayApplicationInfo(&ctx)== OK)
		{

			if(	ctx.current_state != APPMGR_APP_STATE_UNDEF &&
				ctx.current_state != APPMGR_APP_STATE_DESTROYED &&
				ctx.application_id == appinfo->appID &&
				ctx.provider_id== appinfo->providerID)
				{
					ret = TRUE;
					APPMGR_DBG(("is_alive: application is alive"));
				}
		}
	}
#endif	
	return ret;
}


/*Below is shortened 2 pass loop which checks to see if any slots are availabe in the list. If no slots are availabe,
trigger a cleanup and do the check again
the variable 'repeat' makes sure that the loop runs exactly twice.
the switch statement acts as a kind of "goto" , so that the excution can jump to a particular statement in the block.
*/
static BOOLEAN isSlotAvailable(void)
{
	ULONG nitems = 0;
	ULONG repeat = 0;
	do
	{
		switch(repeat)
		{
			case 1:APPMGRWebIntentCleanup(); /*second iteration starts from here.*/
			case 0:repeat = repeat ^ 1; /*first Iteration starts from here.*/
			       if(APPMGRIntentList_GetNumberOfItems(&nitems) == OK && nitems < APPMGR_INTENT_LIST_SIZE)
			       {
				       return TRUE;
			       }
		}
	}while(repeat);
	return FALSE;	
}

/*Removes all the intents marked a "ZOMBIE". Apporpriated response will be sent in JSON format to the sender of the intent.*/

static STATUS ReapZombieIntents(void)
{
	APPMGRWebIntents *array[APPMGR_LIST_MAX_PENDING_INTENTS] = {0};
	ULONG nintents = 0;
	ULONG i = 0;
	ULONG count =0;
	ULONG nevents =0;
	STATUS status = ERROR;
	VWS_JSON_Context_t json_resp = {0};
	ULONG dummy_payload = 0;

	do
	{
		if(APPMGRIntentList_GetIntents(find_zombie_intents, NULL, (APPMGRWebIntents **)(&array), &nintents) != OK)
		{
			APPMGR_DBG( ( "ReapZombieIntents: Failed to get List of  intents"));
			break;
		}
		if(nintents == 0)
		{
			APPMGR_DBG( ( "ReapZombieIntents: No Zombie intents found"));
			status = OK;
			break;
		}
		if(!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_resp)))
		{
			APPMGR_DBG( ( "ReapZombieIntents: Couldnt create JSON context"));
			break;
		}
		APPMGR_DBG( ( "ReapZombieIntents: Number of Zombie Intents = %u ", nintents));
		APPMGRGetNumberOfFreeSlotsInEventQueue(&nevents);
		for(; i < nintents && (nevents > 2); i++)
		{
			APPMGR_DBG( ( "ReapZombieIntents: Number of free slots in the queue = %u ", nevents));
			if(array[i]->payload_creator(&json_resp, (struct APPMGRWebIntents *)array[i]) == OK)
			{
				if(APPMGRSendWebIntentResponse((UBYTE *)json_resp.buffer, array[i]->handle, INTENT_STATUS_FAILED) == OK)
				{
					count ++;
				}
			}
			VWS_JSON_Clear_Buffer(&json_resp);
			APPMGRGetNumberOfFreeSlotsInEventQueue(&nevents);
		}
		VWS_JSON_Context_Term(&json_resp);
		status = OK;
	}while(0);
	if(nintents != count)
	{
		APPMGR_DBG( ( "ReapZombieIntents: There are more intents to be cleaned up..will be done in the next cycle"));
		status = APPMGRPostSelfEvent(APPMGR_EV_WEBINTENT_CLEANUP_LIST, &dummy_payload, sizeof(ULONG));
	}

	return  status;
}



static STATUS MarkIntents(compareFunc filter, void *filter_data, JSONCreator json_creator)
{
	APPMGRWebIntents *array[APPMGR_LIST_MAX_PENDING_INTENTS] = {0};
	ULONG nintents = 0;
	ULONG i = 0;
	STATUS status = ERROR;

	do
	{
		if(!filter || !json_creator)
		{
			APPMGR_DBG( ( "MarkIntents: Invalid Args"));
			break;
		}
		if(APPMGRIntentList_GetIntents(filter, filter_data, (APPMGRWebIntents **)(&array), &nintents) != OK)
		{
			APPMGR_DBG( ( "MarkIntents: Failed to get List of  intents"));
			break;
		}
		if(nintents == 0)
		{
			APPMGR_DBG( ( "MarkIntents: filterd list is empty"));
			status = OK;
			break;
		}
		APPMGR_DBG( ( "MarkIntents: Number of filter Intents = %d ", nintents));
		for(; i<nintents; i++)
		{
			array[i]->state = INTENT_STATE_ZOMBIE;
			array[i]->payload_creator = json_creator;
		}
		status = OK;
	}while(0);
	return  status;
}



/*
 * * compare function for finding application based on intents which it support: used with applist
 * * in param : listitem --> list itemt,  supplied by the Find method of the list.
 * * in params: servicename --> intent name
 * */
static int32_t find_app_using_intents(const void *listitem, const void *data )
{
	WebIntent_2_0 *intent = NULL;
	Intent *intents_in = NULL;
	ApplicationInfo *appinfo = ((AppListItem*)listitem)->appInfo;
	ULONG i =0;
	if(data && 
			appinfo && 
			appinfo->manifest && 
			appinfo->manifest->user_interfaces && 
			appinfo->manifest->user_interfaces[0])
	{
		intents_in = (Intent *)data;
		for(i = 0; i < appinfo->manifest->user_interfaces[0]->n_intents; i++)
		{
			intent = appinfo->manifest->user_interfaces[0]->intents[i];
			if(!(strcmp((char *)intent->action, (char *)intents_in->intentAction)))
			{
				APPMGR_DBG(("find_apps_using_intents: Found INtent @ appID = %u provider ID  = %u and is alive\n", appinfo->appID, appinfo->providerID));
				return 0;
			}
		}
	}
	return 1;
}

/*
* compare function for finding application based on intents which it support: used with applist
* in param : listitem --> list itemt,  supplied by the Find method of the list.
* in params: servicename --> intent name
*/
static int32_t find_live_app_using_intents(const void *listitem, const void *data )
{
	WebIntent_2_0 *intent = NULL;
	Intent *intents_in = NULL;
	ApplicationInfo *appinfo = ((AppListItem*)listitem)->appInfo;
	ULONG i =0;
	if(data &&
			appinfo &&
			appinfo->manifest &&
			appinfo->manifest->user_interfaces &&
			appinfo->manifest->user_interfaces[0])
	{
		intents_in = (Intent *)data;
		for(i = 0; i < appinfo->manifest->user_interfaces[0]->n_intents; i++)
		{
			intent = appinfo->manifest->user_interfaces[0]->intents[i];
			if(!(strcmp((char *)intent->action, (char *)intents_in->intentAction)))
			{

				if(is_alive(appinfo))
				{
					APPMGR_DBG(("find_apps_using_intents: Found INtent @ appID = %u provider ID  = %u and is alive\n", appinfo->appID, appinfo->providerID));
					return 0;
				}
				else
				{
					APPMGR_DBG(("find_apps_using_intents: Found INtent @ appID = %u provider ID  = %u..but not alive..!!!!! \n", appinfo->appID, appinfo->providerID));
				}

			}
		}
	}
	return 1;
}


/*compare function for finding intent using handle from the intent list
* in param: dataleft --> appmgrintent structure supplied by teh Find function.
* in param : data--> hanle (which is supplied as data in the find function)
*/
static COMPARE_STATUS find_intents_using_handle(void *dataleft, void *data)
{
	COMPARE_STATUS ret = NOT_FOUND_AND_CONTINUE;
	APPMGRWebIntents *intent = NULL;
	
	intent = (APPMGRWebIntents *)dataleft;
	if(intent->handle == *((ULONG *)data))
	{
		ret = FOUND_AND_BREAK;
	}
	return ret;
}

/*compare function for finding "pending"  intents  from the intent list
* in param: dataleft --> appmgrintent structure supplied by teh Find function.
* in param : data--> hanle (which is supplied as data in the find function)
*/
static COMPARE_STATUS find_requested_intents_for_html(void *dataleft, void *data)
{
	COMPARE_STATUS ret = NOT_FOUND_AND_CONTINUE;
	APPMGRWebIntents *intent = NULL;
	
	intent = (APPMGRWebIntents *)dataleft;
	if(intent->state == INTENT_STATE_REQUESTED && intent->receiver->type == APPTYPE_HTML)
	{
		APPMGR_INTENT_LOG(("find_requested_intents_for_html: Found intent = %d \n", (int)intent->handle));
		ret = FOUND_AND_CONTINUE;
	}
	return ret;
}



static COMPARE_STATUS find_time_expired_intents(void *dataleft, void *data)
{
	COMPARE_STATUS ret = NOT_FOUND_AND_CONTINUE;
	APPMGRWebIntents *intent = NULL;
	ULONG current_time = 0;
	
	if(data && dataleft)
	{
		intent = (APPMGRWebIntents *)dataleft;
		current_time = *((ULONG *)data);
		if((current_time - intent->timestamp)  > TIME_OUT_IN_TICKS
		&& intent->state != INTENT_STATE_ZOMBIE	)
		{
			APPMGR_INTENT_LOG(("find_time_expired_intents: Found intent = %d \n", (int)intent->handle));
			ret = FOUND_AND_CONTINUE;
		}
		
	}
	return ret;
}


static COMPARE_STATUS find_intents_for_deadapps(void *dataleft, void *data)
{

	COMPARE_STATUS ret = NOT_FOUND_AND_CONTINUE;
	APPMGRWebIntents *intent = NULL;
	ApplicationInfo *current_appInfo = NULL;
	
	if(data && dataleft)
	{
		intent = (APPMGRWebIntents *)dataleft;
		current_appInfo = (ApplicationInfo *)data;

		if(intent->receiver->appID != DEFAULT_EPG_APP_ID 
			&& intent->receiver->providerID!= DEFAULT_EPG_PROVIDER_ID
			&& intent->state != INTENT_STATE_ZOMBIE )/*Skipping EPG*/
		{
			if(intent->receiver->appID != current_appInfo->appID ||
				intent->receiver->providerID != current_appInfo->providerID)
			{
				APPMGR_INTENT_LOG(("find_intents_for_deadapps: Found intent = %d \n", (int)intent->handle));
				ret = FOUND_AND_CONTINUE;
			}
		}
		
	}
	return ret;
}

static COMPARE_STATUS find_zombie_intents(void *dataleft, void *data)
{
        COMPARE_STATUS ret = NOT_FOUND_AND_CONTINUE;
        APPMGRWebIntents *intent = NULL;
        if(dataleft)
        {
                intent = (APPMGRWebIntents *)dataleft;
                if(intent->state == INTENT_STATE_ZOMBIE)
                {
                      APPMGR_INTENT_LOG(("find_zombie_intents : found intent = %d \n", intent->handle));
                      ret = FOUND_AND_CONTINUE;
                }
        }
        return ret;
}

static void append_intent_response_metadata(UBYTE *result_data, APPMGRWebIntents * appmgrintent)
{
    SYSTEMUTIL_CTX_Context ctx;
    SYSTEMUTIL_JSON_Item  rootJsonItem;
    SYSTEMUTIL_JSON_Item  json_item;
    UBYTE *str = NULL;
    VWS_JSON_Context_t json_resp = {0};
    ULONG len = 0;

    do
    {
        if(!result_data || !appmgrintent)
        {
            APPMGR_ERROR_DBG(("append_intent_response_metadata :failed Invalid Args"));
            break;
        }
        if(!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Init(&json_resp)))
        {
            APPMGR_DBG( ( "append_intent_response_metadata: Couldnt create JSON context"));
            break;
        }
        if(VWS_STATUS_OK != VWS_JSON_StartObject(&json_resp))
        {
            APPMGR_DBG(("append_intent_response_metadata: VWS_JSON_StartObject failed !!"));
            break;
        }
        str = "";
        if(appmgrintent->intent->intentAction)
        {
            str = (char *)appmgrintent->intent->intentAction;
        }
        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(&json_resp, JSON_FIELD_INTENT_ACTION, str)))
        {
            APPMGR_DBG(("append_intent_response_metadata: Error while setting JSON_FIELD_INTENT_ACTION !!"));
            break;
        }
        str = "";
        if(appmgrintent->intent->intentType)
        {
            str =(char *) appmgrintent->intent->intentType;
        }
        if(VWS_STATUS_OK != (VWS_Format_String_Property_To_JSON(&json_resp, JSON_FIELD_INTENT_TYPE, str)))
        {
            APPMGR_DBG(("append_intent_response_metadata :Error while setting JSON_FIELD_INTENT_TYPE !!"));
            break;
        }
        str = (char *)result_data;
        if(VWS_STATUS_OK != (VWS_Format_JSON_Property_To_JSON(&json_resp, JSON_FIELD_INTENT_DATA, str)))
        {
            APPMGR_DBG(("append_intent_response_metadata : Error while setting JSON_FIELD_INTENT_DATA !!"));
            break;
        }
        if(VWS_STATUS_OK!= VWS_JSON_EndObject(&json_resp))
        {
            APPMGR_DBG(("append_intent_response_metadata: VWS_JSON_EndObject failed !!"));
            break;
        }
         len = strlen((UBYTE *)json_resp.buffer);
         appmgrintent->result = (UBYTE *)APPMGR_INTENT_ALLOCATE(len + 1);
         if(!(appmgrintent->result))
         {
             APPMGR_DBG(("append_intent_response_metadata: Mem allocation failed"));
             break;
         }
         strncpy((char *)appmgrintent->result, (char *)json_resp.buffer, len);
         appmgrintent->result[len] = '\0';
         }while(0);

    VWS_JSON_Context_Term(&json_resp);
}

#endif /*FEATURE_CMAF*/




