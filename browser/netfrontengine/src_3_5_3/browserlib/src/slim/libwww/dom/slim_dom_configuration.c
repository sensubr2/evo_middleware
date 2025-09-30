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

#ifdef SLIM_CONFIG_USE_HBBTV

#include <slim/hbbtv/oipfpeer.h>
#include "slim_dom_ext_framework.h"
#include "slim_dom_ext_private.h"



enum {
	SLIM_OIPFCONFIGURATION_PREFERREDAUDIOLANGUAGE,
	SLIM_OIPFCONFIGURATION_PREFERREDSUBTITLELANGUAGE,
	SLIM_OIPFCONFIGURATION_COUNTRYID,
	SLIM_OIPFCONFIGURATION_REGIONID,
	SLIM_OIPFCONFIGURATION_ISPINENTRYLOCKED,
	SLIM_OIPFCONFIGURATION_PVRPOLICY,
	SLIM_OIPFCONFIGURATION_PVRSAVEEPISODES,
	SLIM_OIPFCONFIGURATION_PVRSAVEDAYS,
	SLIM_OIPFCONFIGURATION_PVRSTARTPADDING,
	SLIM_OIPFCONFIGURATION_PVRENDPADDING
};

static slim_bool
OIPFConfiguration_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) {
	
	/*
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(in_engine, in_obj, out_instanceID)) {
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
		return slim_false;
	}
	*/
	out_instanceID = slim_nil;
	
	return slim_true;
	
}

slim_bool
OIPFConfiguration_New(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TDOMObj obj;
	obj = DOMExt_NewInstance(in_engine, SLIM_DOM_EXT_CONFIGURATION_SEQID, in_func, in_argv,slim_nil,slim_nil,SLIM_DOMEXT_CREATIONREASON_NONE);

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
	TDOMValue value;
	TConfigurationPData* pData = slim_nil;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TOIPFInstanceID instanceId;
	TDOMObj pparent = slim_nil;

	pparent = (TDOMObj)in_ctor_ctx;

	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
	
	if (SLIM_DOMEXT_CREATIONREASON_NEW == in_reason) {
		return;
	}

	/* pparent is oipfConfiguration */
	if (SLIM_E_OK != TDOMExt_GetOIPFInstanceID(self, pparent, &instanceId)) {
		return;
	}

	pData = (TConfigurationPData*)slim_memory_zeroalloc(sizeof(TConfigurationPData));
	
	if (!pData) {
		TScriptEngine_SetMemoryError(self);
		return;
	}
	pData->oipfInstanceID = instanceId;
	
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

	TDOMValue_SetUserData(&value, (slim_opaque)pData);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);	
}

static void
OIPFConfigurationObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMValue value;
	TConfigurationPData* pData = slim_nil;
	TDOMObj_DOMValue(in_engine_class, in_obj, &value);
	pData = (TConfigurationPData*)TDOMValue_UserData(&value);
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
	
	slim_memory_free(pData);
	pData = slim_nil;
	/* remove it from the list */
    
	TDOMValue_SetUserData(&value, (slim_opaque)0);
	TDOMObj_SetDOMValue(in_engine_class, in_obj, &value);	
}

static slim_bool
OIPFConfigurationPrototype_Get(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *out_v)
{
	TDOMValue value;
	slim_opaque v;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TConfigurationPData *pData;
	TOIPFInstanceID instanceId;
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	v = TDOMValue_UserData(&value);
	pData = (TConfigurationPData*)v;
	if (!pData) {
		TScriptEngine_SetMemoryError(self);
		return slim_false;
	}

	instanceId = pData->oipfInstanceID;

	switch (in_tokenID)
	{
	case SLIM_OIPFCONFIGURATION_PREFERREDAUDIOLANGUAGE:
		{
			TDOMString result;
			slim_char *str = pData->fPreferredAudioLanguage;
			if (str) {
				result = DOMString_NewSS(str, slim_strlen(str));
			} else {
				TOIPFLocaleInfo localeInfo;
				localeInfo.fPreferredAudioLanguage = slim_nil;
				OIPFConfiguration_GetLocaleInfoPeer(slim_nil, &instanceId, &localeInfo);
				if (localeInfo.fPreferredAudioLanguage) {
					slim_char * platformString = TString_Lock(localeInfo.fPreferredAudioLanguage);
					result = DOMString_NewSS(platformString, slim_strlen(platformString));
					TString_Unlock(localeInfo.fPreferredAudioLanguage);
				} else {
					result = DOMString_NewSS(SLIM_T(("de_DE")), 5);
				}
			}
			if (!result) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetDOMString(out_v, result);
		}
		break;
	case SLIM_OIPFCONFIGURATION_PREFERREDSUBTITLELANGUAGE:
		{
			TDOMString result;
			slim_char *str = pData->fPreferredSubtitleLanguage;
			if (str) {
				result = DOMString_NewSS(str, slim_strlen(str));
			} else {
				TOIPFLocaleInfo localeInfo;
				localeInfo.fPreferredSubtitleLanguage = slim_nil;
				OIPFConfiguration_GetLocaleInfoPeer(slim_nil, &instanceId, &localeInfo);
				if (localeInfo.fPreferredSubtitleLanguage) {
					slim_char * platformString = TString_Lock(localeInfo.fPreferredSubtitleLanguage);
					result = DOMString_NewSS(platformString, slim_strlen(platformString));
					TString_Unlock(localeInfo.fPreferredSubtitleLanguage);
				} else {
					result = DOMString_NewSS(SLIM_T(("de_DE")), 5);
				}
			}
			if (!result) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetDOMString(out_v, result);
		}
		break;
	case SLIM_OIPFCONFIGURATION_COUNTRYID:
		{
			TDOMString result;
			slim_char *str = pData->fCountryId;
			if (str) {
				result = DOMString_NewSS(str, slim_strlen(str));
			} else {
				TOIPFLocaleInfo localeInfo;
				localeInfo.fCountryId = slim_nil;
				OIPFConfiguration_GetLocaleInfoPeer(slim_nil, &instanceId, &localeInfo);
				if (localeInfo.fCountryId) {
					slim_char * platformString = TString_Lock(localeInfo.fCountryId);
					result = DOMString_NewSS(platformString, slim_strlen(platformString));
					TString_Unlock(localeInfo.fCountryId);
				} else {
					result = DOMString_NewSS(SLIM_T("DEU"), 3);
				}
			}
			if (!result) {
				TScriptEngine_SetMemoryError(self);
				return slim_false;
			}
			TDOMValue_SetDOMString(out_v, result);
		}
		break;
	case SLIM_OIPFCONFIGURATION_ISPINENTRYLOCKED:
		TDOMValue_SetBool(out_v, OIPFConfiguration_GetPINEntryLockedPeer(slim_nil, &instanceId));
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
	return slim_true;
}

static slim_bool
OIPFConfigurationPrototype_Set(TScriptEngine self, TDOMObj in_obj, slim_int in_tokenID, TDOMValue *in_v)
{
	TDOMValue value;
	slim_opaque v;
	TConfigurationPData *pData;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	v = TDOMValue_UserData(&value);
	pData = (TConfigurationPData*)v;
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
			return slim_false;
		}
		{
			TDOMString dStr;
			slim_char *str;
			dStr = TDOMValue_GetDOMString(in_v);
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
			return slim_false;
		}
		{
			TDOMString dStr;
			slim_char *str;
			dStr = TDOMValue_GetDOMString(in_v);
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
			return slim_false;
		}
		{
			TDOMString dStr;
			slim_char *str;
			dStr = TDOMValue_GetDOMString(in_v);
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
	TDOMValue_SetUserData(&value, (slim_opaque)pData);
	TDOMObj_SetDOMValue(engine_class, in_obj, &value);

	return slim_true;
}

static void
DOMBind_OIPFConfigurationClass_Init(TDOMObjClass *in_class)
{
}

static void
OIPFConfigurationPrototype_setParentalControlPIN(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFConfigurationPrototype_setParentalControlPINEnable(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFConfigurationPrototype_getParentalControlPINEnable(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

static void
OIPFConfigurationPrototype_unlockWithParentalControlPIN(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_char *paramPcPin = slim_nil;
	TDOMObj paramTarget = slim_nil;
	slim_int paramDuration = 0;
	slim_int result = -1;
	TOIPFInstanceID instanceID;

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

	if (!OIPFConfiguration_GetOIPFInstanceID(in_engine, in_obj, &instanceID)) {
		return;
	}

	/* result = OIPFConfiguration_UnlockWithParentalControlPINPeer(slim_nil, &instanceID, paramTarget, paramPcPin, paramDuration); */
	TScriptEngine_SetReturn_long(in_engine, result);
}

static void
OIPFConfigurationPrototype_verifyParentalControlPIN(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	TScriptEngine_SetReturn_void(in_engine);
}

static void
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

static void
OIPFConfigurationPrototype_getBlockUnrated(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	if ( 0 == TDOMUtil_checkDOMArgCount(in_engine, in_argv, 0))
	{
			slim_bool               bBlock = slim_false;
			TOIPFInstanceID   instanceID;

		if (SLIM_E_OK == TDOMExt_GetOIPFInstanceID(in_engine,in_obj,&instanceID))
		{
			bBlock = OIPFConfiguration_GetBlockUnratedPeer(slim_nil,&instanceID);
			TScriptEngine_SetReturn_boolean(in_engine, bBlock);
		}
		else
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_VALIDATION_ERR);
	}

}

static void
OIPFConfigurationPrototype_getText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_char *paramKey = slim_nil;
	TDOMString result = slim_nil;
	TConfigurationPData *pData;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue value;
	slim_opaque v;
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	v = TDOMValue_UserData(&value);
	pData = (TConfigurationPData*)v;
	if (!pData) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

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

	if (!result) {
		TScriptEngine_SetReturn_void(in_engine);
		return;
	}
	TScriptEngine_SetReturn_DOMString(in_engine, result);
}

static void
OIPFConfigurationPrototype_setText(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv)
{
	slim_char *paramKey = slim_nil;
	slim_char *paramValue = slim_nil;
	slim_int result = -1;
	TOIPFInstanceID instanceID;
	
	TConfigurationPData *pData;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue value;
	slim_opaque v;
	
	TDOMObj_DOMValue(engine_class, in_obj, &value);
	v = TDOMValue_UserData(&value);
	pData = (TConfigurationPData*)v;
	if (!pData) {
		TScriptEngine_SetMemoryError(in_engine);
		return;
	}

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
	
	if (!OIPFConfiguration_GetOIPFInstanceID(in_engine, in_obj, &instanceID)) {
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
	
	TScriptEngine_SetReturn_void(in_engine);
}

SLIM_ROM TDOMExtMethod cDOMExtOIPFConfigurationMethods[] = {
	/* Integer setParentalControlPIN( String oldPcPIN, String newPcPIN ) */
	{ SLIM_T("setParentalControlPIN"), 21, OIPFConfigurationPrototype_setParentalControlPIN, 0 },
	/* Integer setParentalControlPINEnable( String pcPIN, Boolean enable ) */
	{ SLIM_T("setParentalControlPINEnable"), 27, OIPFConfigurationPrototype_setParentalControlPINEnable, 0 },
	/* Boolean getParentalControlPINEnable() */
	{ SLIM_T("getParentalControlPINEnable"), 27, OIPFConfigurationPrototype_getParentalControlPINEnable, 0 },
	/* Integer unlockWithParentalControlPIN( String pcPIN, Object target, Integer duration ) */
	{ SLIM_T("unlockWithParentalControlPIN"), 28, OIPFConfigurationPrototype_unlockWithParentalControlPIN, 0 },
	/* Integer verifyParentalControlPIN( String pcPIN ) */
	{ SLIM_T("verifyParentalControlPIN"), 24, OIPFConfigurationPrototype_verifyParentalControlPIN, 0 },
	/* Integer setBlockUnrated( String pcPIN, Boolean block ) */
	{ SLIM_T("setBlockUnrated"), 15, OIPFConfigurationPrototype_setBlockUnrated, 0 },
	/* Boolean getBlockUnrated() */
	{ SLIM_T("getBlockUnrated"), 15, OIPFConfigurationPrototype_getBlockUnrated, 0 },
	/* String getText( String key ) */
	{ SLIM_T("getText"), 7, OIPFConfigurationPrototype_getText, 0 },
	/* void setText( String key, String value ) */
	{ SLIM_T("setText"), 7, OIPFConfigurationPrototype_setText, 0 }
};

SLIM_ROM TDOMExtAttribute cDOMExtOIPFConfigurationAttributes[] = {
	/* String preferredAudioLanguage */
	{ SLIM_OIPFCONFIGURATION_PREFERREDAUDIOLANGUAGE, SLIM_T("preferredAudioLanguage"), 22,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_STRING, 0},
	/* String preferredSubtitleLanguage */
	{ SLIM_OIPFCONFIGURATION_PREFERREDSUBTITLELANGUAGE, SLIM_T("preferredSubtitleLanguage"), 25,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_STRING, 0},
	/* String countryId */
	{ SLIM_OIPFCONFIGURATION_COUNTRYID, SLIM_T("countryId"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_STRING, 0},
	  /* readonly Boolean isPINEntryLocked */
	{ SLIM_OIPFCONFIGURATION_ISPINENTRYLOCKED, SLIM_T("isPINEntryLocked"), 16,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},
#if 0
/* Deactivated, because properties are unneeded 
   (see. https://hqwkdev01.tok.access-company.com:8001/svn/HbbTV/Documents/ASG/Function/HBBTV_OIPTV_Function_Specification_v1.0.1.xls)
 */

	/* Integer regionId */
	{ SLIM_OIPFCONFIGURATION_REGIONID, SLIM_T("regionId"), 8,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},
	/* readonly Boolean isPINEntryLocked */
	{ SLIM_OIPFCONFIGURATION_ISPINENTRYLOCKED, SLIM_T("isPINEntryLocked"), 16,
	  SLIM_DOMEXT_ATTR_FLAG_READONLY, JS_PRM_INT, 0},
	/* Integer pvrPolicy */
	{ SLIM_OIPFCONFIGURATION_PVRPOLICY, SLIM_T("pvrPolicy"), 9,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},
	/* Integer pvrSaveEpisodes */
	{ SLIM_OIPFCONFIGURATION_PVRSAVEEPISODES, SLIM_T("pvrSaveEpisodes"), 15,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},
	/* Integer pvrSaveDays */
	{ SLIM_OIPFCONFIGURATION_PVRSAVEDAYS, SLIM_T("pvrSaveDays"), 11,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},
	/* Integer pvrStartPadding */
	{ SLIM_OIPFCONFIGURATION_PVRSTARTPADDING, SLIM_T("pvrStartPadding"), 15,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0},
	/* Integer pvrEndPadding */
	{ SLIM_OIPFCONFIGURATION_PVRENDPADDING, SLIM_T("pvrEndPadding"), 13,
	  SLIM_DOMEXT_ATTR_FLAG_NONE, JS_PRM_INT, 0}
#endif
};

SLIM_ROM TDOMExtClassEntry cDOMExtOIPFConfigurationClass = 
{
	SLIM_OBJCLASS_DOM_EXT_OIPF_CONFIGURATION, /* fClassID */
	SLIM_T("Configuration"), /* fClassName */
	13, /* fClassNameLen */
	0, /* fClassType */
	{0}, /* fMIMETypeList */
	slim_nil, /* fPluginRegistrar */
	DOMBind_OIPFConfigurationClass_Init, /* fInitializer */
	cDOMExtOIPFConfigurationMethods, /* fMethods */
	sizeof(cDOMExtOIPFConfigurationMethods)/sizeof(TDOMExtMethod), /* fMethodsCount */
	cDOMExtOIPFConfigurationAttributes, /* fAttributes */
	sizeof(cDOMExtOIPFConfigurationAttributes)/sizeof(TDOMExtAttribute), /* fAttributesCount */
	OIPFConfigurationPrototype_Get, /* fAttributesGetter */
	OIPFConfigurationPrototype_Set, /* fAttributesSetter */
	OIPFConfiguration_New, /* fConstructor */
	OIPFConfigurationObj_Finalize, /* fDestructor */
	OIPFConfigurationObj_Creator, /* fCreator */
	slim_nil, /* fArrayNotation */
	slim_nil /* fProtoInstanceForIndex */
};

#endif /* SLIM_CONFIG_USE_HBBTV */
