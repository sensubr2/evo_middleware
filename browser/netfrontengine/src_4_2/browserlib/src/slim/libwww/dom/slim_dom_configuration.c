/*
	slim_dom_configuration.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include <slim/hbbtv/oipfpeer.h>
#include "oipf_peerwrapper.h"
#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"

#ifdef SLIM_CONFIG_USE_HBBTV

enum {
	SLIM_OIPFCONFIGURATION_PREFERREDAUDIOLANGUAGE,
	SLIM_OIPFCONFIGURATION_PREFERREDSUBTITLELANGUAGE,
	SLIM_OIPFCONFIGURATION_COUNTRYID
#ifndef STB_PATCHES_ST20
,
#endif /* STB_PATCHES_ST20 */
};

slim_bool
OIPFConfiguration_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM822_IF_Configuration, in_func, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NEW_CONFIGURATION);

	if(!obj) {
		TScriptEngine_SetReturn_void(in_engine);
		return slim_false;
	}

	TScriptEngine_SetReturn_obj(in_engine, obj);
	return slim_true;
}

static void
OIPFConfigurationObj_Creator(TScriptEngine self, TDOMObj in_obj, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason) 
{
	TConfigurationObjectValue* pData = slim_nil;
	TOipfConfigurationObjectValue * parentData = slim_nil;
	slim_handle parentHndl = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDOMObj pparent = slim_nil;

	pparent = (TDOMObj)in_ctor_ctx;

	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)slim_nil);

	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}

	pData = (TConfigurationObjectValue*)slim_memory_zeroalloc(sizeof(TConfigurationObjectValue));
	
	if (!pData) {
		TScriptEngine_SetMemoryError(self);
		return;
	}

	parentHndl = TDOMObj_GetObjectValue(engine_class, pparent);
	parentData = (TOipfConfigurationObjectValue*)slim_handle_lock(parentHndl);
#ifdef STB_PATCHES_218
	pData->ancestorOipfInstanceID = &parentData->fOipfInstanceID;
#else
	pData->ancestorOipfInstanceID = parentData->fOipfInstanceID;
#endif

	/* setting default values for keys */
	pData->fNoTitle = slim_memory_zeroalloc(slim_strlen(SLIM_T("No information")) + 1);
	slim_strcpy(pData->fNoTitle, SLIM_T("No information"));
	pData->fNoSynopsis = slim_memory_zeroalloc(slim_strlen(SLIM_T("No further information available")) + 1);
	slim_strcpy(pData->fNoSynopsis, SLIM_T("No further information available"));
	pData->fBlockedTitle = slim_memory_zeroalloc(slim_strlen(SLIM_T("BLOCKED")) + 1);
	slim_strcpy(pData->fBlockedTitle, SLIM_T("BLOCKED"));
	pData->fBlockedSynopsis = slim_memory_zeroalloc(slim_strlen(SLIM_T("Program blocked by user")) + 1);
	slim_strcpy(pData->fBlockedSynopsis, SLIM_T("Program blocked by user"));
	pData->fManualRecording = slim_memory_zeroalloc(slim_strlen(SLIM_T("Manual Recording")) + 1);
	slim_strcpy(pData->fManualRecording, SLIM_T("Manual Recording"));

	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)pData);
	slim_handle_unlock(parentHndl);
}

static void
OIPFConfigurationObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TConfigurationObjectValue* pData = slim_nil;
	slim_handle hndl = slim_nil;

	hndl = TDOMObj_GetObjectValue(in_engine_class, in_obj);
	pData = (TConfigurationObjectValue*)slim_handle_lock(hndl);
	if (pData) {
		if (pData->fPreferredAudioLanguage) {
			slim_memory_free(pData->fPreferredAudioLanguage);
			pData->fPreferredAudioLanguage = slim_nil;
		}
		if (pData->fPreferredSubtitleLanguage) {
			slim_memory_free(pData->fPreferredSubtitleLanguage);
			pData->fPreferredSubtitleLanguage = slim_nil;
		}
		if (pData->fCountryId) {
			slim_memory_free(pData->fCountryId);
			pData->fCountryId = slim_nil;
		}
		if (pData->fNoTitle) {
			slim_memory_free(pData->fNoTitle);
			pData->fNoTitle = slim_nil;
		}
		if (pData->fNoSynopsis) {
			slim_memory_free(pData->fNoSynopsis);
			pData->fNoSynopsis = slim_nil;
		}
		if (pData->fBlockedTitle) {
			slim_memory_free(pData->fBlockedTitle);
			pData->fBlockedTitle = slim_nil;
		}
		if (pData->fBlockedSynopsis) {
			slim_memory_free(pData->fBlockedSynopsis);
			pData->fBlockedSynopsis = slim_nil;
		}
		if (pData->fManualRecording) {
			slim_memory_free(pData->fManualRecording);
			pData->fManualRecording = slim_nil;
		}
	}
	
	slim_handle_unlock(hndl);
	slim_memory_free(pData);
	pData = slim_nil;
	/* remove it from the list */
    
	TDOMObj_SetObjectValue(in_engine_class, in_obj, (slim_handle)slim_nil);
}

slim_bool
OIPFConfigurationPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TConfigurationObjectValue *pData;
	slim_handle hndl = slim_nil;
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TConfigurationObjectValue*)slim_handle_lock(hndl);
	if (!pData) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}

	switch (in_tokenID)
	{
	case SLIM_TKID_DOM822A_preferredAudioLanguage:
		{
			TDOMString result;
			slim_char *str = pData->fPreferredAudioLanguage;
			if (str) {
				result = DOMString_NewSS(str, slim_strlen(str));
			} else {
				TOIPFLocaleInfo localeInfo;
				localeInfo.fPreferredAudioLanguage = slim_nil;
#ifdef STB_PATCHES_218
				OIPFConfiguration_GetLocaleInfoPeer(slim_nil, pData->ancestorOipfInstanceID, &localeInfo);
#else
				OIPFConfiguration_GetLocaleInfoPeer(slim_nil, &pData->ancestorOipfInstanceID, &localeInfo);
#endif
				if (localeInfo.fPreferredAudioLanguage) {
					slim_char * platformString = TString_Lock(localeInfo.fPreferredAudioLanguage);
					result = DOMString_NewSS(platformString, slim_strlen(platformString));
					TString_Unlock(localeInfo.fPreferredAudioLanguage);
				} else {
					result = DOMString_NewSS(SLIM_T(("")), 0);
				}
			}
			if (!result) {
				TScriptEngine_SetMemoryError(self);
				slim_handle_unlock(hndl);
				return slim_false;
			}
			TDOMValue_SetDOMString(self, out_v, result);
		}
		break;
	case SLIM_TKID_DOM822A_preferredSubtitleLanguage:
		{
			TDOMString result;
			slim_char *str = pData->fPreferredSubtitleLanguage;
			if (str) {
				result = DOMString_NewSS(str, slim_strlen(str));
			} else {
				TOIPFLocaleInfo localeInfo;
				localeInfo.fPreferredSubtitleLanguage = slim_nil;
#ifdef STB_PATCHES_218
				OIPFConfiguration_GetLocaleInfoPeer(slim_nil, pData->ancestorOipfInstanceID, &localeInfo);
#else
				OIPFConfiguration_GetLocaleInfoPeer(slim_nil, &pData->ancestorOipfInstanceID, &localeInfo);
#endif
				if (localeInfo.fPreferredSubtitleLanguage) {
					slim_char * platformString = TString_Lock(localeInfo.fPreferredSubtitleLanguage);
					result = DOMString_NewSS(platformString, slim_strlen(platformString));
					TString_Unlock(localeInfo.fPreferredSubtitleLanguage);
				} else {
					result = DOMString_NewSS(SLIM_T(("")), 0);
				}
			}
			if (!result) {
				TScriptEngine_SetMemoryError(self);
				slim_handle_unlock(hndl);
				return slim_false;
			}
			TDOMValue_SetDOMString(self, out_v, result);
		}
		break;
	case SLIM_TKID_DOM822A_countryId:
		{
			TDOMString result;
			slim_char *str = pData->fCountryId;
			if (str) {
				result = DOMString_NewSS(str, slim_strlen(str));
			} else {
				TOIPFLocaleInfo localeInfo;
				localeInfo.fCountryId = slim_nil;
#ifdef STB_PATCHES_218
				OIPFConfiguration_GetLocaleInfoPeer(slim_nil, pData->ancestorOipfInstanceID, &localeInfo);
#else
				OIPFConfiguration_GetLocaleInfoPeer(slim_nil, &pData->ancestorOipfInstanceID, &localeInfo);
#endif
				if (localeInfo.fCountryId) {
					slim_char * platformString = TString_Lock(localeInfo.fCountryId);
					result = DOMString_NewSS(platformString, slim_strlen(platformString));
					TString_Unlock(localeInfo.fCountryId);
				} else {
					result = DOMString_NewSS(SLIM_T(""), 0);
				}
			}
			if (!result) {
				TScriptEngine_SetMemoryError(self);
				slim_handle_unlock(hndl);
				return slim_false;
			}
			TDOMValue_SetDOMString(self, out_v, result);
			TDOMString_Delete(result);
		}
		break;
	case SLIM_TKID_DOM822A_isPINEntryLocked:
#ifdef STB_PATCHES_218
		TDOMValue_SetBool(out_v, OIPFConfiguration_GetPINEntryLockedPeer(slim_nil, pData->ancestorOipfInstanceID));
#else
		TDOMValue_SetBool(out_v, OIPFConfiguration_GetPINEntryLockedPeer(slim_nil, &pData->ancestorOipfInstanceID));
#endif
		break;
/* Deactivated, because properties are unneeded 
   (see. https://hqwkdev01.tok.access-company.com:8001/svn/HbbTV/Documents/ASG/Function/HBBTV_OIPTV_Function_Specification_v1.0.1.xls)

	case SLIM_OIPFCONFIGURATION_REGIONID:
		break;
	case SLIM_OIPFCONFIGURATION_ISPINENTRYLOCKED:
		break;
	case SLIM_OIPFCONFIGURATION_PVRPOLICY:
		break;
	case SLIM_OIPFCONFIGURATION_PVRSAVEEPISODES:
		break;
	case SLIM_OIPFCONFIGURATION_PVRSAVEDAYS:
		break;
	case SLIM_OIPFCONFIGURATION_PVRSTARTPADDING:
		break;
	case SLIM_OIPFCONFIGURATION_PVRENDPADDING:
		break;
*/	
	default: 
		SLIM_ASSERT(slim_false);
		break;
	}
	slim_handle_unlock(hndl);
	return slim_true;
}

static slim_bool
OIPFConfigurationPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	TConfigurationObjectValue *pData;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	slim_handle hndl = slim_nil;
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TConfigurationObjectValue*)slim_handle_lock(hndl);
	if (!pData) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}

	switch (in_tokenID) {
	case SLIM_OIPFCONFIGURATION_PREFERREDAUDIOLANGUAGE:
		/* HbbTV specifies preferredAudoLanguage as readOnly, therefor we don't need to do anything here */

		/*
		if (!TDOMValue_IsDOMString(in_v)) {
			TScriptEngine_SetMemoryError(self);
			slim_handle_unlock(hndl);
			return slim_false;
		}
		{
			TDOMString dStr;
			slim_char *str;
			dStr = TDOMValue_MakeDOMString(in_v);
			str = TDOMString_Lock(dStr);
			if (pData->fPreferredAudioLanguage) {
				slim_memory_free(pData->fPreferredAudioLanguage);
				pData->fPreferredAudioLanguage = slim_nil;
			}
			pData->fPreferredAudioLanguage = slim_memory_zeroalloc(slim_strlen(str) + 1);
			slim_strcpy(pData->fPreferredAudioLanguage, str);
			TDOMString_Unlock(dStr);
		}
		*/
		break;
	case SLIM_OIPFCONFIGURATION_PREFERREDSUBTITLELANGUAGE:
		/* HbbTV specifies preferredSubtitleLanguage as readOnly, therefor we don't need to do anything here */

		/*
		if (!TDOMValue_IsDOMString(in_v)) {
			TScriptEngine_SetMemoryError(self);
			slim_handle_unlock(hndl);
			return slim_false;
		}
		{
			TDOMString dStr;
			slim_char *str;
			dStr = TDOMValue_MakeDOMString(in_v);
			str = TDOMString_Lock(dStr);
			if (pData->fPreferredSubtitleLanguage) {
				slim_memory_free(pData->fPreferredSubtitleLanguage);
				pData->fPreferredSubtitleLanguage = slim_nil;
			}
			pData->fPreferredSubtitleLanguage = slim_memory_zeroalloc(slim_strlen(str) + 1);
			slim_strcpy(pData->fPreferredSubtitleLanguage, str);
			TDOMString_Unlock(dStr);
		}
		*/
		break;
	case SLIM_OIPFCONFIGURATION_COUNTRYID:
		/* HbbTV specifies countryId as readOnly, therefor we don't need to do anything here */

		/*
		if (!TDOMValue_IsDOMString(in_v)) {
			TScriptEngine_SetMemoryError(self);
			slim_handle_unlock(hndl);
			return slim_false;
		}
		{
			TDOMString dStr;
			slim_char *str;
			dStr = TDOMValue_MakeDOMString(in_v);
			str = TDOMString_Lock(dStr);
			if (pData->fCountryId) {
				slim_memory_free(pData->fCountryId);
				pData->fCountryId = slim_nil;
			}
			pData->fCountryId = slim_memory_zeroalloc(slim_strlen(str) + 1);
			slim_strcpy(pData->fCountryId, str);
			TDOMString_Unlock(dStr);
		}
		*/
		break;
/* Deactivated, because properties are unneeded 
   (see. https://hqwkdev01.tok.access-company.com:8001/svn/HbbTV/Documents/ASG/Function/HBBTV_OIPTV_Function_Specification_v1.0.1.xls)

	case SLIM_OIPFCONFIGURATION_REGIONID:
		break;
	case SLIM_OIPFCONFIGURATION_ISPINENTRYLOCKED:
		break;
	case SLIM_OIPFCONFIGURATION_PVRPOLICY:
		break;
	case SLIM_OIPFCONFIGURATION_PVRSAVEEPISODES:
		break;
	case SLIM_OIPFCONFIGURATION_PVRSAVEDAYS:
		break;
	case SLIM_OIPFCONFIGURATION_PVRSTARTPADDING:
		break;
	case SLIM_OIPFCONFIGURATION_PVRENDPADDING:
		break;
*/
	default: 
		SLIM_ASSERT(slim_false);
		break;
	}
	TDOMObj_SetObjectValue(engine_class, in_obj, (slim_handle)pData);

	slim_handle_unlock(hndl);
	return slim_true;
}

static void
DOMBind_OIPFConfigurationClass_Init(TDOMObjClass *in_class)
{
}

void
OIPFConfigurationPrototype_setParentalControlPIN(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFConfigurationPrototype_setParentalControlPINEnable(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFConfigurationPrototype_getParentalControlPINEnable(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFConfigurationPrototype_unlockWithParentalControlPIN(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_char *paramPcPin = slim_nil;
	TDOMObj paramTarget = slim_nil;
	slim_int paramDuration = 0;
	slim_int result = -1;
	TConfigurationObjectValue * pData;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_handle hndl = slim_nil;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 3)) {
		return;
	}

	if (!TDOMUtil_processDOMArg_String(in_engine, in_argv, slim_true, 0, &paramPcPin)) {
		return;
	}
	if (!paramPcPin) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	if (!TDOMUtil_processDOMArg_DOMObj(in_engine, in_argv, slim_true, 1, &paramTarget)) {
		return;
	}
	if (!paramTarget) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 2, &paramDuration)) {
		return;
	}
	if (!paramDuration) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TConfigurationObjectValue*)slim_handle_lock(hndl);

	/* result = OIPFConfiguration_UnlockWithParentalControlPINPeerWrapper(slim_nil, &pData->ancestorInstanceId, paramTarget, paramPcPin, paramDuration); */
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_long(in_engine, result);
}

void
OIPFConfigurationPrototype_verifyParentalControlPIN(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

void
OIPFConfigurationPrototype_setBlockUnrated(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_char* pcPin;
	TDOMString DSpcPin = slim_nil;
	slim_bool block;

	/* TODO: implementation 
	* HbbTV spec Annex A.1 for "The Configuration Class" marks setBlockUnrated as optional, currently not implemented 
	*/

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 2)) {
		return;
	}

	if (!TDOMUtil_processDOMArg_DOMString(in_engine, in_argv, slim_true, 0, &DSpcPin)) {
		return;
	}
	pcPin = TDOMString_Lock(DSpcPin);
	TDOMString_Unlock(DSpcPin);

	if (!TDOMUtil_processDOMArg_Bool(in_engine, in_argv, slim_true, 1, &block)) {
		return;
	}

	TScriptEngine_SetReturn_long(in_engine, -1);
}

void
OIPFConfigurationPrototype_getBlockUnrated(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

	if ( 0 == TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0))
	{
		slim_bool bBlock = slim_false;
		TConfigurationObjectValue * pData;
		slim_handle hndl = slim_nil;

		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		pData = (TConfigurationObjectValue*)slim_handle_lock(hndl);

#ifdef STB_PATCHES_218
		bBlock = OIPFConfiguration_GetBlockUnratedPeerWrapper(slim_nil, pData->ancestorOipfInstanceID);
#else
		bBlock = OIPFConfiguration_GetBlockUnratedPeerWrapper(slim_nil, &pData->ancestorOipfInstanceID);
#endif

		slim_handle_unlock(hndl);
		TScriptEngine_SetReturn_boolean(in_engine, bBlock);
	}

}

void
OIPFConfigurationPrototype_getText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_char *paramKey = slim_nil;
	TDOMString result = slim_nil;
	TConfigurationObjectValue *pData;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_handle hndl = slim_nil;
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return;
	}
	
	if (!TDOMUtil_processDOMArg_String(in_engine, in_argv, slim_true, 0, &paramKey)) {
		return;
	}
	if (!paramKey) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TConfigurationObjectValue*)slim_handle_lock(hndl);
	if (!pData) {
		TScriptEngine_SetMemoryError(in_engine);
		slim_handle_unlock(hndl);
		return;
	}

	if (0 == slim_strcmp(paramKey, SLIM_T(("no_title")))) {
		result = DOMString_NewSS(pData->fNoTitle, slim_strlen(pData->fNoTitle));
	} else if (0 == slim_strcmp(paramKey, SLIM_T(("no_synopsis")))) {
		result = DOMString_NewSS(pData->fNoSynopsis, slim_strlen(pData->fNoSynopsis));
	} else if (0 == slim_strcmp(paramKey, SLIM_T(("blocked_title")))) {
		result = DOMString_NewSS(pData->fBlockedTitle, slim_strlen(pData->fBlockedTitle));
	} else if (0 == slim_strcmp(paramKey, SLIM_T(("blocked_synopsis")))) {
		result = DOMString_NewSS(pData->fBlockedSynopsis, slim_strlen(pData->fBlockedSynopsis));
	} else if (0 == slim_strcmp(paramKey, SLIM_T(("manual_recording")))) {
		result = DOMString_NewSS(pData->fManualRecording, slim_strlen(pData->fManualRecording));
	}
	slim_handle_unlock(hndl);

	if (!result) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	TScriptEngine_SetReturn_DOMString(in_engine, result);
}

void
OIPFConfigurationPrototype_setText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_char *paramKey = slim_nil;
	slim_char *paramValue = slim_nil;
	slim_int result = -1;
	TConfigurationObjectValue *pData;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_handle hndl = slim_nil;
	
	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 2)) {
		return;
	}
	
	if (!TDOMUtil_processDOMArg_String(in_engine, in_argv, slim_true, 0, &paramKey)) {
		return;
	}
	if (!paramKey) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	if (!TDOMUtil_processDOMArg_String(in_engine, in_argv, slim_true, 1, &paramValue)) {
		return;
	}
	if (!paramValue) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}
	
	hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
	pData = (TConfigurationObjectValue*)slim_handle_lock(hndl);
	if (!pData) {
		TScriptEngine_SetMemoryError(in_engine);
		slim_handle_unlock(hndl);
		return;
	}
	
	if (0 == slim_strcmp(paramKey, SLIM_T(("no_title")))) {
		if (pData->fNoTitle) {
			slim_memory_free(pData->fNoTitle);
			pData->fNoTitle = slim_nil;
		}
		pData->fNoTitle = slim_memory_zeroalloc(slim_strlen(paramValue) + 1);
		slim_strcpy(pData->fNoTitle, paramValue);
	} else if (0 == slim_strcmp(paramKey, SLIM_T(("no_synopsis")))) {
		if (pData->fNoSynopsis) {
			slim_memory_free(pData->fNoSynopsis);
			pData->fNoSynopsis = slim_nil;
		}
		pData->fNoSynopsis = slim_memory_zeroalloc(slim_strlen(paramValue) + 1);
		slim_strcpy(pData->fNoSynopsis, paramValue);
	} else if (0 == slim_strcmp(paramKey, SLIM_T(("blocked_title")))) {
		if (pData->fBlockedTitle) {
			slim_memory_free(pData->fBlockedTitle);
			pData->fBlockedTitle = slim_nil;
		}
		pData->fBlockedTitle = slim_memory_zeroalloc(slim_strlen(paramValue) + 1);
		slim_strcpy(pData->fBlockedTitle, paramValue);
	} else if (0 == slim_strcmp(paramKey, SLIM_T(("blocked_synopsis")))) {
		if (pData->fBlockedSynopsis) {
			slim_memory_free(pData->fBlockedSynopsis);
			pData->fBlockedSynopsis = slim_nil;
		}
		pData->fBlockedSynopsis = slim_memory_zeroalloc(slim_strlen(paramValue) + 1);
		slim_strcpy(pData->fBlockedSynopsis, paramValue);
	} else if (0 == slim_strcmp(paramKey, SLIM_T(("manual_recording")))) {
		if (pData->fManualRecording) {
			slim_memory_free(pData->fManualRecording);
			pData->fManualRecording = slim_nil;
		}
		pData->fManualRecording = slim_memory_zeroalloc(slim_strlen(paramValue) + 1);
		slim_strcpy(pData->fManualRecording, paramValue);
	}
	
	slim_handle_unlock(hndl);
	TScriptEngine_SetReturn_void(in_engine);
}

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFConfigurationClass = 
{
	SLIM_DOM822_IF_Configuration,
	SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATION, /* fClassID */
	SLIM_T("Configuration"), /* fClassName */
	13, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFConfigurationClass_Init, /* fInitializer */
	slim_nil, /* fMethods */
	0, /* fMethodsCount */
	slim_nil, /* fAttributes */
	0, /* fAttributesCount */
	OIPFConfigurationPrototype_Get, /* fAttributesGetter */
	OIPFConfigurationPrototype_Set, /* fAttributesSetter */
	OIPFConfiguration_New, /* fConstructor */
	OIPFConfigurationObj_Finalize, /* fDestructor */
	OIPFConfigurationObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
