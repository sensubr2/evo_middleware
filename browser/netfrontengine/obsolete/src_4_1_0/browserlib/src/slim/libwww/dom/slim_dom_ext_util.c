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
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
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
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_ToInt32(&v, TScriptEngine_GetContext(in_engine));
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
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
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
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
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
TDOMUtil_processDOMArg_TString(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, TString *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsDOMString(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
/*MARCIN		*out_result = TDOMValueString_ToTString(&v);*/
		if (*out_result == slim_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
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
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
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
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_GetObj(&v);
	}
	return slim_true;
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
	TRect plugin_r, view_r;

	if (out_rect == slim_nil) {
		return slim_false;
	}

	if (!APA_GetWindowRect(instance, &plugin_r)) {
		return slim_false;
	}
	APA_GetViewportRect(instance, &view_r);

	TRect_SetRect(out_rect, &plugin_r);
	TRect_Offset(out_rect, -view_r.fX, -view_r.fY);

	return slim_true;
}

slim_bool
DOMExtUtil_IsObjectHbbtvObject(TScriptEngine in_engine, TDOMObj in_obj) 
{
    TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
    slim_int iftype = TDOMObj_GetInterface(engine_class, in_obj);

    switch (iftype) {
    case SLIM_DOM1_IF_ApplicationManager:
    case SLIM_DOM1_IF_ConfigurationPlugin:
    case SLIM_DOM1_IF_Capabilities:
    case SLIM_DOM1_IF_DownloadTrigger:
    case SLIM_DOM1_IF_DownloadManager:
    case SLIM_DOM1_IF_DrmAgent:
    case SLIM_DOM1_IF_ParentalControlManager:
    case SLIM_DOM1_IF_AVControl:
    case SLIM_DOM1_IF_VideoBroadcast:
        return slim_true;

    default:
        ;; /* Do nothing */
    }

    return slim_false;
}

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
		*out_classSeqId = 2;
		*out_mime = SLIM_T("application/oipfApplicationManager");
		break;
    case SLIM_DOM822_IF_ApplicationPrivateData:
		*out_classSeqId = 3;
		break;
    case SLIM_DOM822_IF_AVComponent:
		*out_classSeqId = 4;
		break;
    case SLIM_DOM1_IF_AVControl:
		*out_classSeqId = 5;
		*out_mime = SLIM_T("video/mpeg");
		break;
    case SLIM_DOM1_IF_Capabilities:
		*out_classSeqId = 6;
		*out_mime = SLIM_T("application/oipfCapabilities");
		break;
    case SLIM_DOM822_IF_Channel:
		*out_classSeqId = 7;
		break;
    case SLIM_DOM822_IF_ChannelConfig:
		*out_classSeqId = 8;
		break;
    case SLIM_DOM822_IF_ChannelList:
		*out_classSeqId = 9;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM822_IF_Configuration:
		*out_classSeqId = 10;
		break;
    case SLIM_DOM1_IF_ConfigurationPlugin:
		*out_classSeqId = 11;
		*out_mime = SLIM_T("application/oipfConfiguration");
		break;
    case SLIM_DOM822_IF_DiscInfo:
		*out_classSeqId = 12;
		break;
    case SLIM_DOM822_IF_Download:
		*out_classSeqId = 13;
		break;
    case SLIM_DOM822_IF_DownloadCollection:
		*out_classSeqId = 14;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM1_IF_DownloadManager:
		*out_classSeqId = 15;
		*out_mime = SLIM_T("application/oipfDownloadManager");
		break;
    case SLIM_DOM1_IF_DownloadTrigger:
		*out_classSeqId = 16;
		*out_mime = SLIM_T("application/oipfDownloadTrigger");
		break;
    case SLIM_DOM1_IF_DrmAgent:
		*out_classSeqId = 17;
		*out_mime = SLIM_T("application/oipfDRMAgent");
		break;
    case SLIM_DOM822_IF_DRMControlInformation:
		*out_classSeqId = 19;
		break;
    case SLIM_DOM822_IF_DRMControlInformationCollection:
		*out_classSeqId = 18;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM822_IF_Keyset:
    case SLIM_DOM822_IF_KeySet:
		*out_classSeqId = 21;
		break;
    case SLIM_DOM1_IF_ParentalControlManager:
		*out_classSeqId = 23;
		*out_mime = SLIM_T("application/oipfParentalControlManager");
		break;
    case SLIM_DOM822_IF_ParentalRating:
		*out_classSeqId = 24;
		break;
    case SLIM_DOM822_IF_ParentalRatingCollection:
		*out_classSeqId = 25;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM822_IF_ParentalRatingScheme:
		*out_classSeqId = 26;
		break;
    case SLIM_DOM822_IF_ParentalRatingSchemeCollection:
		*out_classSeqId = 27;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM822_IF_Programme:
		*out_classSeqId = 28;
		break;
    case SLIM_DOM822_IF_ProgrammeCollection:
		*out_classSeqId = 29;
		*out_isCollection = slim_true;
		break;
    case SLIM_DOM1_IF_VideoBroadcast:
		*out_classSeqId = 30;
		*out_mime = SLIM_T("video/broadcast");
		break;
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
	TNDCObjectInfo object;
	
    if (variable == NPPVpluginNF3DirectConnect) {
		slim_memset(&object, 0, sizeof(object));
		object.fMethods = 0;
		object.fMethodList = slim_nil;
		object.fProps = 0;
		object.fPropList = slim_nil;
		object.fUserData = (slim_opaque)SLIM_T("object userdata");
		err = APA_RegisterNDCObject(instance, &object);
    } else
#endif
		err = NPERR_GENERIC_ERROR;
	
    return err;
}




