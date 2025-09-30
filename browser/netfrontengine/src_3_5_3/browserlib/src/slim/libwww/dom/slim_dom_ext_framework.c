/*
	slim_dom_ext_framework.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/dom.h>
#include <slim/private/www/dom.h>
#include <slim/private/www/dombind.h>

#ifdef SLIM_CONFIG_USE_HBBTV

#include "slim_dom_ext_framework.h"

extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationManagerClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationPrivateDataClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVComponentClass;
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
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFApplicationCollectionClass;
extern SLIM_ROM TDOMExtClassEntry cDOMExtOIPFAVStreamClass;

SLIM_ROM TDOMExtClassEntry* cDOMExtClasses[SLIM_CONFIG_DOM_EXT_CLASS_COUNT] = 
{
	&cDOMExtOIPFApplicationClass,
	&cDOMExtOIPFApplicationCollectionClass,
	&cDOMExtOIPFApplicationManagerClass,
	&cDOMExtOIPFApplicationPrivateDataClass,
	&cDOMExtOIPFAVComponentClass,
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
	&cDOMExtOIPFAVStreamClass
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
		TDOMValue value;
		slim_handle hndl;
		if (isconst == slim_true)
		{
			TDOMValue_SetInt(out_v, cstval);
			return slim_true;
		}
		TDOMObj_DOMValue(engine_class, in_obj, &value);
		hndl = (slim_handle)TDOMValue_UserData(&value);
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
	slim_int  i;
	TJSValue val;
	slim_bool isfound = slim_false, isreadonly;

	if (DOMUtil_GetSetAttributeStr2(self, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		TJSString js;
		slim_char *str;
		slim_int len;
		slim_int tkid, cstval;	
		slim_bool isconst;
		
		if (TJSValue_IsString(&val)) {
			js = TJSValue_JS(&val);
			str = TJSString_Lock(js);
			len = TJSString_Length(js);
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
							TDOMValue_SetInt(out_v, cstval);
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
			TJSString_Unlock(js);
			TJSValue_DeleteNTS(&val);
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
	TJSValue val;
	slim_bool isfound = slim_false, isreadonly;
	
	if (DOMUtil_GetSetAttributeStr2(self, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		TJSString js;
		slim_char *str;
		slim_int len;
		
		if (TJSValue_IsString(&val)) {
			js = TJSValue_JS(&val);
			str = TJSString_Lock(js);
			len = TJSString_Length(js);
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
						TJSValue_DeleteNTS(&val);
						return SLIM_E_OK;
					}
					TJSValue_DeleteNTS(&val);
					return SLIM_E_NOTFOUND;
				}
			}
			TJSValue_DeleteNTS(&val);
		}
	}
	return SLIM_E_NOTFOUND;
}

slim_bool
TDOMExt_PluginObj_Put(TScriptEngine self, TDOMObj in_obj, TFixedString in_prop, TDOMValue *in_v, slim_int in_attr)
{
	slim_int  i;
	TJSValue val;
	slim_bool isfound = slim_false, isreadonly;
	
	if (DOMUtil_GetSetAttributeStr2(self, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		TJSString js;
		slim_char *str;
		slim_int len;
		
		if (TJSValue_IsString(&val)) {
			js = TJSValue_JS(&val);
			str = TJSString_Lock(js);
			len = TJSString_Length(js);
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
						TDOMValue value;
						slim_handle hndl;
						if (isreadonly)
						{
							TScriptEngine_ThrowException(self,SLIM_DOM_EXCEPTION_NO_MODIFICATION_ALLOWED_ERR);
							TJSValue_DeleteNTS(&val);
							return slim_true;
						}
						TDOMObj_DOMValue(engine_class, in_obj, &value);
						hndl = (slim_handle)TDOMValue_UserData(&value);
						if (!hndl) {
							TJSValue_DeleteNTS(&val);
							return slim_true;
						}
						TJSValue_DeleteNTS(&val);
						return (*cDOMExtClasses[cDOMExtClasses[i]->fClassID-SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION]->fAttributeSetter)(self, in_obj, tkid, in_v);
					}
					TJSValue_DeleteNTS(&val);
					return slim_true;/*slim_false would come again ;*/
				}
			}
			TJSValue_DeleteNTS(&val);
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

static void
TDOMExt_DefaultObj_ObjGCMark(TJSClass *in_class, TDOMObj in_obj)
{

}

static void
DOMBind_DefaultClass_Init(TDOMObjClass *in_class)
{
	slim_memset(in_class, 0, sizeof(TDOMObjClass));
	/*in_class->fID = SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION;*/
	in_class->fNameProc = TDOMExt_DefaultObj_NameProc;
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
}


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

SLIM_ROM TDOMExtMethod cDOMExtMethodDefaultItem = { SLIM_T("item"), 4, (js_ccode)TDOMExt_DefaultObj_Item, 1};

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
			in_class->fDOMExtClassProcInfo[i].fCCodeProc = (js_ccode)(cDOMExtClasses[i]->fConstructor);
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
	TDOMObj obj, context_object;
	TDOMBind *bind;
	TJSDelayCCodeObject	*temp;
	slim_int methodCountPlusItemFunction;
	
	bind = DOMBind_WindowTargetBind(in_class, in_window_pix);
	if (!bind) {
		TScriptEngine_SetMemoryError(in_engine);
		return TDOMObj_Nil;
	}
	if (bind->fExtProtoObj[idx]) {
		return bind->fExtProtoObj[idx];
	} else {
		context_object = TDOMBind_ContextObject(bind);
		obj = JSObjectObject_New(in_engine, context_object, JS_OBJ_PERMANENT);
		if (!obj){
			TScriptEngine_SetReturn_void(in_engine);
			return obj;
		}
		/* initialize method */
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
/*		{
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
	}
}

/* XMLHttpRequest constructor */

slim_int
DOMBind_Ext_New(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix, TDOMValue *out_val,
				slim_int idx)
{
	TDOMObj obj, proto;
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
	TDOMValue_SetObj(out_val, engine_class, obj);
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

void DOMBind_Ext_AddAttributesToObject(TDOMBindClass *self, TScriptEngine in_engine, slim_pix in_window_pix,
									   slim_pix in_tree_pix, TDOMObj in_obj, TPageOutline *outline)
{
	slim_int off = 0, len = 0, i;
	slim_char *s;
	TScriptEngineClass *engine_class;
	THTMLBox *box;
	slim_int err = SLIM_E_OK;
	slim_int methodsCountPlusItemFunction;
	
	box = TPageOutline_LockItem(outline, in_tree_pix);
	s = TPageOutline_LockContentString(outline, 0);
	if(TPageOutline_FindAttributeByTKID(outline,box->uElement.fBase.fAttrPix, SLIM_TKID_HTAT_type, SLIM_xxML_HTML, &off, &len))
	{
		for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
		{
			if ((cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME) &&
				TDOMExt_IsMIMETypeMatch(s+off, len, cDOMExtClasses[i]) )
			{
				TDOMObj context_object;
				TDOMBind *bind;
				engine_class = TScriptEngine_Class(in_engine);
				bind = TDOMObj_GetBind(engine_class, in_obj);
				context_object = TDOMBind_ContextObject(bind);
				methodsCountPlusItemFunction = cDOMExtClasses[i]->fMethodsCount;
				methodsCountPlusItemFunction += ( cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION) ? 1 : 0;
				TJSObject_PutDelayCCodeObj(in_engine, in_obj, context_object,
					self->fDOMExtClassObj_MethodList[i], methodsCountPlusItemFunction);
			}
		}
	}
	TPageOutline_UnlockContentString(outline);
	TPageOutline_UnlockItem(outline, in_tree_pix);
}

void DOMBind_Ext_AddAttributesToAppendedObject(TDOMBindClass *self, TScriptEngine in_engine, TDOMObj in_obj)
{
	slim_int  i;
	TJSValue val;

	if (DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		TJSString js;
		slim_char *str;
		slim_int len;
		slim_int methodsCountPlusItemFunction;
		
		if (TJSValue_IsString(&val)) {
			js = TJSValue_JS(&val);
			str = TJSString_Lock(js);
			len = TJSString_Length(js);
			for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
			{
				if ((cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME) &&
					TDOMExt_IsMIMETypeMatch(str, len, cDOMExtClasses[i]))
				{
					TDOMObj context_object;
					TDOMBind *bind;
					TScriptEngineClass *engine_class;
					engine_class = TScriptEngine_Class(in_engine);
					bind = TDOMObj_GetBind(engine_class, in_obj);
					context_object = TDOMBind_ContextObject(bind);
					methodsCountPlusItemFunction = cDOMExtClasses[i]->fMethodsCount;
					methodsCountPlusItemFunction += (cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_IS_COLLECTION) ? 1 : 0;
					TJSObject_PutDelayCCodeObj(in_engine, in_obj, context_object,
						self->fDOMExtClassObj_MethodList[i], methodsCountPlusItemFunction);
				}
			}
			TJSString_Unlock(js);
			TJSValue_DeleteNTS(&val);
		}
	}
}

slim_bool
DOMBind_Ext_CheckWidthHeightIsWritable(TScriptEngine in_engine, TDOMObj in_obj)
{
	slim_int  i;
	TJSValue val;
	slim_bool ret = slim_true;
	if (DOMUtil_GetSetAttributeStr2(in_engine, in_obj, SLIM_TOKEN_HTAT_type, &val, slim_true, slim_false) == SLIM_E_OK)
	{
		TJSString js;
		slim_char *str;
		slim_int len;
		
		if (TJSValue_IsString(&val)) {
			js = TJSValue_JS(&val);
			str = TJSString_Lock(js);
			len = TJSString_Length(js);
			for(i=0;i<SLIM_CONFIG_DOM_EXT_CLASS_COUNT;i++)
			{
				if ((cDOMExtClasses[i]->fClassType & SLIM_DOMEXT_CLASS_TYPE_FLAG_HAS_MIME) &&
					TDOMExt_IsMIMETypeMatch(str, len, cDOMExtClasses[i]))
				{
					if (i+SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION == SLIM_OBJCLASS_DOM_EXT_OIPF_VIDEOBROADCAST)
					{
						slim_int err;
						TVideoBroadcastPData *pData = slim_nil;
						
						if (TDOMExt_IsPluginFromDomObjInstantiated(in_engine, in_obj) == SLIM_E_OK)
						{
							err = TDOMExt_GetPluginDataFromDomObj(in_engine, in_obj, (slim_opaque*)&pData);
							SLIM_ASSERT(err == SLIM_E_OK);
							if (err == SLIM_E_OK) {
								if (pData->fFullScreen)
									ret = slim_false;
							}
							else
								ret = slim_false;
						}
					}
/*					else
					{
						ret = slim_false;
					} other plug-ins	*/
					break;
				}
			}
			TJSString_Unlock(js);
			TJSValue_DeleteNTS(&val);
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
TDOMExt_RegisterInstance(NPP instance, OipfInstanceType in_type)
{
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	TOIPFContext ctx = slim_nil;

	/* we'll just use the plugin instance here, 
	* that's enough to retrieve element_pix and 
	* page editor for firing events */
	plugin_instance->fOIPFInstanceID.fBrowserObject = instance->ndata;
	plugin_instance->fOIPFInstanceID.fType = in_type;
	plugin_instance->fOIPFInstanceID.fUserData = slim_nil;
	
	/* notifying peer when the plugin instance goes live */
	Oipf_CreateOipfInstancePeer(ctx, &plugin_instance->fOIPFInstanceID);
}

void
TDOMExt_UnregisterInstance(NPP instance) 
{
	TNSPlugin_Instance *plugin_instance = (TNSPlugin_Instance*)instance->ndata;
	TOIPFContext ctx = slim_nil;

	Oipf_DiscardOipfInstancePeer(ctx, &plugin_instance->fOIPFInstanceID);
}

/* ugh: this should be in a DOM-related header somewhere */
slim_int
TDOMObj_GetPluginInstance(TScriptEngine in_engine, TDOMObj self, TNSPlugin **out_plugin, slim_pix *out_pix);


slim_int
TDOMExt_GetOIPFInstanceID(TScriptEngine in_engine, TDOMObj in_obj, TOIPFInstanceID* out_instanceID) 
{
	slim_int ret;
	slim_pix plugin_pix = slim_nil;
	TNSPlugin* plugin = slim_nil;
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


extern SLIM_ROM TJSDelayObject cSlim_JSDelayObject_Factory;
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

TDOMObj DOMExt_NewProtoInstance(TScriptEngine in_engine, slim_int in_classSeqID, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMValue val;
	slim_int err;
	TDOMBindClass *bind_class;
	TDOMBind *bind;
	slim_pix window_pix;
	TBrowserPane *pane;
	TDOMObj tmpobj, retobj;
	
	bind = TScriptEngine_GetBind(in_engine);
	bind_class = bind->fClass;
	pane = bind->fSelfPane;
	window_pix = DOMBind_NewValidWindow(bind_class, pane);
	
	err = DOMBind_Ext_New(bind_class, in_engine, window_pix, &val, in_classSeqID);
	tmpobj = TDOMValue_GetObj(&val);
	retobj = DOMExt_NewInstance(in_engine, in_classSeqID, tmpobj, in_argv, in_ctor_ctx, in_ctor_param, in_reason);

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


TDOMObj
DOMExt_NewInstance(TScriptEngine in_engine, slim_int in_classSeqID, TDOMObj in_func, TDOMArgs* in_argv, TDOMObj in_ctor_ctx, slim_opaque in_ctor_param, TDOMObjCreationReason in_reason)
{
	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TJSValue value;
	TDOMValue v;
	TDOMBind *bind;
	TDOMObj obj = slim_nil;
	TDOMObj prototype = slim_nil;

	engine_class = TScriptEngine_Class(in_engine);
	prototype = TJSObject_Prototype(engine_class, in_func);

	obj = JSObject_New(in_engine, SLIM_JSGC_GEN_TEMPORARY);
	bind = TScriptEngine_GetBind(in_engine);
	bind_class = bind->fClass;
	TDOMObj_SetClass(engine_class, obj, &bind_class->fDOMExtClass[in_classSeqID]);

	/* obj.[[prototype]] = Class.prototype; */
	TJSObject_InvokeGet(in_engine, in_func, engine_class->fFS_prototype, JS_OBJECTGET_FLAG_NONE, &value);
	if (TDOMValue_IsObj(&value)) {
		prototype = TJSValue_Obj(&value);
		TDOMObj_SetPrototype(engine_class, obj, prototype);
		TDOMObj_SetHbbTvWindowPix(engine_class, obj, bind->fSelfWindowPix);
	}
	TJSValue_DeleteNTS(&value);

	TDOMObj_GCUnlock(engine_class, obj);
	TDOMValue_SetUserData(&v, slim_nil);
	TDOMObj_SetDOMValue(engine_class, obj, &value);
	TDOMObj_SetInterface(engine_class, obj, SLIM_OBJCLASS_DOM_EXT_OIPF_APPLICATION+in_classSeqID);
	if (cDOMExtClasses[in_classSeqID]->fCreator)
		(*cDOMExtClasses[in_classSeqID]->fCreator)(in_engine, obj, in_argv, in_ctor_ctx, in_ctor_param, in_reason);
	return obj;
}

TDOMObj
DOMExt_NewMIMEObj(TScriptEngine in_engine, slim_int in_classSeqID)
{
	TDOMBindClass *bind_class;
	TScriptEngineClass *engine_class;
	TDOMValue v;
	TDOMObj obj;
	TDOMBind *bind;
	slim_pix window_pix, outline_pix;
	TBrowserPane *pane;
	slim_int err;
	TDOMString str;
	
	engine_class = TScriptEngine_Class(in_engine);
	bind = TScriptEngine_GetBind(in_engine);
	bind_class = bind->fClass;
	pane = bind->fSelfPane;
	window_pix = DOMBind_NewValidWindow(bind_class, pane);
	err = DOMUtil_CreateElement(bind_class, in_engine, window_pix, SLIM_T("object"), sizeof("object")-1, &outline_pix, &obj);
	TDOMObj_SetHbbTvWindowPix(engine_class, obj, bind->fSelfWindowPix);
	str = DOMString_NewCS(cDOMExtClasses[in_classSeqID]->fMIMETypeList.fMIMETypes[0]);
	TDOMValue_SetDOMString(&v,str);
	DOMUtil_GetSetAttributeStr2(in_engine, obj, SLIM_TOKEN_HTAT_type, &v, slim_false, slim_false);
	TDOMValue_SetInt(&v,0);
	DOMUtil_GetSetAttributeStr2(in_engine, obj, SLIM_TOKEN_HTAT_width, &v, slim_false, slim_false);
	TDOMValue_SetInt(&v,0);
	DOMUtil_GetSetAttributeStr2(in_engine, obj, SLIM_TOKEN_HTAT_height, &v, slim_false, slim_false);
	TDOMString_Delete(str);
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
		TJSValue_DeleteNTS(&value);
		TJSThread_Delete(script_engine);
		return SLIM_E_NOTFOUND;
	}
	if (!TJSThread_Begin(script_engine)) {
		TJSThread_Delete(script_engine);
		return SLIM_E_NOMEM;
	}
	if (!TJSThread_InvokeCall(script_engine, in_obj, listener)) {
		TScriptEngine_Delete(script_engine);
		return SLIM_E_NOMEM;
	}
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

#endif /* SLIM_CONFIG_USE_HBBTV */
