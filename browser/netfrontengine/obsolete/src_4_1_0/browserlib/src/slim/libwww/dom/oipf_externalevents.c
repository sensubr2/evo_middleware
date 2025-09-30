/*
	oipfpeer_externalevents.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/hbbtv/oipf_externalevents.h>
#include <libwww/dom/slim_dom_ext_framework.h>
#include <libwww/dom/slim_dom_ext_private.h>
#include <slim/hbbtv/oipfpeer.h>
#include <slim/www/npglue.h>

#ifdef SLIM_CONFIG_USE_HBBTV
/*To verify object's interface*/
#include <slim/private/www/dombind.h>

extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFVideoBroadcastClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadManagerClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationManagerClass;

/*!
	Type of objects user data
 */
struct THBBTV_EventTargetSpec_
{
	TPageEditor *fEditor;
	TBrowserPane *fPane;
	slim_pix fElement_pix;
	TPageDepotScriptEngine *fScriptEngine;
	slim_pix fOutlinePix;
};

typedef struct THBBTV_EventTargetSpec_ THBBTV_EventTargetSpec;

/*Helper macros*/
#define TPageDepotScriptEngineClass_DOMBindClass(classe) (&(classe)->fDOMBindClass)
#define TPageDepotScriptEngine_DOMBind(engine) (&(engine)->fDOMBind)
#define TPageDepotScriptEngineDOMBind_Context(engine) ((TPageDepotScriptEngine_DOMBind(engine))->fScriptEngineContext)

/*
	Common to all objects
*/
slim_bool HbbTVObject_extractEventTarget(TOIPFInstanceID* in_OIPFInstanceID, THBBTV_EventTargetSpec *out_eventTargetSpec)
{
	THbbTvGenericObjectValue* pluginJSData;
	slim_handle	handleJSData;

	TPageDepot *depot = slim_nil;
	TPageOutline *outline = slim_nil;
	TPageEditor *editor = slim_nil;
	slim_pix page_embed_pix, outline_pix, element_pix;
	TPageEmbed *page_embed;
	TOutlineItem_Element *item;


	/* Get plugin data handle */
	handleJSData = in_OIPFInstanceID->fBrowserObject;
	pluginJSData = slim_handle_lock(handleJSData);

    if (pluginJSData == slim_nil || pluginJSData->fBrowserPane == slim_nil) {
        slim_handle_unlock(handleJSData);
        return slim_false;
    }

    if (pluginJSData->fPageEmbedPix != slim_nil) {
        depot = TBrowserPane_PageDepot(pluginJSData->fBrowserPane);
        outline = TBrowserPane_PageOutline(pluginJSData->fBrowserPane);
        editor = TBrowserPane_PageEditor(pluginJSData->fBrowserPane);

		/*Still some security checks needed*/
		if ( slim_nil == depot || slim_nil == outline || slim_nil == editor)
		{
			/*leave - @TODO (should not happen - desync)*/
			slim_handle_unlock(handleJSData);
			return slim_false;
		}
        page_embed_pix = pluginJSData->fPageEmbedPix;
        page_embed = TPageDepot_LocateItem(depot, page_embed_pix);
        outline_pix = page_embed->fOutlinePix;
        TPageDepot_UnlocateItem(depot, page_embed_pix);
        item = TPageOutline_LocateItem(outline, outline_pix);
        element_pix = item->fEditorElement;
        TPageOutline_UnlocateItem(outline, outline_pix);

        out_eventTargetSpec->fEditor = editor;
        out_eventTargetSpec->fElement_pix = element_pix;
        out_eventTargetSpec->fPane = pluginJSData->fBrowserPane;
        out_eventTargetSpec->fScriptEngine = TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
        out_eventTargetSpec->fOutlinePix = outline_pix;

    } else { /* This case should be called only when object is partialy constructed (only JS part) */

		depot = TBrowserPane_PageDepot(pluginJSData->fBrowserPane);

		out_eventTargetSpec->fEditor = pluginJSData->fEditor;
		out_eventTargetSpec->fElement_pix = pluginJSData->fElementPix;
		out_eventTargetSpec->fPane = pluginJSData->fBrowserPane;
		out_eventTargetSpec->fScriptEngine = TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
		/*This will work only case object declared within <object> tag
		Fails with object factory creation
		- @TODO still a way of getting an JS object needed*/
        out_eventTargetSpec->fOutlinePix = PageDepotScriptEngine_OutlinePixForElement(out_eventTargetSpec->fScriptEngine,pluginJSData->fElementPix);
    }

	slim_handle_unlock(handleJSData);
	return slim_true;
}


static TDOMObj
HbbTV_FindObjectFromOutline(TPageDepotScriptEngine* in_engine, slim_pix in_outline_pix, sii_int itfype)
{
	TDOMBindEntry entry;
	TDOMObj				  global_obj = slim_nil;
	TDOMObj						 obj = slim_nil;
	TScriptEngineClass* engine_class = slim_nil;
	slim_pix			  window_pix = slim_pix_nil;
	TDOMBindClass*		  bind_class = TPageDepotScriptEngineClass_DOMBindClass(in_engine->fClass);
	TDOMBind*					bind = TPageDepotScriptEngine_DOMBind(in_engine);


	engine_class = bind->fScriptEngineClass;
	global_obj   = TJSContext_GObj(TPageDepotScriptEngineDOMBind_Context(in_engine));
	window_pix   = TDOMObj_GetWindowPix(engine_class, global_obj);

	entry.fBase.fType	   = SLIM_DOM_BIND_TYPE_NODE;
	entry.fBase.fFlag	   = SLIM_FLAG_NONE;
	entry.fBase.fObj	   = TDOMObj_Nil;
	entry.fNode.fTreePix   = in_outline_pix;
	entry.fNode.fWindowPix = window_pix;
	entry.fNode.fAttrList  = slim_pix_nil;

	obj = TDOMBind_FindBind(bind,&entry);
	/*Verify if this is what we are looking for*/
	if (obj && itfype != TDOMObj_GetInterface(engine_class,obj))
		obj = slim_nil;
	return obj;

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
	TDOMObj parent_object;
	TExternChannel extChannel;


	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	parent_object = HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_VideoBroadcast);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_object) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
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
		object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Channel, slim_nil, parent_object, (slim_opaque)&extChannel, SLIM_DOMEXT_CREATIONREASON_EXTERNAL_CHANNEL);
		TString_Delete(extChannel.ccid);
	}

	if(object)
	{
		/* TODO: initialize JS object for incoming in_channel */

		sent = TPageEditor_VideoBroadcast_FireOnChannelChangeError(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object, in_errorState);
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
	TDOMObj parent_obj;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_VideoBroadcast);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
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
		object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Channel, slim_nil,parent_obj, (slim_opaque)&extChannel, SLIM_DOMEXT_CREATIONREASON_EXTERNAL_CHANNEL);
		TString_Delete(extChannel.ccid);
	}

	if(object)
	{
		/* TODO: initialize JS object for incoming in_channel */
		sent = TPageEditor_VideoBroadcast_FireOnChannelChangeSucceeded(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object);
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

	sent = TPageEditor_VideoBroadcast_FireOnPlayStateChange(eventTarget.fEditor, eventTarget.fElement_pix, state, in_errorState);

	return sent;
}

slim_int
OIPFVideoBroadcast_GenerateFullScreenChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_VideoBroadcast_FireOnFullScreenChange(eventTarget.fEditor, eventTarget.fElement_pix);
}

slim_int
OIPFVideoBroadcast_GeneratePlaySpeedChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_VideoBroadcast_FireOnPlaySpeedChanged(eventTarget.fEditor, eventTarget.fElement_pix, in_speed);
}



slim_int
OIPFVideoBroadcast_GeneratePlayPositionChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_position)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_VideoBroadcast_FireOnPlayPositionChanged(eventTarget.fEditor, eventTarget.fElement_pix, in_position);
}

slim_int
OIPFVideoBroadcast_GenerateRecordingEvent(TOIPFContext in_ctx, TOIPFInstanceID *in_instance,  OIPFVideoBroadcastRecordingStateEnum in_state, OIPFVideoBroadcastRecordingErrorEnum in_error, slim_char const *in_recordingId)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_VideoBroadcast_FireOnRecordingEvent(eventTarget.fEditor, eventTarget.fElement_pix, in_state, in_error, (slim_char*)in_recordingId);
}

slim_int
OIPFVideoBroadcast_GenerateProgrammesChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_VideoBroadcast_FireOnProgrammesChanged(eventTarget.fEditor, eventTarget.fElement_pix);
}

slim_int
OIPFVideoBroadcast_GenerateParentalRatingChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_contentID, slim_opaque *in_rating, slim_char const *in_DRMSystemID)
{
	slim_int sent = 0;
	slim_opaque object;
	THBBTV_EventTargetSpec eventTarget;
	TJSThread thread;
	TString rating;
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)in_instance->fBrowserObject;
	TDOMObj parent_obj;

	if(!plugin_instance)
		return slim_false;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_VideoBroadcast);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;

	/* TODO: Should be OK now ? initialize JS object for incoming in_rating */
	rating = String_NewCS(SLIM_T("in_rating"));
	if (rating == slim_nil) {
		goto exit_memory_error;
	}

	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_ParentalRating, slim_nil, parent_obj, (slim_opaque)rating, SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_ONPARENTALRATINGCHANGE);
	TString_Delete(rating);

	if(object == slim_nil) {
		goto exit_memory_error;
	}
	/* TODO: initialize JS object for incoming TOIPFParentalRating */
	sent = TPageEditor_VideoBroadcast_FireOnParentalRatingChange(eventTarget.fEditor, eventTarget.fElement_pix, (slim_char*)in_contentID, (slim_opaque)TJSThread_JSClass(thread), object, (slim_char*)in_DRMSystemID);

	/*Setting return value removed (as well as setting memory error)- for all event-triggering calls*/
	/* TJSThread_ReturnSetUndefined(thread); */
	TJSThread_Delete(thread);

	return sent;

exit_memory_error:
	TJSThread_Delete(thread);

	return slim_false;
}

slim_int
OIPFVideoBroadcast_GenerateParentalRatingError(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_contentID, slim_char const *in_rating, slim_char const *in_DRMSystemID)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TJSThread thread;
	TString rating;
	TDOMObj vbo_obj;
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)in_instance->fBrowserObject;

	if(in_rating == slim_nil)
		return slim_false;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	vbo_obj = HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_VideoBroadcast);
	if (vbo_obj == slim_nil) {
		return slim_false;
	}

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;

	rating = String_NewCS((slim_char*)in_rating);
	if(rating == slim_nil) {
		goto exit_memory_error;
	}

	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_ParentalRating, slim_nil, vbo_obj, (slim_opaque)rating, SLIM_DOMEXT_CREATIONREASON_VIDEOBROADCAST_ONPARENTALRATINGCHANGE);
	TString_Delete(rating);
	if(object == slim_nil) {
		goto exit_memory_error;
	}
	sent = TPageEditor_VideoBroadcast_FireOnParentalRatingError(eventTarget.fEditor, eventTarget.fElement_pix, (slim_char*)in_contentID, (slim_opaque)TJSThread_JSClass(thread), object, (slim_char*)in_DRMSystemID);
	TJSThread_Delete(thread);

	return sent;

exit_memory_error:
	TJSThread_Delete(thread);
	return slim_false;
}

slim_int
OIPFVideoBroadcast_GenerateStreamEvent(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_url, slim_char const *in_name, slim_char const *in_data, slim_char const *in_text, slim_char const *in_status)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_VideoBroadcast_FireOnStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, (slim_char*)in_url, (slim_char*)in_name, (slim_char*)in_data, (slim_char*)in_text, (slim_char*)in_status);
}

/*
	Events for ApplicationManager class
*/
slim_int OIPFApplicationManager_GenerateApplicationLoaded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TDOMObj parent_obj = slim_nil;
	TJSThread thread;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_ApplicationManager);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;


	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Application, slim_nil, parent_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_APPLICATIONMANAGER_GETOWNERAPPLICATION);
	if(object)
	{
		/* TODO: initialize JS object for incoming in_application */

		sent = TPageEditor_ApplicationManager_FireOnApplicationLoaded(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object);
	}

	TJSThread_Delete(thread);

	return sent;
}

slim_int OIPFApplicationManager_GenerateApplicationUnloaded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TDOMObj parent_obj = slim_nil;
	TJSThread thread;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_ApplicationManager);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;

	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Application, slim_nil, parent_obj, slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);
	if(object)
	{
		/* TODO: initialize JS object for incoming in_application */

		sent = TPageEditor_ApplicationManager_FireOnApplicationUnloaded(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object);
	}

	TJSThread_Delete(thread);

	return sent;
}

slim_int OIPFApplicationManager_GenerateLowMemory(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget)) {
		SLIM_DP(("OIPFApplicationManager_GenerateLowMemory, event target could not be extracted."));
		return slim_false;
	}

	return TPageEditor_ApplicationManager_FireOnLowMemory(eventTarget.fEditor, eventTarget.fElement_pix);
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
	TDOMObj parent_obj;
	TString ts_downloadid;
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)in_instance->fBrowserObject;


	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_DownloadManager);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;

	/* TODO: Should be OK now ? initialize JS object for incoming in_download */
	ts_downloadid = String_NewCS((slim_char*)in_downloadid);
	if(ts_downloadid == slim_nil) {
		goto exit_memory_error;
	}

	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Download, slim_nil, parent_obj, (slim_opaque)ts_downloadid, SLIM_DOMEXT_CREATIONREASON_DOWNLOADMANAGER_ONDOWNLOADSTATECHANGE);
	TString_Delete(ts_downloadid);

	if(object == slim_nil) {
		goto exit_memory_error;
	}
	/* ugh: casting state and reason to slim_init for now */
	sent = TPageEditor_DownloadManager_FireOnDownloadStateChange(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object, (slim_int)in_state, (slim_int)in_reason);

	TJSThread_Delete(thread);

	return sent;

exit_memory_error:
	TJSThread_Delete(thread);

	return slim_false;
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

	return TPageEditor_AVControl_FireOnFullScreenChange(eventTarget.fEditor, eventTarget.fElement_pix);
}

slim_int
OIPFAVControl_GeneratePlayStateChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_AVControl_FireOnPlayStateChangeX(eventTarget.fEditor, eventTarget.fElement_pix, 0, 0, 0);
}

slim_int
OIPFAVControl_GeneratePlaySpeedChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_AVControl_FireOnPlaySpeedChanged(eventTarget.fEditor, eventTarget.fElement_pix, in_speed);
}

slim_int
OIPFAVControl_GeneratePlayPositionChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_position)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_AVControl_FireOnPlayPositionChanged(eventTarget.fEditor, eventTarget.fElement_pix, in_position);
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
	/* ugh, needs to be implemented */
	return SLIM_E_OK;
}

OIPFDRMCPResultEnum
OIPFDRMAgent_GenerateContentPurchase(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFDRMCPeventIDEnum in_cpEventID, slim_char const *in_DRMSystemID)
{
	/* ugh, needs to be implemented */
	return SLIM_E_OK;
}


#endif

