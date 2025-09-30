/*
	jsglobal.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libjs.h>
#ifdef SLIM_CONFIG_USE_HBBTV
#include <slim/hbbtv/oipfpeer.h>
#endif
/* Method */

void
TJSGlobalObject_eval(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSValue v;
	TJSString string;
	TJSObject func, context_object;
	TJSFunction tfunc;
	TJSFrame *caller_frame, *callee_frame;
	TJSFrameArray *stack;
	slim_char *str;
	slim_int len, i;
	TJSClass *classe;
	slim_bool found;
	classe = TJSThread_JSClass(in_thrd);

	TJSRegArray_GetItem(in_reg, 0, &v);
	if (!TJSValue_IsString(&v)) {
		TJSValue_Use(&v, &v);/* no error */
		TJSThread_ReturnSet(in_thrd, &v);
		return;
	}
	context_object = TJSCCodeObject_ContextObject(classe, in_function);
	string = TJSValue_JS(&v);
	str = TJSString_Lock(string);
	len = TJSString_Length(string);
	func = JSFunctionObject_NewSS(in_thrd, context_object, JS_OBJ_GCLOCK, slim_nil, slim_nil, 0, str, len, 1,
		JS_CODETYPE_EVAL, JS_FUNCTION_FLAG_USE_LAST_VALUE|JS_FUNCTION_FLAG_INHIBIT_RETURN);
	TJSString_Unlock(string);
	if (!func)
		return;

	TJSFunctionObject_Display(classe, func);

	TJSThread_EndVisitCode(in_thrd);

	stack = TJSThread_LockStack(in_thrd);
	
	/* find user function */
	found = slim_false;
	for (i = TJSFrameArray_Length(stack) - 1; i >= 0; i--) {
		caller_frame = TJSFrameArray_LocateItem(stack, i);
		switch (caller_frame->fFCType) {
		case JS_F_WITH:
		case JS_F_TRY:
		case JS_F_CATCH:
		case JS_F_FINALLY:
		case JS_F_CALL:
		case JS_F_CONSTRUCT:
		case JS_F_FORIN:
			/* information for fTJSFunction is available */
			if (caller_frame->fTJSFunction != slim_nil) {
				/* user function found */
				found = slim_true;
			}
			break;
		case JS_F_END:
		case JS_F_EMPTY:
		default:
			break;
		}

		TJSFrameArray_UnlocateItem(stack, i);
		if (found) {
			break;
		}
	}

	if (i < 0) {
		TJSThread_UnlockStack(in_thrd);
		TJSThread_SetFatalError(in_thrd);
		TJSThread_BeginVisitCode(in_thrd);
		return;
	}

	callee_frame = TJSThread_LockFrame(in_thrd);
	caller_frame = TJSFrameArray_LockItem(stack, i);

	tfunc = TJSFunctionObject_TJSFunction(classe, func);
	TJSObject_InvokeAddVariables(in_thrd, caller_frame->fLocal, caller_frame->fScope, tfunc, context_object);
	/* local object */
	TJSObject_GCLock(classe, caller_frame->fLocal);
	callee_frame->fLocal = caller_frame->fLocal;
	/* this object */
	TJSObject_GCLock(classe, caller_frame->fThis);
	TJSObject_GCUnlock(classe, callee_frame->fThis);
	callee_frame->fThis = caller_frame->fThis;
	/* function object */
	TJSObject_GCUnlock(classe, callee_frame->fFObj);
	callee_frame->fFObj = func;
	/* context object */
	callee_frame->fContextObject = context_object;
	/* function struct */
	callee_frame->fTJSFunction = tfunc;
	TJSFunction_Use(callee_frame->fTJSFunction, 1);
	callee_frame->fCCode = slim_nil;
	/* scope */
	TJSScope_Use(caller_frame->fScope, 1);
	callee_frame->fScope = caller_frame->fScope;
	/* pc, etc. */
	callee_frame->fPC = 0;
	callee_frame->fInstructionState = JS_INST_STATE_INIT;
	callee_frame->fCount = 0;
	callee_frame->fFrameFlag = SLIM_JSFRAME_FLAG_NONE;
	SLIM_ASSERT(callee_frame->fFCType == JS_F_CALL || callee_frame->fFCType == JS_F_CONSTRUCT);
	TJSRegArray_MakeEmpty(&callee_frame->fReg);

	TJSFrameArray_UnlockItem(stack, i);
	TJSThread_UnlockFrame(in_thrd);
	TJSThread_UnlockStack(in_thrd);

	TJSThread_BeginVisitCode(in_thrd);
}

void
TJSGlobalObject_parseInt(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						 TJSRegArray *in_reg)
{
	TJSString ts;
	slim_char *s;
	slim_int radix;
	TJSValue v;

	ts = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!ts)
		return;
	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 1, &v))
		return;
	radix = TJSValue_ToInt32(&v, TJSThread_Context(in_thrd));

	TJSValue_SetNaN(&v);
	if (radix == 0 || (radix >= 2 && radix <= 36)) {
		s = TJSString_Lock(ts);
		js_util_parseint(s, TJSString_Length(ts), radix, TJSThread_Context(in_thrd), slim_nil, slim_nil, &v);
		TJSString_Unlock(ts);
	}
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSGlobalObject_parseFloat(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						   TJSRegArray *in_reg)
{
	TJSValue v;
	TJSString ts;
	slim_char *str;

	/*  If arguments[0] is an object, toString() method is called implicitly */
	ts = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!ts)
		return;

	str = TJSString_Lock(ts);
	js_util_parsefloat(str, TJSString_Length(ts), TJSThread_Context(in_thrd), slim_nil, slim_nil, &v);
	TJSString_Unlock(ts);
	TJSThread_ReturnSet(in_thrd, &v);
}

void
TJSGlobalObject_isNaN(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					  TJSRegArray *in_reg)
{
	TJSValue v;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	TJSThread_ReturnSetBool(in_thrd, TJSValue_IsNaN(&v));
}

/* global.isFinite(number) */

void
TJSGlobalObject_isFinite(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
						 TJSRegArray *in_reg)
{
	TJSValue v;

	if (!TJSRegArray_ToNumber(in_thrd, in_reg, 0, &v))
		return;

	TJSThread_ReturnSetBool(in_thrd, TJSValue_IsFinite(&v));
}

void
TJSGlobalObject_escape(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	slim_char *ts_s;
	slim_int ts_l;
	TJSString ts, escaped;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	ts = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!ts)
		return;

	ts_s = TJSString_Lock(ts);
	ts_l = TJSString_Length(ts);
	escaped = js_util_escape(ts_s, ts_l, TJSThread_CharSet(in_thrd), classe->fI18NConverterClass);
	TJSString_Unlock(ts);

	if (escaped) {
		TJSThread_ReturnSetTS(in_thrd, escaped);
	} else {
		TJSThread_SetMemoryError(in_thrd);
	}
}

static void
TJSGlobalObject_encodeURIX(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg, slim_ctype_proc in_ctype_proc)
{
	slim_char *ts_s;
	slim_int ts_l, err;
	TJSString ts, encoded;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	ts = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!ts)
		return;

	ts_s = TJSString_Lock(ts);
	ts_l = TJSString_Length(ts);
	err = js_util_encodeuri(ts_s, ts_l, TJSThread_CharSet(in_thrd), classe->fI18NConverterClass,
		in_ctype_proc, &encoded);
	TJSString_Unlock(ts);

	if (err == SLIM_E_OK) {
		TJSThread_ReturnSetTS(in_thrd, encoded);
	} else if (err == SLIM_E_INVAL) {
		TJSThread_SetURIError(in_thrd);
	} else {
		TJSThread_SetMemoryError(in_thrd);
	}
}

/*
  uriReserved ::: one of
	;  /  ?  :  @  &  =  +  $  ,

  uriUnescaped :::
	uriAlpha
	DecimalDigit
	uriMark

  uriMark ::: one of
	-  _  .  !  ~  *  '  (  )

  #
*/

static slim_bool
JSGlobalObject_unescapedURISet(slim_int in_c)
{
	return slim_isalnum(in_c) || slim_memchr(SLIM_T(";/?:@&=+$,-_.!~*'()#"), in_c, 20);
}

void
TJSGlobalObject_encodeURI(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSGlobalObject_encodeURIX(in_thrd, in_this, in_function, in_reg,
		JSGlobalObject_unescapedURISet);
}

/*
  uriUnescaped :::
	uriAlpha
	DecimalDigit
	uriMark

  uriMark ::: one of
	-  _  .  !  ~  *  '  (  )
*/

static slim_bool
JSGlobalObject_unescapedURIComponentSet(slim_int in_c)
{
	return slim_isalnum(in_c) || slim_memchr(SLIM_T("-_.!~*'()"), in_c, 9);
}

void
TJSGlobalObject_encodeURIComponent(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	TJSGlobalObject_encodeURIX(in_thrd, in_this, in_function, in_reg,
		JSGlobalObject_unescapedURIComponentSet);
}

/* unescape */

void
TJSGlobalObject_unescape(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	slim_char *ts_s;
	slim_int ts_l;
	TJSString ts, rst;
	TJSClass *classe;

	classe = TJSThread_JSClass(in_thrd);

	ts = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!ts)
		return;

	ts_s = TJSString_Lock(ts);
	ts_l = TJSString_Length(ts);

	rst = js_util_unescape(ts_s, ts_l, TJSThread_CharSet(in_thrd), SLIM_CHARSET_UNKNOWN, classe->fI18NConverterClass);

	TJSString_Unlock(ts);
	if (rst) {
		TJSThread_ReturnSetTS(in_thrd, rst);
	} else {
		TJSThread_SetMemoryError(in_thrd);
	}
}

/*
uriReserved ::: one of
	;  /  ?  :  @  &  =  +  $  ,
#
*/

slim_bool
JSGlobalObject_reservedURISet(slim_int in_c)
{
	return slim_memchr(SLIM_T(";/?:@&=+$,#"), in_c, 11) != slim_nil;
}

void
TJSGlobalObject_decodeURI(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	slim_char *s;
	slim_int l, err;
	TJSString string, decoded;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	string = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!string)
		return;

	s = TJSString_Lock(string);
	l = TJSString_Length(string);
	err = js_util_decodeuri(s, l, TJSThread_CharSet(in_thrd), classe->fI18NConverterClass,
		JSGlobalObject_reservedURISet, &decoded);
	TJSString_Unlock(string);

	if (err == SLIM_E_OK) {
		TJSThread_ReturnSetTS(in_thrd, decoded);
	} else if (err == SLIM_E_INVAL) {
		TJSThread_SetURIError_InvalidURI(in_thrd);
	} else {
		TJSThread_SetMemoryError(in_thrd);
	}
}

/*
empty
*/

static slim_bool
JSGlobalObject_reservedURIComponentSet(slim_int in_c)
{
	return slim_false;
}

void
TJSGlobalObject_decodeURIComponent(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	slim_char *s;
	slim_int l, err;
	TJSString string, decoded;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	string = TJSRegArray_ToString(in_thrd, in_reg, 0);
	if (!string)
		return;

	s = TJSString_Lock(string);
	l = TJSString_Length(string);
	err = js_util_decodeuri(s, l, TJSThread_CharSet(in_thrd), classe->fI18NConverterClass,
		JSGlobalObject_reservedURIComponentSet, &decoded);
	TJSString_Unlock(string);

	if (err == SLIM_E_OK) {
		TJSThread_ReturnSetTS(in_thrd, decoded);
	} else if (err == SLIM_E_INVAL) {
		TJSThread_SetURIError_InvalidURI(in_thrd);
	} else {
		TJSThread_SetMemoryError(in_thrd);
	}
}

#ifdef JS_CONFIG_CONSOLE_DOCUMENT_WRITE
void
TJSGlobalObject_JS_DP(TJSThread in_thrd, TJSObject in_this, TJSObject in_function,
					 TJSRegArray *in_reg)
{
	slim_int argc, i, l;
	TJSString s;
	slim_char *cs;

	argc = TJSRegArray_Length(in_reg);
	for(i = 0; i < argc; i++) {
		if (!TJSRegArray_ToString(in_thrd, in_reg, i))
			return;
	}

	s = TJSRegArray_MakeConcatString(in_reg, 0, argc - 1, slim_nil, 0);
	if (!s) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}

	l = TJSString_Length(s);
	if (l < 2048) {
		cs = TJSString_Lock(s);
		SLIM_JS_DP(("%s", cs));
		TJSString_Unlock(s);
	} else {
		SLIM_JS_DP(("JS_DP: string, length = %d", l));
	}

	TJSThread_ReturnSetTS(in_thrd, s);
}
#endif /* JS_CONFIG_CONSOLE_DOCUMENT_WRITE */

#ifdef SLIM_CONFIG_USE_HBBTV
extern slim_bool
DOMExt_OipfObjectFactoryObject_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
extern slim_bool
DOMExt_OipfKeyEventObject_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
#endif
TJSObject
JSGlobalObject_New(TJSContext in_cnt, TJSThread in_thrd)
{
	TJSObject obj, func, gobj, context_object, obj_proto, func_proto;
	TJSValue v;
	TJSClass *classe;
	classe = TJSThread_JSClass(in_thrd);

	context_object = JSContextObject_New(classe, in_cnt);
	if (context_object == slim_nil) {
		TJSThread_SetMemoryError(in_thrd);
		return slim_nil;
	}
	/* new Object.prototype */
	obj_proto = JSObjectPrototype_New(in_thrd, context_object, JS_OBJ_PERMANENT);
	if (!obj_proto)
		return slim_nil;
	TJSContext_SetPrototype(in_cnt, JS_CONTEXT_OBJECT_PROTOTYPE, obj_proto);
	TJSObject_GCUnlock(classe, obj_proto);

	/* new Function.prototype */
	func_proto = JSFunctionPrototype_New(in_thrd, context_object, JS_OBJ_PERMANENT);
	if (!func_proto)
		return slim_nil;
	TJSContext_SetPrototype(in_cnt, JS_CONTEXT_FUNCTION_PROTOTYPE, func_proto);
	TJSObject_GCUnlock(classe, func_proto);

	/* new GlobalObject */
	gobj = JSObjectObject_New(in_thrd, context_object, JS_OBJ_PERMANENT);
	if (!gobj)
		return gobj;
	TJSContext_SetGObj(in_cnt, gobj);
	TJSObject_GCUnlock(classe, gobj);

	/* new Object */
	obj = TJSObject_RegisterCConsObj(in_thrd, gobj, context_object, obj_proto, classe->fJSObjectClass_InitializeTable);
	if (!obj)
		goto memory_error;

	/* new Function */
	func = TJSObject_RegisterCConsObj(in_thrd, gobj, context_object, func_proto, classe->fJSFunctionClass_InitializeTable);
	if (!func)
		goto memory_error;

	if (!TJSObjectPrototype_Initialize(in_thrd, obj_proto, context_object))
		goto memory_error;

	if (!TJSFunctionPrototype_Initialize(in_thrd, func_proto, context_object))
		goto memory_error;

	/* Object.prototype.[[prototype]] is null */
	SLIM_ASSERT(TJSObject_Prototype(classe, obj_proto) == slim_nil);
	/* Function.prototype.[[prototype]] is Object.prototype */
	SLIM_ASSERT(TJSObject_Prototype(classe, func_proto) == obj_proto);
	/* Object.[[prototype]] is Function.prototype */
	SLIM_ASSERT(TJSObject_Prototype(classe, obj) == func_proto);
	/* Function.[[prototype]] is Function.prototype */
	SLIM_ASSERT(TJSObject_Prototype(classe, func) == func_proto);

	TJSValue_SetNaN(&v);
	if (!TJSObject_PutSS(in_thrd, gobj, SLIM_TKNAM_JSTOKEN_NaN, SLIM_TKLEN_JSTOKEN_NaN, &v, JS_A_DE | JS_A_DD))
		goto memory_error;
	if (TJSContext_CheckUseDouble(in_cnt)) {
		TJSValue_SetPositiveInfinity(&v);
		if (!TJSObject_PutSS(in_thrd, gobj, SLIM_TKNAM_JSTOKEN_Infinity, SLIM_TKLEN_JSTOKEN_Infinity, &v, JS_A_DE | JS_A_DD))
			goto memory_error;
	}
	TJSValue_SetUndefined(&v);
	if (!TJSObject_PutSS(in_thrd, gobj, SLIM_TKNAM_JSTOKEN_undefined, SLIM_TKLEN_JSTOKEN_undefined, &v, JS_A_DE | JS_A_DD))
		goto memory_error;

	/* global.window */
	TJSValue_SetObj(&v, classe, gobj);
	if (!TJSObject_PutSS(in_thrd, gobj, SLIM_TKNAM_JSTOKEN_window, SLIM_TKLEN_JSTOKEN_window, &v, JS_A_NORMAL))
		goto memory_error;

#ifdef JS_CONFIG_CONSOLE_DOCUMENT_WRITE
	/* global.document */
	TJSValue_SetObj(&v, gobj);
	if (!TJSObject_PutSS(in_thrd, gobj, SLIM_TKNAM_JSTOKEN_document, SLIM_TKLEN_JSTOKEN_document, &v, JS_A_NORMAL))
		goto memory_error;

#endif /* JS_CONFIG_CONSOLE_DOCUMENT_WRITE */

	if (!TJSObject_PutDelayCCodeObj(in_thrd, gobj, context_object, classe->fJSGlobalObject_BindFunction,
		classe->fJSGlobalObject_Size_BindFunction))
		goto memory_error;

	if (TJSContext_CheckUseDouble(in_cnt)) {
		/* Math Object */
		if (!JSMathObject_Register(in_thrd, gobj, context_object))
			goto memory_error;
	}
#ifdef SLIM_CONFIG_USE_HBBTV
	DOMExt_OipfObjectFactoryObject_Register(in_thrd, gobj, context_object);
	DOMExt_OipfKeyEventObject_Register(in_thrd, gobj, context_object);
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_OIPFOBJECTFACTORY
	if (!JSHbbTVOipfObjectFactoryObject_Register(in_thrd, gobj, context_object))
			goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_CHANNEL
	if (!JSHbbTVChannelObject_Register(in_thrd, gobj, context_object))
			goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_CHANNEL_CONFIG
	if (!JSHbbTVChannelConfigObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_CHANNEL_LIST
	if (!JSHbbTVChannelListObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_KEYSET
	if (!JSHbbTVKeySetObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_VIDEO_BROADCAST
	if (!JSHbbTVVideoBroadcastObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif

#ifdef SLIM_CONFIG_USE_HBBTV_PROGRAMMECOLLECTION
	if (!JSHbbTVProgrammeCollectionObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif /*SLIM_CONFIG_USE_HBBTV_PROGRAMMECOLLECTION*/

#ifdef SLIM_CONFIG_USE_HBBTV_DOWNLOADCOLLECTION
	if (!JSHbbTVDownloadCollectionObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif /*SLIM_CONFIG_USE_HBBTV_DOWNLOADCOLLECTION*/

#ifdef SLIM_CONFIG_USE_HBBTV_DOWNLOADMANAGER
	if (!JSHbbTVDownloadManagerObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif /*SLIM_CONFIG_USE_HBBTV_DOWNLOADMANAGER*/

#ifdef SLIM_CONFIG_USE_HBBTV_APPMGR
	if (!JSHbbTVApplicationManagerObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_APP
	if (!JSHbbTVApplicationObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_APPPRIVATEDATA
	if (!JSHbbTVApplicationPrivateDataObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_PARENTALRATINGSCHEMECOLLECTION
	if (!JSHbbTVParentalRatingSchemeCollectionObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif /*SLIM_CONFIG_USE_HBBTV_PARENTALRATINGSCHEMECOLLECTION*/
#ifdef SLIM_CONFIG_USE_HBBTV_PARENTALCONTROLMGR
	if (!JSHbbTVParentalControlManagerObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_PARENTALRATINGSCHEME
	if (!JSHbbTVParentalRatingSchemeObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif

#ifdef SLIM_CONFIG_USE_HBBTV_PARENTALRATING
	if (!JSHbbTVParentalRatingObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif	/* SLIM_CONFIG_USE_HBBTV_PARENTALRATING */
#ifdef SLIM_CONFIG_USE_HBBTV_PARENTALRATINGCOLL
	if (!JSHbbTVParentalRatingCollectionObject_Register(in_thrd, gobj, context_object))
		goto memory_error;	
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_PROGRAMME
	if (!JSHbbTVProgrammeObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif

#ifdef SLIM_CONFIG_USE_HBBTV_DOWNLOAD
	if (!JSHbbTVDownloadObject_Register(in_thrd, gobj, context_object))
		goto memory_error;
#endif /*SLIM_CONFIG_USE_HBBTV_DOWNLOAD*/

#ifdef SLIM_CONFIG_USE_HBBTV_CAPABILITIES
		if (!JSHbbTVCapabilitiesObject_Register(in_thrd, gobj, context_object))
			goto memory_error;
#endif	/* SLIM_CONFIG_USE_HBBTV_CAPABILITIES */
#ifdef SLIM_CONFIG_USE_HBBTV_AVCOMPONENT
	if (!JSHbbTVAVComponentObject_Register(in_thrd, gobj, context_object))
			goto memory_error;
#endif
#ifdef SLIM_CONFIG_USE_HBBTV_OIPFCONFIGURATION
			if (!JSHbbTVOipfConfigurationObject_Register(in_thrd, gobj, context_object))
				goto memory_error;
#endif	/* SLIM_CONFIG_USE_HBBTV_OIPFCONFIGURATION */

#ifdef SLIM_CONFIG_USE_HBBTV_CONFIGURATION
	if (!JSHbbTVConfigurationObject_Register(in_thrd, gobj, context_object))
		goto memory_error;

#ifdef SLIM_CONFIG_USE_HBBTV_DISCINFO
			if (!JSHbbTVDiscInfoObject_Register(in_thrd, gobj, context_object))
				goto memory_error;
#endif	/* SLIM_CONFIG_USE_HBBTV_DISCINFO */
#ifdef SLIM_CONFIG_USE_HBBTV_DOWNLOADTRIGGER
		if (!JSHbbTVDownloadTriggerObject_Register(in_thrd, gobj, context_object))
			goto memory_error;
#endif	/* SLIM_CONFIG_USE_HBBTV_DOWNLOADTRIGGER */

#endif /* SLIM_CONFIG_USE_HBBTV_CONFIGURATION */

	/* Constructor */
	if (!JSNumberConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSBooleanConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSArrayConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSStringConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSDateConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSRegExpConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSErrorConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSEvalErrorConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSRangeErrorConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSReferenceErrorConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSSyntaxErrorConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSTypeErrorConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;
	if (!JSURIErrorConstructor_Register(in_thrd, gobj, context_object))
		goto memory_error;

	return gobj;

memory_error:
	return js_obj_nil;
}
