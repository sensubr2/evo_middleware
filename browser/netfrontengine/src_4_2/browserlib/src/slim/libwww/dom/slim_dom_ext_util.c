/*
	slim_dom_ext_util.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include "slim_dom_ext_framework.h"


slim_bool
TDOMUtil_processDOMArg_Bool(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, slim_bool *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	
	if (!TDOMValue_IsBool(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_ToBoolean(&v);
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_Int(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, slim_int *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);

	if (!TDOMValue_IsInt(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		return TDOMValue_ToInt32(&v, in_engine,out_result);
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_Double(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, slim_double *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsDouble(&v) && !TDOMValue_IsInt(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_ToDouble(&v);
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_String(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, slim_char **out_result)
{
	TDOMValue v;
	TDOMString dstr = slim_nil;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsDOMString(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		}
		return slim_false;
	}
	if (out_result) {
 		dstr = TDOMValue_ToDOMString(in_engine, &v);
		if (!dstr) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
 		*out_result = TDOMString_Lock(dstr);
 		TDOMString_Unlock(dstr);
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_DOMString(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, TDOMString *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsDOMString(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_ToDOMString(in_engine, &v);
		
		if (!*out_result) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_DOMObj(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, TDOMObj *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsObj(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_TYPE_MISMATCH_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_GetObj(&v);
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_Undefined(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_position)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	
	if (!TDOMValue_IsUndefined(&v)) {
		return slim_false;
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_Null(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_position)
{
	TDOMValue v;
	slim_char* idParam;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	
    /* @WB TODO: TDOMValue_IsNull(&v) should work, but it doesn't - ugh !!!! */
	if (!TDOMValue_IsDOMString(&v)) {
		return slim_false;
	}
    if (!TDOMUtil_processDOMArg_String(in_engine, in_argv, slim_true, 0, &idParam)) {
        return slim_false;
    }
#ifndef STB_PATCHES_ST20
    if (!slim_strcmp(idParam, "null")) {
#else
		if (!slim_strcmp(idParam, (slim_char*) "null")) {
#endif
			return slim_true;
		}
		return slim_false;
	}

slim_bool
TDOMUtil_checkDOMArgCount(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_expectedCount) 
{
	slim_int paramcount = in_expectedCount;
	
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != in_expectedCount)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return slim_false;
	}
	return slim_true;
}

slim_bool
TDOMUtil_checkDOMArgCountRange(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_minCount, slim_int in_maxCount, slim_int *out_paramcount) 
{
	slim_int paramcount = 0;
	
	paramcount = TDOMArgs_Length(in_argv);
	if (in_minCount > paramcount || paramcount > in_maxCount)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return slim_false;
	}
	if (!out_paramcount) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	*out_paramcount = paramcount;
	return slim_true;
}

slim_bool
APA_GetPluginRectByViewPort(NPP instance, TRect *out_rect)
{
	TRect plugin_r, view_r, rect;
	TBrowserPane* pane;

	if (out_rect == slim_nil) {
		return slim_false;
	}

	if (!APA_GetWindowRect(instance, &plugin_r)) {
		return slim_false;
	}
	APA_GetViewportRect(instance, &view_r);

	/*in case of pane nesting we need to loop through whole hierarchy*/
	pane = APA_BrowserPane(instance);
	
	rect.fX = 0;
	rect.fY = 0;
	while(pane->fParent)
	{
		slim_int fX,fY;
		TBrowserPane_AWSGetPanePosition(pane,pane->fParent,0,&fX,&fY);
		
		rect.fX += fX;rect.fY += fY;
		pane = pane->fParent;
	}
	
	/*loop end*/
	
	TRect_SetRect(out_rect, &plugin_r);
	TRect_Offset(out_rect, -view_r.fX, -view_r.fY);
	TRect_Offset(out_rect, rect.fX, rect.fY);

	return slim_true;
}

slim_bool
DOMExtUtil_IsIDHbbtvObjectID(slim_int in_iftypeId) 
{
    switch (in_iftypeId) {
    case SLIM_DOM822_IF_Application:
    case SLIM_DOM1_IF_ApplicationManager:
    case SLIM_DOM822_IF_ApplicationPrivateData:
    case SLIM_DOM822_IF_AVComponent:
    case SLIM_DOM1_IF_AVControl:
    case SLIM_DOM1_IF_Capabilities:
    case SLIM_DOM822_IF_Channel:
    case SLIM_DOM822_IF_ChannelConfig:
    case SLIM_DOM822_IF_ChannelList:
    case SLIM_DOM822_IF_Configuration:
    case SLIM_DOM1_IF_ConfigurationPlugin:
    case SLIM_DOM822_IF_DiscInfo:
    case SLIM_DOM822_IF_Download:
    case SLIM_DOM822_IF_DownloadCollection:
    case SLIM_DOM1_IF_DownloadManager:
    case SLIM_DOM1_IF_DownloadTrigger:
    case SLIM_DOM1_IF_DrmAgent:
    case SLIM_DOM822_IF_DRMControlInformation:
    case SLIM_DOM822_IF_DRMControlInfoCollection:
    case SLIM_DOM822_IF_Keyset:
	case SLIM_DOM822_IF_KeySet: 
    case SLIM_DOM1_IF_ParentalControlManager:
    case SLIM_DOM822_IF_ParentalRating:
    case SLIM_DOM822_IF_ParentalRatingCollection:
    case SLIM_DOM822_IF_ParentalRatingScheme:
    case SLIM_DOM822_IF_ParentalRatingSchemeCollection:
    case SLIM_DOM822_IF_Programme:
    case SLIM_DOM822_IF_ProgrammeCollection:
    case SLIM_DOM1_IF_VideoBroadcast:
	case SLIM_DOM822_IF_AVComponentArray:
        return slim_true;
		
    default:
        ;; /* Do nothing */
    }
	
    return slim_false;
}

slim_bool
DOMExtUtil_IsObjectHbbtvObject(TScriptEngine in_engine, TDOMObj in_obj) 
{
    TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
    slim_int iftype = TDOMObj_GetInterface(engine_class, in_obj);
	
    return DOMExtUtil_IsIDHbbtvObjectID(iftype);
}

slim_bool
DOMExtUtil_IsObjectHbbtvPlugin(TScriptEngine in_engine, TDOMObj in_obj) 
{
	slim_int ifTypeId = TDOMObj_GetInterface(TScriptEngine_Class(in_engine), in_obj);
	slim_int ifModuleNumber = DOMIF_GetModuleNum(ifTypeId);
	slim_bool isHbbObject = DOMExtUtil_IsObjectHbbtvObject(in_engine, in_obj);
	
	if (ifModuleNumber == 1 && isHbbObject) {
		return slim_true;
	} else {
		return slim_false;
	}
}
#ifdef SLIM_CONFIG_USE_WEBGL
slim_bool
DOMExtUtil_IsObjectTypedArrayObject(TScriptEngine *engine_class, TDOMObj in_obj) 
{
	
    slim_int iftype = TDOMObj_GetInterface(engine_class, in_obj);
	
    switch (iftype) {
	case SLIM_DOM712_IF_ArrayBuffer:
//	case SLIM_DOM712_IF_ArrayBufferView:
    case SLIM_DOM712_IF_Int8Array:
	case SLIM_DOM712_IF_Uint8Array:
	case SLIM_DOM712_IF_Int16Array:
	case SLIM_DOM712_IF_Uint16Array:
	case SLIM_DOM712_IF_Int32Array:
	case SLIM_DOM712_IF_Uint32Array:
	case SLIM_DOM712_IF_Float32Array:
	case SLIM_DOM712_IF_Float64Array:
    return slim_true;
	break;
    default:
    return slim_false;
    }
	return slim_false;
    
}
#endif

slim_bool
TDOMUtil_GetClassSeqIDAndMimeTypeAndCollectionFromInterfaceID(slim_int in_ifTypeId, slim_int *out_classSeqId, slim_char **out_mime, slim_bool *out_isCollection)
{
	/* PLEASE NOTE:
	 * out_classSeqId depends on position of corresponding entry in cDOMExtClasses[slim_dom_ext_framework.c]
	 * so please be sure that the position matches
	 */
	*out_classSeqId = -1;
	*out_mime = SLIM_T("");
	*out_isCollection = slim_false;

	switch (in_ifTypeId) {
    case SLIM_DOM822_IF_Application:
		*out_classSeqId = 0;
		break;
    case SLIM_DOM1_IF_ApplicationManager:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONMANAGER-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;
		*out_mime = SLIM_T("application/oipfApplicationManager");
		break;
    case SLIM_DOM822_IF_ApplicationPrivateData:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATIONPRIVATEDATA-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM822_IF_AVComponent:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENT-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM1_IF_AVControl:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_AVCONTROL-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_mime = SLIM_T("video/mpeg");
		break;
    case SLIM_DOM1_IF_Capabilities:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_CAPABILITIES-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_mime = SLIM_T("application/oipfCapabilities");
		break;
    case SLIM_DOM822_IF_Channel:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNEL-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM822_IF_ChannelConfig:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELCONFIG-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM822_IF_ChannelList:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_CHANNELLIST-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM822_IF_Configuration:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM1_IF_ConfigurationPlugin:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATIONPLUGIN-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_mime = SLIM_T("application/oipfConfiguration");
		break;
    case SLIM_DOM822_IF_DiscInfo:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_DISCINFO-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM822_IF_Download:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOAD-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM822_IF_DownloadCollection:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADCOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM1_IF_DownloadManager:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADMANAGER-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_mime = SLIM_T("application/oipfDownloadManager");
		break;
    case SLIM_DOM1_IF_DownloadTrigger:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_DOWNLOADTRIGGER-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_mime = SLIM_T("application/oipfDownloadTrigger");
		break;
    case SLIM_DOM1_IF_DrmAgent:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_mime = SLIM_OBJCLASS_DOM_EXT_OIPF_DRMAGENT_NAME;
		break;
    case SLIM_DOM822_IF_DRMControlInformation:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_DRMCONTROLINFORMATION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM822_IF_DRMControlInfoCollection:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_DRMCONTROLINFOCOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM822_IF_Keyset:
	case SLIM_DOM822_IF_KeySet: 
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_KEYSET-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM1_IF_ParentalControlManager:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALCONTROLMANAGER-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_mime = SLIM_T("application/oipfParentalControlManager");
		break;
    case SLIM_DOM822_IF_ParentalRating:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATING-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM822_IF_ParentalRatingCollection:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGCOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM822_IF_ParentalRatingScheme:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEME-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM822_IF_ParentalRatingSchemeCollection:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_PARENTALRATINGSCHEMECOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM822_IF_Programme:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMME-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		break;
    case SLIM_DOM822_IF_ProgrammeCollection:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_PROGRAMMECOLLECTION-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM1_IF_VideoBroadcast:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_VIDEOBROADCAST-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;;
		*out_mime = SLIM_T("video/broadcast");
		break;
	case SLIM_DOM822_IF_AVComponentArray:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_AVCOMPONENTARRAY-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;
		*out_isCollection = slim_true;
		break;
#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
	case SLIM_DOM822_IF_SearchManager:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_SEARCHMANAGER-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;
		*out_mime = SLIM_T("application/oipfSearchManager");
		break;
	case SLIM_DOM822_IF_MetadataSearch:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_METADATASEARCH-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;
		*out_isCollection = slim_false;
		break;
	case SLIM_DOM822_IF_Query:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_QUERY-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;
		*out_isCollection = slim_false;
		break;
	case SLIM_DOM822_IF_SearchResults:
		*out_classSeqId = SLIM_OBJCLASS_DOM_EXT_OIPF_SEARCHRESULTS-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;
		*out_isCollection = slim_false;
	break;
#endif
	default:
		return slim_false;
	}
	return slim_true;
}

/* Standard implementations of NPP methods */

NPError
hbbtvNPP_Initialize(void)
{
	return NPERR_NO_ERROR;
}

void
hbbtvNPP_Shutdown(void) {}

int32
hbbtvNPP_WriteReady(NPP instance, NPStream* stream)
{
	return 65536;
}

int32
hbbtvNPP_Write(NPP instance, NPStream* stream, int32 offset, int32 len, void* buffer)
{
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	return len;
}

void
hbbtvNPP_StreamAsFile(NPP instance, NPStream* stream, const char* fname)
{
	void *buffer;
	int32 len;
	buffer = APA_LockStream(instance, stream, &len);
	if (len <= 40) {
		SLIM_NSP_DP(("%.*s", len, buffer));
	} else {
		SLIM_NSP_DP(("%.*s ... %.*s", 20, buffer, 20, (slim_char*)buffer + len - 20));
	}
	APA_UnlockStream(instance, stream);
}

NPError
hbbtvNPP_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
#ifdef SLIM_CONFIG_DOM
#ifdef STB_PATCHES_216a
    slim_pix ndc;
#endif /* STB_PATCHES_216a */
	TNDCObjectInfo object;
	
    if (variable == NPPVpluginNF3DirectConnect) {
		slim_memset(&object, 0, sizeof(object));
		object.fMethods = 0;
		object.fMethodList = slim_nil;
		object.fProps = 0;
		object.fPropList = slim_nil;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
#ifdef STB_PATCHES_216a
		err = NPN_RegisterNDCObject(instance, &object, &ndc, slim_nil);
#else /* STB_PATCHES_216a */
		err = APA_RegisterNDCObject(instance, &object);
#endif /* STB_PATCHES_216a */
    } else
#endif
		err = NPERR_GENERIC_ERROR;
	
    return err;
}




