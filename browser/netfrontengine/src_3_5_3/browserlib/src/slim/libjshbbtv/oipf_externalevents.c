/*
	oipfpeer_externalevents.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/hbbtv/oipf_externalevents.h>
#include "../libwww/dom/slim_dom_ext_framework.h"
#include <libwww/dom/slim_dom_ext_private.h>
#include <slim/hbbtv/oipfpeer.h>
#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV
/*!
	Type of objects user data
 */

struct THBBTV_EventTargetSpec_
{
	TPageEditor *fEditor;
	TBrowserPane *fPane;
	slim_pix fElement_pix;
	TPageDepotScriptEngine *fScriptEngine;
};

typedef struct THBBTV_EventTargetSpec_ THBBTV_EventTargetSpec;


/*
	Common to all objects
*/

slim_bool HbbTVObject_extractEventTarget(TOIPFInstanceID* in_OIPFInstanceID, THBBTV_EventTargetSpec *out_eventTargetSpec)
{
	TNSPlugin_Instance* plugin_instance = (TNSPlugin_Instance*)in_OIPFInstanceID->fBrowserObject;
	TPageDepot *depot;
	TPageOutline *outline;
	TPageEditor *editor;
	slim_pix page_embed_pix, outline_pix, element_pix;
	TPageEmbed *page_embed;
	TOutlineItem_Element *item;

	if(!plugin_instance)
		return slim_false;

	depot = TBrowserPane_PageDepot(plugin_instance->fBrowserPane);
	outline = TBrowserPane_PageOutline(plugin_instance->fBrowserPane);
	editor = TBrowserPane_PageEditor(plugin_instance->fBrowserPane);
	
	page_embed_pix = plugin_instance->fPageEmbedPix;
	page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
	outline_pix = page_embed->fOutlinePix;
	TPageDepot_UnlocateItem(depot, page_embed_pix);
	item = TPageOutline_LocateItem(outline, outline_pix);
	element_pix = item->fEditorElement;
	TPageOutline_UnlocateItem(outline, outline_pix);

	out_eventTargetSpec->fEditor = editor;
	out_eventTargetSpec->fElement_pix= element_pix;
	out_eventTargetSpec->fPane = plugin_instance->fBrowserPane;
	out_eventTargetSpec->fScriptEngine = TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);

	return slim_true;
}

/*
	Events for VideoBroadcast class
*/

slim_int
OIPFVideoBroadcast_GenerateChannelChangeError(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_ccid,
														  OIPFVideoBroadCastErrorStateEnum in_errorState)
{
	slim_int sent = 0;
	slim_int error = 0;
	THBBTV_EventTargetSpec eventTarget;
	TJSThread thread;
	slim_opaque object;
	TExternChannel extChannel;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;
	
	thread = JSThread_New((TJSContext)(eventTarget.fScriptEngine)->fContext);
	if(!thread)
		return slim_false;

	if(in_ccid)
	{
		extChannel.ccid  = String_NewCS((slim_char*)in_ccid);  /* casting const away, fine for copying into new string */
		if (!extChannel.ccid)
		{	
			TJSThread_Delete(thread);
			return slim_false;
		}
		extChannel.fInstanceId = *in_instance;
		
		/* gets copied and deleted in the creator function */
		object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_CHANNEL_SEQID, slim_nil,slim_nil, (slim_opaque)&extChannel, SLIM_DOMEXT_CREATIONREASON_EXTERNAL_CHANNEL);
		TString_Delete(extChannel.ccid);
	}

	if(object)
	{
		/* TODO: initialize JS object for incoming in_channel */

		sent = TPageEditor_FireOnChannelChangeError(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object, error);

		TJSThread_ReturnSetUndefined(thread);
	}
	TJSThread_Delete(thread);

	return sent;
}

/* first function to follow new way of event target storage */
slim_int
OIPFVideoBroadcast_GenerateChannelChangeSucceeded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_ccid)
{
	slim_int sent = 0;
	slim_int error = 0;
	THBBTV_EventTargetSpec eventTarget;
	TJSThread thread;
	slim_opaque object;
	TExternChannel extChannel;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;
	
	thread = JSThread_New((TJSContext)(eventTarget.fScriptEngine)->fContext);
	if(!thread)
		return slim_false;

	if(in_ccid)
	{
		extChannel.ccid  = String_NewCS((slim_char*)in_ccid); 
		if (!extChannel.ccid)
		{	
			TJSThread_Delete(thread);
			return slim_false;
		}
		extChannel.fInstanceId = *in_instance;

		/* gets copied and deleted in the creator function */
		object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_CHANNEL_SEQID, slim_nil,slim_nil, (slim_opaque)&extChannel, SLIM_DOMEXT_CREATIONREASON_EXTERNAL_CHANNEL);
		TString_Delete(extChannel.ccid);
	}

	if(object)
	{
		/* TODO: initialize JS object for incoming in_channel */
		sent = TPageEditor_FireOnChannelChangeSucceeded(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object);
		TJSThread_ReturnSetUndefined(thread);
	}
	TJSThread_Delete(thread);

	return sent;
}

slim_int
OIPFVideoBroadcast_GeneratePlayStateChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFVideoBroadCastPlaystateEnum in_state,
													   OIPFVideoBroadCastErrorStateEnum in_errorState)
{
	THBBTV_EventTargetSpec eventTarget;
	slim_int sent = 0;
	slim_int state = in_state;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;
	
	sent = TPageEditor_FireOnPlayStateChange(eventTarget.fEditor, eventTarget.fElement_pix, state, in_errorState);

	return sent;
}

slim_int
OIPFVideoBroadcast_GenerateFullScreenChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;
	
	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnFullScreenChange(eventTarget.fEditor, eventTarget.fElement_pix);
}

slim_int
OIPFVideoBroadcast_GeneratePlaySpeedChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnPlaySpeedChanged(eventTarget.fEditor, eventTarget.fElement_pix, in_speed);
}



slim_int
OIPFVideoBroadcast_GeneratePlayPositionChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_position)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnPlayPositionChanged(eventTarget.fEditor, eventTarget.fElement_pix, in_position);
}

slim_int
OIPFVideoBroadcast_GenerateRecordingEvent(TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  OIPFVideoBroadcastRecordingStateEnum in_state, OIPFVideoBroadcastRecordingErrorEnum in_error, slim_char const *in_recordingId)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnRecordingEvent(eventTarget.fEditor, eventTarget.fElement_pix, in_state, in_error, (slim_char*)in_recordingId);
}

slim_int
OIPFVideoBroadcast_GenerateProgrammesChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnProgrammesChanged(eventTarget.fEditor, eventTarget.fElement_pix);
}

slim_int
OIPFVideoBroadcast_GenerateParentalRatingChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_contentID, slim_opaque *in_rating, slim_char const *in_DRMSystemID)
{
	slim_int sent = 0;
	slim_opaque object; 
	THBBTV_EventTargetSpec eventTarget;
	TJSThread thread;
	TDOMObj	parentalRatingCollectionObject;
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)in_instance->fBrowserObject;

	if(!plugin_instance)
		return slim_false;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	thread = JSThread_New((TJSContext)(eventTarget.fScriptEngine)->fContext);
	if(!thread)
		return slim_false;

	parentalRatingCollectionObject = DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_PARENTALRATINGCOLLECTION_SEQID, slim_nil, slim_nil, (slim_opaque)in_instance, SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_ONPARENTALRATINGCHANGE);

	if(parentalRatingCollectionObject)
	{
		/* TODO: Should be OK now ? initialize JS object for incoming in_rating */
		TString rating = String_NewCS(SLIM_T("in_rating"));
		if(rating)
		{
			object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_PARENTALRATING_SEQID, slim_nil, parentalRatingCollectionObject,(slim_opaque)rating,SLIM_DOMEXT_CREATIONREASON_NONE);
			
			TString_Delete(rating);

			if(object)
			{
				/* TODO: initialize JS object for incoming TOIPFParentalRating */

				sent = TPageEditor_FireOnParentalRatingChange(eventTarget.fEditor, eventTarget.fElement_pix, (slim_char*)in_contentID, (slim_opaque)TJSThread_JSClass(thread), object, (slim_char*)in_DRMSystemID);

				TJSThread_ReturnSetUndefined(thread);
			}
		}
	}
	TJSThread_Delete(thread);

	return sent;
}

slim_int
OIPFVideoBroadcast_GenerateParentalRatingError(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_contentID, slim_char const *in_rating, slim_char const *in_DRMSystemID)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TJSThread thread;
	TDOMObj	parentalRatingCollectionObject;
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)in_instance->fBrowserObject;

	if(in_rating == slim_nil)
		return slim_false;

	if(!plugin_instance)
		return slim_false;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	thread = JSThread_New((TJSContext)(eventTarget.fScriptEngine)->fContext);
	if(!thread)
		return slim_false;

	parentalRatingCollectionObject = DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_PARENTALRATINGCOLLECTION_SEQID, slim_nil, slim_nil, (slim_opaque)in_instance, SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_ONPARENTALRATINGCHANGE);

	if(parentalRatingCollectionObject)
	{
		TString rating = String_NewCS((slim_char*)in_rating);
		if(rating)
		{

			object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_PARENTALRATING_SEQID, slim_nil, parentalRatingCollectionObject,(slim_opaque)rating,SLIM_DOMEXT_CREATIONREASON_NONE);
			
			TString_Delete(rating);
			if(object)
			{
				/* TODO: initialize JS object for incoming TOIPFParentalRating */

				sent = TPageEditor_FireOnParentalRatingError(eventTarget.fEditor, eventTarget.fElement_pix, (slim_char*)in_contentID, (slim_opaque)TJSThread_JSClass(thread), object, (slim_char*)in_DRMSystemID);

				TJSThread_ReturnSetUndefined(thread);
			}
		}
	}
	TJSThread_Delete(thread);

	return sent;
}

slim_int
OIPFVideoBroadcast_GenerateStreamEvent(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_url, slim_char const *in_name, slim_char const *in_data, slim_char const *in_text, slim_char const *in_status)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, (slim_char*)in_url, (slim_char*)in_name, (slim_char*)in_data, (slim_char*)in_text, (slim_char*)in_status);
}

/*
	Events for ApplicationManager class
*/
slim_int OIPFApplicationManager_GenerateApplicationLoaded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TDOMObj appmgr;
	TJSThread thread;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	thread = JSThread_New((TJSContext)eventTarget.fScriptEngine->fContext);
	if(!thread)
		return slim_false;

	appmgr = DOMExt_NewMIMEObj(thread, SLIM_DOM_EXT_APPLICATIONMANAGER_SEQID);
	if(appmgr)
	{

		object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_APPLICATION_SEQID, slim_nil, appmgr, slim_nil, SLIM_DOMEXT_CREATIONREASON_APPLICATIONMANAGER_GETOWNERAPPLICATION);
		if(object)
		{
			/* TODO: initialize JS object for incoming in_application */

			sent = TPageEditor_FireOnApplicationLoaded(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object);

			TJSThread_ReturnSetUndefined(thread);
		}
	}
	TJSThread_Delete(thread);

	return sent;
}

slim_int OIPFApplicationManager_GenerateApplicationUnloaded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TDOMObj appmgr;
	TJSThread thread;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	thread = JSThread_New((TJSContext)eventTarget.fScriptEngine->fContext);
	if(!thread)
		return slim_false;

	appmgr = DOMExt_NewMIMEObj(thread, SLIM_DOM_EXT_APPLICATIONMANAGER_SEQID);
	if(appmgr)
	{
		object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_APPLICATION_SEQID, slim_nil, appmgr, slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
		if(object)
		{
			/* TODO: initialize JS object for incoming in_application */

			sent = TPageEditor_FireOnApplicationUnloaded(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object);

			TJSThread_ReturnSetUndefined(thread);
		}
		
	}
	TJSThread_Delete(thread);

	return sent;
}

slim_int OIPFApplicationManager_GenerateLowMemory(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnLowMemory(eventTarget.fEditor, eventTarget.fElement_pix);
}

/*
	Events for DownloadManager class
*/

slim_int OIPFDownloadManager_GenerateDownloadStateChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_downloadid, OIPFDownloadStateEnum in_state, OIPFDownloadReasonEnum in_reason)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	TJSThread thread;
	slim_opaque object;
	TDOMObj	downloadCollectionObject;
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)in_instance->fBrowserObject;

	if(!plugin_instance)
		return slim_false;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	thread = JSThread_New((TJSContext)eventTarget.fScriptEngine->fContext);
	if(!thread)
		return slim_false;

	downloadCollectionObject = DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_DOWNLOADCOLLECTION_SEQID, slim_nil, slim_nil, (slim_opaque)in_instance, SLIM_DOMEXT_CREATIONREASON_DOWNLOADMANAGER_ONDOWNLOADSTATECHANGE);

	if(downloadCollectionObject)
	{
		/* TODO: Should be OK now ? initialize JS object for incoming in_download */
		TString ts_downloadid = String_NewCS((slim_char*)in_downloadid);
		if(ts_downloadid)
		{
			object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM_EXT_DOWNLOAD_SEQID, slim_nil, downloadCollectionObject, (slim_opaque)ts_downloadid, SLIM_DOMEXT_CREATIONREASON_DOWNLOADMANAGER_GETDOWNLOADS);
			TString_Delete(ts_downloadid);

			if(object)
			{
				/* ugh: casting state and reason to slim_init for now */
				sent = TPageEditor_FireOnDownloadStateChange(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object, (slim_int)in_state, (slim_int)in_reason);

				TJSThread_ReturnSetUndefined(thread);
			}
		}
	}
	TJSThread_Delete(thread);

	return sent;
}

/*
	Events for CEA 2014 A/V Control embedded object
*/

slim_int
OIPFAVControl_GenerateFullScreenChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;
	
	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnFullScreenChange(eventTarget.fEditor, eventTarget.fElement_pix);
}

slim_int
OIPFAVControl_GeneratePlayStateChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;
	
	return TPageEditor_FireOnPlayStateChangeX(eventTarget.fEditor, eventTarget.fElement_pix, 0, 0, 0);
}

slim_int
OIPFAVControl_GeneratePlaySpeedChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnPlaySpeedChanged(eventTarget.fEditor, eventTarget.fElement_pix, in_speed);
}

slim_int
OIPFAVControl_GeneratePlayPositionChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_position)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnPlayPositionChanged(eventTarget.fEditor, eventTarget.fElement_pix, in_position);
}

slim_int 
OIPFAVControl_GenerateDRMRightsError(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_errorState, slim_char const *in_contentID, slim_char const *in_DRMSystemID, slim_char const *in_rightsIssuerURL)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnDRMRightsError(eventTarget.fEditor, eventTarget.fElement_pix, in_errorState, (slim_char*)in_contentID, (slim_char*)in_DRMSystemID, (slim_char*)in_rightsIssuerURL);
}

slim_int 
OIPFDRMAgent_GenerateDRMMessageResult(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_msgId, slim_char const *in_resultMsg, OIPFDRMMessageResultEnum in_resultCode)
{
	THBBTV_EventTargetSpec eventTarget;
		
	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;
	
	return TPageEditor_FireOnDRMMessageResult(eventTarget.fEditor, eventTarget.fElement_pix, (slim_char*)in_msgId, (slim_char*)in_resultMsg, in_resultCode);
}

slim_int 
OIPFDRMAgent_GenerateContentPurchaseMessageReceived(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_messageNb, slim_char const *in_messageBytes, slim_char const *in_DRMSystemID)
{
	// needs to be implemented
	return SLIM_E_OK;
}

OIPFDRMCPResultEnum 
OIPFDRMAgent_GenerateContentPurchase(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFDRMCPeventIDEnum in_cpEventID, slim_char const *in_DRMSystemID)
{
	// needs to be implemented
	return SLIM_E_OK;
}


#endif /*SLIM_CONFIG_USE_HBBTV*/

