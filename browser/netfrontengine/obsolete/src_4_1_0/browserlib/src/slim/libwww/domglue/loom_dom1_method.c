/*
	loom_dom1_method.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/www/domevent.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/domevent.h>
#include <slim/private/www/dombind.h>
#include <slim/private/token/domev.h>

#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>
#include "../dom/slim_dom_ext_framework.h"
#endif /* SLIM_CONFIG_USE_HBBTV */

#ifdef SLIM_CONFIG_LOOM
#ifdef SLIM_CONFIG_DOM

#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
/* VideoBroadcast object function prototypes */
void OIPFVideoBroadcastPrototype_bindToCurrentChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_createChannelObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_getChannelConfig(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_getVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_nextChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_prevChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_recordNow(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_release(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_setChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_setSpeed(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_stopRecording(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_stopTimeshift(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFVideoBroadcastPrototype_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* AVControlObject function prototypes */
void OIPFAVControlPrototype_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_getSinkProtocolInfo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_getTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_next(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_play(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_previous(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_setTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFAVControlPrototype_setSource(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfDrmAgent function prototypes */
void OIPFDrmAgentPrototype_sendDRMMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfDownloadManager function prototypes */
void OIPFDownloadManagerPrototype_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadManagerPrototype_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadManagerPrototype_getDownloads(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadManagerPrototype_createFilteredList(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfDownloadTrigger */
void OIPFDownloadTriggerPrototype_registerDownload(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
void OIPFDownloadTriggerPrototype_registerDownloadURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfParentalControlManager */
void OIPFParentalControlManagerPrototype_getBlockUnrated(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfCapabilities */
void OIPFCapabilitiesPrototype_hasCapability(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);
/* oipfApplicationManager */
void OIPFApplicationManagerPrototype_getOwnerApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv);

#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */

void
DOM1_Method_addColorStop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double offset;
	TDOMString color_str;
	TScriptEngineClass *engine_class;
	TColor color;
	slim_bool valid_color, finite;
	TDOMBind *bind;
	slim_pix entry_pix;
	TDOMBindCanvasGradientObjEntry *entry;
	TCanvasGradient gradient;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_addColorStop);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addColorStop()"));
    /*
      CanvasGradient            retval = void, args = {in float offset,  in DOMString color}, exceptions = {}
    */

	if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_addColorStop->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "addColorStop()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &offset, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	color_str = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!color_str) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TDOMString_Delete(color_str);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_CanvasGradient) {
		TDOMString_Delete(color_str);
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	valid_color = slim_www_read_css3_color(TDOMString_Lock(color_str), TDOMString_Length(color_str), &color);
	TDOMString_Unlock(color_str);
	TDOMString_Delete(color_str);
	if (!valid_color) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return;
	}
	
	TDOMObj_GetBindAndBindPix(engine_class, in_obj, &bind, &entry_pix);
	entry = (TDOMBindCanvasGradientObjEntry *) TDOMBind_LocateEntry(bind, entry_pix);
	gradient = (TCanvasGradient) entry->fUserData;
	TDOMBind_UnlocateEntry(bind, entry_pix);
	
	err = TCanvasGradient_AddColorStop(gradient, offset, color);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "addColorStop()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_addEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, flag, len;
	slim_char *s;
	slim_bool use_capture, b;

    SLIM_ENTER(DOM1_Method_addEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addEventListener()"));
    /*
      Node                      retval = void, args = {in DOMString type, in EventListener listener, in boolean useCapture}, exceptions = {}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	s = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	event_type = DOMUtil_FindEventType(&s, &len, slim_false);
	if (event_type < 0) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 1, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	use_capture = TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	flag = use_capture ? SLIM_PAGELISTENER_FLAG_USECAPTURE : SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_USE_HBBTV
	if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event_type))
		flag = SLIM_FLAG_NONE;
#endif

	b = DOMUtil_AddEventListener(in_engine, in_obj, fobj, event_type, s, len, flag);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (b) {
		TScriptEngine_SetReturn_void(in_engine);
	}
}

#ifdef SLIM_CONFIG_USE_HBBTV
slim_int StreamEventListenerArgumentParsing(TScriptEngine in_engine, TDOMObj in_obj, TDOMArgs* in_argv, slim_bool enable, TDOMString *out_domus, TDOMObj *out_fobj)
{
	TDOMString dom_url, dom_str, domus;
	TDOMObj fobj;
	TDOMStringFormatCookie cookie;
	TDOMValue v;
	slim_char *u, *s;
	slim_int ulen, slen, err = SLIM_E_OK;
	TOIPFInstanceID instanceId = {0};
	TDOMValue arg0;
	TDOMValue arg1;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);
	slim_int domModule = DOMIF_GetModuleNum(interfaceType);
	slim_handle hndl = slim_nil;

	if(!out_fobj || !out_domus) {
		return SLIM_E_INVAL;
	}

	TDOMArgs_GetItem(in_argv, 0, &arg0);
	if (!TDOMValue_IsDOMString(&arg0)) {
		return SLIM_E_INVAL;
	}
	dom_url = TDOMArgs_ToString(in_engine, in_argv, 0);
	if (!dom_url) {
		return SLIM_E_INVAL;
	}

	TDOMArgs_GetItem(in_argv, 1, &arg1);
	if (!TDOMValue_IsDOMString(&arg1)) {
		return SLIM_E_INVAL;
	}
	dom_str = TDOMArgs_ToString(in_engine, in_argv, 1);
	if (!dom_str) {
		return SLIM_E_INVAL;
	}

	TDOMArgs_GetItem(in_argv, 2, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		return SLIM_E_INVAL;
	}

	u = TDOMString_Lock(dom_url);
	s = TDOMString_Lock(dom_str);
	ulen = TDOMString_Length(dom_url);
	slen = TDOMString_Length(dom_str);

	/* Peer filtering notification */
	if (domModule == 1) {
		/* HbbTV objects in DOM module 1 are all plugins. */
		THbbTvGenericObjectValue *pluginJSData = slim_nil;
		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		pluginJSData = (THbbTvGenericObjectValue*)slim_handle_lock(hndl);
		OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &pluginJSData->oipfInstanceID, u, s, enable);
		slim_handle_unlock(hndl);
	} else if (domModule = 3) {
		/* In DOM module 3 (DOM822) there are only non-plugin classes, they store the instance ID of
		   the pluin which created them 
		 */
		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		switch (interfaceType) {
		case SLIM_DOM822_IF_Programme:
			{
				TProgrammeObjectValue * objectValue;
				objectValue = (TProgrammeObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_ProgrammeCollection:
			{
				TProgrammeCollectionObjectValue * objectValue;
				objectValue = (TProgrammeCollectionObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_Channel:
			{
				TChannelObjectValue * objectValue;
				objectValue = (TChannelObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_ChannelList:
			{
				TChannelListObjectValue * objectValue;
				objectValue = (TChannelListObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_ChannelConfig:
			{
				TChannelConfigObjectValue * objectValue;
				objectValue = (TChannelConfigObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_ParentalRating:
			{
				TParentalRatingObjectValue * objectValue;
				objectValue = (TParentalRatingObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_ParentalRatingCollection:
			{
				TParentalRatingCollectionObjectValue * objectValue;
				objectValue = (TParentalRatingCollectionObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_ParentalRatingScheme:
			{
				TParentalRatingSchemeObjectValue * objectValue;
				objectValue = (TParentalRatingSchemeObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_ParentalRatingSchemeCollection:
			{
				TParentalRatingSchemeCollectionObjectValue * objectValue;
				objectValue = (TParentalRatingSchemeCollectionObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_Download:
			{
				TDownloadObjectValue * objectValue;
				objectValue = (TDownloadObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_DownloadCollection:
			{
				TDownloadCollectionObjectValue * objectValue;
				objectValue = (TDownloadCollectionObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_Application:
			{
				TApplicationObjectValue * objectValue;
				objectValue = (TApplicationObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_ApplicationPrivateData:
			{
				TApplicationPrivateDataObjectValue * objectValue;
				objectValue = (TApplicationPrivateDataObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_KeySet:
		case SLIM_DOM822_IF_Keyset:
			{
				TKeySetObjectValue * objectValue;
				objectValue = (TKeySetObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_Configuration:
			{
				TConfigurationObjectValue * objectValue;
				objectValue = (TConfigurationObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_DiscInfo:
			{
				TDiscInfoObjectValue * objectValue;
				objectValue = (TDiscInfoObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_DRMControlInformation:
			{
				TDRMControlInformationObjectValue * objectValue;
				objectValue = (TDRMControlInformationObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_DRMControlInformationCollection:
			{
				TDRMControlInfoCollectionObjectValue * objectValue;
				objectValue = (TDRMControlInfoCollectionObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_AVComponent:
			{
				TAVComponentObjectValue * objectValue;
				objectValue = (TAVComponentObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		case SLIM_DOM822_IF_OipfObjectFactory:
			{
				TOipfObjectFactoryObjectValue * objectValue;
				objectValue = (TOipfObjectFactoryObjectValue*)slim_handle_lock(hndl);
				OIPFVideoBroadcast_SetStreamEventFilterPeer(slim_nil, &objectValue->ancestorOipfInstanceID, u, s, enable);
				slim_handle_unlock(hndl);
			}
			break;
		}
	}


	/* Create a user event with the eventType set to "StreamEventListener::targetURL::eventName" */
	domus = DOMString_NewCS(SLIM_T("StreamEventListener::"));
	if(domus) {
		slim_bool format;
		TDOMString_StartFormat(domus, &cookie);
		format = TDOMString_FormatSS(domus, &cookie, u, ulen);
		format = format && TDOMString_FormatCS(domus, &cookie, SLIM_T("::"));
		format = format && TDOMString_FormatSS(domus, &cookie, s, slen);
		TDOMString_EndFormat(domus, &cookie);

		if(format) {
			*out_domus = domus;
			*out_fobj = fobj;
			err = SLIM_E_OK;
		} else {
			TDOMString_Delete(domus);
			err = SLIM_E_NOMEM;
		}
	} else {
		err = SLIM_E_NOMEM;
	}

	TDOMString_Unlock(dom_str);
	TDOMString_Unlock(dom_url);

	return err;
}
#endif

void
DOM1_Method_addStreamEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TDOMString dom_us;
	TDOMObj fobj;
	slim_int err, uslen;
	slim_char *us;
	slim_bool b;

    SLIM_ENTER(DOM1_Method_addStreamEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method addStreamEventListener()"));
    SLIM_DP(("DOM1_Method_addStreamEventListener"));
    /*
      VideoBroadcast            retval = void, args = {DOMString targetURL,  DOMString eventName,  EventListener listener}, exceptions = {}
    */

	err = StreamEventListenerArgumentParsing(in_engine, in_obj, in_argv, slim_true, &dom_us, &fobj);
	if (err == SLIM_E_NOTFOUND || err == SLIM_E_INVAL) {
/*		TScriptEngine_SetSyntaxError(in_engine);*/
		return;
	}
	if(err != SLIM_E_OK) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	us = TDOMString_Lock(dom_us);
	uslen = TDOMString_Length(dom_us);
	b = DOMUtil_AddEventListener(in_engine, in_obj, fobj, SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT, us, uslen, SLIM_FLAG_NONE);
	TDOMString_Unlock(dom_us);
	TDOMString_Delete(dom_us);

	if (b) {
		TScriptEngine_SetReturn_void(in_engine);
	}
#else
	TScriptEngine_SetReturn_void(in_engine);
#endif
}

void DOMBind_Ext_AddAttributesToAppendedObject(TScriptEngine in_engine, TDOMObj in_obj, slim_pix in_tree_pix, TPageOutline *outline);

void
DOM1_Method_appendChild(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj child_obj;
	TScriptEngineClass *engine_class;
	TNetDoc *child_netdoc, *this_netdoc;
	slim_pix child_start_pix, child_end_pix, this_tree_pix;
	slim_int err, iftype;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_appendChild);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method appendChild()"));
    /*
      Node                      retval = Node, args = {in Node newChild}, exceptions = {DOMException}
    */

	err = TDOMArgs_GetDOMObj(in_argv, 0, &child_obj);
	if (err != SLIM_E_OK || !child_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodeOrDocumentFragmentPix(engine_class, child_obj, &child_netdoc, &child_start_pix, &child_end_pix)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &this_netdoc, &this_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}
	if (child_netdoc != this_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
#ifdef SLIM_CONFIG_USE_HBBTV
	{
		TPageOutline *outline;
		slim_pix tree_pix;
		TDOMBindClass *bind_class;
		slim_int iftype;
		TNetDoc *netdoc;		
		outline = TNetDoc_PageOutline(child_netdoc);
		
		TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype);
		tree_pix = TPageOutline_ParentItem(outline, child_start_pix);
		if (iftype == SLIM_DOM1_IF_HTMLObjectElement)
			DOMBind_Ext_AddAttributesToAppendedObject(in_engine, child_obj, tree_pix, outline);
	}
#endif	
	err = TNetDoc_AppendChildNode(this_netdoc, this_tree_pix, child_start_pix, child_end_pix, &invoker);
#ifdef REDUCE_DRAW_FOR_APPENDCHILD
	TScriptEngine_NotifyUpdateWindowByAppendChild(in_engine, in_obj);
#endif /* REDUCE_DRAW_FOR_APPENDCHILD */
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).appendChild(%x-%x)", this_tree_pix, child_start_pix, child_end_pix));
#ifdef REDUCE_DRAW_FOR_APPENDCHILD
		TScriptEngine_SkipUpdateWindowByAppendChild(in_engine, in_obj);
#endif /* REDUCE_DRAW_FOR_APPENDCHILD */
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_obj(in_engine, child_obj);
	}
}


void
DOM1_Method_appendData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	TDOMString dom_str;
	slim_char *str;
	slim_int len, err, iftype;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_appendData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method appendData()"));
    /*
      CharacterData             retval = void, args = {in DOMString arg}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	dom_str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!dom_str)
		return;
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	str = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	err = DOMUtil_AppendTextData(netdoc, tree_pix, str, len, &invoker);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
	    TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_arc(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, radius, startAngle, endAngle;
	slim_bool anticlockwise, finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_arc);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method arc()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float radius,  in float startAngle,  in float endAngle,  in boolean anticlockwise}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_arc->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "arc()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &radius, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &startAngle, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &endAngle, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	anticlockwise = TDOMArgs_ToBoolean(in_engine, in_argv, 5);

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_Arc(canvas, x, y, radius, startAngle, endAngle, anticlockwise);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "arc()");
    TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_arcTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_arcTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method arcTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x1,  in float y1,  in float x2,  in float y2,  in float radius}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_arcTo->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "arcTo()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "arcTo()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_attachEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, len;
	slim_char *s;
	slim_bool b;

    SLIM_ENTER(DOM1_Method_attachEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method attachEvent()"));
    /*
      Node                      retval = void, args = {in DOMString type, in EventListener listener}, exceptions = {}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	s = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	event_type = DOMUtil_FindEventType(&s, &len, slim_true);
	if (event_type < 0) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 1, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	b = DOMUtil_AddEventListener(in_engine, in_obj, fobj, event_type, s, len, SLIM_FLAG_NONE);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (b) {
		TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_beginPath(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_beginPath);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method beginPath()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_BeginPath(canvas);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "beginPath()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_bezierCurveTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double cp1x, cp1y, cp2x, cp2y, x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_bezierCurveTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bezierCurveTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float cp1x,  in float cp1y,  in float cp2x,  in float cp2y,  in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_bezierCurveTo->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bezierCurveTo()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &cp1x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &cp1y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &cp2x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &cp2y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 5, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_BezierCurveTo(canvas, cp1x, cp1y, cp2x, cp2y, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bezierCurveTo()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}

#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_bindToCurrentChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_bindToCurrentChannel);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method bindToCurrentChannel()"));
    SLIM_DP(("DOM1_Method_bindToCurrentChannel"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_bindToCurrentChannel->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "bindToCurrentChannel()");
    }

	OIPFVideoBroadcastPrototype_bindToCurrentChannel(in_engine, in_obj, in_function, in_argv);
	return;
	
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "bindToCurrentChannel()");
    TScriptEngine_SetReturn_void(in_engine);
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */

void
DOM1_Method_clearRect(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, w, h;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_clearRect);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clearRect()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float w,  in float h}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_clearRect->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "clearRect()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &h, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_ClearRect(canvas, x, y, w, h);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clearRect()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_clip(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_clip);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method clip()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_clip->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "clip()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "clip()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_cloneNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	slim_bool deep;
	TDOMBindClass *bind_class;
	TNetDoc *netdoc;
	slim_pix window_pix, tree_pix;
	TDOMObj obj;
	slim_int err, iftype;

	SLIM_ENTER(DOM1_Method_cloneNode);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method cloneNode()"));
	/*
	  Node                      retval = Node, args = {in boolean deep}, exceptions = {}
	*/

	deep = TDOMArgs_ToBoolean(in_engine, in_argv, 0);

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		/* Ugh!: not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	err = DOMUtil_CloneNode(bind_class, in_engine, window_pix, netdoc, tree_pix, deep, &obj);
	if (err == SLIM_E_OK) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else if (err == SLIM_E_NOTSUPPORTED) {
		TScriptEngine_SetReturn_null(in_engine);
	} else {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
	}
}


void
DOM1_Method_closePath(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_closePath);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method closePath()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_ClosePath(canvas);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "closePath()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_contains(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_pix element_pix, this_pix;
	TDOMObj element_obj;
	TNetDoc *netdoc, *element_netdoc;
	TPageOutline *outline;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_int iftype;
	slim_int err;
	slim_bool result;
	
    SLIM_ENTER(DOM1_Method_contains);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method contains()"));
    /*
      Element                   retval = boolean, args = {in Element element}, exceptions = {}
    */

	err = TDOMArgs_GetDOMObj(in_argv, 0, &element_obj);
	if (err != SLIM_E_OK || !element_obj) {
	    TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}
	engine_class = TScriptEngine_Class(in_engine);

	iftype = TDOMObj_GetInterface(engine_class, element_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &this_pix) ||
		!TDOMObj_GetNetDocPix(engine_class, element_obj, &element_netdoc, &element_pix)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
		return;
	}

	if (element_netdoc != netdoc) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}
	
	outline = TNetDoc_PageOutline(netdoc);
	result = TPageOutline_IsAncestorOf(outline, this_pix, element_pix);
	TScriptEngine_SetReturn_boolean(in_engine, result);
}


void
DOM1_Method_createAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	TDOMString name;
	slim_split_ss localname, value;
	slim_pix window_pix;
	TDOMObj attr_obj;

    SLIM_ENTER(DOM1_Method_createAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createAttribute()"));
    /*
      Document                  retval = Attr, args = {in DOMString name}, exceptions = {DOMException}
    */

	name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!name)
		return;
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	SLIM_SPLIT_SS_SET(localname, TDOMString_Lock(name), TDOMString_Length(name));
	SLIM_SPLIT_SS_SET(value, slim_nil, 0);
	attr_obj = DOMBind_CreateAttrNodeObj(bind_class, in_engine, window_pix, TDOMObj_Nil, slim_nil, slim_nil, &localname, &value, SLIM_FLAG_NONE, slim_nil);
	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	if (!attr_obj)
		return;
	TScriptEngine_SetReturn_obj(in_engine, attr_obj);
}


void
DOM1_Method_createAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	TDOMString uri, qname;
	slim_split_ss uri_ss, ss[2], value_ss;
	slim_pix window_pix;
	TDOMObj attr_obj;

    SLIM_ENTER(DOM1_Method_createAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createAttributeNS()"));
    /*
      Document                  retval = Attr, args = {in DOMString namespaceURI, in DOMString qualifiedName}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	qname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!qname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	ss[0].s = TDOMString_Lock(qname);
	ss[0].len = TDOMString_Length(qname);

	if (!slim_splboth_char(&ss[0], SLIM_C(':'))) {
		ss[0] = ss[1];
		SLIM_SPLIT_SS_SET(ss[1], slim_nil, 0);
	}
	/* ss[1] is prefix and ss[0] is localname */
	if (!uri && ss[1].len > 0)
		goto namespace_err;

	SLIM_SPLIT_SS_SET(value_ss, slim_nil, 0);
	attr_obj = DOMBind_CreateAttrNodeObj(bind_class, in_engine, window_pix, TDOMObj_Nil, &uri_ss, &ss[1], &ss[0], &value_ss, SLIM_FLAG_NONE, slim_nil);
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	TDOMString_Unlock(qname);
	TDOMString_Delete(qname);
	if (!attr_obj)
		return;
	TScriptEngine_SetReturn_obj(in_engine, attr_obj);
	return;

namespace_err:
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	TDOMString_Unlock(qname);
	TDOMString_Delete(qname);
	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NAMESPACE_ERR);
}


void
DOM1_Method_createCDATASection(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString text_data;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *text_data_s;
	slim_int text_data_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createCDATASection);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createCDATASection()"));
    /*
      Document                  retval = CDATASection, args = {in DOMString data}, exceptions = {DOMException}
    */

    text_data = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!text_data) {
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	text_data_s = TDOMString_Lock(text_data);
	text_data_len = TDOMString_Length(text_data);
	err = DOMUtil_CreateCDATASection(bind_class, in_engine, window_pix, text_data_s, text_data_len, &obj);
	TDOMString_Unlock(text_data);
	TDOMString_Delete(text_data);
	if (err != SLIM_E_OK) {
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_createChannelObject(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createChannelObject);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createChannelObject()"));
    SLIM_DP(("DOM1_Method_createChannelObject"));
    /*
      VideoBroadcast            retval = Channel, args = {in long idType,  in long onid,  in long tsid,  in long sid,  in long sourceID,  in DOMString dsd}, exceptions = {}
      VideoBroadcast            retval = Channel, args = {in long idType,  in long onid,  in long tsid,  in long sid,  in long sourceID,  in DOMString dsd}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createChannelObject->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createChannelObject()");
    }

	OIPFVideoBroadcastPrototype_createChannelObject(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_createComment(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString text_data;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *text_data_s;
	slim_int text_data_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createComment);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createComment()"));
    /*
      Document                  retval = Comment, args = {in DOMString data}, exceptions = {}
    */

	text_data = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!text_data)
		return;

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	text_data_s = TDOMString_Lock(text_data);
	text_data_len = TDOMString_Length(text_data);
	err = DOMUtil_CreateComment(bind_class, in_engine, window_pix, text_data_s, text_data_len, &obj);
	TDOMString_Unlock(text_data);
	TDOMString_Delete(text_data);
	if (err != SLIM_E_OK)
		return;
	TScriptEngine_SetReturn_obj(in_engine, obj);
}


void
DOM1_Method_createDocument(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, qname;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMBindClass *bind_class;
	slim_pix window_pix, root_pix;
	slim_split_ss uri_ss, qname_ss, prefix_ss, localname_ss;
	slim_int err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createDocument);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createDocument()"));
    /*
      DOMImplementation         retval = Document, args = {in DOMString namespaceURI, in DOMString qualifiedName, in DocumentType doctype}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 1, &qname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		if (qname) {
			TDOMString_Delete(qname);
		}
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if ((uri != slim_nil) && (qname == slim_nil)) {
		TDOMString_Delete(uri);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NAMESPACE_ERR);
		return;
	}

	bind = TDOMObj_GetBind(engine_class, in_obj);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	if (qname) {
		qname_ss.s = TDOMString_Lock(qname);
		qname_ss.len = TDOMString_Length(qname);
	} else {
		qname_ss.s = slim_nil; qname_ss.len = 0;
	}

	if (!DOMUtil_IsValidQualifiedName(&uri_ss, &qname_ss, &prefix_ss, &localname_ss)) {
		goto namespace_err;
	}

	err = DOMBind_NewXMLDocumentWindow(bind_class, bind->fSelfPane, bind, &uri_ss, &prefix_ss, &localname_ss, TScriptEngine_CharSet(in_engine), &window_pix, &root_pix);
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}
	if (err != SLIM_E_OK) {
		if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_CHARACTER_ERR);
		} else {
			TScriptEngine_SetMemoryError(in_engine);
		}
		return;
	}
	obj = DOMBind_CreateNodeObj(bind_class, in_engine, window_pix, root_pix, SLIM_DOM_READONLY, SLIM_DOM1_IF_Document, slim_nil);
	if (TDOMObj_IsNil(obj)) {
		DOMBind_DeleteDOMBindWindow(bind_class, window_pix);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	DOMBind_DeleteDOMBindWindow(bind_class, window_pix);
	return;

namespace_err:
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}
	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NAMESPACE_ERR);
}

static slim_int
DOMUtil_CreateDocumentFragmentObj(TScriptEngine in_engine, TDOMObj in_document_obj, TDOMValue *out_val)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix window_pix, pix;

	if (!TDOMObj_GetNetDoc(engine_class, in_document_obj, &netdoc)) {
		TDOMValue_SetNull(out_val);
		return SLIM_E_OK;
	}
	outline = TNetDoc_PageOutline(netdoc);
	pix = TPageOutline_NewRoot(outline);
	if (pix == slim_pix_nil) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	TPageOutline_ChainChildLast(outline, outline->fUnchainRoot, pix);

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_document_obj);
	if (TDOMObj_IsNil(DOMBind_CreateNodeObj(bind_class, in_engine, window_pix, pix, slim_false, SLIM_DOM1_IF_DocumentFragment, out_val))) {
		TPageOutline_DeleteNode(outline, pix);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

void
DOM1_Method_createDocumentFragment(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMValue value;
	slim_int err;

    SLIM_ENTER(DOM1_Method_createDocumentFragment);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createDocumentFragment()"));
    /*
      Document                  retval = DocumentFragment, args = {}, exceptions = {}
    */

	err = DOMUtil_CreateDocumentFragmentObj(in_engine, in_obj, &value);
	if (err != SLIM_E_OK)
		return;
    TScriptEngine_SetReturn_value(in_engine, &value);
}


void
DOM1_Method_createDocumentType(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createDocumentType);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createDocumentType()"));
    /*
      DOMImplementation         retval = DocumentType, args = {in DOMString qualifiedName, in DOMString publicId, in DOMString systemId}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createDocumentType->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createDocumentType()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createDocumentType()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_createElement(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString tag_name;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *tag_name_s;
	slim_int tag_name_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createElement);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createElement()"));
    /*
      Document                  retval = Element, args = {in DOMString tagName}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &tag_name)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	if (tag_name) {
		tag_name_s = TDOMString_Lock(tag_name);
		tag_name_len = TDOMString_Length(tag_name);
	} else {
		tag_name_s = slim_nil; tag_name_len = 0;
	}
	err = DOMUtil_CreateElement(bind_class, in_engine, window_pix, tag_name_s, tag_name_len, slim_nil, &obj);
	if (tag_name) {
		TDOMString_Unlock(tag_name);
		TDOMString_Delete(tag_name);
	}
	if (err != SLIM_E_OK) {
		if (err != SLIM_E_NOMEM && err != SLIM_E_INVAL)
			TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}


void
DOM1_Method_createElementNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, qname;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_split_ss uri_ss, qname_ss, prefix_ss, localname_ss;
	slim_int err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createElementNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createElementNS()"));
    /*
      Document                  retval = Element, args = {in DOMString namespaceURI, in DOMString qualifiedName}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 1, &qname)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	if (qname) {
		qname_ss.s = TDOMString_Lock(qname);
		qname_ss.len = TDOMString_Length(qname);
	} else {
		qname_ss.s = slim_nil; qname_ss.len = 0;
	}

	if (!DOMUtil_IsValidQualifiedName(&uri_ss, &qname_ss, &prefix_ss, &localname_ss)) {
		goto namespace_err;
	}

	err = DOMUtil_CreateElementNS(bind_class, in_engine, window_pix, &uri_ss, &prefix_ss, &localname_ss, slim_nil, &obj);
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}
	if (err != SLIM_E_OK) {
		if (err != SLIM_E_NOMEM && err != SLIM_E_INVAL) {
			TScriptEngine_SetReturn_null(in_engine);
		}
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
	return;

namespace_err:
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (qname) {
		TDOMString_Unlock(qname);
		TDOMString_Delete(qname);
	}
	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NAMESPACE_ERR);
}


void
DOM1_Method_createEntityReference(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createEntityReference);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createEntityReference()"));
    /*
      Document                  retval = EntityReference, args = {in DOMString name}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createEntityReference->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createEntityReference()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createEntityReference()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_createEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	slim_char *str;
	slim_int len, module;
	TDOMBind *bind;
	TDOMObj event_obj;
	TDOMValue v;
	TScriptEngineClass *engine_class;

    SLIM_ENTER(DOM1_Method_createEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createEvent()"));
    /*
      Document                  retval = Event, args = {in DOMString eventType}, exceptions = {DOMException}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	str = TDOMString_Locate(dom_str);
	len = TDOMString_Length(dom_str);
	module = DOMEvent_FindModule(str, len);
	TDOMString_Unlocate(dom_str);
	TDOMString_Delete(dom_str);
	if (module == SLIM_DOMEVENT_MODULE_NONE) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_SUPPORTED_ERR);
		return;
	}
	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	bind = TDOMObj_GetBind(engine_class, in_obj);
	event_obj = TScriptEngine_NewDOMEventObj(in_engine, module, bind);
	if (!event_obj)
		return;
    TScriptEngine_SetReturn_obj(in_engine, event_obj);
	TDOMObj_GCUnlock(engine_class, event_obj);
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_createFilteredList(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createFilteredList);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createFilteredList()"));
    SLIM_DP(("DOM1_Method_createFilteredList"));
    /*
      DownloadManager           retval = DownloadCollection, args = {in boolean currentDomain,  in long states}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createFilteredList->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createFilteredList()");
    }

	OIPFDownloadManagerPrototype_createFilteredList(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_createLinearGradient(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x0, y0, x1, y1;
	slim_bool finite;
	TScriptEngineClass *engine_class;
	TCanvasGradient gradient;
	slim_int err;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMObj obj;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_createLinearGradient);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createLinearGradient()"));
    /*
      CanvasRenderingContext2D  retval = CanvasGradient, args = {in float x0,  in float y0,  in float x1,  in float y1}, exceptions = {}
    */

	if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_createLinearGradient->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createLinearGradient()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &x1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &y1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_CanvasRenderingContext2D) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	/* Create Linear Canvas Gradient */
	err = CanvasGradient_NewLinear(x0, y0, x1, y1, &gradient);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	obj = TDOMBind_CreateCanvasGradientObj(bind_class, in_engine, window_pix, (slim_opaque) gradient, slim_nil);
	if (obj) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else {
		TCanvasGradient_Delete(gradient);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createLinearGradient()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_createPattern(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_createPattern);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createPattern()"));
    /*
      CanvasRenderingContext2D  retval = CanvasPattern, args = {in HTMLCanvasElement image,  DOMString repetition}, exceptions = {}
      CanvasRenderingContext2D  retval = CanvasPattern, args = {in HTMLCanvasElement image,  DOMString repetition}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_createPattern->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createPattern()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createPattern()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_createProcessingInstruction(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString target, data;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *target_s, *data_s;
	slim_int target_len, data_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createProcessingInstruction);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createProcessingInstruction()"));
    /*
      Document                  retval = ProcessingInstruction, args = {in DOMString target, in DOMString data}, exceptions = {DOMException}
    */
	
	target = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!target) {
		return;
	}

	data = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!data) {
		TDOMString_Delete(target);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	target_s = TDOMString_Lock(target);
	target_len = TDOMString_Length(target);
	data_s = TDOMString_Lock(data);
	data_len = TDOMString_Length(data);
	err = DOMUtil_CreateProcessingInstruction(bind_class, in_engine, window_pix, target_s, target_len, data_s, data_len, &obj);
	TDOMString_Unlock(data);
	TDOMString_Delete(data);
	TDOMString_Unlock(target);
	TDOMString_Delete(target);
	if (err != SLIM_E_OK) {
		return;
	}
	TScriptEngine_SetReturn_obj(in_engine, obj);
}


void
DOM1_Method_createRadialGradient(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x0, y0, r0, x1, y1, r1;
	slim_bool finite;
	TScriptEngineClass *engine_class;
	TCanvasGradient gradient;
	slim_int err;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMObj obj;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_createRadialGradient);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createRadialGradient()"));
    /*
      CanvasRenderingContext2D  retval = CanvasGradient, args = {in float x0,  in float y0,  in float r0,  in float x1,  in float y1,  in float r1}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_createRadialGradient->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "createRadialGradient()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
    }

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &r0, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &x1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &y1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 5, &r1, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (TDOMObj_GetInterface(engine_class, in_obj) != SLIM_DOM1_IF_CanvasRenderingContext2D) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}

	/* Create Linear Canvas Gradient */
	err = CanvasGradient_NewRadial(x0, y0, r0, x1, y1, r1, &gradient);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
	obj = TDOMBind_CreateCanvasGradientObj(bind_class, in_engine, window_pix, (slim_opaque) gradient, slim_nil);
	if (obj) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else {
		TCanvasGradient_Delete(gradient);
	}
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "createRadialGradient()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_createTextNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString text_data;
	TScriptEngineClass *engine_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	slim_char *text_data_s;
	slim_int text_data_len, err;
	TDOMObj obj;

    SLIM_ENTER(DOM1_Method_createTextNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method createTextNode()"));
    /*
      Document                  retval = Text, args = {in DOMString data}, exceptions = {}
    */

	text_data = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!text_data)
		return;

	engine_class = TScriptEngine_Class(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);

	text_data_s = TDOMString_Lock(text_data);
	text_data_len = TDOMString_Length(text_data);
	err = DOMUtil_CreateTextNode(bind_class, in_engine, window_pix, text_data_s, text_data_len, slim_nil, &obj);
	TDOMString_Unlock(text_data);
	TDOMString_Delete(text_data);
	if (err != SLIM_E_OK)
		return;
	TScriptEngine_SetReturn_obj(in_engine, obj);
}


void
DOM1_Method_deleteData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_int err, offset, count, iftype;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_deleteData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method deleteData()"));
    /*
      CharacterData             retval = void, args = {in unsigned long offset, in unsigned long count}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &count)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = DOMUtil_ReplaceTextData(netdoc, tree_pix, offset, count, slim_nil, 0, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
	    TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_detachEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, len, err;
	slim_char *s;

    SLIM_ENTER(DOM1_Method_detachEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method detachEvent()"));
    /*
      Node                      retval = void, args = {in DOMString type, in EventListener listener}, exceptions = {}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	s = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	event_type = DOMUtil_FindEventType(&s, &len, slim_true);
	if (event_type < 0) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 1, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = DOMUtil_RemoveEventListener(in_engine, in_obj, fobj, event_type, s, len, SLIM_FLAG_NONE);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err != SLIM_E_OK)
		return;
	TScriptEngine_SetReturn_void(in_engine);
}

#ifdef SLIM_CONFIG_USE_HBBTV
slim_int dispatchEventParameters(TScriptEngine in_engine, TDOMObj event_obj, TPageEvent *event, TPageEditor *editor, slim_pix element_pix)
{
	slim_int i = 0;
	slim_int event_type = event->u.Object.fEventType->fID;
	slim_opaque values[HBBTV_MAX_PARAMS_NUMBER];
	slim_opaque pixes[HBBTV_MAX_PARAMS_NUMBER];
	slim_int nvalues = 0, npixes = 0;
	slim_int err = SLIM_E_OK;
	slim_char *event_name = slim_nil;
	TString string = slim_nil;
	TStringFormatCookie cookie;

	/* Parse events properties */
	for(i = 0; i<HBBTVEvent_GetNumberOfParameters(event_type); i++) {
		SLIM_ROM HBBTVParamsInfo *paramInfo = HBBTVEvent_GetParametersInfo(event_type, i);
		if(paramInfo) {
			TDOMValue out_v;
			slim_char* pars;
			slim_bool getret;
			TFixedString ts = FixedString_NewCS(paramInfo->attr);
			getret = TJSObject_Get(in_engine, event_obj, ts, JS_OBJECTGET_FLAG_NONE, &out_v);
			pars = TFixedString_Lock(ts);
			if (getret)
			{
				SLIM_DP(("Getting %s succeeded.",pars));
			}
			else
			{
				SLIM_DP(("Getting %s failed.",pars));
				TDOMValue_SetUndefined(&out_v);
				values[nvalues] = slim_nil;
			}
			TFixedString_Unlock(ts);
			TFixedString_Delete(ts);

/*			if(out_v.uInt.fType == JS_PRM_INT && paramInfo->type == HBBTV_EVENT_PARAM_INT) {
				values[nvalues] = (slim_opaque)out_v.uInt.fInt;
			} else if(out_v.uInt.fType == JS_PRM_STRING && paramInfo->type == HBBTV_EVENT_PARAM_STRING) {
				values[nvalues] = (slim_opaque)TJSString_Lock(out_v.uString.fString);
				pixes[npixes++] = values[nvalues];
			} else if(out_v.uInt.fType == JS_PRM_STRING && paramInfo->type == HBBTV_EVENT_PARAM_STRING_OPTIONAL) {
				values[nvalues] = (slim_opaque)TJSString_Lock(out_v.uString.fString);
				pixes[npixes++] = values[nvalues];
			} else if(out_v.uInt.fType == JS_PRM_UNDEFINED && paramInfo->type == HBBTV_EVENT_PARAM_STRING_OPTIONAL) {
				values[nvalues] = slim_nil;
			} else if(out_v.uInt.fType == JS_PRM_NULL && paramInfo->type == HBBTV_EVENT_PARAM_STRING_OPTIONAL) {
				values[nvalues] = slim_nil;
			} else if(out_v.uInt.fType == JS_PRM_OBJECT && paramInfo->type == HBBTV_EVENT_PARAM_OBJ) {
				values[nvalues++] = (slim_opaque)out_v.uObject.fClass;
				values[nvalues] = (slim_opaque)out_v.uObject.fObject;
			} else {
				err = SLIM_E_INVAL;
				break;
			}
*/		}
		nvalues++;
	}

	/* For StreamEvent, check url and name */
/*	if(SLIM_PAGEEVENT_IS_STREAM_EVENT(event_type)) {
		TJSValue out_url;
		TJSValue out_name;
		TFixedString tsUrl, tsName;
		slim_char *se_url = slim_nil;
		slim_char *se_name = slim_nil;

		tsUrl = FixedString_NewCS(SLIM_T("url"));
		tsName = FixedString_NewCS(SLIM_T("name"));

		if(tsUrl) {
			if(TJSObject_Get(in_engine, event_obj, tsUrl, JS_OBJECTGET_FLAG_NONE, &out_url)) {
				if(out_url.uString.fType == JS_PRM_STRING) {
					se_url = TJSString_Lock(out_url.uString.fString);
				}
			}
			TFixedString_Delete(tsUrl);
		}

		if(tsName) {
			if(TJSObject_Get(in_engine, event_obj, tsName, JS_OBJECTGET_FLAG_NONE, &out_name)) {
				if(out_name.uString.fType == JS_PRM_STRING) {
					se_name = TJSString_Lock(out_name.uString.fString);
				}
			}
			TFixedString_Delete(tsName);
		}

		string = String_NewCS(SLIM_T("StreamEventListener::"));
		if(string && se_name && se_url) {
			slim_bool format;
			TString_StartFormat(string, &cookie);
			format = TString_FormatSS(string, &cookie, se_url, slim_strlen(se_url));
			format = format && TString_FormatCS(string, &cookie, SLIM_T("::"));
			format = format && TString_FormatSS(string, &cookie, se_name, slim_strlen(se_name));
			TString_EndFormat(string, &cookie);
			if(format) {
				event_name = TString_Lock(string);
			}
		}
		if(se_name) {
			TJSString_Unlock(out_name.uString.fString);
		}
		if(se_url) {
			TJSString_Unlock(out_url.uString.fString);
		}
	}

	/* Dispatch the event to the element */
	if(SLIM_PAGEEVENT_IS_STREAM_EVENT(event_type)) {
		if(event_name) {
			TPageEditor_FireStreamEvent(editor, element_pix, event_type, event_name, values, nvalues);
		} else {
			 err = SLIM_E_NOMEM;
		}
	} else if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event_type)) {
		TPageEditor_FireStreamEvent(editor, element_pix, event_type, slim_nil, values, nvalues);
	} else {
		err = SLIM_E_INVAL;
	}

	/* Unlock strings, Free additional data */
	for(i = 0; i<npixes; i++) {
		TJSString_Unlock(pixes[i]);
	}
	if(event_name) {
		TString_Unlock(string);
	}
	if(string) {
		TString_Delete(string);
	}

	return err;
}
#endif

void
DOM1_Method_dispatchEvent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMValue value;
	TDOMObj event_obj;
	TScriptEngineClass *engine_class;
	TDOMBind *bind;
	TDOMEvent domevent;
	TPageEvent event;
	iTDOMEvent *idomevent;
	slim_pix element_pix;
	TPageEditor *editor;
	slim_int err;

    SLIM_ENTER(DOM1_Method_dispatchEvent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method dispatchEvent()"));
    /*
      Node                      retval = boolean, args = {in Event evt}, exceptions = {EventException}
    */

	/* get target element */
	err = TDOMObj_GetElementPix2(in_engine, in_obj, &editor, &element_pix);
	if (err != SLIM_E_OK)
		return;
	if (!element_pix) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_true);
		return;
	}

	/* get event object */
	TDOMArgs_GetItem(in_argv, 0, &value);
	if (TDOMValue_IsObj(&value))
		event_obj = TDOMValue_GetObj(&value);
	else
		event_obj = TDOMObj_Nil;

	engine_class = TScriptEngine_Class(in_engine);
	if (!event_obj || !ScriptEngine_DOMEventObjPeekValue(engine_class, event_obj, &bind, &domevent)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	idomevent = TDOMBind_LocateDOMEvent(bind, domevent);
	event = idomevent->fPageEvent;
	TDOMBind_UnlocateDOMEvent(bind, domevent);
	if (!event.u.Object.fEventType) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
#ifdef SLIM_CONFIG_USE_HBBTV
	if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event.u.Object.fEventType->fID)) {
		dispatchEventParameters(in_engine, event_obj, &event, editor, element_pix);
	} else {
#endif
	TPageEditor_FireEventAtElement(editor, element_pix, &event);
#ifdef SLIM_CONFIG_USE_HBBTV
	}
#endif
	/* Ugh!: not supported return value */
	TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}


void
DOM1_Method_drawImage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int args_len, err, iftype;
	TDOMObj src_obj;
	slim_double sx, sy, sw, sh, dx, dy, dw, dh, intrinsic_width, intrinsic_height;
	slim_bool finite;
	/* HTMLCanvasElement */
	TWWWCanvas src_canvas, target_canvas;
	/* HTMLImageElement */
	TWWWImage src_image;
	iTWWWImage *i_image;
	TWWWPixelMap *src_pixmap;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_drawImage);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method drawImage()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in HTMLCanvasElement image,  in float dx,  in float dy}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLCanvasElement image,  in float dx,  in float dy,  in float dw,  in float dh}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLCanvasElement image,  in float sx,  in float sy,  in float sw,  in float sh,  in float dx,  in float dy,  in float dw,  in float dh}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLImageElement image,  in float dx,  in float dy}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLImageElement image,  in float dx,  in float dy,  in float dw,  in float dh}, exceptions = {}
      CanvasRenderingContext2D  retval = void, args = {in HTMLImageElement image,  in float sx,  in float sy,  in float sw,  in float sh,  in float dx,  in float dy,  in float dw,  in float dh}, exceptions = {}
    */

	if (TDOMArgs_Length(in_argv) < 3) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "drawImage()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	src_canvas = target_canvas = slim_nil;
	src_image = slim_nil;

	/* get arguments */
	err = TDOMArgs_GetDOMObj(in_argv, 0, &src_obj);
	if (err != SLIM_E_OK || !src_obj) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}
	/* if successfull, args_len is updated and should be 3, 5, or 9 */
	err = DOMUtil_GetDrawImageRects(in_engine, in_obj, in_argv, &args_len, &sx, &sy, &sw, &sh, &dx, &dy, &dw, &dh, &finite);
	if (err == SLIM_E_NOTFOUND) {
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &target_canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	iftype = TDOMObj_GetInterface(engine_class, src_obj);
	if (iftype == SLIM_DOM1_IF_HTMLCanvasElement) {
		if (!DOMUtil_GetWWWCanvasInfo(in_engine, src_obj, &src_canvas, &intrinsic_width, &intrinsic_height)) {
			return;
		}
	} else if (iftype == SLIM_DOM1_IF_HTMLImageElement) {
		err = DOMUtil_GetWWWImageInfo(engine_class, src_obj, &src_image, &intrinsic_width, &intrinsic_height);
		if (err == SLIM_E_GENERIC) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INVALID_STATE_ERR);
			return;
		} else if (err == SLIM_E_WOULDBLOCK) {
			TScriptEngine_WouldBlock(in_engine);
			return;
		} else if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
			return;
		}
		SLIM_ASSERT(err == SLIM_E_OK);

	} else {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	}

	/* assign intrinsic dimensions */
	if (args_len != 9) {
		sw = intrinsic_width;
		sh = intrinsic_height;
	}

	/* prepare destination dimensions */
	if (args_len == 3) {
		dw = sw;
		dh = sh;
	}

	if (iftype == SLIM_DOM1_IF_HTMLCanvasElement) {
		err = TWWWCanvas_DrawImageByCanvas(target_canvas, src_canvas, sx, sy, sw, sh, dx, dy, dw, dh);
	} else {
		i_image = TWWWImage_Lock(src_image);
		src_pixmap = TWWWImage_LockPixelMap(src_image, i_image->fCurFrame);
		err = TWWWCanvas_DrawImage(target_canvas, src_pixmap, sx, sy, sw, sh, dx, dy, dw, dh);
		TWWWImage_UnlockPixelMap(src_image, i_image->fCurFrame);
		TWWWImage_Unlock(src_image);
	}
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_NOTFOUND) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "drawImage()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_fill(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_fill);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method fill()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_Fill(canvas);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "fill()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_fillRect(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, w, h;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_fillRect);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method fillRect()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float w,  in float h}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_fillRect->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "fillRect()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &h, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_FillRect(canvas, x, y, w, h);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "fillRect()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


static slim_int
TScriptEngine_getAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMString in_name, TDOMString *out_str)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix;
	slim_int name_len, off, len;
	slim_char *name_s, *str;
	TDOMString value;
	slim_bool found;

	SLIM_INT_UNINITIALIZE(off);
	SLIM_INT_UNINITIALIZE(len);

	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
	outline = TNetDoc_PageOutline(netdoc);
	name_s = TDOMString_Lock(in_name);
	name_len = TDOMString_Length(in_name);
	found = TPageOutline_FindElementAttributeBySS(outline, tree_pix, name_s, name_len, SLIM_xxML_ANON, &off, &len);
	TDOMString_Unlock(in_name);
	if (!found)
		return SLIM_E_NOTFOUND;
	str = TPageOutline_LockContentString(outline, off);
	value = DOMString_NewSS(str, len);
	TPageOutline_UnlockContentString(outline);
	if (!value) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	*out_str = value;
	return SLIM_E_OK;
}


void
DOM1_Method_getAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttribute()"));
    /*
      Element                   retval = DOMString, args = {in DOMString name}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getAttribute->fArgs) {
		TDOMObj attr;
		TDOMString name, attr_str;
		slim_int err;
		slim_char *name_s;

		name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!name) {
			return;
		}

		if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
			TDOMString_Delete(name);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
			name_s = TDOMString_Lock(name);
			attr = DOMUtil_GetAttributeNode(in_engine, in_obj, name_s);
			TDOMString_Unlock(name);
			TDOMString_Delete(name);
			if (attr) {
				attr_str = DOMUtil_GetSetAttributeStrAttrNode(in_engine, attr, slim_nil, slim_true /* get */, slim_false);
				if (!attr_str)
					return;
			} else {
				TScriptEngine_SetReturn_null(in_engine);
				return;
			}
		} else {
			err = TScriptEngine_getAttribute(in_engine, in_obj, name, &attr_str);
			TDOMString_Delete(name);
			if (err != SLIM_E_OK) {
				if (err == SLIM_E_NOTFOUND) {
					TScriptEngine_SetReturn_null(in_engine);
				}
				return;
			}
		}
		if (!TScriptEngine_SetReturn_DOMString(in_engine, attr_str)) {
			SLIM_ASSERT(0); /* ugh!; nothing to do ? */
		}
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getAttribute()");
    }
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}

static slim_int
TScriptEngine_getAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMString in_uri, TDOMString in_localname, TDOMString *out_str)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	TPageOutline *outline;
	slim_pix tree_pix;
	slim_int off, len;
	slim_char *str;
	TDOMString value;
	slim_bool found;
	slim_split_ss uri_ss, localname_ss;

	TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix);
	outline = TNetDoc_PageOutline(netdoc);
	
	if (in_uri) {
		SLIM_SPLIT_SS_SET(uri_ss, TDOMString_Lock(in_uri), TDOMString_Length(in_uri));
	} else {
		SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
	}
	SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(in_localname), TDOMString_Length(in_localname));
	found = TPageOutline_FindElemAttrNS(outline, tree_pix, &uri_ss, &localname_ss, &off, &len);
	TDOMString_Unlock(in_localname);
	if (in_uri)
		TDOMString_Unlock(in_uri);
	if (!found)
		off = len = 0;
	str = TPageOutline_LockContentString(outline, off);
	value = DOMString_NewSS(str, len);
	TPageOutline_UnlockContentString(outline);
	if (!value) {
		TScriptEngine_SetMemoryError(in_engine);
		return SLIM_E_NOMEM;
	}
	*out_str = value;
	return SLIM_E_OK;
}


void
DOM1_Method_getAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, localname, attr_value;
	slim_int err;
	TDOMObj attrnodemap, attr_obj;

    SLIM_ENTER(DOM1_Method_getAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttributeNS()"));
    /*
      Element                   retval = DOMString, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}
	if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	attrnodemap = DOMBind_PeekCreatedAttrNodeMap(in_engine, in_obj);
	if (attrnodemap) {
		err = DOMUtil_GetNamedItemNS(in_engine, attrnodemap, uri, localname, &attr_obj);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		if (err != SLIM_E_OK) {
			SLIM_ASSERT(err == SLIM_E_NOMEM);
			return;
		} else if (!TDOMObj_IsNil(attr_obj)) {
			attr_value = DOMUtil_GetSetAttributeStrAttrNode(in_engine, attr_obj, slim_nil, slim_true /* get */, slim_false);
			if (!attr_value)
				return;
		} else {
			attr_value = DOMString_NewSS(slim_nil, 0);
			if (!attr_value) {
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
		}
		if (!TScriptEngine_SetReturn_DOMString(in_engine, attr_value)) {
			SLIM_ASSERT(0); /* ugh!; nothing to do ? */
		}
	} else {
		err = TScriptEngine_getAttributeNS(in_engine, in_obj, uri, localname, &attr_value);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		if (err != SLIM_E_OK)
			return;
		if (!TScriptEngine_SetReturn_DOMString(in_engine, attr_value)) {
			SLIM_ASSERT(0); /* ugh!; nothing to do ? */
		}
	}
}


void
DOM1_Method_getAttributeNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getAttributeNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttributeNode()"));
    /*
      Element                   retval = Attr, args = {in DOMString name}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getAttributeNode->fArgs) {

		TDOMString str;
		TDOMObj attr;
		slim_char *s;

		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
			TDOMString_Delete(str);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		s = TDOMString_Lock(str);
		attr = DOMUtil_GetAttributeNode(in_engine, in_obj, s);
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (attr) {
			TScriptEngine_SetReturn_obj(in_engine, attr);
		} else {
			TScriptEngine_SetReturn_null(in_engine);
		}
		return;
		
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getAttributeNode()");
    }
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getAttributeNodeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getAttributeNodeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getAttributeNodeNS()"));
    /*
      Element                   retval = Attr, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getAttributeNodeNS->fArgs) {
		TDOMString uri, localname;
		TDOMObj attr;

		if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!localname) {
			if (uri) {
				TDOMString_Delete(uri);
			}
			return;
		}
		if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
			if (uri) {
				TDOMString_Delete(uri);
			}
			TDOMString_Delete(localname);
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		attr = DOMUtil_GetAttributeNodeNS(in_engine, in_obj, uri, localname);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		if (attr) {
			TScriptEngine_SetReturn_obj(in_engine, attr);
		} else {
			TScriptEngine_SetReturn_null(in_engine);
		}
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getAttributeNodeNS()");
    }

    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_getBlockUnrated(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getBlockUnrated);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getBlockUnrated()"));
    SLIM_DP(("DOM1_Method_getBlockUnrated"));
    /*
      ParentalControlManager    retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getBlockUnrated->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getBlockUnrated()");
    }
	
	OIPFParentalControlManagerPrototype_getBlockUnrated(in_engine, in_obj, in_function, in_argv);
    return;
}


void
DOM1_Method_getChannelConfig(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getChannelConfig);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getChannelConfig()"));
    SLIM_DP(("DOM1_Method_getChannelConfig"));
    /*
      VideoBroadcast            retval = ChannelConfig, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getChannelConfig->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getChannelConfig()");
    }

    OIPFVideoBroadcastPrototype_getChannelConfig(in_engine, in_obj, in_function, in_argv);
    return;
}


void
DOM1_Method_getComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

    SLIM_ENTER(DOM1_Method_getComponents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getComponents()"));
    SLIM_DP(("DOM1_Method_getComponents"));
    /*
      AVControl                 retval = AVComponent, args = {in long componentType}, exceptions = {}
      VideoBroadcast            retval = AVComponent, args = {in long componentType}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getComponents->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getComponents()");
    }

    switch (interfaceType) {
        case SLIM_DOM1_IF_AVControl:
            OIPFAVControlPrototype_getComponents(in_engine, in_obj, in_function, in_argv);
            return;

        case SLIM_DOM1_IF_VideoBroadcast:
            OIPFVideoBroadcastPrototype_getComponents(in_engine, in_obj, in_function, in_argv);
            return;
		default:
			/* Ugh!: N/A */
			SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getComponents()");
			TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
    }
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_getContext(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TDOMString context_id;
	TDOMObj context;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_getContext);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getContext()"));
    /*
      HTMLCanvasElement         retval = DOMObject, args = {in DOMString contextID}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_getContext->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getContext()");
		TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &context_id)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}

	if (TDOMString_EqualCS(context_id, SLIM_T("2d"))) {
		if (context_id) {
			TDOMString_Delete(context_id);
		}
		context = TDOMBind_CreateSimpleObj(TDOMObj_GetBind(TScriptEngine_Class(in_engine), in_obj), in_engine, in_obj, &SLIM_TOKEN_DOM1M_getContext->fBase,
					 SLIM_DOM_READWRITE, slim_false, SLIM_DOM1_IF_CanvasRenderingContext2D, slim_nil);
		if (context) {
			TScriptEngine_SetReturn_obj(in_engine, context);
		}
		return;
	}
	if (context_id) {
		TDOMString_Delete(context_id);
	}

	/* Does not support other context type */
	TScriptEngine_SetReturn_null(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getContext()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_getCurrentActiveComponents(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

    SLIM_ENTER(DOM1_Method_getCurrentActiveComponents);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getCurrentActiveComponents()"));
    SLIM_DP(("DOM1_Method_getCurrentActiveComponents"));
    /*
      AVControl                 retval = AVComponent, args = {in long componentType}, exceptions = {}
      VideoBroadcast            retval = AVComponent, args = {in long componentType}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getCurrentActiveComponents->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getCurrentActiveComponents()");
    }

    switch (interfaceType) {
        case SLIM_DOM1_IF_AVControl:
            OIPFAVControlPrototype_getCurrentActiveComponents(in_engine, in_obj, in_function, in_argv);
            return;

        case SLIM_DOM1_IF_VideoBroadcast:
            OIPFVideoBroadcastPrototype_getCurrentActiveComponents(in_engine, in_obj, in_function, in_argv);
            return;
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getCurrentActiveComponents()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getDownloads(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getDownloads);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getDownloads()"));
    SLIM_DP(("DOM1_Method_getDownloads"));
    /*
      DownloadManager           retval = DownloadCollection, args = {in DOMString id}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getDownloads->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getDownloads()");
    }
	
	OIPFDownloadManagerPrototype_getDownloads(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_getElementsByTagName(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getElementsByTagName);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getElementsByTagName()"));
    /*
      Document                  retval = NodeList, args = {in DOMString tagname}, exceptions = {}
      Element                   retval = NodeList, args = {in DOMString name}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getElementsByTagName->fArgs) {

		TDOMString str;
		TDOMObj obj;
		slim_int iftype;
		slim_char *tagname;
		TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
		TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);

		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TDOMString_Delete(str);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		if (TDOMString_EqualCS(str, SLIM_T("*"))) {
			TDOMString_Delete(str);
			str = slim_nil;	/* wildcard */
		}
		if (str)
			tagname = TDOMString_Lock(str);
		else
			tagname = slim_nil;

		iftype = (TDOMObj_GetInterface(engine_class, in_obj));
		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_HTMLDocument, iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_HTMLElement, iftype))
			iftype = SLIM_DOM1_IF_HTMLCollection;
		else
			iftype = SLIM_DOM1_IF_NodeList;
		obj = DOMBind_CreateTagNameList(bind_class, in_engine, in_obj, &SLIM_TOKEN_DOM1M_getElementsByTagName->fBase,
			slim_nil, tagname, SLIM_FLAG_NONE, iftype, slim_nil);
		if (str) {
			TDOMString_Unlock(str);
			TDOMString_Delete(str);
		}
		if (!TDOMObj_IsNil(obj)) {
			TScriptEngine_SetReturn_obj(in_engine, obj);
		}
		return;

    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getElementsByTagName()");
    }
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getElementsByTagNameNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, local;
	TDOMObj obj;
	slim_int iftype;
	slim_char *uri_s, *local_s;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);

    SLIM_ENTER(DOM1_Method_getElementsByTagNameNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getElementsByTagNameNS()"));
    /*
      Document                  retval = NodeList, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
      Element                   retval = NodeList, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	local = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!local) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(local);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	if (!uri) {
		uri_s = SLIM_T("");
	} else if (TDOMString_EqualCS(uri, SLIM_T("*"))) {
		TDOMString_Delete(uri);
		uri = slim_nil;
		uri_s = slim_nil;	/* wildcard */
	} else {
		uri_s = TDOMString_Lock(uri);
	}
	if (TDOMString_EqualCS(local, SLIM_T("*"))) {
		TDOMString_Delete(local);
		local = slim_nil;
		local_s = slim_nil;	/* wildcard */
	} else {
		local_s = TDOMString_Lock(local);
	}

	iftype = (TDOMObj_GetInterface(engine_class, in_obj));
	if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_HTMLDocument, iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_HTMLElement, iftype))
		iftype = SLIM_DOM1_IF_HTMLCollection;
	else
		iftype = SLIM_DOM1_IF_NodeList;
	obj = DOMBind_CreateTagNameList(bind_class, in_engine, in_obj, &SLIM_TOKEN_DOM1M_getElementsByTagName->fBase,
		uri_s, local_s, SLIM_FLAG_NONE, iftype, slim_nil);
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	if (local) {
		TDOMString_Unlock(local);
		TDOMString_Delete(local);
	}
	if (!TDOMObj_IsNil(obj)) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	}
}


void
DOM1_Method_getImageData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getImageData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getImageData()"));
    /*
      CanvasRenderingContext2D  retval = ImageData, args = {in float sx,  in float sy,  in float sw,  in float sh}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getImageData->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getImageData()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "getImageData()");
    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_getNamedItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString str;
	TDOMObj obj;
	slim_char *s;
	slim_int len, err;

    SLIM_ENTER(DOM1_Method_getNamedItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getNamedItem()"));
    /*
      NamedNodeMap              retval = Node, args = {in DOMString name}, exceptions = {}
    */

	str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!str) {
		return;
	}

	if (!TDOMObj_IsDOMObj(TScriptEngine_Class(in_engine), in_obj)) {
		TDOMString_Delete(str);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}

	s = TDOMString_Lock(str);
	len = TDOMString_Length(str);
	err = DOMUtil_GetNamedItem(in_engine, in_obj, s, len, &obj);
	TDOMString_Unlock(str);
	TDOMString_Delete(str);
	if (err != SLIM_E_OK)
		return;
	if (!TDOMObj_IsNil(obj)) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else {
		/* Ugh!: What value should be returned */
		TScriptEngine_SetReturn_null(in_engine);
	}
	return;
}


void
DOM1_Method_getNamedItemNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, localname;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMObj obj;
	slim_int err;

    SLIM_ENTER(DOM1_Method_getNamedItemNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getNamedItemNS()"));
    /*
      NamedNodeMap              retval = Node, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	err = DOMUtil_GetNamedItemNS(in_engine, in_obj, uri, localname, &obj);
	if (uri) {
		TDOMString_Delete(uri);
	}
	TDOMString_Delete(localname);
	if (err != SLIM_E_OK)
		return;
	if (!TDOMObj_IsNil(obj)) {
		TScriptEngine_SetReturn_obj(in_engine, obj);
	} else {
		/* Return null if uri-localname pair do not identify any node in this map */
		TScriptEngine_SetReturn_null(in_engine);
	}
	return;
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_getOwnerApplication(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getOwnerApplication);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getOwnerApplication()"));
    SLIM_DP(("DOM1_Method_getOwnerApplication"));
    /*
      ApplicationManager        retval = Application, args = {in Document document}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getOwnerApplication->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getOwnerApplication()");
    }
	
	OIPFApplicationManagerPrototype_getOwnerApplication(in_engine, in_obj, in_function, in_argv);
	return;
}


void
DOM1_Method_getSinkProtocolInfo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getSinkProtocolInfo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getSinkProtocolInfo()"));
    SLIM_DP(("DOM1_Method_getSinkProtocolInfo"));
    /*
      AVControl                 retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getSinkProtocolInfo->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getSinkProtocolInfo()");
    }

    OIPFAVControlPrototype_getSinkProtocolInfo(in_engine, in_obj, in_function, in_argv);
    return;
}


void
DOM1_Method_getTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getTransportStateVariables);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getTransportStateVariables()"));
    SLIM_DP(("DOM1_Method_getTransportStateVariables"));
    /*
      AVControl                 retval = DOMString, args = {in DOMString stateVariableList}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getTransportStateVariables->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getTransportStateVariables()");
    }

    OIPFAVControlPrototype_getTransportStateVariables(in_engine, in_obj, in_function, in_argv);
    return;
}


void
DOM1_Method_getVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_getVolume);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method getVolume()"));
    SLIM_DP(("DOM1_Method_getVolume"));
    /*
      VideoBroadcast            retval = long, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_getVolume->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "getVolume()");
    }

	OIPFVideoBroadcastPrototype_getVolume(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_hasAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	slim_int iftype, name_len;
	TDOMString name;
	slim_char *name_s;
	TDOMObj map, attr;
	slim_bool found;

    SLIM_ENTER(DOM1_Method_hasAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasAttribute()"));
    /*
      Element                   retval = boolean, args = {in DOMString name}, exceptions = {}
    */

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
	    TScriptEngine_SetTypeError(in_engine);
		return;
	}
	name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!name)
		return;

	if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
		map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
		SLIM_ASSERT(!TDOMObj_IsNil(map));
		name_s = TDOMString_Lock(name);
		attr = DOMUtil_GetAttributeNode(in_engine, in_obj, name_s);
		TDOMString_Unlock(name);
		found = !TDOMObj_IsNil(attr);
	} else {
		name_s = TDOMString_Lock(name);
		name_len = TDOMString_Length(name);
		found = TPageOutline_FindElementAttributeBySS(TNetDoc_PageOutline(netdoc), tree_pix, name_s, name_len, SLIM_xxML_ANON, slim_nil, slim_nil);
		TDOMString_Unlock(name);
	}
	TDOMString_Delete(name);
    TScriptEngine_SetReturn_boolean(in_engine, found);
}


void
DOM1_Method_hasAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	slim_int iftype;
	TDOMString uri, localname;
	slim_split_ss uri_ss, localname_ss;
	TDOMObj map, attr;
	slim_bool found;

    SLIM_ENTER(DOM1_Method_hasAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasAttributeNS()"));
    /*
      Element                   retval = boolean, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {}
    */

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
	    TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
		map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
		SLIM_ASSERT(!TDOMObj_IsNil(map));
		attr = DOMUtil_GetAttributeNodeNS(in_engine, in_obj, uri, localname);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		found = !TDOMObj_IsNil(attr);
	} else {
		if (uri) {
			SLIM_SPLIT_SS_SET(uri_ss, TDOMString_Lock(uri), TDOMString_Length(uri));
		} else {
			SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
		}
		SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(localname), TDOMString_Length(localname));
		found = TPageOutline_FindElemAttrNS(TNetDoc_PageOutline(netdoc), tree_pix, &uri_ss, &localname_ss, slim_nil, slim_nil);
		if (uri) {
			TDOMString_Unlock(uri);
			TDOMString_Delete(uri);
		}
		TDOMString_Unlock(localname);
		TDOMString_Delete(localname);
	}
    TScriptEngine_SetReturn_boolean(in_engine, found);
}


void
DOM1_Method_hasAttributes(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	slim_pix tree_pix;
	TDOMBindClass *bind_class;
	slim_int iftype, length;
	TDOMObj map;

    SLIM_ENTER(DOM1_Method_hasAttributes);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasAttributes()"));
    /*
      Node                      retval = boolean, args = {}, exceptions = {}
    */

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
	    TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}
	if (DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
		map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
		SLIM_ASSERT(!TDOMObj_IsNil(map));
		DOMUtil_SearchNodeMap(in_engine, map, SLIM_DOM_SEARCH_MODE_LENGTH, &length, slim_nil);
	} else {
		length = TPageOutline_ElemAttrsLength(TNetDoc_PageOutline(netdoc), tree_pix);
	}
    TScriptEngine_SetReturn_boolean(in_engine, length > 0);
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_hasCapability(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_hasCapability);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasCapability()"));
    SLIM_DP(("DOM1_Method_hasCapability"));
    /*
      Capabilities              retval = boolean, args = {in DOMString profileName}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_hasCapability->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "hasCapability()");
    }

	OIPFCapabilitiesPrototype_hasCapability(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_hasChildNodes(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_bool result;
	TDOMBindClass *bind_class;
	slim_int iftype;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TPageOutline *outline;

    SLIM_ENTER(DOM1_Method_hasChildNodes);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasChildNodes()"));
    /*
      Node                      retval = boolean, args = {}, exceptions = {}
    */

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		result = slim_false;
	} else {
		outline = TNetDoc_PageOutline(netdoc);
		result = (TPageOutline_FirstChild(outline, tree_pix) != slim_pix_nil);
	}
	TScriptEngine_SetReturn_boolean(in_engine, result);
}


static slim_bool
DOMUtil_CheckFeatureAndVersion(TDOMString in_feature, TDOMString in_version)
{
	TDOMFeatureInfo *feature_info;
	slim_bool result;

	feature_info = DOMFeatureInfo_FindSS(TDOMString_Lock(in_feature), TDOMString_Length(in_feature));
	TDOMString_Unlock(in_feature);
	if (feature_info) {
		if ((in_version == slim_nil) || (TDOMString_Length(in_version) == 0)) {
			/* NULL value: version = null  OR Empty value: version = '' */
			result = feature_info->fVersionFlag;
		} else if (TDOMString_EqualCS(in_version, SLIM_T("1.0"))) {
			result = feature_info->fVersionFlag & SLIM_DOM_FEATURE_VERSION_1;
		} else if (TDOMString_EqualCS(in_version, SLIM_T("2.0"))) {
			result = feature_info->fVersionFlag & SLIM_DOM_FEATURE_VERSION_2;
		} else if (TDOMString_EqualCS(in_version, SLIM_T("3.0"))) {
			result = feature_info->fVersionFlag & SLIM_DOM_FEATURE_VERSION_3;
		} else {
			result = slim_false;
		}
	} else {
		result = slim_false;
	}
	/* Need to handle SVG explicitly instead of using token */
	return result;
}


void
DOM1_Method_hasFeature(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_bool result;

    SLIM_ENTER(DOM1_Method_hasFeature);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasFeature()"));
    /*
      DOMImplementation         retval = boolean, args = {in DOMString feature, in DOMString version}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_hasFeature->fArgs) {
		TDOMString feature, version;
		TDOMValue value;
		slim_bool is_null;
		
		feature = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!feature) {
			return;
		}
		TDOMArgs_GetItem(in_argv, 1, &value);
		is_null = TDOMValue_IsNull(&value);
		if (!is_null) {
			version = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!version) {
				TDOMString_Delete(feature);
				return;
			}
		} else {
			/* Handling version = null */
			version = slim_nil;
		}
		result = DOMUtil_CheckFeatureAndVersion(feature, version);		
		TDOMString_Delete(feature);
		if (version) {
			TDOMString_Delete(version);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "hasFeature()");
		result = slim_false;
    }
    TScriptEngine_SetReturn_boolean(in_engine, result);
}


void
DOM1_Method_hasFocus(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TBrowserPane *doc_pane, *focused_pane;
	TNetDoc *netdoc;
	slim_bool result;

    SLIM_ENTER(DOM1_Method_hasFocus);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method hasFocus()"));
    /*
      Document                  retval = boolean, args = {}, exceptions = {}
    */

	TDOMObj_GetNetDoc(engine_class, in_obj, &netdoc);
	SLIM_ASSERT(netdoc != slim_nil);
	doc_pane = TNetDoc_BrowserPane(netdoc);
	if (doc_pane != slim_nil) {
		focused_pane = TBrowserWindow_FocusedPane(TBrowserPane_BrowserWindow(doc_pane));
		result = (focused_pane != slim_nil) && TBrowserPane_IsDescendantPane(focused_pane, doc_pane);
	} else {
		result = slim_false;
	}
    TScriptEngine_SetReturn_boolean(in_engine, result);
}


void
DOM1_Method_importNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	SLIM_ENTER(DOM1_Method_importNode);
	SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method importNode()"));
	/*
	  Document                  retval = Node, args = {in Node importedNode, in boolean deep}, exceptions = {DOMException}
	*/
	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_importNode->fArgs) {
		TScriptEngineClass *engine_class;
		slim_bool deep;
		TDOMBindClass *bind_class;
		TNetDoc *src_netdoc, *target_netdoc;
		slim_pix window_pix, src_tree_pix, target_tree_pix;
		TDOMObj attr_obj, target_obj;
		slim_int err, iftype;

		err = TDOMArgs_GetDOMObj(in_argv, 0, &attr_obj);
		if (err != SLIM_E_OK || !attr_obj) {
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		deep = TDOMArgs_ToBoolean(in_engine, in_argv, 1);

		engine_class = TScriptEngine_Class(in_engine);
		/* Prepare source objects */
		if (!TDOMObj_GetNodePix(engine_class, attr_obj, &src_netdoc, &src_tree_pix, &bind_class, &iftype)) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		if (DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
			/* Ugh!: not yet implemented */
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}
		/* Prepare target objects */
		if (!TDOMObj_GetNodePix(engine_class, in_obj, &target_netdoc, &target_tree_pix, &bind_class, &iftype) ||
			!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Document, iftype)) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		window_pix = TDOMObj_GetWindowPix(engine_class, in_obj);
		err = DOMUtil_ImportNode(bind_class, in_engine, window_pix, target_netdoc, src_netdoc, src_tree_pix, deep, &target_obj);
		if (err == SLIM_E_OK) {
			TScriptEngine_SetReturn_obj(in_engine, target_obj);
		} else {
			SLIM_ASSERT(err == SLIM_E_NOMEM || err == SLIM_E_NOTSUPPORTED);
		}

		return;
	} else {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "importNode()");
	}

	TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
}


void
DOM1_Method_insertBefore(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj child_obj, ref_obj;
	TScriptEngineClass *engine_class;
	TNetDoc *child_netdoc, *this_netdoc, *ref_netdoc;
	slim_pix child_start_pix, child_end_pix, this_tree_pix, ref_tree_pix;
	slim_int err, iftype;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;
	TPageOutline *outline;
	slim_pix next_ref_tree_pix;

    SLIM_ENTER(DOM1_Method_insertBefore);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertBefore()"));
    /*
      Node                      retval = Node, args = {in Node newChild, in Node refChild}, exceptions = {DOMException}
    */
	err = TDOMArgs_GetDOMObj(in_argv, 0, &child_obj);
	if (err != SLIM_E_OK || !child_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	err = TDOMArgs_GetDOMObj(in_argv, 1, &ref_obj);
	if (err != SLIM_E_OK) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &this_netdoc, &this_tree_pix, &bind_class, &iftype)||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}

	if (!TDOMObj_GetNodeOrDocumentFragmentPix(engine_class, child_obj, &child_netdoc, &child_start_pix, &child_end_pix)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}
	if (ref_obj) {
		if (!TDOMObj_GetNodePix(engine_class, ref_obj, &ref_netdoc, &ref_tree_pix, &bind_class, &iftype) ||
			DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		}
	} else {
		ref_netdoc = this_netdoc;
		ref_tree_pix = slim_pix_nil;
	}

	if (child_netdoc != this_netdoc || ref_netdoc != this_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);

	if (child_obj == ref_obj) {
		outline = TNetDoc_PageOutline(this_netdoc);
		next_ref_tree_pix = TPageOutline_NextItem(outline, ref_tree_pix);
		err = TNetDoc_RemoveChildNode(this_netdoc, this_tree_pix, ref_tree_pix, ref_tree_pix, &invoker);
		if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
			return;
		} else if (err == SLIM_E_WOULDBLOCK) {
			SLIM_DP(("wouldblock (%x).removeChild(%x)", this_tree_pix, ref_tree_pix));
			TScriptEngine_WouldBlock(in_engine);
			return;
		} else if (err != SLIM_E_OK) {
			TScriptEngine_SetMemoryError(in_engine);
			return;
		} else {
			ref_tree_pix = next_ref_tree_pix;
		}
	} 

	err = TNetDoc_InsertBeforeNode(this_netdoc, this_tree_pix, ref_tree_pix, child_start_pix, child_end_pix, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).insertBefore(%x-%x, %x)", this_tree_pix, child_start_pix, child_end_pix, ref_tree_pix));
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_obj(in_engine, child_obj);
	}
}


void
DOM1_Method_insertData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_int err, offset, len, iftype;
	slim_pix tree_pix;
	TDOMString dom_str;
	slim_char *str;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_insertData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method insertData()"));
    /*
      CharacterData             retval = void, args = {in unsigned long offset, in DOMString arg}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	dom_str = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!dom_str)
		return;
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	str = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	err = DOMUtil_ReplaceTextData(netdoc, tree_pix, offset, 0, str, len, &invoker);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
	    TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_isPointInPath(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_isPointInPath);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isPointInPath()"));
    /*
      CanvasRenderingContext2D  retval = boolean, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_isPointInPath->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isPointInPath()");
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
    }

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_boolean(in_engine, slim_false);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_IsPointInPath(canvas, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_boolean(in_engine, err == SLIM_E_OK ? slim_true : slim_false);
#else
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "isPointInPath()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_isSupported(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_bool result;

    SLIM_ENTER(DOM1_Method_isSupported);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method isSupported()"));
    /*
      Node                      retval = boolean, args = {in DOMString feature, in DOMString version}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_isSupported->fArgs) {
		TDOMString feature, version;
		TDOMValue value;
		slim_bool is_null;
		
		feature = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!feature) {
			return;
		}
		TDOMArgs_GetItem(in_argv, 1, &value);
		is_null = TDOMValue_IsNull(&value);
		if (!is_null) {
			version = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
			if (!version) {
				TDOMString_Delete(feature);
				return;
			}
		} else {
			/* Handling version = null */
			version = slim_nil;
		}
		result = DOMUtil_CheckFeatureAndVersion(feature, version);
		TDOMString_Delete(feature);
		if (version) {
			TDOMString_Delete(version);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "isSupported()");
		result = slim_false;
    }

    TScriptEngine_SetReturn_boolean(in_engine, result);
}


void
DOM1_Method_item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_item);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method item()"));
    /*
      NodeList                  retval = Node, args = {in unsigned long index}, exceptions = {}
      NamedNodeMap              retval = Node, args = {in unsigned long index}, exceptions = {}
      HTMLCollection            retval = Node, args = {in unsigned long index}, exceptions = {}
      HTMLOptionsCollection     retval = Node, args = {in unsigned long index}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_item->fArgs) {
		slim_int iftype;
		slim_int nth, err;
		TScriptEngineClass *engine_class;
		TDOMObj obj = TDOMObj_Nil;
		TDOMValue v;
		TDOMString str;
		slim_char *s;
		
		engine_class = TScriptEngine_Class(in_engine);
		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		iftype = TDOMObj_GetInterface(engine_class, in_obj);
		if ((iftype == SLIM_DOM1_IF_HTMLCollection) || (iftype == SLIM_DOM1_IF_HTMLOptionsCollection)) {
#if 0 /* Loom: the argument should be converted in previous progressive methods */
			if (!TDOMArgs_ToPrimitive(in_engine, in_argv, 0)) {
				return;
			}
#endif
			TDOMArgs_GetItem(in_argv, 0, &v);
			if (TDOMValue_IsNumber(&v)) {
				if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &nth)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
					return;
				}
				err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
				if (err != SLIM_E_OK) {
					return;
				}
			} else {
				str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
				if (!str) {
					return;
				}
				s = TDOMString_Lock(str);
				/* first try id, second try name */
				err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_ID, slim_nil, s, &obj);
				if (err == SLIM_E_OK && !obj) {
					err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s, &obj);
				}
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				if (err != SLIM_E_OK) {
					return;
				}
				if (!TDOMObj_IsNil(obj)) {
					TScriptEngine_SetReturn_obj(in_engine, obj);
					return;
				}
				if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &nth)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
					return;
				}
				err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
				if (err != SLIM_E_OK) {
					return;
				}
			}
		} else if (iftype == SLIM_DOM1_IF_NodeList) {
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &nth)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				return;
			}
			err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil, &obj);
			if (err != SLIM_E_OK) {
				return;
			}
		} else if (iftype == SLIM_DOM1_IF_NamedNodeMap) {
			if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &nth)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
				return;
			}
			obj = DOMUtil_SearchNodeMap(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NTH, &nth, slim_nil);
		}

		if (TDOMObj_IsNil(obj)) {
			TScriptEngine_SetReturn_null(in_engine);
		} else {
			TScriptEngine_SetReturn_obj(in_engine, obj);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "item()");
	    TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
    }
}


void
DOM1_Method_lineTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_lineTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method lineTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_lineTo->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "lineTo()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_LineTo(canvas, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "lineTo()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_moveTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_moveTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method moveTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_moveTo->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "moveTo()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_MoveTo(canvas, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "moveTo()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_namedItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_namedItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method namedItem()"));
    /*
      HTMLCollection            retval = Node, args = {in DOMString name}, exceptions = {}
      HTMLOptionsCollection     retval = Node, args = {in DOMString name}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_namedItem->fArgs) {
		TDOMString str;
		slim_char *s;
		TDOMObj obj;
		TScriptEngineClass *engine_class;
		slim_int err;

		engine_class = TScriptEngine_Class(in_engine);
		if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
			TScriptEngine_SetReturn_null(in_engine);
			return;
		}

		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		s = TDOMString_Lock(str);
		/* first try id, second try name */
		err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_ID, slim_nil, s, &obj);
		if (err == SLIM_E_OK && !obj) {
			err = DOMUtil_SearchNodeList(in_engine, in_obj, SLIM_DOM_SEARCH_MODE_NAME, slim_nil, s, &obj);
		}
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		if (err != SLIM_E_OK) {
			return;
		}
		if (TDOMObj_IsNil(obj)) {
			TScriptEngine_SetReturn_null(in_engine);
		} else {
			TScriptEngine_SetReturn_obj(in_engine, obj);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "namedItem()");
		TScriptEngine_SetReturn_void(in_engine); /* TScriptEngine_SetReturn_obj(in_engine, TDOMObj_Nil); */
    }
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_next(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_next);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method next()"));
    SLIM_DP(("DOM1_Method_next"));
    /*
      AVControl                 retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_next->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "next()");
    }

    OIPFAVControlPrototype_next(in_engine, in_obj, in_function, in_argv);
    return;
}


void
DOM1_Method_nextChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_nextChannel);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method nextChannel()"));
    SLIM_DP(("DOM1_Method_nextChannel"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_nextChannel->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "nextChannel()");
    }

	OIPFVideoBroadcastPrototype_nextChannel(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_normalize(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int err;
	slim_int limit_time;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_normalize);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method normalize()"));
    /*
      Node                      retval = void, args = {}, exceptions = {}
    */

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	limit_time = TScriptEngine_ProgressLimitTime(in_engine);
	do {
		err = TNetDoc_Normalize(netdoc, tree_pix, &invoker);
		if (SLIM_E_WOULDBLOCK != err) {
			break;
		}
	} while (limit_time - slimGetTickCount() > 0);

	if (SLIM_E_WOULDBLOCK == err || SLIM_E_IOSLEEP == err) {
		TScriptEngine_WouldBlock(in_engine);
		return;
	} else if (SLIM_E_NOMEM == err) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);

    TScriptEngine_SetReturn_void(in_engine);
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_pause(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

    SLIM_ENTER(DOM1_Method_pause);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method pause()"));
    SLIM_DP(("DOM1_Method_pause"));
    /*
      DownloadManager           retval = boolean, args = {in Download download}, exceptions = {}
      VideoBroadcast            retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_pause->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "pause()");
    }

	switch (interfaceType) {

	case SLIM_DOM1_IF_DownloadManager:
		OIPFDownloadManagerPrototype_pause(in_engine, in_obj, in_function, in_argv);
		return;		

	case SLIM_DOM1_IF_VideoBroadcast:
		OIPFVideoBroadcastPrototype_pause(in_engine, in_obj, in_function, in_argv);
		return;
	}


    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "pause()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}


void
DOM1_Method_play(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_play);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method play()"));
    SLIM_DP(("DOM1_Method_play"));
    /*
      AVControl                 retval = boolean, args = {in float speed}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_play->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "play()");
    }

    OIPFAVControlPrototype_play(in_engine, in_obj, in_function, in_argv);
    return;
}


void
DOM1_Method_prevChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_prevChannel);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method prevChannel()"));
    SLIM_DP(("DOM1_Method_prevChannel"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_prevChannel->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "prevChannel()");
    }

	OIPFVideoBroadcastPrototype_prevChannel(in_engine, in_obj, in_function, in_argv);
	return;
}


void
DOM1_Method_previous(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_previous);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method previous()"));
    SLIM_DP(("DOM1_Method_previous"));
    /*
      AVControl                 retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_previous->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "previous()");
    }

    OIPFAVControlPrototype_previous(in_engine, in_obj, in_function, in_argv);
    return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_putImageData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_putImageData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method putImageData()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in ImageData image,  in float dx,  in float dy}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_putImageData->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "putImageData()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "putImageData()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_quadraticCurveTo(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double cpx, cpy, x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_quadraticCurveTo);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method quadraticCurveTo()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float cpx,  in float cpy,  in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_quadraticCurveTo->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "quadraticCurveTo()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &cpx, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &cpy, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_QuadraticCurveTo(canvas, cpx, cpy, x, y);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "quadraticCurveTo()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}

#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_queue(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_queue);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method queue()"));
    SLIM_DP(("DOM1_Method_queue"));
    /*
      AVControl                 retval = boolean, args = {in DOMString url}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_queue->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "queue()");
    }
    
    /* Ugh!: N/A */
    TScriptEngine_SetReturn_void(in_engine); 
}


void
DOM1_Method_recordNow(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_recordNow);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method recordNow()"));
    SLIM_DP(("DOM1_Method_recordNow"));
    /*
      VideoBroadcast            retval = DOMString, args = {in long duration}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_recordNow->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "recordNow()");
    }

	OIPFVideoBroadcastPrototype_recordNow(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_rect(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, w, h;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_rect);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method rect()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float w,  in float h}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_rect->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "rect()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &h, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_Rect(canvas, x, y, w, h);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "rect()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}

#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_registerDownload(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_registerDownload);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method registerDownload()"));
    SLIM_DP(("DOM1_Method_registerDownload"));
    /*
      DownloadTrigger           retval = DOMString, args = {in DOMString contentAccessDownloadDescriptor,  in Date downloadStart}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_registerDownload->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "registerDownload()");
    }

	OIPFDownloadTriggerPrototype_registerDownload(in_engine, in_obj, in_function, in_argv);
	return;
}


void
DOM1_Method_registerDownloadURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_registerDownloadURL);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method registerDownloadURL()"));
    SLIM_DP(("DOM1_Method_registerDownloadURL"));
    /*
      DownloadTrigger           retval = DOMString, args = {in DOMString URL,  in DOMString contentType,  in Date downloadStart}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_registerDownloadURL->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "registerDownloadURL()");
    }

	OIPFDownloadTriggerPrototype_registerDownloadURL(in_engine, in_obj, in_function, in_argv);
	return;
}


void
DOM1_Method_release(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_release);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method release()"));
    SLIM_DP(("DOM1_Method_release"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_release->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "release()");
    }

	OIPFVideoBroadcastPrototype_release(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


static slim_int
TScriptEngine_removeAttribute(TScriptEngine in_engine, TDOMObj in_obj, slim_char *in_name_s, slim_int in_name_len)
{
	slim_int err;
	slim_pix tree_pix;
	TNetDoc *netdoc;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_split_ss name_ss;
	TInvokerInfo invoker;

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		return SLIM_E_GENERIC;
	}
	SLIM_SPLIT_SS_SET(name_ss, in_name_s, in_name_len);
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_RemoveElemAttrNS(netdoc, tree_pix, slim_nil, &name_ss, &invoker);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED || err == SLIM_E_NOMEM);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	}
	return err;
}

void
DOM1_Method_removeAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj map;
	TDOMString name;
	slim_char *name_s;
	slim_int err, name_len;

    SLIM_ENTER(DOM1_Method_removeAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeAttribute()"));
    /*
      Element                   retval = void, args = {in DOMString name}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_removeAttribute->fArgs) {
		name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!name) {
			return;
		}
		name_s = TDOMString_Lock(name);
		name_len = TDOMString_Length(name);
		err = TScriptEngine_removeAttribute(in_engine, in_obj, name_s, name_len);
		TDOMString_Unlock(name);
		if (err == SLIM_E_GENERIC) {
			TDOMString_Delete(name);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		} else if (err == SLIM_E_NOMEM) {
			TDOMString_Delete(name);
			return;
		} else {
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
			/* success to remove attribute */
			if ((err == SLIM_E_NOTSUPPORTED) ||
				DOMBind_CheckCreatedAttrNodeMap(in_engine, in_obj)) {
				map = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
				SLIM_ASSERT(!TDOMObj_IsNil(map));
				name_s = TDOMString_Lock(name);
				name_len = TDOMString_Length(name);
				err = DOMUtil_RemoveNamedItem(in_engine, map, name_s, name_len, slim_nil);
				TDOMString_Unlock(name);
				if (err == SLIM_E_NOMEM) {
					TDOMString_Delete(name);
					return;
				}
			}
			TDOMString_Delete(name);
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "removeAttribute()");
    }

    TScriptEngine_SetReturn_void(in_engine);
}

static slim_int
TScriptEngine_removeAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMString in_uri, TDOMString in_localname)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TNetDoc *netdoc;
	slim_pix tree_pix;
	slim_int err;
	slim_split_ss uri_ss, localname_ss;
	TInvokerInfo invoker;

	if (!TDOMObj_GetNetDocPix(engine_class, in_obj, &netdoc, &tree_pix)) {
		return SLIM_E_GENERIC;
	}

	if (in_uri) {
		SLIM_SPLIT_SS_SET(uri_ss, TDOMString_Lock(in_uri), TDOMString_Length(in_uri));
	} else {
		SLIM_SPLIT_SS_SET(uri_ss, slim_nil, 0);
	}
	SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(in_localname), TDOMString_Length(in_localname));
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_RemoveElemAttrNS(netdoc, tree_pix, &uri_ss, &localname_ss, &invoker);
	if (in_uri)
		TDOMString_Unlock(in_uri);
	TDOMString_Unlock(in_localname);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED || err == SLIM_E_NOMEM);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
	}
	return err;
}


void
DOM1_Method_removeAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, localname;
	slim_int err;
	TDOMObj attrnodemap;
	slim_split_ss uri_ss, localname_ss;

    SLIM_ENTER(DOM1_Method_removeAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeAttributeNS()"));
    /*
      Element                   retval = void, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}

	err = TScriptEngine_removeAttributeNS(in_engine, in_obj, uri, localname);
	if (err == SLIM_E_GENERIC) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		TScriptEngine_SetReturn_void(in_engine);
		return;
	} else if (err == SLIM_E_NOMEM) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);

	attrnodemap = DOMBind_PeekCreatedAttrNodeMap(in_engine, in_obj);
	if (!TDOMObj_IsNil(attrnodemap)) {
		if (uri) {
			uri_ss.s = TDOMString_Lock(uri);
			uri_ss.len = TDOMString_Length(uri);
		} else {
			uri_ss.s = slim_nil; uri_ss.len = 0;
		}
		SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(localname), TDOMString_Length(localname));
		err = DOMUtil_RemoveNamedItemNS(in_engine, attrnodemap, &uri_ss, &localname_ss, slim_nil);
		if (uri)
			TDOMString_Unlock(uri);
		TDOMString_Unlock(localname);
		if (err == SLIM_E_NOMEM) {
			if (uri) {
				TDOMString_Delete(uri);
			}
			TDOMString_Delete(localname);
			return;
		}
	}
	if (uri) {
		TDOMString_Delete(uri);
	}
	TDOMString_Delete(localname);
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_removeAttributeNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	TNetDoc *netdoc, *attr_netdoc;
	slim_char *name_s;
	slim_int err, iftype, name_len;
	TDOMObj attr_obj, old_attr_obj, nodemap_obj, elem_obj;
	slim_pix tree_pix;
	TFixedString name;
	TDOMString value;

    SLIM_ENTER(DOM1_Method_removeAttributeNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeAttributeNode()"));
    /*
      Element                   retval = Attr, args = {in Attr oldAttr}, exceptions = {DOMException}
    */

	err = TDOMArgs_GetDOMObj(in_argv, 0, &attr_obj);
	if (err != SLIM_E_OK || !attr_obj) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Element, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, attr_obj, &attr_netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (netdoc != attr_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	nodemap_obj = DOMBind_CreateAttrNodeMap(in_engine, in_obj, SLIM_DOM_READWRITE, slim_nil);
	if (!nodemap_obj)
		return;
	err = DOMUtil_RemoveAttrNodeMapByObj(in_engine, nodemap_obj, attr_obj, &old_attr_obj);
	if (err == SLIM_E_NOMEM) {
		return;
	}
	if (TDOMObj_IsNil(old_attr_obj)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
		return;
	}
	TDOMObj_GetAttrNameValue(engine_class, old_attr_obj, &elem_obj, slim_nil, slim_nil, &name, &value);
	name_s = TFixedString_Lock(name);
	name_len = TFixedString_Length(name);
	err = TScriptEngine_removeAttribute(in_engine, in_obj, name_s, name_len);
	SLIM_ASSERT(err != SLIM_E_GENERIC);
	TFixedString_Unlock(name);
	if (err != SLIM_E_NOMEM) {
		SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
		TScriptEngine_SetReturn_obj(in_engine, old_attr_obj);
	}
	TDOMObj_GCUnlock(engine_class, old_attr_obj);
}


void
DOM1_Method_removeChild(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj child_obj;
	TScriptEngineClass *engine_class;
	TNetDoc *child_netdoc, *this_netdoc;
	slim_pix child_tree_pix, this_tree_pix;
	slim_int err, iftype;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_removeChild);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeChild()"));
    /*
      Node                      retval = Node, args = {in Node oldChild}, exceptions = {DOMException}
    */

	err = TDOMArgs_GetDOMObj(in_argv, 0, &child_obj);
	if (err != SLIM_E_OK || !child_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, child_obj, &child_netdoc, &child_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}

	if (!TDOMObj_GetNodePix(engine_class, in_obj, &this_netdoc, &this_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}
	if (child_netdoc != this_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_RemoveChildNode(this_netdoc, this_tree_pix, child_tree_pix, child_tree_pix, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).removeChild(%x)", this_tree_pix, child_tree_pix));
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_obj(in_engine, child_obj);
	}
}


void
DOM1_Method_removeEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString dom_str;
	TDOMValue v;
	TDOMObj fobj;
	slim_int event_type, flag, len, err;
	slim_char *s;
	slim_bool use_capture;

    SLIM_ENTER(DOM1_Method_removeEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeEventListener()"));
    /*
      Node                      retval = void, args = {in DOMString type, in EventListener listener, in boolean useCapture}, exceptions = {}
    */

	TDOMArgs_GetItem(in_argv, 0, &v);
	dom_str = TDOMValue_ToDOMString(in_engine, &v);
	if (!dom_str)
		return;
	s = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	event_type = DOMUtil_FindEventType(&s, &len, slim_false);
	if (event_type < 0) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	TDOMArgs_GetItem(in_argv, 1, &v);
	fobj = TDOMValue_FObj(&v);
	if (!fobj) {
		TDOMString_Unlock(dom_str);
		TDOMString_Delete(dom_str);
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	use_capture = TDOMArgs_ToBoolean(in_engine, in_argv, 2);
	flag = use_capture ? SLIM_PAGELISTENER_FLAG_USECAPTURE : SLIM_FLAG_NONE;
#ifdef SLIM_CONFIG_USE_HBBTV
	if(SLIM_PAGEEVENT_IS_HBBTV_EVENT(event_type))
		flag = SLIM_FLAG_NONE;
#endif

	err = DOMUtil_RemoveEventListener(in_engine, in_obj, fobj, event_type, s, len, flag);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err != SLIM_E_OK)
		return;
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_removeNamedItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	slim_char *name_s;
	slim_int iftype, name_len, err;
	TDOMObj elem_obj, old_attr_obj;
	TToken *token;
	TDOMString name;

    SLIM_ENTER(DOM1_Method_removeNamedItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeNamedItem()"));
    /*
      NamedNodeMap              retval = Node, args = {in DOMString name}, exceptions = {DOMException}
    */

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NamedNodeMap, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TDOMObj_GetListNodeObj(engine_class, in_obj, &elem_obj, &token);
	if (token != &SLIM_TOKEN_DOM1A_attributes->fBase) {
		/* not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	name = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!name)
		return;
	name_s = TDOMString_Lock(name);
	name_len = TDOMString_Length(name);
	err = DOMUtil_RemoveNamedItem(in_engine, in_obj, name_s, name_len, &old_attr_obj);
	TDOMString_Unlock(name);
	if (err == SLIM_E_NOMEM) {
		TDOMString_Delete(name);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	if (TDOMObj_IsNil(old_attr_obj)) {
		TDOMString_Delete(name);
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
		return;
	}
	name_s = TDOMString_Lock(name);
	name_len = TDOMString_Length(name);
	err = TScriptEngine_removeAttribute(in_engine, elem_obj, name_s, name_len);
	SLIM_ASSERT(err != SLIM_E_GENERIC);
	TDOMString_Unlock(name);
	TDOMString_Delete(name);
	if (err != SLIM_E_NOMEM) {
		SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
		TScriptEngine_SetReturn_obj(in_engine, old_attr_obj);
	}
	TDOMObj_GCUnlock(engine_class, old_attr_obj);
}


void
DOM1_Method_removeNamedItemNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);
	slim_int iftype, err;
	TDOMString uri, localname;
	slim_split_ss uri_ss, localname_ss;
	TDOMObj elem_obj, old_attr_obj;
	TToken *token;

    SLIM_ENTER(DOM1_Method_removeNamedItemNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeNamedItemNS()"));
    /*
      NamedNodeMap              retval = Node, args = {in DOMString namespaceURI, in DOMString localName}, exceptions = {DOMException}
    */

	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NamedNodeMap, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TDOMObj_GetListNodeObj(engine_class, in_obj, &elem_obj, &token);
	if (token != &SLIM_TOKEN_DOM1A_attributes->fBase) {
		/* not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
		return;
	}
	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	localname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!localname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}
	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	SLIM_SPLIT_SS_SET(localname_ss, TDOMString_Lock(localname), TDOMString_Length(localname));
	err = DOMUtil_RemoveNamedItemNS(in_engine, in_obj, &uri_ss, &localname_ss, &old_attr_obj);
	if (uri)
		TDOMString_Unlock(uri);
	TDOMString_Unlock(localname);
	if (err == SLIM_E_NOMEM) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		return;
	}
	SLIM_ASSERT(err == SLIM_E_OK);
	if (TDOMObj_IsNil(old_attr_obj)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NOT_FOUND_ERR);
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(localname);
		return;
	}
	err = TScriptEngine_removeAttributeNS(in_engine, elem_obj, uri, localname);
	if (uri) {
		TDOMString_Delete(uri);
	}
	TDOMString_Delete(localname);
	if (err != SLIM_E_NOMEM) {
		SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
		TScriptEngine_SetReturn_obj(in_engine, old_attr_obj);
	}
	TDOMObj_GCUnlock(engine_class, old_attr_obj);
}


void
DOM1_Method_removeStreamEventListener(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_HBBTV
	TDOMString dom_us;
	TDOMObj fobj;
	slim_int uslen, err;
	slim_char *us;

    SLIM_ENTER(DOM1_Method_removeStreamEventListener);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method removeStreamEventListener()"));
    SLIM_DP(("DOM1_Method_removeStreamEventListener"));
    /*
      VideoBroadcast            retval = void, args = {DOMString eventURL,  DOMString eventName,  EventListener listener}, exceptions = {}
    */

	err = StreamEventListenerArgumentParsing(in_engine, in_obj, in_argv, slim_false, &dom_us, &fobj);
	if (err == SLIM_E_NOTFOUND || err == SLIM_E_INVAL) {
/*		TScriptEngine_SetSyntaxError(in_engine);*/
		return;
	}
	if(err != SLIM_E_OK) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	us = TDOMString_Lock(dom_us);
	uslen = TDOMString_Length(dom_us);
	err = DOMUtil_RemoveEventListener(in_engine, in_obj, fobj, SLIM_PAGEEVENT_TYPEID_ON_STREAM_EVENT, us, uslen, SLIM_FLAG_NONE);
	TDOMString_Unlock(dom_us);
	TDOMString_Delete(dom_us);

	if (err == SLIM_E_OK) {
		TScriptEngine_SetReturn_void(in_engine);
	}
#else
	TScriptEngine_SetReturn_void(in_engine);
#endif
}

void
DOM1_Method_replaceChild(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMObj child_obj, old_obj;
	TScriptEngineClass *engine_class;
	TNetDoc *child_netdoc, *this_netdoc, *old_netdoc;
	slim_pix child_start_pix, child_end_pix, this_tree_pix, old_tree_pix;
	slim_int err, iftype;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_replaceChild);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method replaceChild()"));
    /*
      Node                      retval = Node, args = {in Node newChild, in Node oldChild}, exceptions = {DOMException}
    */
	err = TDOMArgs_GetDOMObj(in_argv, 0, &child_obj);
	if (err != SLIM_E_OK || !child_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	err = TDOMArgs_GetDOMObj(in_argv, 1, &old_obj);
	if (err != SLIM_E_OK || !old_obj) {
	    TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &this_netdoc, &this_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
		return;
	}

	if (!TDOMObj_GetNodeOrDocumentFragmentPix(engine_class, child_obj, &child_netdoc, &child_start_pix, &child_end_pix)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}
	if (!TDOMObj_GetNodePix(engine_class, old_obj, &old_netdoc, &old_tree_pix, &bind_class, &iftype) ||
		DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_Attr, iftype)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
		return;
	}

	if (child_netdoc != this_netdoc || old_netdoc != this_netdoc) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_WRONG_DOCUMENT_ERR);
		return;
	}
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	err = TNetDoc_ReplaceChildNode(this_netdoc, this_tree_pix, child_start_pix, child_end_pix, old_tree_pix, &invoker);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_HIERARCHY_REQUEST_ERR);
	} else if (err == SLIM_E_WOULDBLOCK) {
		SLIM_DP(("wouldblock (%x).replaceChild(%x-%x, %x)", this_tree_pix, child_start_pix, child_end_pix, old_tree_pix));
		TScriptEngine_WouldBlock(in_engine);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
		TScriptEngine_SetReturn_obj(in_engine, old_obj);
	}
}


void
DOM1_Method_replaceData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	TNetDoc *netdoc;
	slim_int err, offset, count, len, iftype;
	slim_pix tree_pix;
	TDOMString dom_str;
	slim_char *str;
	TDOMBindClass *bind_class;
	TInvokerInfo invoker;

    SLIM_ENTER(DOM1_Method_replaceData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method replaceData()"));
    /*
      CharacterData             retval = void, args = {in unsigned long offset, in unsigned long count, in DOMString arg}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
		!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	if (!TDOMArgs_ToNumber(in_engine, in_argv, 1, &count)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	dom_str = TDOMArgs_ToString(in_engine, in_argv, 2); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!dom_str)
		return;
	TScriptEngine_DetermineInvoker(in_engine, in_obj, &invoker);
	str = TDOMString_Lock(dom_str);
	len = TDOMString_Length(dom_str);
	err = DOMUtil_ReplaceTextData(netdoc, tree_pix, offset, count, str, len, &invoker);
	TDOMString_Unlock(dom_str);
	TDOMString_Delete(dom_str);
	if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
	} else if (err != SLIM_E_OK) {
		TScriptEngine_SetMemoryError(in_engine);
	} else {
	    TScriptEngine_SetReturn_void(in_engine);
	}
}


void
DOM1_Method_restore(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_restore);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method restore()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Restore(canvas);

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "restore()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_resume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

    SLIM_ENTER(DOM1_Method_resume);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method resume()"));
    SLIM_DP(("DOM1_Method_resume"));
    /*
      DownloadManager           retval = boolean, args = {in Download download}, exceptions = {}
      VideoBroadcast            retval = boolean, args = {}, exceptions = {}
    */
  
	if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_resume->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "resume()");
    }
	
	switch (interfaceType) {

	case SLIM_DOM1_IF_DownloadManager:
		OIPFDownloadManagerPrototype_resume(in_engine, in_obj, in_function, in_argv);
		return;		

	case SLIM_DOM1_IF_VideoBroadcast:
		OIPFVideoBroadcastPrototype_resume(in_engine, in_obj, in_function, in_argv);
		return;
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "resume()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_rotate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double angle;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_rotate);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method rotate()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float angle}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_rotate->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "rotate()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &angle, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Rotate(canvas, angle);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "rotate()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_save(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_save);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method save()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	if (!TWWWCanvas_Save(canvas)) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "save()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_scale(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_scale);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method scale()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_scale->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "scale()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Scale(canvas, x, y);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "scale()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_seek(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

    SLIM_ENTER(DOM1_Method_seek);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method seek()"));
    SLIM_DP(("DOM1_Method_seek"));
    /*
      AVControl                 retval = boolean, args = {in long pos}, exceptions = {}
      VideoBroadcast            retval = boolean, args = {in long offset,  in long reference}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_seek->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "seek()");
    }
    
    switch (interfaceType) {
    
    case SLIM_DOM1_IF_AVControl:
        OIPFAVControlPrototype_seek(in_engine, in_obj, in_function, in_argv);
        return; 

    case SLIM_DOM1_IF_VideoBroadcast:
	    OIPFVideoBroadcastPrototype_seek(in_engine, in_obj, in_function, in_argv);
        return;
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "seek()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}


void
DOM1_Method_selectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

    SLIM_ENTER(DOM1_Method_selectComponent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method selectComponent()"));
    SLIM_DP(("DOM1_Method_selectComponent"));
    /*
      AVControl                 retval = void, args = {in AVComponent component}, exceptions = {}
      VideoBroadcast            retval = void, args = {in AVComponent component}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_selectComponent->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "selectComponent()");
    }
    
    switch (interfaceType) {
    case SLIM_DOM1_IF_AVControl:
    	OIPFAVControlPrototype_selectComponent(in_engine, in_obj, in_function, in_argv);
	    return;
    case SLIM_DOM1_IF_VideoBroadcast:
    	OIPFVideoBroadcastPrototype_selectComponent(in_engine, in_obj, in_function, in_argv);
	    return;
	default:
		/* Ugh!: N/A */
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "selectComponent()");
		TScriptEngine_SetReturn_void(in_engine);
    }
}


void
DOM1_Method_sendDRMMessage(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_sendDRMMessage);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method sendDRMMessage()"));
    SLIM_DP(("DOM1_Method_sendDRMMessage"));
    /*
      DrmAgent                  retval = DOMString, args = {in DOMString msgType,  in DOMString msg,  in DOMString DRMSystemID}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_sendDRMMessage->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "sendDRMMessage()");
    }

	OIPFDrmAgentPrototype_sendDRMMessage(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_setAttribute(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int err;
	TDOMCanPutInfo canput;
	TDOMObj attrnodemap;

    SLIM_ENTER(DOM1_Method_setAttribute);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setAttribute()"));
    /*
      Element                   retval = void, args = {in DOMString name, in DOMString value}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setAttribute->fArgs) {
		TDOMString str;
		TDOMValue v;
		TFixedString prop;
		slim_char *s, *name_s;
		slim_int name_len;
		TDOMString arg1;
		str = TDOMArgs_ToString(in_engine, in_argv, 0); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!str) {
			return;
		}
		arg1 = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
		if (!arg1) {
			TDOMString_Delete(str);
			return;
		}
		name_s = TDOMString_Lock(str);
		name_len = TDOMString_Length(str);
		err = TScriptEngine_setAttribute(in_engine, in_obj, name_s, name_len, arg1);
		TDOMString_Unlock(str);
		if (err == SLIM_E_OK) {
			attrnodemap = DOMBind_PeekCreatedAttrNodeMap(in_engine, in_obj);
			if (!TDOMObj_IsNil(attrnodemap)) {
				name_s = TDOMString_Lock(str);
				name_len = TDOMString_Length(str);
				err = DOMUtil_SetNamedItem(in_engine, attrnodemap, name_s, name_len, arg1);
				TDOMString_Unlock(str);
			}
			TDOMString_Delete(str);
			TDOMString_Delete(arg1);
		    TScriptEngine_SetReturn_void(in_engine);
			return;
		} else if (err == SLIM_E_GENERIC) {
			TDOMString_Delete(str);
			TDOMString_Delete(arg1);
			TScriptEngine_SetReturn_void(in_engine);
			return;
		} else if (err != SLIM_E_NOTSUPPORTED) {
			/* error */
			TDOMString_Delete(str);
			TDOMString_Delete(arg1);
			return;
		}
		s = TDOMString_Lock(str);
		prop = FixedString_NewSS(s, TDOMString_Length(str));
		if (prop) {
			err = DOMBind_ObjCanPut(in_engine, in_obj, prop, &canput);
			if (err == SLIM_E_NOTFOUND) {
				canput.fAttrFlag = JS_A_NORMAL;
			} else if (err != SLIM_E_OK) {
				TFixedString_Delete(prop);
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				TDOMString_Delete(arg1);
				return;
			}
			if (canput.fAttrFlag & JS_A_READONLY) {
				TFixedString_Delete(prop);
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				TDOMString_Delete(arg1);
				TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
				return;
			} 
			if (!TDOMValue_SetDOMString(in_engine, &v, arg1)) {
				SLIM_ASSERT(0); /* ugh!; */
				TDOMString_Unlock(str);
				TDOMString_Delete(str);
				TDOMString_Delete(arg1);
				TScriptEngine_SetReturn_void(in_engine);
				return;
			}
			if (DOMBind_ObjPut(in_engine, in_obj, prop, &v, canput.fAttrFlag & JS_A_HOST)) {
				/* do nothing */
			} else {
				TDOMArgs_GetItem(in_argv, 1, &v);
				DOMUtil_GetSetAttributeStr(in_engine, in_obj, s,
										   &v, slim_false /* set */, slim_false);
			}
			TFixedString_Delete(prop);
		}
		TDOMString_Unlock(str);
		TDOMString_Delete(str);
		TDOMString_Delete(arg1);
		/* Ugh!: side effect !!! */
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setAttribute()");
    }

    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_setAttributeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TDOMString uri, qname, value;
	slim_split_ss uri_ss, ss[2];
	slim_int err;
	TDOMObj attrnodemap;

    SLIM_ENTER(DOM1_Method_setAttributeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setAttributeNS()"));
    /*
      Element                   retval = void, args = {in DOMString namespaceURI, in DOMString qualifiedName, in DOMString value}, exceptions = {DOMException}
    */

	if (!TDOMArgs_GetDOMString(in_engine, in_argv, 0, &uri)) /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	qname = TDOMArgs_ToString(in_engine, in_argv, 1); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!qname) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		return;
	}
	value = TDOMArgs_ToString(in_engine, in_argv, 2); /* Loom: this argument should be converted to primitive in the previous progressive phase */
	if (!value) {
		if (uri) {
			TDOMString_Delete(uri);
		}
		TDOMString_Delete(qname);
		return;
	}

	if (uri) {
		uri_ss.s = TDOMString_Lock(uri);
		uri_ss.len = TDOMString_Length(uri);
	} else {
		uri_ss.s = slim_nil; uri_ss.len = 0;
	}
	ss[0].s = TDOMString_Lock(qname);
	ss[0].len = TDOMString_Length(qname);

	if (!slim_splboth_char(&ss[0], SLIM_C(':'))) {
		ss[0] = ss[1];
		SLIM_SPLIT_SS_SET(ss[1], slim_nil, 0);
	}
	/* ss[1] is prefix and ss[0] is localname */
	if (!uri && ss[1].len > 0)
		goto namespace_err;

	err = TScriptEngine_setAttributeNS(in_engine, in_obj, &uri_ss, &ss[1], &ss[0], value);
	if (err == SLIM_E_OK) {
		attrnodemap = DOMBind_PeekCreatedAttrNodeMap(in_engine, in_obj);
		if (attrnodemap) {
			err = DOMUtil_SetNamedItemNS(in_engine, attrnodemap, &uri_ss, &ss[1], &ss[0], value);
		}
	}
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	TDOMString_Unlock(qname);
	TDOMString_Delete(qname);
	TDOMString_Delete(value);

	if (err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED || err == SLIM_E_GENERIC) {
		TScriptEngine_SetReturn_void(in_engine);
	} else {
		SLIM_ASSERT(err == SLIM_E_NOMEM);
	}
	return;

namespace_err:
	if (uri) {
		TDOMString_Unlock(uri);
		TDOMString_Delete(uri);
	}
	TDOMString_Unlock(qname);
	TDOMString_Delete(qname);
	TDOMString_Delete(value);
	TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_NAMESPACE_ERR);
}


void
DOM1_Method_setAttributeNode(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setAttributeNode);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setAttributeNode()"));
    /*
      Element                   retval = Attr, args = {in Attr newAttr}, exceptions = {DOMException}
    */

	TScriptEngine_setAttributeNodeNS(in_engine, in_obj, in_argv);
}


void
DOM1_Method_setAttributeNodeNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setAttributeNodeNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setAttributeNodeNS()"));
    /*
      Element                   retval = Attr, args = {in Attr newAttr}, exceptions = {DOMException}
    */

    TScriptEngine_setAttributeNodeNS(in_engine, in_obj, in_argv);
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_setChannel(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setChannel);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setChannel()"));
    SLIM_DP(("DOM1_Method_setChannel"));
    /*
      VideoBroadcast            retval = void, args = {in Channel channel,  in boolean trickplay,  in DOMString contentAccessDescriptorURL,  in long offset}, exceptions = {}
      VideoBroadcast            retval = void, args = {in Channel channel,  in boolean trickplay,  in DOMString contentAccessDescriptorURL,  in long offset}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setChannel->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setChannel()");
    }
    
	OIPFVideoBroadcastPrototype_setChannel(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setChannel()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_setFullScreen(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

    SLIM_ENTER(DOM1_Method_setFullScreen);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setFullScreen()"));
    SLIM_DP(("DOM1_Method_setFullScreen"));
    /*
      AVControl                 retval = void, args = {in boolean fullscreen}, exceptions = {}
      VideoBroadcast            retval = void, args = {in boolean fullscreen}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setFullScreen->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setFullScreen()");
    }

    switch (interfaceType) {
    case SLIM_DOM1_IF_AVControl:
    	OIPFAVControlPrototype_setFullScreen(in_engine, in_obj, in_function, in_argv);
	    return;
    case SLIM_DOM1_IF_VideoBroadcast:
    	OIPFVideoBroadcastPrototype_setFullScreen(in_engine, in_obj, in_function, in_argv);
	    return;
    }
    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setFullScreen()");
    TScriptEngine_SetReturn_void(in_engine);
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_setNamedItem(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class;
	slim_int iftype;
	TDOMObj elem_obj;
	TToken *token;

    SLIM_ENTER(DOM1_Method_setNamedItem);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setNamedItem()"));
    /*
      NamedNodeMap              retval = Node, args = {in Node arg}, exceptions = {DOMException}
    */

	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NamedNodeMap, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TDOMObj_GetListNodeObj(engine_class, in_obj, &elem_obj, &token);
	if (token == &SLIM_TOKEN_DOM1A_attributes->fBase) {
		TScriptEngine_setAttributeNodeNS(in_engine, elem_obj, in_argv);
	} else {
		/* not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
	}
}


void
DOM1_Method_setNamedItemNS(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMBindClass *bind_class = TScriptEngineClass_GetBindClass(engine_class);
	slim_int iftype;
	TDOMObj elem_obj;
	TToken *token;

    SLIM_ENTER(DOM1_Method_setNamedItemNS);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setNamedItemNS()"));
    /*
      NamedNodeMap              retval = Node, args = {in Node arg}, exceptions = {DOMException}
    */

	iftype = TDOMObj_GetInterface(engine_class, in_obj);
	if (!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_NamedNodeMap, iftype)) {
		TScriptEngine_SetTypeError(in_engine);
		return;
	}
	TDOMObj_GetListNodeObj(engine_class, in_obj, &elem_obj, &token);
	if (token == &SLIM_TOKEN_DOM1A_attributes->fBase) {
		TScriptEngine_setAttributeNodeNS(in_engine, elem_obj, in_argv);
	} else {
		/* not yet implemented */
		TScriptEngine_SetReturn_null(in_engine);
	}
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_setSource(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setSource);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setSource()"));
    SLIM_DP(("DOM1_Method_setSource"));
    /*
      AVControl                 retval = boolean, args = {in DOMString id}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setSource->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setSource()");
    }

    OIPFAVControlPrototype_setSource(in_engine, in_obj, in_function, in_argv);
    return;
}


void
DOM1_Method_setSpeed(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setSpeed);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setSpeed()"));
    SLIM_DP(("DOM1_Method_setSpeed"));
    /*
      VideoBroadcast            retval = boolean, args = {in float speed}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setSpeed->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setSpeed()");
    }
    
	OIPFVideoBroadcastPrototype_setSpeed(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setSpeed()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_setTransform(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double m11, m12, m21, m22, dx, dy;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_setTransform);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setTransform()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float m11,  in float m12,  in float m21,  in float m22,  in float dx,  in float dy}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_setTransform->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setTransform()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &m11, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &m12, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &m21, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &m22, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &dx, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 5, &dy, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_SetTransform(canvas, m11, m12, m21, m22, dx, dy);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setTransform()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}

#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_setTransportStateVariables(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_setTransportStateVariables);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setTransportStateVariables()"));
    SLIM_DP(("DOM1_Method_setTransportStateVariables"));
    /*
      AVControl                 retval = DOMString, args = {in DOMString stateVariableValuePairs}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setTransportStateVariables->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setTransportStateVariables()");
    }

    OIPFAVControlPrototype_setTransportStateVariables(in_engine, in_obj, in_function, in_argv);
    return;
}


void
DOM1_Method_setVolume(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

    SLIM_ENTER(DOM1_Method_setVolume);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method setVolume()"));
    SLIM_DP(("DOM1_Method_setVolume"));
    /*
      AVControl                 retval = boolean, args = {in long volume}, exceptions = {}
      VideoBroadcast            retval = boolean, args = {in long volume}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_setVolume->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "setVolume()");
    }

    switch (interfaceType) {
    
    case SLIM_DOM1_IF_AVControl:
	    OIPFAVControlPrototype_setVolume(in_engine, in_obj, in_function, in_argv);
        return;

    case SLIM_DOM1_IF_VideoBroadcast:
	    OIPFVideoBroadcastPrototype_setVolume(in_engine, in_obj, in_function, in_argv);
	    return;
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "setVolume()");
    TScriptEngine_SetReturn_boolean(in_engine, slim_true);
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_splitText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	slim_int offset;
	slim_int err;
	TDOMObj new_obj;

    SLIM_ENTER(DOM1_Method_splitText);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method splitText()"));
    /*
      Text                      retval = Text, args = {in unsigned long offset}, exceptions = {DOMException}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_splitText->fArgs) {
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
			TScriptEngine_SetReturn_void(in_engine);
			return;
		}
		if (offset < 0) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
			return;
		}

		SLIM_ASSERT(offset >= 0);
		err = DOMUtil_SplitText(in_engine, in_obj, offset, &new_obj);
		if (SLIM_E_GENERIC == err) {
			TScriptEngine_SetReturn_void(in_engine);
			return;
		} else if (SLIM_E_OK != err) {
			return;
		}

		TScriptEngine_SetReturn_obj(in_engine, new_obj);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "splitText()");
    }

    TScriptEngine_SetReturn_void(in_engine);
}


#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_stop(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_stop);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stop()"));
    SLIM_DP(("DOM1_Method_stop"));
    /*
      AVControl                 retval = boolean, args = {}, exceptions = {}
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_stop->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stop()");
    }
    
	OIPFVideoBroadcastPrototype_stop(in_engine, in_obj, in_function, in_argv);
	return;

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stop()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_stopRecording(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_stopRecording);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stopRecording()"));
    SLIM_DP(("DOM1_Method_stopRecording"));
    /*
      VideoBroadcast            retval = void, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_stopRecording->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stopRecording()");
    }
    
	OIPFVideoBroadcastPrototype_stopRecording(in_engine, in_obj, in_function, in_argv);
	return;
}


void
DOM1_Method_stopTimeshift(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_stopTimeshift);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stopTimeshift()"));
    SLIM_DP(("DOM1_Method_stopTimeshift"));
    /*
      VideoBroadcast            retval = boolean, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_stopTimeshift->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "stopTimeshift()");
    }
    
	OIPFVideoBroadcastPrototype_stopTimeshift(in_engine, in_obj, in_function, in_argv);
	return;
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_stroke(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_stroke);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method stroke()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {}, exceptions = {}
    */

#ifdef SLIM_CONFIG_USE_CANVAS
	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_Stroke(canvas);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

    TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "stroke()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_strokeRect(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y, w, h;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_strokeRect);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method strokeRect()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y,  in float w,  in float h}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_strokeRect->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "strokeRect()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &w, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &h, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	err = TWWWCanvas_StrokeRect(canvas, x, y, w, h);
	if (err == SLIM_E_NOMEM) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	} else if (err == SLIM_E_INVAL) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		return;
	}

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "strokeRect()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_substringData(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
    
	SLIM_ENTER(DOM1_Method_substringData);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method substringData()"));
    /*
      CharacterData             retval = DOMString, args = {in unsigned long offset, in unsigned long count}, exceptions = {DOMException}
    */

	engine_class = TScriptEngine_Class(in_engine);
    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_substringData->fArgs) {
		slim_pix tree_pix;
		slim_int offset, count, err, iftype;
		TDOMString str;
		TNetDoc *netdoc;
		TDOMBindClass *bind_class;

		if (!TDOMObj_GetNodePix(engine_class, in_obj, &netdoc, &tree_pix, &bind_class, &iftype) ||
			!DOMBind_IsInherit(bind_class, SLIM_DOM1_IF_CharacterData, iftype)) {
			TScriptEngine_SetTypeError(in_engine);
			return;
		}
		if (!TDOMArgs_ToNumber(in_engine, in_argv, 0, &offset) || !TDOMArgs_ToNumber(in_engine, in_argv, 1, &count)) {		 /* Loom: this argument should be converted to primitive in the previous progressive phase */
			return;
		}
		err = DOMUtil_MakeTextDataSS(netdoc, tree_pix, offset, count, &str);
		if (err == SLIM_E_INVAL) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_INDEX_SIZE_ERR);
		} else if(err == SLIM_E_NOMEM) {
			TScriptEngine_SetMemoryError(in_engine);
		} else {
			if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
				SLIM_ASSERT(0); /* ugh!; nothing to do ? */
			}
		}
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "substringData()");
		TScriptEngine_SetReturn_void(in_engine);
    }
}


void
DOM1_Method_toDataURL(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_toDataURL);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method toDataURL()"));
    /*
      HTMLCanvasElement         retval = DOMString, args = {}, exceptions = {}
      HTMLCanvasElement         retval = DOMString, args = {in DOMString type}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_toDataURL->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "toDataURL()");
    }

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "toDataURL()");
    TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_toString(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class;
	slim_int iftype;

    SLIM_ENTER(DOM1_Method_toString);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method toString()"));
    /*
      DOMImplementation         retval = DOMString, args = {}, exceptions = {}
      DocumentFragment          retval = DOMString, args = {}, exceptions = {}
      Document                  retval = DOMString, args = {}, exceptions = {}
      Node                      retval = DOMString, args = {}, exceptions = {}
      NodeList                  retval = DOMString, args = {}, exceptions = {}
      NamedNodeMap              retval = DOMString, args = {}, exceptions = {}
      CharacterData             retval = DOMString, args = {}, exceptions = {}
      Attr                      retval = DOMString, args = {}, exceptions = {}
      Element                   retval = DOMString, args = {}, exceptions = {}
      Text                      retval = DOMString, args = {}, exceptions = {}
      Comment                   retval = DOMString, args = {}, exceptions = {}
      CDATASection              retval = DOMString, args = {}, exceptions = {}
      DocumentType              retval = DOMString, args = {}, exceptions = {}
      Notation                  retval = DOMString, args = {}, exceptions = {}
      Entity                    retval = DOMString, args = {}, exceptions = {}
      EntityReference           retval = DOMString, args = {}, exceptions = {}
      ProcessingInstruction     retval = DOMString, args = {}, exceptions = {}
      HTMLCollection            retval = DOMString, args = {}, exceptions = {}
      HTMLOptionsCollection     retval = DOMString, args = {}, exceptions = {}
      HTMLDocument              retval = DOMString, args = {}, exceptions = {}
      HTMLElement               retval = DOMString, args = {}, exceptions = {}
      HTMLHtmlElement           retval = DOMString, args = {}, exceptions = {}
      HTMLHeadElement           retval = DOMString, args = {}, exceptions = {}
      HTMLLinkElement           retval = DOMString, args = {}, exceptions = {}
      HTMLTitleElement          retval = DOMString, args = {}, exceptions = {}
      HTMLMetaElement           retval = DOMString, args = {}, exceptions = {}
      HTMLBaseElement           retval = DOMString, args = {}, exceptions = {}
      HTMLIsIndexElement        retval = DOMString, args = {}, exceptions = {}
      HTMLStyleElement          retval = DOMString, args = {}, exceptions = {}
      HTMLBodyElement           retval = DOMString, args = {}, exceptions = {}
      HTMLFormElement           retval = DOMString, args = {}, exceptions = {}
      HTMLSelectElement         retval = DOMString, args = {}, exceptions = {}
      HTMLOptGroupElement       retval = DOMString, args = {}, exceptions = {}
      HTMLOptionElement         retval = DOMString, args = {}, exceptions = {}
      HTMLInputElement          retval = DOMString, args = {}, exceptions = {}
      HTMLTextAreaElement       retval = DOMString, args = {}, exceptions = {}
      HTMLButtonElement         retval = DOMString, args = {}, exceptions = {}
      HTMLLabelElement          retval = DOMString, args = {}, exceptions = {}
      HTMLFieldSetElement       retval = DOMString, args = {}, exceptions = {}
      HTMLLegendElement         retval = DOMString, args = {}, exceptions = {}
      HTMLUListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLOListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLDListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLDirectoryElement      retval = DOMString, args = {}, exceptions = {}
      HTMLMenuElement           retval = DOMString, args = {}, exceptions = {}
      HTMLLIElement             retval = DOMString, args = {}, exceptions = {}
      HTMLBlockquoteElement     retval = DOMString, args = {}, exceptions = {}
      HTMLDivElement            retval = DOMString, args = {}, exceptions = {}
      HTMLParagraphElement      retval = DOMString, args = {}, exceptions = {}
      HTMLHeadingElement        retval = DOMString, args = {}, exceptions = {}
      HTMLQuoteElement          retval = DOMString, args = {}, exceptions = {}
      HTMLPreElement            retval = DOMString, args = {}, exceptions = {}
      HTMLBRElement             retval = DOMString, args = {}, exceptions = {}
      HTMLBaseFontElement       retval = DOMString, args = {}, exceptions = {}
      HTMLFontElement           retval = DOMString, args = {}, exceptions = {}
      HTMLHRElement             retval = DOMString, args = {}, exceptions = {}
      HTMLModElement            retval = DOMString, args = {}, exceptions = {}
      HTMLAnchorElement         retval = DOMString, args = {}, exceptions = {}
      HTMLImageElement          retval = DOMString, args = {}, exceptions = {}
      HTMLObjectElement         retval = DOMString, args = {}, exceptions = {}
      HTMLParamElement          retval = DOMString, args = {}, exceptions = {}
      HTMLAppletElement         retval = DOMString, args = {}, exceptions = {}
      HTMLEmbedElement          retval = DOMString, args = {}, exceptions = {}
      HTMLMapElement            retval = DOMString, args = {}, exceptions = {}
      HTMLAreaElement           retval = DOMString, args = {}, exceptions = {}
      HTMLScriptElement         retval = DOMString, args = {}, exceptions = {}
      HTMLTableElement          retval = DOMString, args = {}, exceptions = {}
      HTMLTableCaptionElement   retval = DOMString, args = {}, exceptions = {}
      HTMLTableColElement       retval = DOMString, args = {}, exceptions = {}
      HTMLTableSectionElement   retval = DOMString, args = {}, exceptions = {}
      HTMLTableRowElement       retval = DOMString, args = {}, exceptions = {}
      HTMLTableCellElement      retval = DOMString, args = {}, exceptions = {}
      HTMLFrameSetElement       retval = DOMString, args = {}, exceptions = {}
      HTMLFrameElement          retval = DOMString, args = {}, exceptions = {}
      HTMLIFrameElement         retval = DOMString, args = {}, exceptions = {}
      XMLDocument               retval = DOMString, args = {}, exceptions = {}
      HTMLCanvasElement         retval = DOMString, args = {}, exceptions = {}
      CanvasRenderingContext2D  retval = DOMString, args = {}, exceptions = {}
      CanvasGradient            retval = DOMString, args = {}, exceptions = {}
      CanvasPattern             retval = DOMString, args = {}, exceptions = {}
      ImageData                 retval = DOMString, args = {}, exceptions = {}
      ApplicationManager        retval = DOMString, args = {}, exceptions = {}
      ConfigurationPlugin       retval = DOMString, args = {}, exceptions = {}
      Capabilities              retval = DOMString, args = {}, exceptions = {}
      DownloadTrigger           retval = DOMString, args = {}, exceptions = {}
      DownloadManager           retval = DOMString, args = {}, exceptions = {}
      DrmAgent                  retval = DOMString, args = {}, exceptions = {}
      ParentalControlManager    retval = DOMString, args = {}, exceptions = {}
      AVControl                 retval = DOMString, args = {}, exceptions = {}
      VideoBroadcast            retval = DOMString, args = {}, exceptions = {}
    */

	engine_class = TScriptEngine_Class(in_engine);
	if (!TDOMObj_IsDOMObj(engine_class, in_obj)) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	iftype = TDOMObj_GetInterface(engine_class, in_obj);

	if (iftype == SLIM_DOM1_IF_HTMLAnchorElement || iftype == SLIM_DOM1_IF_HTMLAreaElement) {
		slim_int err;
		TURLString url;
		TDOMString str;
		err = TScriptEngine_MakeAnchorHrefURL(in_engine, in_obj, &url);
		if (err != SLIM_E_OK) {
			return;
		}
		if (url == slim_nil) {
			str = DOMString_NewSS(slim_nil, 0);
		} else {
			str = DOMString_NewUS(url);
			TURLString_Delete(url);
		}
		if (str) {
			if (!TScriptEngine_SetReturn_DOMString(in_engine, str)) {
				SLIM_ASSERT(0); /* ugh!; nothing to do ? */
			}
		} else {
			TScriptEngine_SetMemoryError(in_engine);
		}
		return;
    } else if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_toString->fArgs) {
		DOM0_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "toString()");
    }
	TScriptEngine_SetReturn_void(in_engine);
}


void
DOM1_Method_transform(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double m11, m12, m21, m22, dx, dy;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_transform);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method transform()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float m11,  in float m12,  in float m21,  in float m22,  in float dx,  in float dy}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_transform->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "transform()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &m11, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &m12, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 2, &m21, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 3, &m22, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 4, &dx, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 5, &dy, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Transform(canvas, m11, m12, m21, m22, dx, dy);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "transform()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}


void
DOM1_Method_translate(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
#ifdef SLIM_CONFIG_USE_CANVAS
	slim_double x, y;
	slim_bool finite;
	TWWWCanvas canvas;
	slim_int err;
#endif /* SLIM_CONFIG_USE_CANVAS */

    SLIM_ENTER(DOM1_Method_translate);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method translate()"));
    /*
      CanvasRenderingContext2D  retval = void, args = {in float x,  in float y}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) < SLIM_TOKEN_DOM1M_translate->fArgs) {
		SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "translate()");
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

#ifdef SLIM_CONFIG_USE_CANVAS
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 0, &x, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	if (!TDOMArgs_ToDouble(in_engine, in_argv, 1, &y, &finite)) { /* Loom: this argument should be converted to primitive in the previous progressive phase */
		return;
	}
	if (!finite) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}

	err = TDOMObj_GetWWWCanvas(in_engine, in_obj, &canvas);
	if (err != SLIM_E_OK) {
		return;
	}

	TWWWCanvas_Translate(canvas, x, y);

	TScriptEngine_SetReturn_void(in_engine);
#else
	/* Ugh!: N/A */
	SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "translate()");
	TScriptEngine_SetReturn_void(in_engine);
#endif /* SLIM_CONFIG_USE_CANVAS */
}

#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
void
DOM1_Method_unselectComponent(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_unselectComponent);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method unselectComponent()"));
    SLIM_DP(("DOM1_Method_unselectComponent"));
    /*
      AVControl                 retval = void, args = {in AVComponent component}, exceptions = {}
      VideoBroadcast            retval = void, args = {in AVComponent component}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_unselectComponent->fArgs) {
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "unselectComponent()");
    }

	{
		TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
		slim_int interfaceType = TDOMObj_GetInterface(engine_class, in_obj);

		switch (interfaceType) {
		case SLIM_DOM1_IF_AVControl:
			OIPFAVControlPrototype_unselectComponent(in_engine, in_obj, in_function, in_argv);
			return;
			break;
		case SLIM_DOM1_IF_VideoBroadcast:
			OIPFVideoBroadcastPrototype_unselectComponent(in_engine, in_obj, in_function, in_argv);
			return;
			break;
		default:
			/* this case must not occur */
			SLIM_ASSERT(slim_false);
		}
	}

    /* Ugh!: N/A */
    SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_NA_METHOD, in_obj, "unselectComponent()");
    TScriptEngine_SetReturn_void(in_engine);
}
#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */


void
DOM1_Method_valueOf(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_function, TDOMArgs* in_argv)
{
    SLIM_ENTER(DOM1_Method_valueOf);
    SLIM_DOM_DP(TScriptEngine_GetBind(in_engine), ("DOMBind::method valueOf()"));
    /*
      DOMImplementation         retval = DOMString, args = {}, exceptions = {}
      DocumentFragment          retval = DOMString, args = {}, exceptions = {}
      Document                  retval = DOMString, args = {}, exceptions = {}
      Node                      retval = DOMString, args = {}, exceptions = {}
      NodeList                  retval = DOMString, args = {}, exceptions = {}
      NamedNodeMap              retval = DOMString, args = {}, exceptions = {}
      CharacterData             retval = DOMString, args = {}, exceptions = {}
      Attr                      retval = DOMString, args = {}, exceptions = {}
      Element                   retval = DOMString, args = {}, exceptions = {}
      Text                      retval = DOMString, args = {}, exceptions = {}
      Comment                   retval = DOMString, args = {}, exceptions = {}
      CDATASection              retval = DOMString, args = {}, exceptions = {}
      DocumentType              retval = DOMString, args = {}, exceptions = {}
      Notation                  retval = DOMString, args = {}, exceptions = {}
      Entity                    retval = DOMString, args = {}, exceptions = {}
      EntityReference           retval = DOMString, args = {}, exceptions = {}
      ProcessingInstruction     retval = DOMString, args = {}, exceptions = {}
      HTMLCollection            retval = DOMString, args = {}, exceptions = {}
      HTMLOptionsCollection     retval = DOMString, args = {}, exceptions = {}
      HTMLDocument              retval = DOMString, args = {}, exceptions = {}
      HTMLElement               retval = DOMString, args = {}, exceptions = {}
      HTMLHtmlElement           retval = DOMString, args = {}, exceptions = {}
      HTMLHeadElement           retval = DOMString, args = {}, exceptions = {}
      HTMLLinkElement           retval = DOMString, args = {}, exceptions = {}
      HTMLTitleElement          retval = DOMString, args = {}, exceptions = {}
      HTMLMetaElement           retval = DOMString, args = {}, exceptions = {}
      HTMLBaseElement           retval = DOMString, args = {}, exceptions = {}
      HTMLIsIndexElement        retval = DOMString, args = {}, exceptions = {}
      HTMLStyleElement          retval = DOMString, args = {}, exceptions = {}
      HTMLBodyElement           retval = DOMString, args = {}, exceptions = {}
      HTMLFormElement           retval = DOMString, args = {}, exceptions = {}
      HTMLSelectElement         retval = DOMString, args = {}, exceptions = {}
      HTMLOptGroupElement       retval = DOMString, args = {}, exceptions = {}
      HTMLOptionElement         retval = DOMString, args = {}, exceptions = {}
      HTMLInputElement          retval = DOMString, args = {}, exceptions = {}
      HTMLTextAreaElement       retval = DOMString, args = {}, exceptions = {}
      HTMLButtonElement         retval = DOMString, args = {}, exceptions = {}
      HTMLLabelElement          retval = DOMString, args = {}, exceptions = {}
      HTMLFieldSetElement       retval = DOMString, args = {}, exceptions = {}
      HTMLLegendElement         retval = DOMString, args = {}, exceptions = {}
      HTMLUListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLOListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLDListElement          retval = DOMString, args = {}, exceptions = {}
      HTMLDirectoryElement      retval = DOMString, args = {}, exceptions = {}
      HTMLMenuElement           retval = DOMString, args = {}, exceptions = {}
      HTMLLIElement             retval = DOMString, args = {}, exceptions = {}
      HTMLBlockquoteElement     retval = DOMString, args = {}, exceptions = {}
      HTMLDivElement            retval = DOMString, args = {}, exceptions = {}
      HTMLParagraphElement      retval = DOMString, args = {}, exceptions = {}
      HTMLHeadingElement        retval = DOMString, args = {}, exceptions = {}
      HTMLQuoteElement          retval = DOMString, args = {}, exceptions = {}
      HTMLPreElement            retval = DOMString, args = {}, exceptions = {}
      HTMLBRElement             retval = DOMString, args = {}, exceptions = {}
      HTMLBaseFontElement       retval = DOMString, args = {}, exceptions = {}
      HTMLFontElement           retval = DOMString, args = {}, exceptions = {}
      HTMLHRElement             retval = DOMString, args = {}, exceptions = {}
      HTMLModElement            retval = DOMString, args = {}, exceptions = {}
      HTMLAnchorElement         retval = DOMString, args = {}, exceptions = {}
      HTMLImageElement          retval = DOMString, args = {}, exceptions = {}
      HTMLObjectElement         retval = DOMString, args = {}, exceptions = {}
      HTMLParamElement          retval = DOMString, args = {}, exceptions = {}
      HTMLAppletElement         retval = DOMString, args = {}, exceptions = {}
      HTMLEmbedElement          retval = DOMString, args = {}, exceptions = {}
      HTMLMapElement            retval = DOMString, args = {}, exceptions = {}
      HTMLAreaElement           retval = DOMString, args = {}, exceptions = {}
      HTMLScriptElement         retval = DOMString, args = {}, exceptions = {}
      HTMLTableElement          retval = DOMString, args = {}, exceptions = {}
      HTMLTableCaptionElement   retval = DOMString, args = {}, exceptions = {}
      HTMLTableColElement       retval = DOMString, args = {}, exceptions = {}
      HTMLTableSectionElement   retval = DOMString, args = {}, exceptions = {}
      HTMLTableRowElement       retval = DOMString, args = {}, exceptions = {}
      HTMLTableCellElement      retval = DOMString, args = {}, exceptions = {}
      HTMLFrameSetElement       retval = DOMString, args = {}, exceptions = {}
      HTMLFrameElement          retval = DOMString, args = {}, exceptions = {}
      HTMLIFrameElement         retval = DOMString, args = {}, exceptions = {}
      XMLDocument               retval = DOMString, args = {}, exceptions = {}
      HTMLCanvasElement         retval = DOMString, args = {}, exceptions = {}
      CanvasRenderingContext2D  retval = DOMString, args = {}, exceptions = {}
      CanvasGradient            retval = DOMString, args = {}, exceptions = {}
      CanvasPattern             retval = DOMString, args = {}, exceptions = {}
      ImageData                 retval = DOMString, args = {}, exceptions = {}
      ApplicationManager        retval = DOMString, args = {}, exceptions = {}
      ConfigurationPlugin       retval = DOMString, args = {}, exceptions = {}
      Capabilities              retval = DOMString, args = {}, exceptions = {}
      DownloadTrigger           retval = DOMString, args = {}, exceptions = {}
      DownloadManager           retval = DOMString, args = {}, exceptions = {}
      DrmAgent                  retval = DOMString, args = {}, exceptions = {}
      ParentalControlManager    retval = DOMString, args = {}, exceptions = {}
      AVControl                 retval = DOMString, args = {}, exceptions = {}
      VideoBroadcast            retval = DOMString, args = {}, exceptions = {}
    */

    if (TDOMArgs_Length(in_argv) >= SLIM_TOKEN_DOM1M_valueOf->fArgs) {
		DOM1_Method_toString(in_engine, in_obj, in_function, in_argv);
		return;
    } else {
        SLIM_DOM_NOTIFY(TScriptEngine_GetBind(in_engine), SLIM_DOM_NOTIFY_FEW_ARG, in_obj, "valueOf()");
    }
    TScriptEngine_SetReturn_void(in_engine);
}

SII_ROM jsbFNativeFunctionProc DOM1__method__addEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_ToBooleanProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__attachEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__detachEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__dispatchEvent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__addColorStop__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__appendChild__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__appendData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__arc__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToBooleanProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__arcTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToBooleanProgressive4,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__beginPath__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__bezierCurveTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__clearRect__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__clip__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__cloneNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToBooleanProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__closePath__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__contains__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,	
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createCDATASection__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createComment__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createDocument__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createDocumentFragment__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createDocumentType__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createElement__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createElementNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createEntityReference__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createLinearGradient__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createPattern__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createProcessingInstruction__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createRadialGradient__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createTextNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__deleteData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__drawImage__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	DOMUtil_ToNumberProgressive6,
	DOMUtil_ToNumberProgressive7,
	DOMUtil_ToNumberProgressive8,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__fill__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__fillRect__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__getAttributeNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getAttributeNodeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getContext__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getElementsByTagName__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getElementsByTagNameNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__importNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToBooleanProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertBefore__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__insertData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__isPointInPath__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__isSupported__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__item__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__lineTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__canvas_moveTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__namedItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__normalize__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__putImageData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__quadraticCurveTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__rect__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeAttributeNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeChild__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	DOMUtil_ToBooleanProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__substringData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__toDataURL__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__DOM1toString__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setNamedItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setNamedItemNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setTransform__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__stroke__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__strokeRect__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__splitText__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__transform__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToNumberProgressive2,
	DOMUtil_ToNumberProgressive3,
	DOMUtil_ToNumberProgressive4,
	DOMUtil_ToNumberProgressive5,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__translate__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getNamedItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getNamedItemNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasAttributes__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasChildNodes__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasFeature__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasFocus__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getImageData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeNamedItem__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeNamedItemNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__replaceChild__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__replaceData__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__restore__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__rotate__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};


SII_ROM jsbFNativeFunctionProc DOM1__method__save__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__scale__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setAttribute__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setAttributeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setAttributeNode__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setAttributeNodeNS__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__DOM1valueOf__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

#ifdef SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER
SII_ROM jsbFNativeFunctionProc DOM1__method__getVolume__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__unselectComponent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__bindToCurrentChannel__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createChannelObject__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		DOMUtil_ToNumberProgressive1,
		DOMUtil_ToNumberProgressive2,
		DOMUtil_ToNumberProgressive3,
		DOMUtil_ToNumberProgressive4,
		DOMUtil_ToStringProgressive5,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__createFilteredList__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToBooleanProgressive0,
		DOMUtil_ToNumberProgressive1,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getBlockUnrated__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getChannelConfig__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getComponents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getCurrentActiveComponents__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getDownloads__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getOwnerApplication__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_JustPushProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__hasCapability__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToStringProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};


SII_ROM jsbFNativeFunctionProc DOM1__method__nextChannel__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__pause__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__prevChannel__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__queue__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};
SII_ROM jsbFNativeFunctionProc DOM1__method__recordNow__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__registerDownload__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_JustPushProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__registerDownloadURL__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__release__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__resume__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__seek__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	DOMUtil_ToNumberProgressive1,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__selectComponent__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__sendDRMMessage__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_ToStringProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setChannel__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_JustPushProgressive0,
	DOMUtil_ToBooleanProgressive1,
	DOMUtil_ToStringProgressive2,
	DOMUtil_ToNumberProgressive3,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setFullScreen__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToBooleanProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setSource__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setSpeed__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setVolume__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		DOMUtil_ToNumberProgressive0,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};


SII_ROM jsbFNativeFunctionProc DOM1__method__stop__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__stopRecording__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__stopTimeshift__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__toString__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
		jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__valueOf__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__blur__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__close__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__focus__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__moveTo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__open__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,	/* url */
	DOMUtil_ToStringProgressive1,	/* name */
	DOMUtil_ToStringProgressive2,	/* features */
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__setTransportStateVariables__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getTransportStateVariables__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__play__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToNumberProgressive0,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__previous__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__next__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__getSinkProtocolInfo__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__addStreamEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};

SII_ROM jsbFNativeFunctionProc DOM1__method__removeStreamEventListener__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	DOMUtil_JustPushProgressive2,
	jsbFBindObject_DOMMethodCommon_DOM1_Call,
};


#endif /* SLIM_CONFIG_USE_HBBTV_DOM1_WRAPPER */

#endif /* SLIM_CONFIG_DOM */
#endif /* SLIM_CONFIG_LOOM */
