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

/*To verify object's interface*/
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
#include <libwww/dom/private/oipf_application_manager_private.h>
#endif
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
#ifndef STB_PATCHES_ST20
	handleJSData = in_OIPFInstanceID->fBrowserObject;
#else
	handleJSData = (slim_handle) in_OIPFInstanceID->fBrowserObject;
#endif
	pluginJSData = slim_handle_lock(handleJSData);

    if (pluginJSData == slim_nil || pluginJSData->fBrowserPane == slim_nil) {
        slim_handle_unlock(handleJSData);
        return slim_false;
    }

    if (pluginJSData->fPageEmbedPix != slim_nil) {
        depot = TBrowserPane_PageDepot(pluginJSData->fBrowserPane);
        outline = TBrowserPane_PageOutline(pluginJSData->fBrowserPane);
        editor = TBrowserPane_PageEditor(pluginJSData->fBrowserPane);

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

    } else { /* This case should be called only when object is partially constructed (only JS part) */

        depot = TBrowserPane_PageDepot(pluginJSData->fBrowserPane);

        out_eventTargetSpec->fEditor = pluginJSData->fEditor;
        out_eventTargetSpec->fElement_pix = pluginJSData->fElementPix;
        out_eventTargetSpec->fPane = pluginJSData->fBrowserPane;
        out_eventTargetSpec->fScriptEngine = TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
        out_eventTargetSpec->fOutlinePix = PageDepotScriptEngine_OutlinePixForElement(out_eventTargetSpec->fScriptEngine,pluginJSData->fElementPix);
    }

    slim_handle_unlock(handleJSData);
	
	/* Still some security checks needed */
	if (slim_nil == out_eventTargetSpec->fEditor || slim_nil == out_eventTargetSpec->fElement_pix || slim_nil == out_eventTargetSpec->fOutlinePix) {
		/*leave - @TODO (should not happen - desync)*/
		return slim_false;
	}
	return slim_true;
}

#ifdef SLIM_CONFIG_USE_HBBTV
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFVideoBroadcastClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadManagerClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationManagerClass;
#ifdef STB_PATCHES_HBBTV_QUEUE
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVControlClass;
#endif /* STB_PATCHES_HBBTV_QUEUE */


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

static TDOMObj
HbbTV_ExtractReferenceObject(TOIPFInstanceID *in_instance)
{
	TDOMObj obj = slim_nil;
	if(slim_nil != in_instance)
	{
		THbbTvGenericObjectValue* pluginJSData;
		slim_handle	handleJSData;

#ifndef STB_PATCHES_ST20
		handleJSData = in_instance->fBrowserObject;
#else
		handleJSData = (slim_handle) in_instance->fBrowserObject;
#endif
		pluginJSData = slim_handle_lock(handleJSData);

		if ( slim_nil != pluginJSData  &&  slim_nil != pluginJSData->fRefObject ) 
		{
			obj = pluginJSData->fRefObject;
		}
	}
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
	slim_opaque object = slim_nil;
	TDOMObj parent_object;
	TExternChannel extChannel;


	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	if ( slim_nil == (parent_object =  HbbTV_ExtractReferenceObject(in_instance)))
	parent_object = HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_VideoBroadcast);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_object) 	return slim_false;
#ifdef STB_PATCHES_HBBTV_QUEUE
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	if(in_errorState!=OIPF_VIDEOBROADCAST_ERRORSTATE_NONE)
	{
			slim_handle hndl = TDOMObj_GetObjectValue(TScriptEngine_Class((iTJSThread*)eventTarget.fScriptEngine), parent_object);
			TAVControlObjectValue*	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);
			OIPFAVControl_makeQueueEmpty(pluginJSData);
			slim_handle_unlock(hndl);
	}
#endif
#endif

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
#ifdef STB_PATCHES_218
		extChannel.fInstanceId = in_instance;
#else
		extChannel.fInstanceId = *in_instance;
#endif

		/* gets copied and deleted in the creator function */
		object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Channel, slim_nil, parent_object, (TString)&extChannel, SLIM_DOMEXT_CREATIONREASON_EVENT_CHANNELCHANGEERROR);
		TString_Delete(extChannel.ccid);
	}

	if(object)
	{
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
	slim_opaque object = slim_nil;
	TExternChannel extChannel;
	TDOMObj parent_obj;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	if ( slim_nil == (parent_obj =  HbbTV_ExtractReferenceObject(in_instance)))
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
#ifdef STB_PATCHES_225
	} /* in the case of ccid==slim_nil we set a empty string (channel set to null) */
	else extChannel.ccid  = String_NewCS("");
	{
#endif /* STB_PATCHES_225 */
		if (!extChannel.ccid)
		{
			TJSThread_Delete(thread);
			return slim_false;
		}
#ifdef STB_PATCHES_218
		extChannel.fInstanceId = in_instance;
#else
		extChannel.fInstanceId = *in_instance;
#endif

		/* gets copied and deleted in the creator function */
		object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Channel, slim_nil,parent_obj, (TString)&extChannel, SLIM_DOMEXT_CREATIONREASON_EVENT_CHANNELCHANGESUCCEEDED);
		TString_Delete(extChannel.ccid);
	}

	if(object)
	{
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
#ifdef STB_PATCHES_HBBTV_QUEUE
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	if(in_errorState!=OIPF_VIDEOBROADCAST_ERRORSTATE_NONE)
	{
		TDOMObj o=HbbTV_ExtractReferenceObject(in_instance);
		if(o)
		{
			slim_handle hndl = TDOMObj_GetObjectValue(TScriptEngine_Class(eventTarget.fScriptEngine), o);
			TAVControlObjectValue*	pluginJSData = (TAVControlObjectValue*)slim_handle_lock(hndl);
			OIPFAVControl_makeQueueEmpty(pluginJSData);
			slim_handle_unlock(hndl);
		}
	}
#endif
#endif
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
	slim_opaque object = slim_nil;
	THBBTV_EventTargetSpec eventTarget;
	TJSThread thread;
	TString rating;
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)in_instance->fBrowserObject;
	TDOMObj parent_obj;

	if(!plugin_instance)
		return slim_false;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	if ( slim_nil == (parent_obj =  HbbTV_ExtractReferenceObject(in_instance)))
	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_VideoBroadcast);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;

	/* TODO: Should be OK now ? initialize JS object for incoming in_rating */
	rating = String_NewCS((slim_char*)in_rating);
	if (rating == slim_nil) {
		goto exit_memory_error;
	}

	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_ParentalRating, slim_nil, parent_obj, (TString)rating, SLIM_DOMEXT_CREATIONREASON_EVENT_VIDEOBROADCAST_ONPARENTALRATINGCHANGE);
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

	if ( slim_nil == (vbo_obj =  HbbTV_ExtractReferenceObject(in_instance)))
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

	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_ParentalRating, slim_nil, vbo_obj, (TString)rating, SLIM_DOMEXT_CREATIONREASON_EVENT_VIDEOBROADCAST_ONPARENTALRATINGCHANGE);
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

	if ( slim_nil == (parent_obj =  HbbTV_ExtractReferenceObject(in_instance)))
	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_ApplicationManager);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;


	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Application, slim_nil, parent_obj, slim_nil, SLIM_DOMEXT_CREATIONREASON_METHOD_APPLICATIONMANAGER_GETOWNERAPPLICATION);
	if(object)
	{
		/* TODO: initialize JS object for incoming in_application */

		sent = TPageEditor_ApplicationManager_FireOnApplicationLoaded(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object);
	}

	TJSThread_Delete(thread);

	return sent;
}

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_int OIPFApplicationManager_GenerateApplicationLoadError(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TDOMObj parent_obj = slim_nil;
	TJSThread thread;
	slim_handle hndl;
	
	

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	if ( slim_nil == (parent_obj =  HbbTV_ExtractReferenceObject(in_instance)))
	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_ApplicationManager);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	hndl = TDOMObj_GetObjectValue(TScriptEngine_Class(eventTarget.fScriptEngine), parent_obj);
	if (hndl)
	{
		TApplicationObjectValue * pData = slim_nil;
		iTOIPFAppMgr* appmgr;
		slim_pix app_pix;
		slim_char* id;
		TOIPFApp* app;

		pData = slim_handle_lock(hndl);
		appmgr = (iTOIPFAppMgr*) slim_handle_lock(pData->fAppMgr);
		id=TString_Lock(pData->fApplication.fId);
		app_pix=TOIPFApplicationManager_FindAppByAPPID(pData->fAppMgr,id);
		app = TSpecList_LockItem(&appmgr->fApps, app_pix);
		if(app->fParentApp)
		{
			TOIPFAppMgr_StopApp(pData->fAppMgr,app->fParentApp,slim_nil); /*can't find stop peer*/
		}
		TSpecList_UnlockItem(&appmgr->fApps, app_pix);
		slim_handle_unlock(pData->fAppMgr);
		TString_Unlock(pData->fApplication.fId);
	}
#endif
	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;

	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Application, slim_nil, parent_obj, slim_nil,SLIM_DOMEXT_CREATIONREASON_EVENT_APPLICATION);
	if(object)
	{
		/* TODO: initialize JS object for incoming in_application */

		sent = TPageEditor_ApplicationManager_FireOnApplicationLoadError(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), object);
	}

	TJSThread_Delete(thread);

	return sent;
}
#endif

slim_int OIPFApplicationManager_GenerateApplicationUnloaded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, HbbTVApplicationInfo *in_application)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TDOMObj parent_obj = slim_nil;
	TJSThread thread;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	if ( slim_nil == (parent_obj =  HbbTV_ExtractReferenceObject(in_instance)))
	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM1_IF_ApplicationManager);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;

	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Application, slim_nil, parent_obj, slim_nil,SLIM_DOMEXT_CREATIONREASON_EVENT_APPLICATION);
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

	if ( slim_nil == (parent_obj =  HbbTV_ExtractReferenceObject(in_instance)))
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

	object = (slim_opaque)DOMExt_NewProtoInstance(thread, SLIM_DOM822_IF_Download, slim_nil, parent_obj, (TString)ts_downloadid, SLIM_DOMEXT_CREATIONREASON_EVENT_DOWNLOADMANAGER_ONDOWNLOADSTATECHANGE);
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

#ifdef STB_PATCHES_HBBTV_QUEUE
extern slim_bool OIPFAVControl_checkPlayQueue(TScriptEngine in_engine, TBrowserPane* pane, slim_pix outline_pix);
#endif /* STB_PATCHES_HBBTV_QUEUE */

slim_int
OIPFAVControl_GeneratePlayStateChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
#ifdef STB_PATCHES_HBBTV_QUEUE
	slim_int ret;
	THBBTV_EventTargetSpec eventTarget;
	TJSThread thread;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return SLIM_E_INVAL;

	ret = TPageEditor_AVControl_FireOnPlayStateChangeX(eventTarget.fEditor, eventTarget.fElement_pix, 0, 0, 0);

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return SLIM_E_NOMEM;


	/* check if the player stopped and we can play the next item from the queue */
	if ( ! OIPFAVControl_checkPlayQueue(thread, eventTarget.fPane, eventTarget.fOutlinePix)){
		TJSThread_Delete(thread);
		return SLIM_E_GENERIC;
	}
	/*TJSThread_ReturnSetUndefined(thread);*/

	TJSThread_Delete(thread);

	return ret;
#else
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_AVControl_FireOnPlayStateChangeX(eventTarget.fEditor, eventTarget.fElement_pix, 0, 0, 0);
#endif /* STB_PATCHES_HBBTV_QUEUE */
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
	/* ugh, maybe needs more implementation */
	THBBTV_EventTargetSpec eventTarget;
	
	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnContentPurchaseMessageReceived(eventTarget.fEditor, eventTarget.fElement_pix, in_messageNb, (slim_char*)in_messageBytes, (slim_char*)in_DRMSystemID);
}

OIPFDRMCPResultEnum
OIPFDRMAgent_GenerateContentPurchase(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFDRMCPeventIDEnum in_cpEventID, slim_char const *in_DRMSystemID)
{
	/* ugh, maybe needs more implementation */
	THBBTV_EventTargetSpec eventTarget;
	
	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireOnContentPurchase(eventTarget.fEditor, eventTarget.fElement_pix, in_cpEventID, (slim_char*)in_DRMSystemID);
}


#endif

slim_int
Html5_MediaEvent_Generate_onplaying(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_PLAYING, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onpause(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_PAUSE, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onended(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_ENDED, slim_nil, slim_nil, 0);	
}

slim_int 
Html5_MediaEvent_Generate_onerror(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;
	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_ERROR, slim_nil, slim_nil, 0);	
}

slim_int 
Html5_MediaEvent_Generate_onabort(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_ABORT, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_oncanplay(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_CANPLAY, slim_nil, slim_nil, 0);	
}
	
slim_int
Html5_MediaEvent_Generate_oncanplaythrough(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_CANPLAYTHROUGH, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_ondurationchange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_DURATIONCHANGE, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onemptied(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_EMPTIED, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onloadeddata(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_LOADEDDATA, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onloadedmetadata(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_LOADEDMETADATA, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onloadstart(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_LOADSTART, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onplay(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_PLAY, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onprogress(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_PROGRESS, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onratechange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_RATECHANGE, slim_nil, slim_nil, 0);	
}


slim_int
Html5_MediaEvent_Generate_onseeked(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_SEEKED, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onseeking(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_SEEKING, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onstalled(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_STALLED, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onsuspend(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_SUSPEND, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_ontimeupdate(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_TIMEUPDATE, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onvolumechange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_VOLUMECHANGE, slim_nil, slim_nil, 0);	
}

slim_int
Html5_MediaEvent_Generate_onwaiting(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	THBBTV_EventTargetSpec eventTarget;

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	return TPageEditor_FireStreamEvent(eventTarget.fEditor, eventTarget.fElement_pix, SLIM_PAGEEVENT_TYPEID_WAITING, slim_nil, slim_nil, 0);	
}

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
slim_int OIPFSearchManager_GenerateMetadataUpdate(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TDOMObj parent_obj = slim_nil;
	TJSThread thread;
	slim_handle hndl;
	
	

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	if ( slim_nil == (parent_obj =  HbbTV_ExtractReferenceObject(in_instance)))
	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM822_IF_SearchManager);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;

	/* TODO: initialize JS object for incoming in_application */

	sent = TPageEditor_SearchManager_FireOnMetadataUpdate(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), parent_obj);


	TJSThread_Delete(thread);

	return sent;
}

slim_int OIPFSearchManager_GenerateMetadataSearch(TOIPFContext in_ctx, TOIPFInstanceID *in_instance)
{
	slim_int sent = 0;
	THBBTV_EventTargetSpec eventTarget;
	slim_opaque object;
	TDOMObj parent_obj = slim_nil;
	TJSThread thread;
	slim_handle hndl;
	
	

	if(!HbbTVObject_extractEventTarget(in_instance, &eventTarget))
		return slim_false;

	if ( slim_nil == (parent_obj =  HbbTV_ExtractReferenceObject(in_instance)))
	parent_obj =  HbbTV_FindObjectFromOutline(eventTarget.fScriptEngine, eventTarget.fOutlinePix,SLIM_DOM822_IF_SearchManager);
	/*If there is no JS object assosiated with the OIPF one - do not proceed
	there is no listener for this event*/
	if (!parent_obj) 	return slim_false;

	thread = JSThread_New(TPageDepotScriptEngineDOMBind_Context(eventTarget.fScriptEngine));
	if(!thread)
		return slim_false;


	/* TODO: initialize JS object for incoming in_application */

	sent = TPageEditor_SearchManager_FireOnMetadataSearch(eventTarget.fEditor, eventTarget.fElement_pix, (slim_opaque)TJSThread_JSClass(thread), parent_obj);


	TJSThread_Delete(thread);

	return sent;
}
#endif
