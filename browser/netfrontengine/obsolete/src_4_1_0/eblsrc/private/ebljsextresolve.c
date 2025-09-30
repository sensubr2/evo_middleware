/*
	ebljsext_resolve.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include "ebl.h"
#ifdef EBL_USE_JAVASCRIPT_EXT
#include "eblprivate.h"

#define TJSOneClassObject_Get TJSObjectObject_Get
#define TJSOneClassObject_Put TJSObjectObject_Put
#define TJSOneClassObject_CanPut TJSObject_CanPut
#define TJSOneClassObject_HasProperty TJSObject_HasProperty
#define TJSOneClassObject_Delete TJSObjectObject_Delete
#define TJSOneClassObject_DefaultValue TJSObjectObject_DefaultValue
#define TJSOneClassObject_Enumerate TJSObject_Enumerate

typedef TJSObject (*jsone_proc_new_proto)(TJSThread in_thrd, slim_char* int_str, slim_int in_state);
typedef slim_bool (*jsone_proc_init_cons)(TJSThread in_thrd, slim_char* int_str, TJSObject in_obj);

static sEBLJSExtUserClassFactory* 
GetJSExtUserClassFactory(TJSClass *in_class)
{
	sEBL *iself = (sEBL*)slim_handle_lock((hEBL)in_class->fJSExtUserData);	
	sEBLJSExtUserClassFactory* factory = iself->fJSExtUserClassFactory;
	slim_handle_unlock((hEBL)in_class->fJSExtUserData);
	return factory;
}

TNF3JSExtClassFactory* 
GetNF3JSExtClassFactory(TJSClass *in_class)
{
	sEBL *iself = (sEBL*)slim_handle_lock((hEBL)in_class->fJSExtUserData);	
	TNF3JSExtClassFactory* factory = &iself->fNF3JSExtClassFactory;
	slim_handle_unlock((hEBL)in_class->fJSExtUserData);
	return factory;
}

static slim_int 
GetJSExtMaxParams(TJSClass *in_class)
{
	sEBL *iself = (sEBL*)slim_handle_lock((hEBL)in_class->fJSExtUserData);	
	slim_int max = iself->fJSExtMethodMaxParams;
	slim_handle_unlock((hEBL)in_class->fJSExtUserData);
	return max;
}


static sEBLJSExtUserClass* 
GetJsExtUserClass(TJSClass *in_class, slim_char* in_str)
{
	slim_int classcount = 0;
	sEBLJSExtUserClassFactory* factory = slim_nil;
	sEBLJSExtUserClass* oneclass = slim_nil;
	int i = 0;
	slim_char* s;
	if (in_class)
	{
		factory = GetJSExtUserClassFactory(in_class);
		if (factory)
		{
			classcount = factory->fClassCount;
			for (; i < classcount; i++)
			{
				oneclass  = &factory->fUserClass[i];
				s = (oneclass->fClassNameHandler)();
				if(slim_strcmp(s,in_str) == 0)
				{
					return oneclass;
				}
			}
		}
	}
	
	return slim_nil;
}

static TNF3JSExtClass* 
GetNF3JSExtClass(TJSClass *in_class, slim_char* in_str)
{
	slim_int classcount = 0;
	TNF3JSExtClassFactory* factory = slim_nil;
	TNF3JSExtClass* oneclass = slim_nil;
	int i = 0;
	if ( in_class)
	{
		factory = GetNF3JSExtClassFactory(in_class);
		if (factory)
		{
			classcount = factory->fClassCount;
			for (; i < classcount; i++)
			{
				oneclass  = &factory->fClassArray[i];
				if(slim_strcmp(oneclass->fClassName,in_str) == 0)
				{
					return oneclass;
				}
			}
		}
	}

	return slim_nil;
}

static EBLJSExt_CB_ConstructorProc
GetJSExtClassConstructor(TJSClass* in_class, slim_char* in_classname)
{
	sEBLJSExtUserClass* userclass = GetJsExtUserClass(in_class, in_classname);
	return userclass->fConstructor;
}

static EBLJSExt_CB_DestructorProc
GetJSExtClassDestructor(TJSClass* in_class, slim_char* in_classname)
{
	sEBLJSExtUserClass* userclass = GetJsExtUserClass(in_class, in_classname);
	return userclass->fDestructor;
}


static EBLJSExt_CB_MethodProc
GetJSExtClassFunction(TJSClass* in_class, slim_char* in_classname, slim_char* in_funcname)
{
	sEBLJSExtUserMethod* methods;
	sEBLJSExtUserMethod* method = slim_nil;
	slim_int methodcount,i = 0;
	sEBLJSExtUserClass* userclass = GetJsExtUserClass(in_class, in_classname);
	methods = userclass->fUserMethods;
	methodcount = userclass->fMethodCount;
	for (; i < methodcount; i++)
	{
		method = &methods[i];
		if(slim_strcmp(method->fMethodName,in_funcname) == 0)
		{
			return method->fMethodCallBack;
		}
	}
	return slim_nil;
}

static sEBLJSExtMethodParams*
GetJSExtClassParams(TJSClass* in_class)
{
	sEBL *iself = (sEBL*)slim_handle_lock((hEBL)in_class->fJSExtUserData);	
	sEBLJSExtMethodParams* params = &iself->fJSExtMethodParams;
	slim_handle_unlock((hEBL)in_class->fJSExtUserData);
	return params;

}

static void*
GetJSExtArg(TJSClass* in_class)
{
	sEBL *iself = (sEBL*)slim_handle_lock((hEBL)in_class->fJSExtUserData);	
	void* arg = iself->fJSExtArg;
	slim_handle_unlock((hEBL)in_class->fJSExtUserData);
	return arg;
	
}

static hEBL
GetEBL(TJSClass* in_class)
{
	return (hEBL)in_class->fJSExtUserData;	
}

static void
EBLJSOne_ParserParam(TJSRegArray* in_args, sEBLJSExtMethodParams* out_args, slim_int max_params, slim_bool* stringsthere)
{
	slim_int i = 0, actualparams = 0;
	TJSValue v;
	slim_char* str;
	slim_int slen;
	out_args->fParamCount = TJSRegArray_Length(in_args);

	*stringsthere = slim_false;

	for(; i < out_args->fParamCount && i < max_params; ++i)
    {
		TJSRegArray_GetItem(in_args,i,&v);
		if (TJSValue_IsBool(&v))
		{
			out_args->fParams[actualparams].fType = EBLJS_PARAMTYPE_BOOLEAN;
			out_args->fParams[actualparams].fParam.fBoolean.fVal = v.uBool.fBool;
			actualparams++;
		}else
		if (TJSValue_IsInteger(&v))
		{
			out_args->fParams[actualparams].fType = EBLJS_PARAMTYPE_INTEGER;
			out_args->fParams[actualparams].fParam.fInteger.fVal = v.uInt.fInt;
			actualparams++;
		}
		else
		if (TJSValue_IsString(&v))
		{
			str = TJSString_Lock(TJSValue_JS(&v));
			slen = TJSString_Length(TJSValue_JS(&v));
			out_args->fParams[actualparams].fType = EBLJS_PARAMTYPE_STRING;
			out_args->fParams[actualparams].fParam.fString.fVal = str;
			out_args->fParams[actualparams].fParam.fString.fLength = slen;
			actualparams++;
			*stringsthere = slim_true;

			TJSString_Unlock(TJSValue_JS(&v));
		}
	}
	out_args->fParamCount = actualparams;
}

static void
EBLJSOne_ParserParamUnlockStrings(TJSRegArray* in_args, slim_int max_params)
{
	slim_int i = 0;
	TJSValue v;
	slim_int fParamCount = TJSRegArray_Length(in_args);
	
	for(; i < fParamCount, i < max_params; ++i)
    {
		TJSRegArray_GetItem(in_args,i,&v);
		if (TJSValue_IsString(&v))
		{
			TJSString_Unlock(TJSValue_JS(&v));
		}
	}
}

static slim_bool
JSOneDelayCConsObject_New(TJSThread in_thrd, TJSObject in_gobj, TFixedString in_id,
					   slim_opaque in_delay_obj, TJSValue *out_v)
{
	TJSDelayCConsObject *delay_obj = (TJSDelayCConsObject*)in_delay_obj;
	TJSObject obj, proto;
	TJSClass *classe;
	slim_char* s;
	jsone_proc_new_proto func;
	jsone_proc_init_cons cons;
	classe = TJSThread_JSClass(in_thrd);
	
	TJSValue_SetUndefined(out_v);
	s = TFixedString_Lock(in_id);
	func = (jsone_proc_new_proto)delay_obj->fDelayProto.fProtoNew;
	proto = (*func)(in_thrd, s, JS_OBJ_PERMANENT);
	TFixedString_Unlock(in_id);
	if (!proto)
		return slim_false;
	obj = JSCCodeObject_New(in_thrd, JS_OBJ_PERMANENT, delay_obj->fCCode, delay_obj->fArgc,
		proto, slim_nil, slim_nil, slim_nil, TFixedString_Lock(in_id));
	TFixedString_Unlock(in_id);
	TJSObject_GCUnlock(classe, proto);
	if (!obj)
		return slim_false;
	/* global["id"] = Constructor */
	TJSValue_SetObj(out_v, classe, obj);
	if (!TJSObject_Put(in_thrd, in_gobj, in_id, out_v, JS_A_NORMAL)) {
		TJSObject_GCUnlock(classe, obj);
		TJSValue_SetUndefined(out_v);
		return slim_false;
	}
	TJSObject_GCUnlock(classe, obj);
	if (TJSThread_CheckSupportESMP(in_thrd)) {
		if (!TJSObject_PutSS_SS(in_thrd, obj, SLIM_T("version"), 7, SLIM_T("1.1.1.1"), 7, JS_A_READONLY)) {
			TJSValue_SetUndefined(out_v);
			return slim_false;
		}
	}
	cons = (jsone_proc_init_cons)delay_obj->fConsInit;
/*	if (delay_obj->fConsInit && !(delay_obj->fConsInit)(in_thrd, obj)) { */
	s = TFixedString_Lock(in_id);
	if (delay_obj->fConsInit && !(*cons)(in_thrd, s, obj)) {
		TJSValue_SetUndefined(out_v);
		TFixedString_Unlock(in_id);
		return slim_false;
	}
	TFixedString_Unlock(in_id);
	return slim_true;
}

static slim_bool
JSOneDelayCCodeObject_New(TJSThread in_thrd, TJSObject in_proto_obj, TFixedString in_id,
					   slim_opaque in_delay_obj, TJSValue *out_v)
{
	TJSDelayCCodeObject *delay_obj = (TJSDelayCCodeObject*)in_delay_obj;
	TJSObject obj;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);
	
	TJSValue_SetUndefined(out_v);
	obj = JSCCodeObject_New(in_thrd, JS_OBJ_PERMANENT, delay_obj->fCCode, delay_obj->fArgc,
		slim_nil, slim_nil, slim_nil, slim_nil, TFixedString_Lock(in_id));
	TFixedString_Unlock(in_id);
	if (!obj)
		return slim_false;
	TJSValue_SetObj(out_v, classe, obj);
	if (!TJSObject_Put(in_thrd, in_proto_obj, in_id, out_v, JS_A_NORMAL)) {
		TJSObject_GCUnlock(classe, obj);
		TJSValue_SetUndefined(out_v);
		return slim_false;
	}
	TJSObject_GCUnlock(classe, obj);
	return slim_true;
}

static void
TJSOne_JSMethodProc(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg)
{
	TJSClass* classe = TJSThread_JSClass(in_thrd);
	iTJSObject *iobj;
	TFixedString fix;
	slim_char* classname;
	slim_char* funcname;
	sEBLJSExtMethodParams* params;
	EBLJSExt_CB_MethodProc method = slim_nil;
	slim_bool stringsthere = slim_false;
	sEBL* iself;

	classname = TJSObject_InvokeNameProc(TJSThread_JSClass(in_thrd), in_this);

	iobj = TJSObject_Lock(classe, in_function);
	fix = iobj->fValue.uCCode.fFuncName;
	TJSObject_Unlock(classe, in_function);
	
	funcname = TFixedString_Lock(fix);

	method = GetJSExtClassFunction(classe, classname, funcname);
	 
	params = GetJSExtClassParams(classe);
	EBLJSOne_ParserParam(in_reg, params, GetJSExtMaxParams(classe), &stringsthere);	
	iself = slim_handle_lock(GetEBL(classe));
	iself->fRetValueSet = slim_false;
	iself->fRetString = slim_nil;
	slim_handle_unlock(GetEBL(classe));
	/*CALL FUNCTION funcname OF CLASS classname FOR OBJECT in_this */
	(method)(GetJSExtArg(classe), in_this, Getebl(classe), params);
	if (stringsthere)
	{
		EBLJSOne_ParserParamUnlockStrings(in_reg, GetJSExtMaxParams(classe));	
	}
	TFixedString_Unlock(fix);

	iself = slim_handle_lock(GetEBL(classe));
	if (iself->fRetValueSet)
	{
		switch(iself->fRetValue.fType)
		{
		case EBLJS_PARAMTYPE_BOOLEAN:
			TJSThread_ReturnSetBool(in_thrd, iself->fRetValue.fParam.fBoolean.fVal);
			break;
		case EBLJS_PARAMTYPE_INTEGER:
			TJSThread_ReturnSetInt(in_thrd, iself->fRetValue.fParam.fInteger.fVal);
			break;
		case EBLJS_PARAMTYPE_STRING:
			{
				TJSThread_ReturnSetTS(in_thrd, iself->fRetString);
			}
			break;
		default:
			TJSThread_ReturnSetUndefined(in_thrd);
			break;
		}
	}
	else
	{
		TJSThread_ReturnSetUndefined(in_thrd);
	}
	iself->fRetString = slim_nil;
	slim_handle_unlock(GetEBL(classe));

}

static void
TJSOne_JSCtorInitProc(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg)
{
	slim_char* classname;
	TJSObject object;
	TJSObject prototype;
	TJSValue value;
	TJSClass* classe = TJSThread_JSClass(in_thrd);
	TNF3JSExtClass* EBLjsclass;
	TJSObjectClass* cl;
	sEBLJSExtMethodParams* params;
	EBLJSExt_CB_ConstructorProc construct = slim_nil;
	slim_bool stringsthere = slim_false;


	TJSObject_InvokeGet(in_thrd, in_function, classe->fFS_prototype, &value);
	if (TJSValue_IsObj(&value)) {
		prototype = TJSValue_Obj(&value);
		classname = TJSObject_InvokeNameProc(TJSThread_JSClass(in_thrd), prototype);
	} else {
		TJSValue_DeleteNTS(&value);
		prototype = slim_nil;
	}
	object = JSObjectObject_New(in_thrd, JS_OBJ_GCLOCK);

	EBLjsclass = GetNF3JSExtClass(classe,classname);

	cl = TJSObject_Class(classe,object);
	TJSObject_SetPrototype(classe, object, prototype);

	if (EBLjsclass)
	{
		TJSObject_SetClass(classe, object, &EBLjsclass->fObjectClass);
		
		/* CALL CONSTRUCTOR FOR CLASS classname AND OBJECT object */
		params = GetJSExtClassParams(classe);
		construct = GetJSExtClassConstructor(classe,classname);
		EBLJSOne_ParserParam(in_reg, params, GetJSExtMaxParams(classe),&stringsthere);	
		
		(construct)(GetJSExtArg(classe), object, GetEBL(classe), params);
		if (stringsthere)
		{
			EBLJSOne_ParserParamUnlockStrings(in_reg, GetJSExtMaxParams(classe));	
		}	
	}

	TJSThread_ReturnSetObj(in_thrd, object);
	TJSObject_GCUnlock(TJSThread_JSClass(in_thrd), object);
}

void
EBL_JSExtMethod_SetReturnValue(hEBL self, const EBLJSExtApp in_class, const EBLJSObject in_obj, const sEBLJSExtMethodParam* const in_param)
{
	sEBL *iself = (sEBL*)slim_handle_lock(self);
	slim_memcpy(&iself->fRetValue, (sEBLJSExtMethodParam*)in_param, sizeof(iself->fRetValue));
	iself->fRetValueSet = slim_true;
	if (iself->fRetString)
	{
		TJSString_Delete(iself->fRetString);
		iself->fRetString = slim_nil;
	}
	if (iself->fRetValue.fType == EBLJS_PARAMTYPE_STRING)
		iself->fRetString = JSString_NewSS(in_param->fParam.fString.fVal,in_param->fParam.fString.fLength);
	slim_handle_unlock(self);
}

static TJSObject
TJSOne_JSProtoType_New(TJSThread in_thrd, slim_char* in_str, slim_int in_state)
{
	TJSObject obj;
	TJSClass *classe = TJSThread_JSClass(in_thrd);
	TNF3JSExtClass* EBLjsclass;

	EBLjsclass = GetNF3JSExtClass(classe, in_str);

	obj = JSObjectObject_New(in_thrd, in_state);
	
	if (!obj)
		return obj;
	TJSObject_SetClass(classe, obj, &EBLjsclass->fObjectPrototypeClass);


	if (!TJSObject_PutDelayCCodeObj(in_thrd, obj, EBLjsclass->fDelayCCodeObject, EBLjsclass->fDelayCCodeObjectCount)) 
	{
		TJSObject_GCUnlock(classe, obj);
		return slim_nil;
	}
	
	return obj;	
}

static slim_bool
TJSOne_JSCtorProc(TJSThread in_thrd, slim_char* in_str, TJSObject in_this)
{
	return slim_true;
}

static void
TJSOne_TJSObjectFinalizeProc(TJSClass *in_class, TJSObject in_object)
{
	sEBLJSExtMethodParams* params;
	EBLJSExt_CB_DestructorProc destruct = slim_nil;
	slim_char* classname = TJSObject_InvokeNameProc(in_class, in_object);
	hEBL ebl = GetEBL(in_class);	
	/* CALL DESTRUCTOR FOR CLASS classname AND OBJECT in_object */
	params = GetJSExtClassParams(in_class);
	destruct = GetJSExtClassDestructor(in_class,classname);
	(destruct)(GetJSExtArg(in_class), in_object, ebl);

}

static void
TJSOne_TJSObjectPrototypeFinalizeProc(TJSClass *in_class, TJSObject in_object)
{

}



static void
JSOneClassObject_Initialize(TJSObjectClass *out_class, sEBLJSExtUserClass* in_jsdata)
{
	slim_memset(out_class, 0, sizeof(TJSObjectClass));
	out_class->fID = 1111;
	out_class->fNameProc = (js_method_name)in_jsdata->fClassNameHandler;								    /*decided by ui*/
	out_class->fTypeofProc = (js_method_name)in_jsdata->fClassNameHandler;/*TJSOneClassObject_TypeofProc;*/										
	out_class->fGet = TJSOneClassObject_Get;													
	out_class->fPut = TJSOneClassObject_Put;													
	out_class->fCanPut = TJSOneClassObject_CanPut;												
	out_class->fHasProperty = TJSOneClassObject_HasProperty;									
	out_class->fDelete = TJSOneClassObject_Delete;												
	out_class->fDefaultValue = TJSOneClassObject_DefaultValue;									
	out_class->fEnumerate = TJSOneClassObject_Enumerate;										
	out_class->fFinalize = TJSOne_TJSObjectFinalizeProc;/*in_jsdata->fObjectFinalizeHandler;*/											/*decided by ui*/
}

static void
JSOneClassPrototype_Initialize(TJSObjectClass *out_class, sEBLJSExtUserClass* in_jsdata)
{
	slim_memset(out_class, 0, sizeof(TJSObjectClass));
	out_class->fID = 1111;
	out_class->fNameProc = (js_method_name)in_jsdata->fClassNameHandler;								    /*decided by ui*/
	out_class->fTypeofProc = (js_method_name)in_jsdata->fClassNameHandler;/*TJSOneClassObject_TypeofProc;*/										
	out_class->fGet = TJSOneClassObject_Get;													
	out_class->fPut = TJSOneClassObject_Put;													
	out_class->fCanPut = TJSOneClassObject_CanPut;												
	out_class->fHasProperty = TJSOneClassObject_HasProperty;									
	out_class->fDelete = TJSOneClassObject_Delete;												
	out_class->fDefaultValue = TJSOneClassObject_DefaultValue;									
	out_class->fEnumerate = TJSOneClassObject_Enumerate;										
	out_class->fFinalize = TJSOne_TJSObjectPrototypeFinalizeProc;/*in_jsdata->fObjectFinalizeHandler;*/											/*decided by ui*/
}

static void
TJSOneClassCConsObject_Initalize(TJSDelayCConsObject *out_constructor, sEBLJSExtUserClass* in_jsdata)
{
	/*class Object construct*/
	out_constructor->fDelayNewProc = JSOneDelayCConsObject_New;
	out_constructor->fName = (*in_jsdata->fClassNameHandler)();
	out_constructor->fLen = slim_strlen(out_constructor->fName); /* length of fName */
	out_constructor->fCCode = TJSOne_JSCtorInitProc;										/*decided by ui*/
	out_constructor->fAttr = JS_A_DONTENUM;
	out_constructor->fArgc = 1;
	out_constructor->fConsInit = (js_proc_init_cons)TJSOne_JSCtorProc;/*in_jsdata->fConstructor;*/				/*decided by ui*/
	out_constructor->fDelayProto.fDelayNewProc = JSDelayPrototype_New;
	out_constructor->fDelayProto.fProtoNew = (js_proc_new_proto)TJSOne_JSProtoType_New;/*in_jsdata->fJSPrototype_New;*/							/*decided by ui*/
}

static slim_int
TJSOneClassMethodTable_Initalize(TJSDelayCCodeObject *out_method, slim_int in_size, sEBLJSExtUserClass* in_jsdata)
{
	/* class Object method table*/
	int i = 0;
	slim_int maxMethodParams = 0;
	
	for (; i < in_jsdata->fMethodCount; ++i)
	{
		out_method[i].fDelayNewProc = JSOneDelayCCodeObject_New;
		out_method[i].fName = in_jsdata->fUserMethods[i].fMethodName;
		out_method[i].fLen = slim_strlen(out_method[i].fName);
		out_method[i].fCCode = TJSOne_JSMethodProc;/*in_jsdata.fUserMethod[i].fFMethodCallBack;*/
		out_method[i].fAttr = JS_A_DONTENUM;
		out_method[i].fArgc = 0;
		maxMethodParams = SLIM_MAX(maxMethodParams,in_jsdata->fUserMethods[i].fMethodMaxParams);
	}
	return maxMethodParams;
}

slim_bool
EBL_JSExt_initialize(hEBL self, void* in_arg, const sEBLJSExtUserClassFactory* in_jsClassSet, const slim_char* in_relationships)
{
	slim_bool err = slim_false;
	if (in_jsClassSet)
	{
		sEBL *iself = (sEBL*)slim_handle_lock(self);
		TBrowser* browser = iself->browserLib->fBrowser;
		slim_int totalMaxMethodParams = 0;
		slim_int maxMethodParams = 0;
		
		if (iself->fNF3JSExtClassFactory.fClassArray)
		{
			EBL_JSExt_finalize(self);
		}

		iself->fJSExtUserClassFactory = (sEBLJSExtUserClassFactory*)in_jsClassSet;
		iself->fJSExtArg = in_arg;
		iself->fJSExtMethodParams.fParams = slim_nil;

		if (browser)
		{
			slim_int i = 0;
			iself->fNF3JSExtClassFactory.fClassArray = (TNF3JSExtClass*)slim_memory_zeroalloc(sizeof(TNF3JSExtClass)* in_jsClassSet->fClassCount);	
			if (iself->fNF3JSExtClassFactory.fClassArray == slim_nil)
			{
				err = slim_true;
				goto no_mem;
			}
			iself->fNF3JSExtClassFactory.fClassCount = in_jsClassSet->fClassCount;
			for(; i < in_jsClassSet->fClassCount; ++i)
			{
				iself->fNF3JSExtClassFactory.fClassArray[i].fClassName = (in_jsClassSet->fUserClass[i].fClassNameHandler)();
				JSOneClassObject_Initialize(&iself->fNF3JSExtClassFactory.fClassArray[i].fObjectClass, &in_jsClassSet->fUserClass[i]);
				JSOneClassPrototype_Initialize(&iself->fNF3JSExtClassFactory.fClassArray[i].fObjectPrototypeClass, &in_jsClassSet->fUserClass[i]);
				TJSOneClassCConsObject_Initalize(&iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCConsObject,  &in_jsClassSet->fUserClass[i]);
				iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCCodeObjectCount = in_jsClassSet->fUserClass[i].fMethodCount;
				iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCCodeObject  = (TJSDelayCCodeObject*)slim_memory_alloc(iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCCodeObjectCount * sizeof(TJSDelayCCodeObject));
				if (iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCCodeObject == slim_nil)
				{
					err = slim_true;
					goto no_mem;
				}
				maxMethodParams = TJSOneClassMethodTable_Initalize(iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCCodeObject, SLIM_ARRAYSIZE(&iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCCodeObject), &in_jsClassSet->fUserClass[i]);
				totalMaxMethodParams = SLIM_MAX(totalMaxMethodParams,maxMethodParams);
				totalMaxMethodParams = SLIM_MAX(totalMaxMethodParams,in_jsClassSet->fUserClass[i].fConstructorMaxParams);
			}
			browser->fJavaScriptCoreClass.fJSExtUserData = (slim_opaque)self;/*(slim_opaque)&iself->fNF3JSExtClassFactory;*/
			iself->fNF3JSExtClassFactory.fRelationships = (slim_char*)in_relationships;
			iself->fUserRegisteredExtClass = slim_true;

			iself->fJSExtMethodParams.fParams = slim_memory_zeroalloc(totalMaxMethodParams*sizeof(sEZJSExtMethodParam));

			if (!iself->fJSExtMethodParams.fParams)
			{
				goto no_mem;
			}

			iself->fJSExtMethodMaxParams = totalMaxMethodParams;
		}
		else
		{
			iself->fUserRegisteredExtClass = slim_false;
		}
		
no_mem:
		slim_handle_unlock(self);
		if (err == slim_true)
		{
			EBL_JSExt_finalize(self);
		}
	}
	return !err;
}


void
EBL_JSExt_finalize(hEBL self)
{
	sEBL *iself = (sEBL*)slim_handle_lock(self);
	slim_int i = 0;
	for(; i < iself->fNF3JSExtClassFactory.fClassCount; ++i)
	{
		if (iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCCodeObject)
			slim_memory_free(iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCCodeObject);
		iself->fNF3JSExtClassFactory.fClassArray[i].fDelayCCodeObject = slim_nil;
	}
	if (iself->fNF3JSExtClassFactory.fClassArray)
	{
		slim_memory_free(iself->fNF3JSExtClassFactory.fClassArray);	
	}
	if (iself->fJSExtMethodParams.fParams)
	{
		slim_memory_free(iself->fJSExtMethodParams.fParams);
	}
	iself->fNF3JSExtClassFactory.fClassArray = slim_nil;
	iself->fJSExtMethodParams.fParams = slim_nil;
	iself->fUserRegisteredExtClass = slim_false;
	slim_handle_unlock(self);
}


slim_bool
EBL_JSExt_Register(hEBL self, void* in_arg, const sEBLJSExtUserClassFactory* in_jsClassSet, const slim_char* in_relationships)
{
	return EBL_JSExt_initialize(self,in_arg, in_jsClassSet,in_relationships);
}


#endif
