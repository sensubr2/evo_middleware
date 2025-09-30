/*
	slim_dom_ext_framework.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#include "slim_dom_ext_framework.h"
#include <libwww/dom/private/oipf_application_manager_private.h>

#ifdef SLIM_CONFIG_USE_HBBTV

extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationCollectionClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationManagerClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationPrivateDataClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVComponentClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVControlClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFCapabilitiesClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFChannelClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFChannelListClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFChannelConfigClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFConfigurationClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFConfigurationPluginClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDiscInfoClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadCollectionClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadManagerClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDownloadTriggerClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDRMAgentClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDrmControlInfoCollectionClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFDrmControlInformationClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFKeyEventClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFKeySetClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFObjectFactoryClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalControlManagerClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingCollectionClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingSchemeClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFParentalRatingSchemeCollectionClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFProgrammeClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFProgrammeCollectionClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFVideoBroadcastClass;

/* PLEASE NOTE:
 * Position of elements in cDOMExtClasses are used in
 * TDOMUtil_GetClassSeqIDAndMimeTypeAndCollectionFromInterfaceID [slim_dom_ext_util.c]
 *
 * If order or amount of entries here is being changed, that must be 
 * done in slim_dom_ext_util.c as well.
 */
SLIM_ROM TDOMExtClassEntry* cDOMExtClasses[SLIM_CONFIG_DOM_EXT_CLASS_COUNT] = 
{
	&cDOMExtOIPFApplicationClass,
	&cDOMExtOIPFApplicationCollectionClass,
	&cDOMExtOIPFApplicationManagerClass,
	&cDOMExtOIPFApplicationPrivateDataClass,
	&cDOMExtOIPFAVComponentClass,
	&cDOMExtOIPFAVControlClass,
	&cDOMExtOIPFCapabilitiesClass,
	&cDOMExtOIPFChannelClass,
	&cDOMExtOIPFChannelConfigClass,
	&cDOMExtOIPFChannelListClass,
	&cDOMExtOIPFConfigurationClass,
	&cDOMExtOIPFConfigurationPluginClass,
	&cDOMExtOIPFDiscInfoClass,
	&cDOMExtOIPFDownloadClass,
	&cDOMExtOIPFDownloadCollectionClass,
	&cDOMExtOIPFDownloadManagerClass,
	&cDOMExtOIPFDownloadTriggerClass,
	&cDOMExtOIPFDRMAgentClass,
	&cDOMExtOIPFDrmControlInfoCollectionClass,
	&cDOMExtOIPFDrmControlInformationClass,
	&cDOMExtOIPFKeyEventClass,
	&cDOMExtOIPFKeySetClass,
	&cDOMExtOIPFObjectFactoryClass,
	&cDOMExtOIPFParentalControlManagerClass,
	&cDOMExtOIPFParentalRatingClass,
	&cDOMExtOIPFParentalRatingCollectionClass,
	&cDOMExtOIPFParentalRatingSchemeClass,
	&cDOMExtOIPFParentalRatingSchemeCollectionClass,
	&cDOMExtOIPFProgrammeClass,
	&cDOMExtOIPFProgrammeCollectionClass,
	&cDOMExtOIPFVideoBroadcastClass,
};

static slim_int
TDOMExt_IsPluginFromDomObjInstantiated(TScriptEngine in_engine, TDOMObj in_obj);

static slim_char *
TDOMExt_DefaultObj_NameProc(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMObjClass *obj_class;
	
	obj_class = TDOMObj_Class(in_engine_class, in_obj);
	if ((obj_class->fID < SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION) || (obj_class->fID >= SLIM_OBJCLASS_DOM_EXT_enums))
		return SLIM_T("Unknown"); /* TODO: these 2 lines could be removed after testing */
	return cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fClassName;	
}

static slim_bool
TDOMExt_HasAttribute(slim_int in_classID, slim_char *in_str, slim_int in_len)
{
	slim_int i, attrcount;
	if (cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributesCount == 0)
		return slim_false;
	attrcount = cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributesCount;
	
	for(i=0;i<attrcount;i++)
	{
		if (slim_ss_streq_ss(in_str, in_len, 
			cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fName, 
			cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fLen))
		{
			if (cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fFlag == SLIM_DOMEXT_ATTR_FLAG_DELAY)
				return slim_false;
			return slim_true;
		}
	}
	return slim_false;
}

static slim_int
TDOMExt_FindAttribute(slim_int in_classID, slim_char *in_str, slim_int in_len, slim_bool* out_isconst, slim_int* out_cstval, slim_bool* out_isreadonly)
{
	slim_int i, attrcount;
	if (cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributesCount == 0)
		return slim_false;
	attrcount = cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributesCount;
	
	for(i=0;i<attrcount;i++)
	{
		if (slim_ss_streq_ss(in_str, in_len, 
			cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fName, 
			cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fLen))
		{
			if (cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fFlag == SLIM_DOMEXT_ATTR_FLAG_DELAY)
				return -1;
			if (cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fFlag == SLIM_DOMEXT_ATTR_FLAG_CONSTANT)
			{
				*out_isconst = slim_true;
				*out_cstval = (slim_int)cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fConstOrDelay;
			}
			else
				*out_isconst = slim_false;
			if (cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fFlag == SLIM_DOMEXT_ATTR_FLAG_READONLY)
				*out_isreadonly = slim_true;
			else
				*out_isreadonly = slim_false;
			return cDOMExtClasses[in_classID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributes[i].fTokenID;
		}
	}
	return -1;
}

/* returns slim_false if property cannot be found */
static slim_bool 
TDOMExtDefaultObj_ItemImplementation(TScriptEngine in_engine, TDOMObj in_obj, slim_int in_index, TDOMValue *out_v) 
{

	TDOMObj					obj	= slim_nil;
	TDOMObjClass *obj_class;
	TDOMObj					obj_instance;
	slim_char propertyNameBuf[10];
	slim_int propertyNameLen;
	TFixedString propertyFS;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	slim_bool success = slim_false;

	obj_class = TDOMObj_Class(engine_class, in_obj);

	/* IMPORTANT: Range checking must be done inside the fProtoInstanceForIndex function */

	propertyNameLen = slim_format_uint(propertyNameBuf, in_index);
	propertyFS = FixedString_NewSS(propertyNameBuf, propertyNameLen);

	if(TJSObject_HasProperty(in_engine, in_obj, propertyFS, JS_HASPROP_NONE)) {
		/* property is "cached" */
		TJSObject_Get(in_engine, in_obj, propertyFS, JS_OBJECTGET_FLAG_NONE, out_v);
		success = slim_true;
	} else {
		slim_bool instanceCreated = slim_false;
		/* property wasn't requested before, creating instance */
		if (cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fProtoInstanceForIndex)
			instanceCreated = (*cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fProtoInstanceForIndex)(in_engine, in_obj, in_index, &obj_instance);
		if (instanceCreated && obj_instance){
			TDOMValue_SetObj(out_v,engine_class,obj_instance);
			TJSObject_Put(in_engine, in_obj, propertyFS, out_v, JS_A_NORMAL );
			success = slim_true;
		}
		else{
			TDOMValue_SetUndefined(out_v);
			success = slim_false;
		}
	}
	TFixedString_Delete(propertyFS);
	return success;
}


#define TScriptEngine_LockReg(engine) TJSThread_LockReg(engine)
#define TScriptEngine_UnlockReg(engine) TJSThread_UnlockReg(engine)
#define TDOMArgs_GetItemX(self,index,item) TJSRegArray_GetItemX(self,index,item) 
static slim_bool
TDOMExt_DefaultObj_Get(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, slim_int in_flag, TDOMValue *out_v)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDOMObjClass *obj_class;
	slim_int tkid, cstval;	
	slim_int len = 0, n = 0;
	slim_bool isconst, isreadonly;
	slim_bool arrayNotation = slim_false;
	slim_char* p;

	obj_class = TDOMObj_Class(engine_class, in_obj);
	
	if (TScriptEngine_DefaultGet(self, in_obj, in_prop, in_flag, out_v))
		return slim_true;
	
	p = TFixedString_Lock(in_prop);	
	if(slim_isdigit(p[0])) /* is [x]*/
	{
		arrayNotation = slim_true;	
		len = slim_strlen(p);
		n = slim_ss_strtoi(p, len, slim_nil,slim_nil, 0);
	}
	TFixedString_Unlock(in_prop);

	if (arrayNotation &&
		(cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fClassType & SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION))
	{
			TDOMExtDefaultObj_ItemImplementation(self, in_obj, n, out_v);
			/* we return slim_true if it was out of range and set 
			   the return value to undefined because we're sure this property doesn't exist on this obj */
			return slim_true;
	}

	/* old way, this will be removed */
	if (arrayNotation && cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fArrayNotation) {
		return (*cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fArrayNotation)(self, in_obj, n, out_v);
	}

	tkid = TDOMExt_FindAttribute(obj_class->fID, TFixedString_Lock(in_prop), TFixedString_Length(in_prop), &isconst, &cstval, &isreadonly);
	TFixedString_Unlock(in_prop);
	if (tkid != -1)
	{
		slim_handle hndl;
		if (isconst == slim_true)
		{
			TDOMValue_SetInt(self, out_v, cstval);
			return slim_true;
		}
		hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
		if (!hndl) {
			TDOMValue_SetUndefined(out_v);
			return slim_true;
		} else {
			return (*cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributeGetter)(self, in_obj, tkid, out_v);
		}
	}
	return slim_false;
}

slim_int
TDOMExt_PluginObj_Get(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *out_v)
{
	slim_int i;
	TDOMValue val;
	slim_bool isfound = slim_false, isreadonly;
/*	slim_opaque pdata;
	slim_int ret;

	ret = TDOMExt_GetPluginDataFromDomObj(self, in_obj,&pdata);
	if (ret == SLIM_E_WOULDBLOCK)
	{
		return ret;
	}*/
	if (DOMUtil_GetSetAttributeStr2(self, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		TDOMString domString;
		slim_char *str;
		slim_int len;
		slim_int tkid, cstval;	
		slim_bool isconst;
		
		if (TDOMValue_IsDOMString(&val)) {
			domString = TDOMValue_ToDOMString(self, &val);
			if (!domString) {
				TScriptEngine_SetMemoryError(self);
				return SLIM_E_NOMEM;
			}
			str = TDOMString_Lock(domString);
			len = TDOMString_Length(domString);

			if (len > 0)
			{
				for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
				{
					if ((cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME) &&
						TDOMExt_IsMIMETypeMatch(str, len, cDOMExtClasses[i]))
					{
						TDOMObj context_object;
						TDOMBind *bind;
						TScriptEngineClass *engine_class;
						engine_class = TScriptEngine_Class(self);
						bind = TDOMObj_GetBind(engine_class, in_obj);
						context_object = TDOMBind_ContextObject(bind);
						tkid = TDOMExt_FindAttribute(cDOMExtClasses[i]->fClassID, TFixedString_Lock(in_prop), TFixedString_Length(in_prop), &isconst, &cstval, &isreadonly);
						TFixedString_Unlock(in_prop);
						if (tkid != -1)
						{
							if (isconst == slim_true)
							{
								TDOMValue_SetInt(self, out_v, cstval);
								isfound = slim_true;
							}
							else if ((*cDOMExtClasses[cDOMExtClasses[i]->fClassID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributeGetter)(self, in_obj, tkid, out_v))
							{
								isfound = slim_true;
							}
							break;
						}
					}			
				}
			}
			TDOMString_Unlock(domString);
			TDOMString_Delete(domString);
		}
	}
	if (isfound)
		return SLIM_E_OK;
	return SLIM_E_NOTFOUND;
}

slim_int
TDOMExt_PluginObj_CanPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMCanPutInfo *out_canput)
{
	slim_int  i;
	TDOMValue val;
	slim_bool isfound = slim_false, isreadonly;
	
	if (DOMUtil_GetSetAttributeStr2(self, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		TDOMString domString;
		slim_char *str;
		slim_int len;
		
		if (TDOMValue_IsDOMString(&val)) {
			domString = TDOMValue_ToDOMString(self, &val);
			if (!domString) {
				TScriptEngine_SetMemoryError(self);
				return SLIM_E_NOMEM;
			}
			str = TDOMString_Lock(domString);
			len = TDOMString_Length(domString);

			for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
			{
				if ((cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME) && 
					TDOMExt_IsMIMETypeMatch(str, len, cDOMExtClasses[i]))
				{
					slim_int canput;
					TScriptEngineClass *engine_class = TScriptEngine_Class(self);
					TDOMObjClass *obj_class;
					slim_int tkid, cstval;	
					slim_bool isconst;
					obj_class = TDOMObj_Class(engine_class, in_obj);
					
					tkid = TDOMExt_FindAttribute(cDOMExtClasses[i]->fClassID, TFixedString_Lock(in_prop), TFixedString_Length(in_prop), &isconst, &cstval, &isreadonly);
					TFixedString_Unlock(in_prop);
					if (tkid != -1)
					{
						canput = JS_A_HOST;
						canput |= JS_A_NORMAL;
						if (isconst)
							canput |= JS_A_READONLY;
						out_canput->fAttrFlag = canput;
						TDOMString_Unlock(domString);
						TDOMString_Delete(domString);
						return SLIM_E_OK;
					}
					TDOMString_Unlock(domString);
					TDOMString_Delete(domString);
					return SLIM_E_NOTFOUND;
				}
			}
			TDOMString_Unlock(domString);
			TDOMString_Delete(domString);
		}
	}
	return SLIM_E_NOTFOUND;
}

slim_bool
TDOMExt_PluginObj_Put(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_v, slim_int in_attr)
{
	slim_int  i;
	TDOMValue val;
	slim_bool isfound = slim_false, isreadonly;
	
	if (DOMUtil_GetSetAttributeStr2(self, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		TDOMString domString;
		slim_char *str;
		slim_int len;
		
		if (TDOMValue_IsDOMString(&val)) {
			domString = TDOMValue_ToDOMString(self, &val);
			if (!domString) {
				TScriptEngine_SetMemoryError(self);
				return SLIM_E_NOMEM;
			}
			str = TDOMString_Lock(domString);
			len = TDOMString_Length(domString);
			for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
			{
				if ((cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME) &&
					TDOMExt_IsMIMETypeMatch(str, len, cDOMExtClasses[i]))
				{
					TScriptEngineClass *engine_class = TScriptEngine_Class(self);
					TDOMObjClass *obj_class;
					slim_int tkid, cstval;	
					slim_bool isconst;
					obj_class = TDOMObj_Class(engine_class, in_obj);
					
				/*	if (TScriptEngine_DefaultGet(self, in_obj, in_prop, in_flag, out_v))
						return slim_true;*/
					
					tkid = TDOMExt_FindAttribute(cDOMExtClasses[i]->fClassID, TFixedString_Lock(in_prop), TFixedString_Length(in_prop), &isconst, &cstval, &isreadonly);
					TFixedString_Unlock(in_prop);
					if (tkid != -1)
					{
						slim_handle hndl;
						if (isreadonly)
						{
							TScriptEngine_ThrowException(self,SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
							TDOMString_Unlock(domString);
							TDOMString_Delete(domString);
							return slim_true;
						}
						hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
						if (!hndl) {
							TDOMString_Unlock(domString);
							TDOMString_Delete(domString);
							return slim_true;
						}
						TDOMString_Unlock(domString);
						TDOMString_Delete(domString);
						return (*cDOMExtClasses[cDOMExtClasses[i]->fClassID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributeSetter)(self, in_obj, tkid, in_v);
					}
					TDOMString_Unlock(domString);
					TDOMString_Delete(domString);
					return slim_true;/*slim_false would come again ;*/
				}
			}
			TDOMString_Unlock(domString);
			TDOMString_Delete(domString);
		}
	}
	return slim_true;/*slim_false would come again ;*/
}

static slim_bool
TDOMExt_DefaultObj_HasProperty(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, slim_int in_attr)
{
	slim_bool hasprop;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDOMObjClass *obj_class;
	obj_class = TDOMObj_Class(engine_class, in_obj);
	
	if (TScriptEngine_DefaultHasProperty(self, in_obj, in_prop, in_attr))
		return slim_true;
	if (in_attr & JS_HASPROP_IGNOREHOST) { /* TODO: what is it?*/
		return slim_false;
	}
	
	hasprop = TDOMExt_HasAttribute(obj_class->fID, TFixedString_Lock(in_prop), TFixedString_Length(in_prop));
	TFixedString_Unlock(in_prop);
	return hasprop;
}


slim_int
TDOMExt_DefaultObj_CanPut(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMCanPutInfo *out_canput)
{
	slim_int canput;
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDOMObjClass *obj_class;
	slim_int tkid, cstval;	
	slim_bool isconst, isreadonly;
	obj_class = TDOMObj_Class(engine_class, in_obj);
	
	tkid = TDOMExt_FindAttribute(obj_class->fID, TFixedString_Lock(in_prop), TFixedString_Length(in_prop), &isconst, &cstval, &isreadonly);
	TFixedString_Unlock(in_prop);
	if (tkid != -1)
	{
		canput = JS_A_HOST;
		canput |= JS_A_NORMAL;
		if (isconst)
			canput |= JS_A_READONLY;
		out_canput->fAttrFlag = canput;
		return SLIM_E_OK;
	}
	return TScriptEngine_DefaultCanPut(self, in_obj, in_prop, out_canput);
}

slim_bool
TDOMExt_DefaultObj_Put(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_v, slim_int in_attr)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(self);
	TDOMObjClass *obj_class;
	slim_int tkid, cstval;	
	slim_bool isconst, isreadonly;
	obj_class = TDOMObj_Class(engine_class, in_obj);
	
	tkid = TDOMExt_FindAttribute(obj_class->fID, TFixedString_Lock(in_prop), TFixedString_Length(in_prop), &isconst, &cstval, &isreadonly);
	TFixedString_Unlock(in_prop);
	if (tkid != -1)
	{
		if (isreadonly)
		{
			TScriptEngine_ThrowException(self,SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
			return slim_true;
		}
		return (*cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributeSetter)(self, in_obj, tkid, in_v);
	}
	if (TScriptEngine_DefaultPut(self, in_obj, in_prop, in_v, in_attr))
		return slim_true;
	return slim_true;/*slim_false would come again ;*/
}

static void
TDOMExt_DefaultObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj)
{
	TDOMObjClass *obj_class;
	obj_class = TDOMObj_Class(in_engine_class, in_obj);
	if ((obj_class->fID >= SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION) && (obj_class->fID < SLIM_OBJCLASS_DOM_EXT_enums))
	{
		if (cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fDestructor)
			(*cDOMExtClasses[obj_class->fID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fDestructor)(in_engine_class, in_obj);

	}

}

void
TDOMExt_PluginObj_Finalize(TScriptEngineClass *in_engine_class, TDOMObj in_obj, slim_int in_classid)
{
	in_classid += SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;
	if ((in_classid >= SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION) && (in_classid < SLIM_OBJCLASS_DOM_EXT_enums))
	{
		if (cDOMExtClasses[in_classid-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fDestructor)
			(*cDOMExtClasses[in_classid-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fDestructor)(in_engine_class, in_obj);
		
	}
	
}

static void
TDOMExt_DefaultObj_ObjGCMark(TJSClass *in_class, TDOMObj in_obj)
{

}

static void
DOMBind_DefaultClass_Init(TDOMObjClass *in_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	/*in_class->fID = SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;*/
/*MARCIN	in_class->fNameProc = TDOMExt_DefaultObj_NameProc;
	in_class->fTypeofProc = TScriptEngine_DefaultTypeofProc;
	in_class->fGet = TDOMExt_DefaultObj_Get;
	in_class->fPut = TDOMExt_DefaultObj_Put;
	in_class->fCanPut = TDOMExt_DefaultObj_CanPut;
	in_class->fHasProperty = TDOMExt_DefaultObj_HasProperty;
	in_class->fDelete = TScriptEngine_DefaultDelete;
	in_class->fDefaultValue = TScriptEngine_DefaultDefaultValue;
	
	in_class->fEnumerate = TScriptEngine_DefaultEnumerate;
	in_class->fFinalize = TDOMExt_DefaultObj_Finalize;
	
	in_class->fGCMark = TDOMExt_DefaultObj_ObjGCMark;
	in_class->fDefineGetterSetter = TScriptEngine_DefaultDefineGetterSetter;
*/}


static slim_bool
TDOMExt_DefaultObj_Item(TScriptEngine in_engine, TDOMObj in_obj, TDOMObj in_func, TDOMArgs* in_argv) {

	TDOMValue v;
	slim_int index;

	if (!TDOMUtil_checkDOMArgCount(in_engine, in_argv, 1)) {
		return slim_false;
	}

	/* extracting the requested array index into variable index */
	if (!TDOMUtil_processDOMArg_Int(in_engine, in_argv, slim_true, 0, &index)) {
		return slim_false;
	}

	/* do we need to return a different error for out of range? */
	if(TDOMExtDefaultObj_ItemImplementation(in_engine, in_obj, index, &v)) {
		TScriptEngine_SetReturn_value(in_engine, &v);
	} else {
		TScriptEngine_SetReturn_void(in_engine);
	}

	return slim_true;
}

SLIM_ROM TDOMExtMethod cDOMExtMethodDefaultItem = { SLIM_T("item"), 4, TDOMExt_DefaultObj_Item, 1};

static void
DOMBind_DefaultObjMethodList_Init(TJSDelayCCodeObject** inout_methodList, SLIM_ROM TDOMExtClassEntry *in_classEntry)
{
	slim_int methodTableSize;
	slim_int methodsCount = in_classEntry->fMethodsCount;
	SLIM_ROM TDOMExtMethod *methods = in_classEntry->fMethods;
	slim_int i;

	/* space for one more function needed - "item()" - if we're a collection */
	methodsCount += (in_classEntry->fClassType & SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION) ? 1 : 0;
	methodTableSize = methodsCount * sizeof(TJSDelayCCodeObject);
	*inout_methodList = (TJSDelayCCodeObject*)slim_memory_zeroalloc(methodTableSize);

	for(i=0;i<methodsCount;i++)
	{
		if(i==methodsCount-1 && (in_classEntry->fClassType & SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION)) {
			/* append "item()" function if class is of type SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION */
			(*inout_methodList)[i].fDelayNewProc = JSDelayCCodeObject_New;
			(*inout_methodList)[i].fName = cDOMExtMethodDefaultItem.fName;
			(*inout_methodList)[i].fLen = cDOMExtMethodDefaultItem.fLen;
			(*inout_methodList)[i].fAttr = JS_A_DONTENUM;
			(*inout_methodList)[i].fCCodeInfo.fFuncName = cDOMExtMethodDefaultItem.fName;
			(*inout_methodList)[i].fCCodeInfo.fCCodeProc = cDOMExtMethodDefaultItem.fCCodeProc;
			(*inout_methodList)[i].fCCodeInfo.fArgc = cDOMExtMethodDefaultItem.fArgc;
			(*inout_methodList)[i].fCCodeInfo.fPreCheckProc = slim_nil;
		} else {
			(*inout_methodList)[i].fDelayNewProc = JSDelayCCodeObject_New;
			(*inout_methodList)[i].fName = methods[i].fName;
			(*inout_methodList)[i].fLen = methods[i].fLen;
			(*inout_methodList)[i].fAttr = JS_A_DONTENUM;
			(*inout_methodList)[i].fCCodeInfo.fFuncName = methods[i].fName;
			(*inout_methodList)[i].fCCodeInfo.fCCodeProc = methods[i].fCCodeProc;
			(*inout_methodList)[i].fCCodeInfo.fArgc = methods[i].fArgc;
			(*inout_methodList)[i].fCCodeInfo.fPreCheckProc = slim_nil;
		}
	}
	
}


void DOMBind_Ext_Initialize(TDOMBindClass *in_class)
{
	slim_int i;

	for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
	{
		slim_int methodscount = cDOMExtClasses[i]->fMethodsCount;
		methodscount += (cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION) ? 1 : 0;
		if (methodscount)
		{
			DOMBind_DefaultClass_Init(&in_class->fDOMExtClass[i]);
			if (cDOMExtClasses[i]->fInitializer)
				(*cDOMExtClasses[i]->fInitializer)(&in_class->fDOMExtClass[i]);
			in_class->fDOMExtClass[i].fID = cDOMExtClasses[i]->fClassID;
			DOMBind_DefaultObjMethodList_Init(&(in_class->fDOMExtClassObj_MethodList[i]), cDOMExtClasses[i]);
			in_class->fDOMExtClassProcInfo[i].fArgc = 0;
			in_class->fDOMExtClassProcInfo[i].fPreCheckProc = slim_nil;
			in_class->fDOMExtClassProcInfo[i].fCCodeProc = cDOMExtClasses[i]->fConstructor;
			in_class->fDOMExtClassProcInfo[i].fFuncName = cDOMExtClasses[i]->fClassName;
		}
	}
}

void DOMBind_Ext_Finalize(TDOMBindClass *in_class)
{
	slim_int i;

	for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
	{
		slim_int methodscount = cDOMExtClasses[i]->fMethodsCount;
		methodscount +=  (cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION) ? 1 : 0;
		if (methodscount)
		{
			slim_memory_free(in_class->fDOMExtClassObj_MethodList[i]);
		}
	}
}

static TDOMObj
DOMUtil_Ext_NewPrototype(TScriptEngine in_engine, TDOMBindClass *in_class, slim_pix in_window_pix,
						 slim_int idx)
{
	TDOMObj obj;
/*	TDOMObj context_object; */
	TDOMBind *bind;
/*	TJSDelayCCodeObject	*temp; */
/*	slim_int methodCountPlusItemFunction; */
	
	bind = DOMBind_WindowTargetBind(in_class, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
/*	if (bind->fExtProtoObj[idx]) {
		return bind->fExtProtoObj[idx];
	} else {
		context_object = TDOMBind_ContextObject(bind);
		obj = JSObjectObject_New(in_engine, context_object, JS_OBJ_PERMANENT);
		if (!obj){
			TScriptEngine_SetReturn_void(in_engine);
			return obj;
		}
		temp = in_class->fDOMExtClassObj_MethodList[idx];
		methodCountPlusItemFunction = cDOMExtClasses[idx]->fMethodsCount;
		methodCountPlusItemFunction += ( cDOMExtClasses[idx]->fClassType & SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION) ? 1 : 0;
		TJSObject_PutDelayCCodeObj(in_engine, obj, context_object, temp, methodCountPlusItemFunction);

		bind->fExtProtoObj[idx] = obj;
		{
			TJSValue value;
			TJSObject context_obj;
			TJSObject globalobject;
			TJSClass *classe;
			TDOMBind *bind;
			slim_int i;

			for(i=0;i<cDOMExtClasses[idx]->fAttributesCount;i++)
			{
				if (cDOMExtClasses[idx]->fAttributes[i].fFlag == SLIM_DOMEXT_ATTR_FLAG_DELAY)
				{
					classe = TJSThread_JSClass(in_engine);
					globalobject = TJSThread_GObj(in_engine);
					bind = TDOMObj_GetBind(classe, globalobject);
					context_obj = TDOMBind_ContextObject(bind);
					TJSValue_SetDelayObj(&value, classe, context_obj, (TJSDelayObjectBase*)cDOMExtClasses[idx]->fAttributes[i].fConstOrDelay);
					TJSObject_PutSS(in_engine, obj, cDOMExtClasses[idx]->fAttributes[i].fName, cDOMExtClasses[idx]->fAttributes[i].fLen, &value, JS_A_DONTENUM);
				}
			}
		}
*//*		{
			TJSValue value;
			TJSObject context_obj;
			TJSObject globalobject;
			TJSClass *classe;
			TDOMBind *bind;
			classe = TJSThread_JSClass(in_engine);
			globalobject = TJSThread_GObj(in_engine);
			bind = TDOMObj_GetBind(classe, globalobject);
			context_obj = TDOMBind_ContextObject(bind);
			TJSValue_SetDelayObj(&value, classe, context_obj, (TJSDelayObjectBase*)&cSlim_JSDelayObject_Some);
			TJSObject_PutSS(in_engine, obj, SLIM_T("dly"), 3, &value, JS_A_DONTENUM);
		}*/
		return obj;
/*	}*/
}

/* XMLHttpRequest constructor */

slim_int
DOMBind_Ext_New(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val,
				slim_int idx)
{
/*	TDOMObj obj, proto;
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	
	if (!out_val)
		return SLIM_E_OK;
	proto = DOMUtil_Ext_NewPrototype(in_engine, self, in_window_pix,idx);
	if (TDOMObj_IsNil(proto))
		return SLIM_E_NOMEM;
	obj = DOMBind_NewMethodBind(in_engine, self, in_window_pix, SLIM_DOM0_IF_Window,
		proto, &self->fDOMExtClassProcInfo[idx], slim_nil);
	if (TDOMObj_IsNil(obj))
		return SLIM_E_NOMEM;
	TDOMValue_SetObj(out_val, engine_class, obj);*/
	return SLIM_E_OK;
}



slim_bool DOMBind_Ext_FindAndInstantiate(TDOMBindClass *self, TScriptEngine in_engine,
										slim_pix in_window_pix, TFixedString in_prop,
										TDOMValue *out_val, slim_int *out_err)
{
	slim_int i;
	for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
	{
		if (TFixedString_EqualSS(in_prop, cDOMExtClasses[i]->fClassName, cDOMExtClasses[i]->fClassNameLen)) {
			TDOMObj tmpobj, retObj;
			TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);

			*out_err = DOMBind_Ext_New(self, in_engine, in_window_pix, out_val,i);
			tmpobj = TDOMValue_GetObj(out_val);
			retObj = DOMExt_NewInstance(in_engine, i,tmpobj, slim_nil, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW);
			TDOMValue_SetObj(out_val, engine_class, retObj);
			return slim_true;
		}
	}	
	return slim_false;
}

static void
DOMBind_Ext_InitializeObject(TScriptEngine in_engine, TDOMObj in_obj, slim_char* in_s, slim_int in_len,
							  slim_pix in_tree_pix, TPageOutline *outline, slim_int in_reason)
{
	TScriptEngineClass *engine_class;
	slim_int i;
	for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
	{
		if ((cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME) &&
			TDOMExt_IsMIMETypeMatch(in_s, in_len, cDOMExtClasses[i]) )
		{
			/*TDOMObj context_object;
			TDOMBind *bind;*/
			engine_class = TScriptEngine_Class(in_engine);
			/*bind = TDOMObj_GetBind(engine_class, in_obj);
			context_object = TDOMBind_ContextObject(bind);
			TJSObject_PutDelayCCodeObj(in_engine, in_obj, context_object,
				bind->fClass->fDOMExtClassObj_MethodList[i], cDOMExtClasses[i]->fMethodsCount);*/
			TDOMObj_SetHbbTvClass(engine_class, in_obj,i);
			TDOMObj_SetInterface(engine_class, in_obj, cDOMExtClasses[i]->fInterfaceID);
			if (cDOMExtClasses[i]->fCreator)
				(*cDOMExtClasses[i]->fCreator)(in_engine, in_obj, slim_nil, in_tree_pix, outline, in_reason);
			break;
		}
	}
}

void DOMBind_Ext_CallCreator(TScriptEngine in_engine, TDOMObj in_obj, 
							  slim_pix in_tree_pix, TPageOutline *outline, slim_int in_reason, slim_int in_ifTypeId)
{
	slim_int classSeqId = -1;
	slim_char *mime = SLIM_T("");
	slim_bool isCollection = slim_false;

	if (!TDOMUtil_GetClassSeqIDAndMimeTypeAndCollectionFromInterfaceID(in_ifTypeId, &classSeqId, &mime, &isCollection)) {
		return;
	}
	if (cDOMExtClasses[classSeqId]->fCreator) {
		(*cDOMExtClasses[classSeqId]->fCreator)(in_engine, in_obj, slim_nil, in_tree_pix, outline, in_reason);
	}

}
void DOMBind_Ext_AddAttributesToObject(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix,
									   slim_pix in_tree_pix, TDOMObj in_obj, TPageOutline *outline)
{
	slim_int off = 0;
	slim_int len = 0;
	slim_char *s;
	THTMLBox *box;
	slim_int err = SLIM_E_OK;
	
	box = TPageOutline_LockItem(outline, in_tree_pix);
	s = TPageOutline_LockContentString(outline, 0);
	if(TPageOutline_FindAttributeByTKID(outline,box->uElement.fBase.fAttrPix, SLIM_TKID_HTAT_type, SLIM_xxML_HTML, &off, &len))
	{
		DOMBind_Ext_InitializeObject(in_engine, in_obj, s+off, len, in_tree_pix, outline, SLIM_DOMEXT_CREATIONREASON_JSBIND);
	}
	TPageOutline_UnlockContentString(outline);
	TPageOutline_UnlockItem(outline, in_tree_pix);
}

void DOMBind_Ext_AddAttributesToAppendedObject(TScriptEngine in_engine, TDOMObj in_obj,
											   slim_pix in_tree_pix, TPageOutline *outline)
{
	TDOMValue val;

	if (DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		slim_char *str;
		slim_int len;
		TDOMString domString;
		
		if (TDOMValue_IsDOMString(&val)) {
			domString = TDOMValue_ToDOMString(in_engine, &val);
			if (!domString) {
				TScriptEngine_SetMemoryError(in_engine);
				return;
			}
			str = TDOMString_Lock(domString);
			len = TDOMString_Length(domString);
			DOMBind_Ext_InitializeObject(in_engine, in_obj, str, len, in_tree_pix, outline, SLIM_DOMEXT_CREATIONREASON_JSAPPEND);
			TDOMString_Unlock(domString);
			TDOMString_Delete(domString);
		}
	}
}

slim_bool
DOMBind_Ext_CheckWidthHeightIsWritable(TScriptEngine in_engine, TDOMObj in_obj)
{
	slim_int  i;
	TDOMValue val;
	slim_bool ret = slim_true;
	if (DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		TDOMString domString;
		slim_char *str;
		slim_int len;
		
		if (TDOMValue_IsDOMString(&val)) {
			domString = TDOMValue_ToDOMString(in_engine, &val);
			if (!domString) {
				TScriptEngine_SetMemoryError(in_engine);
				return slim_false;
			}
			str = TDOMString_Lock(domString);
			len = TDOMString_Length(domString);
			for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
			{
				if ((cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME) &&
					TDOMExt_IsMIMETypeMatch(str, len, cDOMExtClasses[i]))
				{
					if (i+SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION == SLIM_OBJCLASS_DOM_EXT_OIPF_VIDEOBROADCAST)
					{
						if (TDOMExt_IsPluginFromDomObjInstantiated(in_engine, in_obj) == SLIM_E_OK)
						{
							TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
							TVideoBroadcastObjectValue * pData = slim_nil;
							slim_handle hndl = slim_nil;

							hndl = TDOMObj_GetObjectValue(engine_class, in_obj);
							pData = (TVideoBroadcastObjectValue*)slim_handle_lock(hndl);
							if (pData) {
								if (pData->fFullScreen) {
									ret = slim_false;
								}
							}
							else {
								ret = slim_false;
							}
							slim_handle_unlock(hndl);
						}
					}
					break;
				}
			}
			TDOMString_Unlock(domString);
			TDOMString_Delete(domString);
		}
	}
	return ret;
}

slim_bool
TDOMExt_RegisterPlugins(TNSPlugin *self)
{
	slim_int  i,j;
	slim_bool ret = slim_true;
	for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
	{
		if (cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME)
		{
			TMIMEInfoClass *mime_class;
			slim_int mime_id;
			mime_class = TBrowser_MIMEInfoClass(self->fBrowser);

			for(j = 0; j < cDOMExtClasses[i]->fMIMETypeList.fNumMimeTypes; ++j) {
				mime_id = MIMEInfo_Register(mime_class, cDOMExtClasses[i]->fMIMETypeList.fMIMETypes[j], 
					cDOMExtClasses[i]->fMIMETypeList.fMIMEExtensions[j], SLIM_MIME_UNKNOWN);
			}

			if(cDOMExtClasses[i]->fPluginRegistrar)
				ret &= (*cDOMExtClasses[i]->fPluginRegistrar)(self);
		}
	}
	return ret;
}

void
TDOMExt_RegisterInstance(TOIPFInstanceID* inout_instance, slim_opaque in_obj, OipfInstanceType in_type)
{
	TOIPFContext ctx = slim_nil;

	/* we'll just use the plugin instance here, 
	* that's enough to retrieve element_pix and 
	* page editor for firing events */
	inout_instance->fBrowserObject = in_obj;
	inout_instance->fType = in_type;
	inout_instance->fUserData = slim_nil;
	
	/* notifying peer when the plugin instance goes live */
	Oipf_CreateOipfInstancePeer(ctx, inout_instance);
}

void
TDOMExt_UnregisterInstance(TOIPFInstanceID* inout_instance) 
{
	TOIPFContext ctx = slim_nil;
	
	Oipf_DiscardOipfInstancePeer(ctx, inout_instance);
}

/* ugh: this should be in a DOM-related header somewhere */
slim_int
TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix);


slim_int
TDOMExt_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) 
{
	slim_int ret;
	slim_pix plugin_pix;
	TNSPlugin* plugin;
	TNSPlugin_Instance* pluginInstance;

	ret = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_pix); 
	if (ret != SLIM_E_OK) {
		return ret;
	}

	if (!plugin || !plugin_pix) {
		return SLIM_E_GENERIC;
	}

	pluginInstance = TNSPlugin_LocateItem(plugin, plugin_pix);
	*out_instanceID = pluginInstance->fOIPFInstanceID;
	TNSPlugin_UnlocateItem(plugin, plugin_pix);

	return SLIM_E_OK;
}


/*extern SLIM_ROM TJSDelayObject cSlim_JSDelayObject_Factory;
extern SLIM_ROM TJSDelayObject cSlim_JSDelayObject_KeyEvent;

slim_bool
DOMExt_OipfObjectFactoryObject_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	
	TJSValue_SetDelayObj(&v, classe, in_context_object, (TJSDelayObjectBase*)&cSlim_JSDelayObject_Factory);
	return TJSObject_PutSS(in_thrd, in_obj, cDOMExtOIPFObjectFactoryClass.fClassName,
		cDOMExtOIPFObjectFactoryClass.fClassNameLen, &v, JS_A_DONTENUM);
}

slim_bool
DOMExt_OipfKeyEventObject_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object)
{
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	
	TJSValue_SetDelayObj(&v, classe, in_context_object, (TJSDelayObjectBase*)&cSlim_JSDelayObject_KeyEvent);
	return TJSObject_PutSS(in_thrd, in_obj, cDOMExtOIPFKeyEventClass.fClassName,
		cDOMExtOIPFKeyEventClass.fClassNameLen, &v, JS_A_DONTENUM);
}

*/
TDOMObj 
DOMExt_NewProtoInstance(TScriptEngine in_engine, slim_int in_ifTypeId, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMObj retobj = slim_nil;
	slim_char* mime = SLIM_T("");
	slim_bool isCollection = slim_false;
	slim_int classSeqId;

	TDOMObj in_parent = in_ctor_ctx; /*MARCIN: to do!! Check & potentially rename in_ctor_ctx to in_parent for clarity*/

	if (!TDOMUtil_GetClassSeqIDAndMimeTypeAndCollectionFromInterfaceID(in_ifTypeId, &classSeqId, &mime, &isCollection)) {
		return slim_nil;
	}

	retobj = TDOMBind_CreateSimpleObj(TScriptEngine_GetBind(in_engine), in_engine, in_parent,
		&SLIM_TOKEN_DOM822M_createApplicationManagerObject->fBase, /*MARCIN: to do based in_reason */
		SLIM_DOM_READONLY, slim_false, in_ifTypeId, slim_nil);
	if (cDOMExtClasses[classSeqId]->fCreator) {
		(*cDOMExtClasses[classSeqId]->fCreator)(in_engine, retobj, in_argv, in_ctor_ctx, in_ctor_param, in_reason);
	}
	return retobj;
}

void
TDOMObj_SetHbbTvWindowPix(TScriptEngineClass *in_class, TDOMObj self, slim_pix in_pix)
{
	iTDOMObj *iobj;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iobj->hbbtvwindowpix = in_pix;
	iTDOMObj_SetWindowPix(iobj, in_pix);
	TDOMObj_Unlocate(in_class, self);
}

TDOMObj DOMExt_NewProtoMIMEInstance(TScriptEngine in_engine, slim_int in_ifTypeId, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason, TDOMObj in_parent)
{
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	slim_pix window_pix;
	slim_pix outline_pix;
	slim_int err;
	slim_int classSeqId;
	slim_bool isCollection;
	TDOMObj retobj;
	TDOMString str;
	iTDOMObj *iobj;
	TDOMValue v;
	TScriptEngineClass *engine_class;
	slim_char* mime = SLIM_T("");
	TPageOutline* outline;

	engine_class = TScriptEngine_Class(in_engine);
	bind = TScriptEngine_GetBind(in_engine);
	bind_class = TScriptEngineClass_GetBindClass(engine_class);
	window_pix = TDOMObj_GetWindowPix(engine_class, in_parent);

	if (!TDOMUtil_GetClassSeqIDAndMimeTypeAndCollectionFromInterfaceID(in_ifTypeId, &classSeqId, &mime, &isCollection)) {
		return slim_nil;
	}

	err = DOMUtil_CreateHbbTvElement(bind_class, in_engine, window_pix, in_ifTypeId, &outline_pix, &retobj);
	TDOMObj_SetHbbTvWindowPix(engine_class, retobj, bind->fSelfWindowPix);
	outline = TBrowserPane_PageOutline(bind->fSelfPane);
	str = DOMString_NewCS(mime);
	iobj = TDOMObj_Lock(engine_class, retobj);
	iTDOMObj_SetInterface(iobj, in_ifTypeId);
	TDOMObj_Unlock(engine_class, retobj);
	TDOMValue_SetDOMString(in_engine, &v, str);
	DOMUtil_GetSetAttributeStr2(in_engine, retobj, SLIM_TOKEN_HTAT_type, &v, slim_false, slim_false);
	if (cDOMExtClasses[classSeqId]->fCreator) {
		(*cDOMExtClasses[classSeqId]->fCreator)(in_engine, retobj, slim_nil, outline_pix, outline, SLIM_DOMEXT_CREATIONREASON_NEW);
	}
	return retobj;

}

void
TDOMObj_SetObjectValue(TScriptEngineClass *in_class, TDOMObj self, slim_handle in_value)
{
	iTDOMObj *iobj;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iobj->fObjectValue = in_value;
	TDOMObj_Unlocate(in_class, self);
}

slim_handle
TDOMObj_GetObjectValue(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_handle ret;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	ret = iobj->fObjectValue;
	TDOMObj_Unlocate(in_class, self);
	return ret;
}

void
TDOMObj_SetHbbTvClass(TScriptEngineClass *in_class, TDOMObj self, slim_int in_classid)
{
	iTDOMObj *iobj;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	iobj->fHBBTVClass = in_classid;
	TDOMObj_Unlocate(in_class, self);
}

slim_int
TDOMObj_GetHbbTvClass(TScriptEngineClass *in_class, TDOMObj self)
{
	iTDOMObj *iobj;
	slim_int ret;
	
	SLIM_ASSERT(self);
	iobj = TDOMObj_Locate(in_class, self);
	ret = iobj->fHBBTVClass;
	TDOMObj_Unlocate(in_class, self);
	return ret;
}


TDOMObj
DOMExt_NewInstance(TScriptEngine in_engine, slim_int in_classSeqID, TDOMObj in_func, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMObj obj = slim_nil;
/*	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TJSValue value;
	TDOMBind *bind;
	TDOMObj prototype = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	prototype = TJSObject_Prototype(engine_class, in_func);

	obj = JSObject_New(in_engine, SLIM_JSGC_GEN_TEMPORARY);
	bind = TScriptEngine_GetBind(in_engine);
	bind_class = bind->fClass;
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[in_classSeqID]);

	TJSObject_InvokeGet(in_engine, in_func, engine_class->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &value);
	if (TDOMValue_IsObj(&value)) {
		prototype = TJSValue_Obj(&value);
		TDOMObj_SetPrototype(engine_class, obj, prototype);
		TDOMObj_SetHbbTvWindowPix(engine_class, obj, bind->fSelfWindowPix);
	}
	TJSValue_DeleteNTS(&value);

	TDOMObj_GCUnlock(engine_class, obj);
	TDOMObj_SetObjectValue(engine_class, obj, slim_nil);
	TDOMObj_SetInterface(engine_class, obj, SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION+in_classSeqID);
	if (cDOMExtClasses[in_classSeqID]->fCreator) {
		(*cDOMExtClasses[in_classSeqID]->fCreator)(in_engine, obj, in_argv, in_ctor_ctx, in_ctor_param, in_reason);
	}
*/	return obj;
}

TDOMObj DOMExt_NewProtoMIMEInstance(TScriptEngine in_engine, slim_int in_ifType, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason, TDOMObj in_parent);

TDOMObj
DOMExt_NewMIMEObj(TScriptEngine in_engine, slim_int in_ifType, TDOMObj in_parent)
{
	TScriptEngineClass *engine_class = TScriptEngine_Class(in_engine);
	TDOMValue v;
	TDOMObj obj = slim_nil;
	TDOMString str;
	
	engine_class = TScriptEngine_Class(in_engine);
	if (0) /*(cDOMExtClasses[in_classSeqID]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_VISUAL)*/
	{
#if 0
		TDOMBindClass *bind_class;
		TDOMBind *bind;
		slim_int err;
		slim_pix window_pix;
		slim_pix outline_pix;
		TBrowserPane *pane;
		bind = TScriptEngine_GetBind(in_engine);
		bind_class = bind->fClass;
		pane = bind->fSelfPane;
		window_pix = TDOMObj_GetWindowPix(engine_class, in_parent);
		err = DOMUtil_CreateElement(bind_class, in_engine, window_pix, SLIM_T("object"), sizeof("object")-1, &outline_pix, &obj);
		TDOMObj_SetHbbTvWindowPix(engine_class, obj, bind->fSelfWindowPix);
#else
		obj = DOMExt_NewProtoMIMEInstance(in_engine, in_ifType, slim_nil, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW, in_parent);
#endif
		str = DOMString_NewCS(cDOMExtClasses[in_ifType]->fMIMETypeList.fMIMETypes[0]);
		TDOMValue_SetDOMString(in_engine, &v, str);
		DOMUtil_GetSetAttributeStr2(in_engine, obj, SLIM_TOKEN_HTAT_type, &v, slim_false, slim_false);
		TDOMValue_SetInt(in_engine, &v, 150);
		DOMUtil_GetSetAttributeStr2(in_engine, obj, SLIM_TOKEN_HTAT_width, &v, slim_false, slim_false);
		TDOMValue_SetInt(in_engine, &v, 150);
		DOMUtil_GetSetAttributeStr2(in_engine, obj, SLIM_TOKEN_HTAT_height, &v, slim_false, slim_false);
		TDOMString_Delete(str);
	}
	else
	{
		obj = DOMExt_NewProtoMIMEInstance(in_engine, in_ifType, slim_nil, slim_nil, slim_nil, SLIM_DOMEXT_CREATIONREASON_NEW, in_parent);
	}

	return obj; 
}

slim_int
TDOMBind_CallHandler(TBrowserPane *self, TDOMObj in_obj, slim_char* in_handlername)
{

	TScriptEngine script_engine;
	TDOMValue value;
	TDOMObj listener;
	TPageDepotScriptEngine *page_depot_script_engine;
	TJSContext jscontext;
	slim_int classCount = 0;
	slim_int i = 0;
	slim_char* propertyText = slim_nil; 
	slim_int err;
	slim_pix out_page_thread_pix;

	if (in_obj == slim_nil)
		return SLIM_E_NOTFOUND;

	page_depot_script_engine = TPageDepot_FindScriptEngine(TBrowserPane_PageDepot(self), SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if (!page_depot_script_engine || !page_depot_script_engine->fContext)
		return SLIM_E_NOMEM;
	jscontext = (TJSContext)page_depot_script_engine->fContext;

	script_engine = JSThread_New(jscontext);
	if (!script_engine)
		return SLIM_E_NOMEM;
	
	TJSObject_InvokeGetSS(script_engine, in_obj, in_handlername, slim_strlen(in_handlername), &value);
	listener = TDOMValue_FObj(&value);
	if (TDOMObj_IsNil(listener)) {
		/* handler does not exist or is not a function object. */
/*MARCIN		TJSValue_DeleteNTS(&value);*/
		TJSThread_Delete(script_engine);
		return SLIM_E_NOTFOUND;
	}
	if (!TJSThread_Begin(script_engine)) {
		TJSThread_Delete(script_engine);
		return SLIM_E_NOMEM;
	}
/*MARCIN
thread = sii_reint_cast(jsbFThread *, script_engine->fThread);
	jsFState_PushObject(thread, &listener->u.CellObject); 
	jsFState_PushValue(thread, jsFValue_ValueOfObject(&in_httpreq_obj->u.CellObject)); 
	if (!jsFState_DoCall(thread, 0)) {
		return SLIM_E_NOMEM;
	}???
	if (!TJSThread_InvokeCall(script_engine, in_obj, listener)) {
		TScriptEngine_Delete(script_engine);
		return SLIM_E_NOMEM;
	}*/
	err = TPageDepot_NewPageThread_Timer(TBrowserPane_PageDepot(self), page_depot_script_engine,
		(slim_opaque)script_engine, (slim_opaque)slim_nil, slim_nil, slim_nil, &out_page_thread_pix);
	if (err != SLIM_E_OK) {
		TScriptEngine_Delete(script_engine);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

slim_int
TDOMExt_GetPluginDataFromDomObj(TScriptEngine in_engine, TDOMObj in_obj, slim_opaque *out_pdata)
{
	TNSPluginInfo info;
	TNSPlugin *plugin;
	slim_int err;
	slim_pix plugin_instance_pix;
	
	err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
	*out_pdata = slim_nil;
	if (err == SLIM_E_OK)
	{
		if (plugin == slim_nil)
		{
/*			TScriptEngine_SetReferenceError(in_engine);*/
			TScriptEngine_WouldBlock(in_engine);
			return SLIM_E_WOULDBLOCK;
		}
		TNSPlugin_LockInfo(plugin, plugin_instance_pix, slim_nil, &info);
		*out_pdata = (slim_opaque)info.fNPP->pdata;
		TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);
		if (*out_pdata == slim_nil)
		{
			TScriptEngine_WouldBlock(in_engine);
			return SLIM_E_WOULDBLOCK;
		}
		{
			TDOMBindClass *bind_class;
			TScriptEngineClass *engine_class;
			TDOMBind *bind;
			
			engine_class = TScriptEngine_Class(in_engine);
			bind = TScriptEngine_GetBind(in_engine);
			bind_class = bind->fClass;
			
			TDOMObj_SetHbbTvWindowPix(engine_class, in_obj, bind->fSelfWindowPix);
		}
	}
	else if (err == SLIM_E_GENERIC)
	{
		TScriptEngineClass *engine_class;
		
		engine_class = TScriptEngine_Class(in_engine);
		*out_pdata = (slim_opaque)TDOMObj_GetObjectValue(engine_class, in_obj);
	}
	return err;
}

static slim_int
TDOMExt_IsPluginFromDomObjInstantiated(TScriptEngine in_engine, TDOMObj in_obj)
{
	/* this method does not modify the JS thread status */
	TNSPlugin *plugin;
	slim_int err;
	slim_pix plugin_instance_pix;
	
	err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
	if (err == SLIM_E_OK)
	{
		if (plugin == slim_nil)
		{
			/*			TScriptEngine_SetReferenceError(in_engine);*/
			return SLIM_E_WOULDBLOCK;
		}
	}
	return err;
}

slim_int
TDOMExt_SetPluginDataForDomObj(TScriptEngine in_engine, TDOMObj in_obj, slim_opaque in_pdata)
{
	TNSPluginInfo info;
	TNSPlugin *plugin;
	slim_int err;
	slim_pix plugin_instance_pix;
	
	err = TDOMObj_GetPluginInstance(in_engine, in_obj, &plugin, &plugin_instance_pix);
	if (err == SLIM_E_OK)
	{
		TNSPlugin_LockInfo(plugin, plugin_instance_pix, slim_nil, &info);/*info->fNPP*/
		info.fNPP->pdata = in_pdata;
		TNSPlugin_UnlockInfo(plugin, plugin_instance_pix, slim_nil, &info);
	}
	return err;
}

slim_bool
TDOMExt_IsMIMETypeMatch(slim_char *in_ss, slim_int in_sslen, const TDOMExtClassEntry* in_domExtClass)
{
	slim_int i;
	slim_bool match = slim_false;
	for(i=0; i<in_domExtClass->fMIMETypeList.fNumMimeTypes; ++i) {
		match = slim_ss_istreq_ss(in_ss, in_sslen, 
			in_domExtClass->fMIMETypeList.fMIMETypes[i], 
			slim_strlen(in_domExtClass->fMIMETypeList.fMIMETypes[i]));
		if(match) {
			break;
		}
	}
	return match;
}

slim_handle EBL_getAppMgr(slim_handle self);

TDOMExt_ObjectHolder TDOMExt_GetObjectHolderByPane(TBrowserPane* in_pane)
{
	TDOMExt_ObjectHolder holder;
	iTOIPFAppMgr *iself = slim_nil;
	TOIPFAppMgr appmgr = slim_nil;

	appmgr = (TOIPFAppMgr)EBL_getAppMgr(in_pane->fBrowserWindow->fUserData);
	iself = slim_handle_lock(appmgr);
	holder = iself->fHolder;
	slim_handle_unlock(appmgr);
	return holder;
}

TDOMExt_ObjectHolder TDOMExt_GetObjectHolderByScriptEngineClass(TScriptEngineClass *in_engine_class)
{
	return (TDOMExt_ObjectHolder)in_engine_class->fObjectHolder;

}

TDOMExt_ObjectHolder
TDOMExtObjectHolder_Initialize(TDOMExt_ObjectHolder* inout_holder)
{
	iTDOMExt_ObjectHolder *iself = slim_nil;

	*inout_holder = slim_handle_zeroalloc(sizeof(iTDOMExt_ObjectHolder));
	if (!(*inout_holder)) {
		return slim_nil;
	}

	iself = (iTDOMExt_ObjectHolder*)slim_handle_lock(*inout_holder);
	if (TSpecList_Initialize(&iself->fObjects, sizeof(TDOMExt_PluginJSEntry)) == slim_false) {
		goto failure;
	}

	slim_handle_unlock(*inout_holder);
	return *inout_holder;
failure:
	if (iself) {
		slim_handle_unlock(*inout_holder);
		slim_handle_free(*inout_holder);
		*inout_holder = slim_nil;
	}
	return *inout_holder;
}

void
TDOMExtObjectHolder_Finalize(TDOMExt_ObjectHolder* inout_holder)
{
	slim_pix pix;
	iTDOMExt_ObjectHolder* iself = slim_nil;

	if (!(*inout_holder))
		return;
	iself = (iTDOMExt_ObjectHolder*)slim_handle_lock(*inout_holder);
	for (;;) {
		pix = TSpecList_Last(&iself->fObjects);
		if (pix == slim_pix_nil) {
			break;
		}
		TSpecList_Remove(&iself->fObjects,pix);
	}
	TSpecList_Finalize(&(iself->fObjects));
	slim_handle_unlock(*inout_holder);
	slim_handle_free(*inout_holder);
	*inout_holder = slim_nil;
}


slim_handle
TDOMExtObjectHolder_FindObjectValue(TDOMExt_ObjectHolder self, slim_pix in_outline_pix, TPageOutline *outline,
									slim_pix* out_pix)
{
	slim_handle ret = slim_nil;
	iTDOMExt_ObjectHolder* iself;
	TSpecList *objects = slim_nil;
	TListVisit visit;
	TDOMExt_PluginJSEntry* entry;

	*out_pix = slim_pix_nil;
	iself = slim_handle_lock(self);
	objects = &(iself->fObjects);
	if (!objects || !TSpecList_BeginVisit(objects, slim_pix_nil, &visit)) {
		return ret;
	}

	entry = TSpecList_VisitFirst(objects, &visit);
	while (entry != slim_nil) {
		if ((entry->outline_pix == in_outline_pix)
			&& (entry->outline == outline))
		{
			ret = entry->value;
			*out_pix = visit.fIndex;
			break;
		}
		entry = TSpecList_VisitNext(objects, &visit);
	}

	TSpecList_EndVisit(objects, &visit);
	slim_handle_unlock(self);
	return ret;
}

slim_int
TDOMExtObjectHolder_RegisterObjectValueByDomObj(TDOMExt_ObjectHolder self, slim_pix in_objpix, slim_pix in_outline_pix, TPageOutline *outline, TDOMObj in_obj,
												slim_handle in_objectvalue)
{
	TDOMExt_PluginJSEntry entry;
	iTDOMExt_ObjectHolder* iself;
	TSpecList *objects = slim_nil;
	slim_pix outpix;

	iself = slim_handle_lock(self);
	objects = &(iself->fObjects);
	if (in_objpix)
	{
		TDOMExt_PluginJSEntry* pentry;
		outpix = in_objpix;
		pentry = TSpecList_LockItem(objects, in_objpix);
		pentry->domobj = in_obj;
		TSpecList_UnlockItem(objects, in_objpix);
	}
	else
	{
		slim_memset(&entry, 0, sizeof(TDOMExt_PluginJSEntry));
		entry.outline_pix = in_outline_pix;
		entry.outline = outline;
		entry.domobj = in_obj;
		entry.value = in_objectvalue;
		outpix = TSpecList_Append(objects,&entry);

	}

	slim_handle_unlock(self);
	if (outpix)
		return SLIM_E_OK;
	else
		return SLIM_E_GENERIC;
}

slim_int
TDOMExtObjectHolder_RegisterObjectValueByNPP(TDOMExt_ObjectHolder self, slim_pix in_objpix, slim_pix in_outline_pix, TPageOutline *outline, NPP instance,
											 slim_handle in_objectvalue)
{
	TDOMExt_PluginJSEntry entry;
	iTDOMExt_ObjectHolder* iself;
	TSpecList *objects = slim_nil;
	slim_pix outpix;

#if 1
	/** LP20110407 this can be null on Linux platforms, and not only */
	if (!self)
		return slim_false;
#endif
	iself = slim_handle_lock(self);
	objects = &(iself->fObjects);
	if (in_objpix)
	{
		TDOMExt_PluginJSEntry* pentry;
		outpix = in_objpix;
		pentry = TSpecList_LockItem(objects, in_objpix);
		pentry->instance = instance;
		TSpecList_UnlockItem(objects, in_objpix);
	}
	else
	{
		slim_memset(&entry, 0, sizeof(TDOMExt_PluginJSEntry));
		entry.outline_pix = in_outline_pix;
		entry.outline = outline;
		entry.instance = instance;
		entry.value = in_objectvalue;
		outpix = TSpecList_Append(objects,&entry);
	}

	slim_handle_unlock(self);
	if (outpix)
		return SLIM_E_OK;
	else
		return SLIM_E_GENERIC;
}

slim_bool
TDOMExtObjectHolder_UnregisterObjectValueByDomObj(TDOMExt_ObjectHolder self, TDOMObj in_obj, slim_handle in_objectvalue)
{
	slim_pix pix = slim_pix_nil;
	iTDOMExt_ObjectHolder* iself;
	TSpecList *objects = slim_nil;
	TListVisit visit;
	TDOMExt_PluginJSEntry* entry;
	NPP instance;
	slim_bool ret = slim_false;

#if 1
	/** LP20110407 this can be null on Linux platforms, and not only */
	if (!self)
		return slim_false;
#endif

	iself = slim_handle_lock(self);
	objects = &(iself->fObjects);
	if (!TSpecList_BeginVisit(objects, slim_pix_nil, &visit))
		return ret;

	entry = TSpecList_VisitFirst(objects, &visit);
	while (entry != slim_nil) {
		if ((entry->domobj == in_obj)
			&& (entry->value == in_objectvalue))
		{
			pix = visit.fIndex;
			instance = entry->instance;
			entry->domobj = slim_nil;
			break;
		}
		entry = TSpecList_VisitNext(objects, &visit);
	}

	TSpecList_EndVisit(objects, &visit);
	if ((pix) && (!instance))
	{
		TSpecList_Remove(objects, pix);
		ret = slim_true;
	}
	slim_handle_unlock(self);
	return ret;
}

slim_bool
TDOMExtObjectHolder_UnregisterObjectValueByNPP(TDOMExt_ObjectHolder self, NPP instance, slim_handle in_objectvalue)
{
	slim_pix pix = slim_pix_nil;
	iTDOMExt_ObjectHolder* iself;
	TSpecList *objects = slim_nil;
	TListVisit visit;
	TDOMExt_PluginJSEntry* entry;
	TDOMObj obj;
	slim_bool ret = slim_false;

#if 1
	/** LP20110407 this can be null on Linux platforms, and not only */
	if (!self)
		return slim_false;
#endif

	iself = slim_handle_lock(self);
	objects = &(iself->fObjects);
	if (!TSpecList_BeginVisit(objects, slim_pix_nil, &visit))
		return ret;

	entry = TSpecList_VisitFirst(objects, &visit);
	while (entry != slim_nil) {
		if ((entry->instance == instance)
			&& (entry->value == in_objectvalue))
		{
			pix = visit.fIndex;
			obj = entry->domobj;
			entry->instance = slim_nil;
			break;
		}
		entry = TSpecList_VisitNext(objects, &visit);
	}

	TSpecList_EndVisit(objects, &visit);
	if ((pix) && (!obj))
	{
		TSpecList_Remove(objects, pix);
		ret = slim_true;
	}
	slim_handle_unlock(self);
	return ret;
}

slim_bool
TDOMExt_IsMIMETypeMatchAndNonVisual(slim_char *in_ss, slim_int in_sslen)
{
	slim_int i;
	for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
	{
		if ((cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME) &&
			(!(cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_VISUAL)) &&
			TDOMExt_IsMIMETypeMatch(in_ss, in_sslen, cDOMExtClasses[i]))
		{
			return slim_true;
		}
	}
	return slim_false;
}

slim_bool TDOMExt_GetInterfaceIDFromMIMEType(slim_char* in_mime, slim_int in_mimelen, slim_int* out_iftype)
{
	slim_bool match = slim_false;
	match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("application/oipfApplicationManager"),34);
	if (match)
	{
		*out_iftype = SLIM_DOM1_IF_ApplicationManager;
		return slim_true;
	}
	match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("application/oipfDownloadManager"),31);
	if (match)
	{
		*out_iftype = SLIM_DOM1_IF_DownloadManager;
		return slim_true;
	}
	match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("video/broadcast"),15);
	if (match)
	{
		*out_iftype = SLIM_DOM1_IF_VideoBroadcast;
		return slim_true;
	}
	match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("application/oipfParentalControlManager"),38);
	if (match)
	{
		*out_iftype = SLIM_DOM1_IF_ParentalControlManager;
		return slim_true;
	}
	match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("application/oipfDrmAgent"),24);
	if (match)
	{
		*out_iftype = SLIM_DOM1_IF_DrmAgent;
		return slim_true;
	}
	match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("application/oipfDownloadTrigger"),31);
	if (match)
	{
		*out_iftype = SLIM_DOM1_IF_DownloadTrigger;
		return slim_true;
	}
	match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("application/oipfCapabilities"),28);
	if (match)
	{
		*out_iftype = SLIM_DOM1_IF_Capabilities;
		return slim_true;
	}
	match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("application/oipfConfiguration"),29);
	if (match)
	{
		*out_iftype = SLIM_DOM1_IF_ConfigurationPlugin;
		return slim_true;
	}
	match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("video/mpeg"),10);
	if (!match)
		match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("video/mp4"),9);
	if (!match)
		match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("video/mpeg4"),11);
	if (!match)
		match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("video/x-ms-wmv"),14);
	if (!match)
		match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("audio/mp4"),9);
	if (!match)
		match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("audio/mpeg"),10);
	if (!match)
		match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("audio/wav"),9);
	if (!match)
		match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("audio/x-wave"),12);
	if (!match)
		match = slim_ss_istreq_ss(in_mime, in_mimelen, SLIM_T("audio/wave"),10);
	if (match)
	{
		*out_iftype = SLIM_DOM1_IF_AVControl;
		return slim_true;
	}
	return slim_false;
}

#endif /* SLIM_CONFIG_USE_HBBTV */
