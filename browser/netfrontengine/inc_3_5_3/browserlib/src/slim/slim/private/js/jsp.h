/*
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/* WARNING: DO NOT EDIT! This file is generated automatically. */



/* jsarray.c */

slim_word js_fs_to_index(TFixedString self, TJSContext in_cnt);
slim_word TJSArrayObject_GetLength(TJSThread in_thrd, TJSObject self);
slim_char * TJSArrayObject_NameProc(TJSClass *in_class, TJSObject self);
slim_bool TJSArrayObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr);
slim_bool JSArrayConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj);
TJSObject JSArrayConstructor_GetPrototype(TJSThread in_thrd, TJSObject in_context_object);
TJSObject JSArrayObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
void TJSGlobalObject_Array(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_toLocaleString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_concat(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_join(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_pop(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_push(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_reverse(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_shift(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_slice(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_sort(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_splice(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSArrayPrototype_unshift(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
#ifdef SLIM_CONFIG_USE_HBBTV
void TJSArrayPrototype_indexOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
#endif /* SLIM_CONFIG_USE_HBBTV */
TJSObject JSArrayPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSArrayConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);

/* jsbool.c */

slim_char * TJSBooleanObject_NameProc(TJSClass *in_class, TJSObject self);
void JSBooleanObject_Boolean(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSBooleanPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSBooleanPrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSBooleanPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSBooleanConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
slim_bool JSBooleanConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj);
TJSObject JSBooleanConstructor_GetPrototype(TJSThread self, TJSObject in_context_object);
TJSObject JSBooleanObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, slim_bool in_b);

/* jsclass.c */

slim_bool JS_Initialize(TJSClass *in_class, TI18NConverterClass *in_conv_class);
void JS_Finalize(TJSClass *in_class);
void JS_MakeEmpty(TJSClass *in_class);
slim_int JS_Progress(TJSClass *in_class, slim_int in_max_staytime, slim_int in_thread_staytime);

/* jscontext.c */

void JSContext_Initialize(TJSClass *in_classe);
void JSContext_Finalize(TJSClass *in_classe);
TJSContext JSContext_New(TJSClass *in_class, slim_int in_charset);
void TJSContext_Delete(TJSContext self);
void TJSContext_SetContextObject(TJSContext self, TJSObject in_context_object);
TJSObject TJSContext_ContextObject(TJSContext self);
void TJSContext_SetGObj(TJSContext self, TJSObject in_obj);
void TJSContext_SetPrototype(TJSContext self, slim_int in_ix, TJSObject in_proto);
TJSObject TJSContext_Prototype(TJSContext self, slim_int in_ix);
void TJSContext_SetCharSet(TJSContext self, slim_int in_charset);
void TJSContext_SetParseScriptObject(TJSContext self, TJSObject in_object);
TJSObject TJSContext_ParseScriptObject(TJSContext self);
void TJSContext_SetUserData(TJSContext self, slim_opaque in_user_data);
void TJSContext_SetBehaviorFlag(TJSContext self, slim_int in_flag);
void TJSContext_SetMakeDateStringProc(TJSContext self, jsdate_make_date_string_proc in_proc);
jsdate_make_date_string_proc TJSContext_MakeDateStringProc(TJSContext self);
void TJSContext_SetRegexpVariableNum(TJSContext self, slim_int variable_num);
slim_int TJSContext_RegexpVariableNum(TJSContext self);
TJSContext TJSContextObject_Context(TJSClass *in_class, TJSObject self);
TJSObject JSContextObject_New(TJSClass *in_class, TJSContext in_context);
slim_char * TJSContextObject_NameProc(TJSClass *in_class, TJSObject self);
slim_char * TJSContextObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len);
slim_bool TJSContextObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_bool TJSContextObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr);
slim_int TJSContextObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput);
slim_bool TJSContextObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
slim_bool TJSContextObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop);
slim_int TJSContextObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
slim_int TJSContextObject_Enumerate(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id);
void TJSContextObject_Finalize(TJSClass *in_class, TJSObject in_obj);
void TJSContextObject_GCMark(TJSClass *in_class, TJSObject self);
TJSObject TJSContextObject_GlobalObject(TJSClass *in_class, TJSObject self);
TJSObject TJSContextObject_ObjectPrototype(TJSClass *in_class, TJSObject self);
TJSObject TJSContextObject_FunctionPrototype(TJSClass *in_class, TJSObject self);
TJSObject TJSContextObject_GetPrototype(TJSThread self, TJSObject in_context_object, slim_char *in_s, slim_int in_l, slim_int in_ix);

/* jsdate.c */

void TJSValue_SetTime(TJSValue *self, slim_bool in_valid, slim_time *in_time, TJSContext in_cnt);
slim_char * TJSDateObject_NameProc(TJSClass *in_class, TJSObject self);
slim_int TJSDateObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
void TJSGlobalObject_Date(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDate_parse(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDate_UTC(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool TJSDate_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object);
void TJSDatePrototype_toMiscString(TJSThread in_thrd, TJSObject in_date, slim_int in_type);
void TJSDatePrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_toDateString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_toTimeString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_toLocaleString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_toLocaleDateString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_toLocaleTimeString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_toUTCString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getTime(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getFullYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getUTCFullYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getMonth(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getUTCMonth(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getDate(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getUTCDate(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getDay(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getUTCDay(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getHours(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getUTCHours(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getMinutes(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getUTCMinutes(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getSeconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getUTCSeconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getMilliseconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getUTCMilliseconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_getTimezoneOffset(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setTime(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setMilliseconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setUTCMilliseconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setSeconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setUTCSeconds(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setMinutes(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setUTCMinutes(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setHours(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setUTCHours(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setDate(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setUTCDate(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setMonth(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setUTCMonth(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setFullYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSDatePrototype_setUTCFullYear(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSDatePrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSDateConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
slim_bool JSDateConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj);
TJSObject JSDateConstructor_GetPrototype(TJSThread self, TJSObject in_context_object);
slim_bool TJSDateObject_SlimTime(TJSClass *in_class, TJSObject self, slim_time *out_time);

/* jsdebug.c */

#ifdef JS_CONFIG_CONSOLE
void JSConsole_SetDisplayFlag(TJSClass *in_class, slim_int in_flag);
slim_int JSConsole_DisplayFlag(TJSClass *in_class);
void TJSFunctionObject_Display(TJSClass *in_class, TJSObject self);
void TJSRegArray_Display(TJSClass *in_class, TJSRegArray *self);
#endif
#ifdef JS_CONFIG_CONSOLE
void TJSValue_Display(TJSClass *in_class, TJSValue *self);
#endif /* JS_CONFIG_CONSOLE */
slim_bool JSDebug_Initialize(TJSClass *in_class);
void JSDebug_Finalize(TJSClass *in_class);
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_SetCallFuncName(TJSClass *in_class, TFixedString in_id);
void JSDebug_NotifyCall(TJSThread self, iTJSThread *iself);
void JSDebug_NotifyReturn(TJSThread self, iTJSThread *iself, js_ctype in_ctype, TFixedString in_id);
void JSDebug_NotifyError(TJSClass *in_class);
void JSDebug_NotifyObject(TJSClass *in_class, TJSObject in_obj, slim_char *in_mes);
void JSDebug_ThreadDumpCurrentSource(TJSThread self, iTJSThread *iself);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_ThreadDumpScope(TJSThread self, iTJSThread *iself);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
slim_bool JSDebug_ThreadNotifyAssign(TJSThread self, iTJSThread *iself, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
slim_bool JSDebug_ThreadNotifyBreakPoint(TJSThread self, iTJSThread *iself);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_ThreadNotifyObjectGet(TJSThread self, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_SetDebugPrintProc(TJSClass *in_class, void (*in_printf_proc)(char *in_format, ...), void (*in_debug_proc)(TJSDebugInfo *in_info));
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_NotFunction(TJSThread self, TFixedString in_id, TJSValue *in_value);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_NotConstructor(TJSThread self, TFixedString in_id, TJSValue *in_value);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_FailToObject(TJSThread self, TJSValue *in_value);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_NullAccess(TJSThread self, TJSValue *in_left_value, TJSValue *in_right_value);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_InNotObject(TJSThread self);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_InstanceofNotFunction(TJSThread self);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_NotGenericMethod(TJSThread self, TJSObject in_this);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_OverArrayLength(TJSThread self);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_VariableNotDefined(TJSThread self, TFixedString in_id);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_NoMessage(TJSThread self, slim_int in_message_type);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyErrorMessage_InvalidAssign(TJSClass *in_class, slim_int in_current_line);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyExecute(TJSThread self, iTJSThread *iself, TJSCode *in_code);
#endif
#ifdef SLIM_CONFIG_JS_DEBUG
void JSDebug_NotifyAssign(TJSThread self, iTJSThread *iself, TJSCode *in_code, TJSObject in_obj, TFixedString in_id, TJSValue *in_value);
#endif

/* jserr.c */

slim_char * TJSErrorObject_NameProc(TJSClass *in_class, TJSObject self);
void TJSErrorPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_Error(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
void TJSGlobalObject_EvalError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSEvalErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSEvalErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
void TJSGlobalObject_RangeError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSRangeErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSRangeErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
void TJSGlobalObject_ReferenceError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSReferenceErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSReferenceErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
void TJSGlobalObject_SyntaxError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSSyntaxErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSSyntaxErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
void TJSGlobalObject_TypeError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSTypeErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSTypeErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
void TJSGlobalObject_URIError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSURIErrorPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSURIErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
TJSObject JSErrorConstructor_GetPrototype(TJSThread self, TJSObject in_context_object);
slim_bool JSErrorConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj);
TJSObject JSErrorObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, slim_int in_type);
TJSString TJSErrorObject_MakeString(TJSThread in_thrd, TJSObject in_err);

/* jsfunc.c */

slim_char * TJSArgumentsObject_NameProc(TJSClass *in_class, TJSObject self);
slim_bool TJSArgumentsObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_bool TJSArgumentsObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr);
void TJSArgumentsObject_GCMark(TJSClass *in_class, TJSObject self);
slim_bool JSArgumentsConstructor_Instanceof(TJSClass *in_class, TJSObject self);
slim_bool JSDelayArgumentsObject_New(TJSThread in_thrd, TJSObject in_base_obj, TFixedString in_id, TJSDelayObjectBase *in_delay_obj, TJSValue *out_v);
TJSBindHash JSBindHash_New(slim_int in_num_of_variables);
void TJSBindHash_Delete(TJSBindHash self);
slim_int TJSBindHash_InsertProperty(TJSBindHash self, TFixedString in_prop);
slim_int TJSBindHash_IndexOfProperty(TJSBindHash self, TFixedString in_prop);
slim_char * TJSLocalObject_NameProc(TJSClass *in_class, TJSObject self);
slim_bool JSLocalConstructor_Instanceof(TJSClass *in_classe, TJSObject in_obj);
slim_bool TJSObject_CheckUseHash(TJSClass *in_class, TJSObject in_obj);
TJSBindHash TJSHashObject_BindHash(TJSClass *in_class, TJSObject in_obj);
slim_bool TJSHashObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_bool TJSHashObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr);
slim_int TJSHashObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput);
slim_bool TJSHashObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
slim_int TJSHashObject_ApplyOperator(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, TJSValue *out_value);
TJSDirectAccessor TJSHashObject_PeekDirectAccessor(TJSClass *in_class, TJSObject in_obj);
slim_bool TJSHashObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop);
slim_int TJSHashObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
slim_int TJSHashObject_Enumerate(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id);
void TJSHashObject_Finalize(TJSClass *in_class, TJSObject in_obj);
void TJSHashObject_GCMark(TJSClass *in_class, TJSObject in_obj);
slim_bool TJSObject_InvokeAddVariables(TJSThread in_thrd, TJSObject self, TJSScope in_scope, TJSFunction in_function, TJSObject in_context_object);
TJSObject JSObjectObject_NewFObj(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSObject in_function);
slim_char * TJSFunctionObject_NameProc(TJSClass *in_class, TJSObject self);
slim_char * TJSFunctionObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len);
slim_bool TJSFunctionObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_bool TJSFunctionObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
void TJSFunctionObject_Finalize(TJSClass *in_class, TJSObject self);
slim_bool TJSFunctionObject_Call(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_arg);
slim_bool TJSFunctionObject_Construct(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_arg);
slim_bool TJSFunctionObject_HasInstance(TJSThread in_thrd, TJSObject self, TJSValue *in_v);
void TJSFunctionObject_GCMark(TJSClass *in_class, TJSObject self);
slim_char * TJSCCodeObject_NameProc(TJSClass *in_class, TJSObject self);
slim_bool TJSCCodeObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_bool TJSCCodeObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
slim_bool TJSCCodeObject_Call(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_arg);
slim_bool TJSCCodeObject_Construct(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_arg);
void TJSCCodeObject_Finalize(TJSClass *in_class, TJSObject in_obj);
void TJSCCodeObject_GCMark(TJSClass *in_class, TJSObject self);
TJSFunction TJSFunctionObject_TJSFunction(TJSClass *in_class, TJSObject self);
slim_int TJSFunctionObject_FuncFlag(TJSClass *in_class, TJSObject self);
TJSObject TJSFunctionObject_ContextObject(TJSClass *in_class, TJSObject self);
TJSObject JSFunctionObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSFunction in_function, TJSScope in_scope);
TJSObject JSFunctionObject_NewSS(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSScope in_scope, slim_char *in_args_s, slim_int in_args_len, slim_char *in_s, slim_int in_l, slim_int in_line, slim_int in_codetype, slim_int in_func_flag);
TJSObject JSFunctionObject_NewBin(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSScope in_scope, slim_char *in_s, slim_int in_l, slim_int in_codetype, slim_int in_func_flag);
slim_bool TJSFunctionObject_InvokeCall(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_reg);
slim_bool TJSFunctionObject_InvokeCall_V(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_reg, TJSListVisitN *inout_visit);
slim_bool TJSFunctionObject_InvokeConstruct(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_reg);
slim_bool TJSFunctionObject_InvokeConstruct_V(TJSThread in_thrd, TJSObject in_this, TJSObject self, TJSRegArray *in_reg, TJSListVisitN *inout_visit);
slim_bool TJSFunctionObject_InvokeHasInstance(TJSThread in_thrd, TJSObject self, TJSValue *in_v);
TJSObject JSCCodeObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSObject in_proto, TJSScope in_scope, TJSCCodeInfo *in_ccode_info, slim_opaque in_data);
slim_opaque TJSCCodeObject_PreCheckData(TJSClass *in_class, TJSObject in_obj);
void TJSCCodeObject_SetPreCheckData(TJSClass *in_class, TJSObject self, slim_opaque in_data);
TJSObject TJSCCodeObject_ContextObject(TJSClass *in_class, TJSObject self);
void TJSGlobalObject_Function(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSFunctionInstancePrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
void TJSFunctionPrototype_Prototype(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSFunctionPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
void TJSFunctionPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSFunctionPrototype_call(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSFunctionPrototype_apply(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool TJSFunctionPrototype_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object);

/* jsgc.c */

void JSGC_Collect(TJSClass *in_class, slim_int in_hint);
void TJSObject_SetGCGray(TJSClass *in_class, TJSObject in_obj);

/* jsglobal.c */

void TJSGlobalObject_eval(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_parseInt(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_parseFloat(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_isNaN(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_isFinite(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_escape(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_encodeURI(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_encodeURIComponent(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_unescape(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool JSGlobalObject_reservedURISet(slim_int in_c);
void TJSGlobalObject_decodeURI(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSGlobalObject_decodeURIComponent(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
#ifdef JS_CONFIG_CONSOLE_DOCUMENT_WRITE
void TJSGlobalObject_JS_DP(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
#endif /* JS_CONFIG_CONSOLE_DOCUMENT_WRITE */
TJSObject JSGlobalObject_New(TJSContext in_cnt, TJSThread in_thrd);

/* jslex.c */

slim_int TJSLex_Progress(TJSLex *self, TJSLexArray *in_array, slim_char *in_s, slim_int in_l, slim_int *inout_start_pos, slim_bool in_blocking);
void TJSToken_Delete(TJSToken *in_item);
slim_bool TJSLexArray_InitializeSS(TJSThread in_thrd, TJSLexArray *self, slim_char *in_s, slim_int in_l, slim_int in_line, slim_int in_charset);
void TJSLexArray_Finalize(TJSLexArray *in_array);
slim_bool TJSLex_Initialize(TJSLex *self, TJSLexArray *in_array, TJSThread in_thrd, slim_int in_line, slim_int in_charset);

/* jslist.c */

TJSScope JSScope_New(TJSObject in_car, TJSScope in_cdr);
TJSScope TJSScope_Append(TJSScope self, TJSObject in_obj);
TJSObject TJSScope_Head(TJSScope in_scope);
TJSScope TJSScope_Tail(TJSScope in_scope);
void TJSScope_HT(TJSScope self, TJSObject *out_head, TJSScope *out_tail);
slim_int TJSScope_Use(TJSScope in_scope, slim_int in_c);
void TJSScope_SetAccessor(TJSScope self, TJSDirectAccessor in_accessor);
void TJSScopeList_Initialize(TJSScopeList *self);
void TJSScopeList_Finalize(TJSScopeList *self);
slim_bool TJSScopeList_Append(TJSScopeList *self, TJSObject in_object);
slim_int slim_format_js(slim_char *out_s, TJSString in_s);
TJSString JSString_NewSS(slim_char *in_s, slim_int in_l);
TJSString JSString_NewSSSS(slim_char *in_s1, slim_int in_l1, slim_char *in_s2, slim_int in_l2);
TJSString JSString_NewCS(slim_char *in_s);
TJSString JSString_NewTS(TString in_ts);
TJSString JSString_NewUS(TURLString in_us);
TJSString JSString_NewFS(TFixedString in_fs);
TJSString JSString_NewJS(TJSString in_js);
TJSString TJSString_Duplicate(TJSString self);
slim_int TJSString_GetRefCount(TJSString self);
void TJSString_SetRefCount(TJSString self, slim_int in_c);
slim_int TJSString_Use(TJSString self, slim_int in_c);
slim_char * TJSString_Lock(TJSString self);
slim_char * TJSString_Locate(TJSString self);
slim_int TJSString_Length(TJSString self);
slim_int TJSString_SetLengthX(TJSString self, slim_int in_len);
slim_bool TJSString_MakeI18NInfo(TJSString self, slim_int in_charset);
slim_int TJSString_I18NChars(TJSString self, slim_int in_charset);
void TJSString_I18NCharToOfflen(TJSString self, slim_int in_char_index, slim_int in_charset, slim_int *out_off, slim_int *out_bytes);
TJSString JSString_NewI18NSubString(TJSString self, slim_int in_start_char_index, slim_int in_end_char_index, slim_int in_charset);
slim_int TJSString_IndexOf(TJSString self, TJSString in_str, slim_int in_pos, slim_int in_charset);
void TJSString_StartFormat(TJSString self, TJSStringFormatCookie *out_cookie);
slim_int TJSString_EndFormat(TJSString self, TJSStringFormatCookie *in_cookie);
slim_bool TJSString_FormatInt(TJSString self, TJSStringFormatCookie *inout_cookie, slim_int in_n);
slim_bool TJSString_FormatIntX(TJSString self, TJSStringFormatCookie *inout_cookie, slim_word in_n, slim_int in_radix, slim_char in_padding, slim_int in_min_width, slim_bool in_upper);
slim_bool TJSString_FormatChar(TJSString self, TJSStringFormatCookie *inout_cookie, slim_int in_c);
slim_bool TJSString_FormatWChar(TJSString self, TJSStringFormatCookie *inout_cookie, slim_wchar in_c, slim_int in_charset);
slim_bool TJSString_FormatSS(TJSString self, TJSStringFormatCookie *inout_cookie, slim_char *in_s, slim_int in_len);
slim_bool TJSString_FormatCS(TJSString self, TJSStringFormatCookie *inout_cookie, slim_char *in_s);
slim_bool TJSString_FormatTS(TJSString self, TJSStringFormatCookie *inout_cookie, TString in_s);
slim_bool TJSString_FormatFS(TJSString self, TJSStringFormatCookie *inout_cookie, TFixedString in_s);
slim_bool TJSString_EqualJS(TJSString self, TJSString in_s);
slim_bool TJSString_EqualCS(TJSString self, slim_char *in_s);
slim_bool TJSString_IEqualCS(TJSString self, slim_char *in_s);
slim_bool TJSString_EqualTS(TJSString self, TString in_s);
slim_bool TJSString_FormatJS(TJSString self, TJSStringFormatCookie *inout_cookie, TJSString in_s);
slim_bool TJSString_FormatEscape(TJSString in_ts, TJSStringFormatCookie *inout_cookie, slim_int in_c);
slim_bool TJSString_FormatTJSValue(TJSString self, TJSStringFormatCookie *inout_cookie, TJSValue *in_v);
slim_bool TJSString_FormatTJSTokenX(TJSString self, TJSStringFormatCookie *inout_cookie, TJSToken *in_token);
#ifdef JS_CONFIG_CONSOLE
slim_bool TJSString_FormatTJSRegArray(TJSString self, TJSStringFormatCookie *inout_cookie, TJSRegArray *in_reg);
#endif
slim_int TJSString_CollateJS(TJSString in_s, TJSString in_t, slim_int in_charset);
TFixedString FixedString_NewJS(TJSString in_js);
TFixedString FixedString_NewUint(slim_word in_i);
TFixedString FixedString_NewTJSValue(TJSValue *in_v);
TJSContainerArray JSContainerArray_New(slim_int in_item_size);
void TJSContainerArray_Delete(TJSContainerArray self);
slim_bool TJSCompoArray_Initialize(TJSCompoArray *self, TJSContainerArray in_container, TJSCompoArray *in_caller);
slim_int TJSCompoArray_AppendN(TJSCompoArray *self, void *in_item, slim_int in_n);
void TJSCompoArray_GetItem(TJSCompoArray *self, slim_int in_i, void *out_item);
void TJSCompoArray_SetItem(TJSCompoArray *self, slim_int in_i, void *in_item);
slim_int TJSCompoArray_BeginVisit(TJSCompoArray *self, slim_int in_ix, TJSCompoArrayVisit *out_visit);
slim_bool TStack_Initialize(TStack *self, slim_int in_itemsize);
void TStack_Finalize(TStack *self);
void * TStack_PushSpec(TStack *self, void *in_item);
void * TStack_PopSpec(TStack *self);
void * TStack_PeekTopSpec(TStack *self);
slim_bool TJSOpaqueContainerList_Initialize(TJSOpaqueContainerList *self);
slim_bool TJSOpaqueCompoList_Initialize(TJSOpaqueCompoList *self, TJSOpaqueContainerList *in_container);
void TJSOpaqueCompoList_Finalize(TJSOpaqueCompoList *self);
slim_pix TJSOpaqueCompoList_Append(TJSOpaqueCompoList *self, slim_opaque in_opaque);
void TJSExactTime_Initialize(TJSExactTime *self);
slim_bool TJSExactTime_CurrentTime(TJSExactTime *self, slim_time *out_time);

/* jsmath.c */

slim_char * TJSMathObject_NameProc(TJSClass *in_class, TJSObject self);
void TJSMathObject_abs(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_ceil(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_floor(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_max(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_min(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_random(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_round(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_acos(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_asin(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_atan(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_atan2(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_cos(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_exp(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_log(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_pow(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_sin(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_sqrt(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSMathObject_tan(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSMathObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSMathObject_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);

/* jsnum.c */

slim_char * TJSNumberObject_NameProc(TJSClass *in_class, TJSObject self);
void TJSNumberPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSNumberPrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSNumberPrototype_toLocaleString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSNumberPrototype_toFixed(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSNumberPrototype_toExponential(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSNumberPrototype_toPrecision(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSNumberPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
void TJSGlobalObject_Number(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool TJSNumberConstructor_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object);
slim_bool JSNumberConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
slim_bool JSNumberConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj);
TJSObject JSNumberConstructor_GetPrototype(TJSThread in_thrd, TJSObject in_context_object);
TJSObject JSNumberObject_NewVal(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSValue *in_v);

/* jsobj.c */

void TJSBindCache_CleanObject(TJSClass *in_class, TJSObject in_obj);
void TJSBindCache_CleanBind(TJSClass *in_class, TJSObject in_obj, TFixedString in_id);
slim_bool TJSSingleListContainer_Initialize(TJSSingleListContainer *self, slim_int in_size);
slim_bool TJSSingleList_Initialize(TJSSingleList *self, TJSSingleListContainer *in_container);
void TJSSingleList_Finalize(TJSSingleList *self);
slim_pix TJSSingleList_Next(TJSSingleList *self, slim_pix in_pix);
slim_pix TJSSingleList_Append(TJSSingleList *self, void *in_item);
slim_bool TJSSingleList_BeginVisit(TJSSingleList *self, slim_pix in_pix, TJSSingleListVisit *out_visit);
void * TJSSingleList_VisitNext(TJSSingleList *self, TJSSingleListVisit *inout_visit);
slim_bool TJSObject_BeginVisitN(TJSObjectList *in_list, TJSObject self, TJSListVisitN *out_visit);
void TJSObject_EndVisitN(TJSObjectList *in_list, TJSListVisitN *inout_visit);
iTJSObject * TJSObject_VisitNAt(TJSObjectList *in_list, TJSObject self, TJSListVisitN *inout_visit);
void iTJSBind_Delete(iTJSBind *iself);
void iTJSBind_Remove(iTJSBind *iself);
void iTJSBind_Swap(iTJSBind *self, iTJSBind *bind);
slim_bool TJSObjectSet_Initialize(TJSClass *self);
void TJSObjectSet_Finalize(TJSClass *self);
void TJSObjectSet_MakeEmpty(TJSClass *self);
TJSObject TJSObjectSet_AppendObject(TJSClass *in_class, TJSContext in_cnt, slim_int in_gen);
void TJSObjectSet_RemoveObject(TJSClass *in_class, TJSObject in_obj);
slim_pix TJSObject_AppendBind(TJSClass *in_class, TJSObject in_obj, iTJSBind *in_bind);
slim_pix TJSObject_FindBind(TJSClass *in_class, TJSObject in_obj, TFixedString in_id);
slim_pix TJSObject_ReadBind(TJSClass *in_class, TJSObject in_obj, TFixedString in_id, js_ibind_find_proc in_proc, slim_opaque in_arg);
slim_pix TJSObject_WriteBind(TJSClass *in_class, TJSObject in_obj, TFixedString in_id, js_ibind_find_proc in_proc, slim_opaque in_arg);
slim_int TJSObject_GCUse(TJSClass *in_class, TJSObject in_obj, slim_int in_c);
void TJSObject_SetValue(TJSClass *in_class, TJSObject self, TJSValue *in_v);
void TJSObject_Value(TJSClass *in_class, TJSObject self, TJSValue *out_v);
void TJSObject_SetPrototype(TJSClass *in_class, TJSObject self, TJSObject in_proto);
TJSObject TJSObject_Prototype(TJSClass *in_class, TJSObject self);
void TJSObject_SetClass(TJSClass *in_class, TJSObject self, TJSObjectClass *in_obj_class);
TJSObjectClass * TJSObject_Class(TJSClass *in_class, TJSObject self);
void TJSObject_SetScope(TJSClass *in_class, TJSObject self, TJSScope in_scope);
TJSScope TJSObject_Scope(TJSClass *in_class, TJSObject self);
void TJSObject_SetColor(TJSClass *in_class, TJSObject in_obj, slim_int in_color);
slim_int TJSObject_Color(TJSClass *in_class, TJSObject in_obj);
void TJSObject_OrFlag(TJSClass *in_class, TJSObject in_obj, slim_int in_flag);
void iTJSObject_WriteBarrier(TJSClass *in_class, TJSObject self, iTJSObject *iself, TJSObject in_obj);
void TJSObject_WriteBarrier(TJSClass *in_class, TJSObject self, TJSObject in_obj);
TJSString TJSObject_MakeString(TJSClass *in_class, TJSObject in_obj);

/* jsobjobj.c */

TJSObject JSObject_NewX(TJSClass *in_class, TJSContext in_context, slim_int in_state);
TJSObject JSObject_New(TJSThread in_thrd, slim_int in_state);
TJSObject JSObjectPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_char * TJSObjectObject_NameProc(TJSClass *in_class, TJSObject self);
TJSObject JSObjectObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_char * TJSObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len);
slim_bool TJSObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_bool TJSObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr);
slim_bool TJSObject_PutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, TJSValue *in_v, slim_int in_attr);
slim_bool TJSObject_PutSS_SS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, slim_char *in_s2, slim_int in_l2, slim_int in_attr);
slim_int TJSObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput);
slim_bool TJSObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
slim_int TJSObject_ApplyOperator(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, TJSValue *out_value);
slim_bool TJSObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop);
slim_int TJSObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
slim_int TJSObject_Enumerate(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id);
void TJSObject_Finalize(TJSClass *in_class, TJSObject in_obj);
slim_int TJSObjectObject_DefineGetterSetter(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object);
void TJSGlobalObject_Object(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSObjectPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSObjectPrototype_toLocaleString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSObjectPrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSObjectPrototype_hasOwnProperty(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSObjectPrototype_isPrototypeOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSObjectPrototype_propertyIsEnumerable(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSObjectPrototype___defineGetter__(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSObjectPrototype___defineSetter__(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool TJSObjectPrototype_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object);
slim_char * TJSObject_InvokeNameProc(TJSClass *in_class, TJSObject self);
slim_bool TJSObject_InvokeGet(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_bool TJSObject_InvokeGet_V(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_flag, TJSValue *out_v, TJSListVisitN *inout_visit);
slim_bool TJSObject_InvokeGetSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_len, TJSValue *out_v);
slim_bool TJSObject_InvokeGetIndex(TJSThread in_thrd, TJSObject self, slim_word in_i, TJSValue *out_v);
slim_bool TJSObject_InvokeGetX(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_int TJSObject_InvokeCanPut(TJSThread in_thrd, TJSObject self, TFixedString in_prop, TJSCanPutInfo *out_canput);
slim_bool TJSObject_InvokePut(TJSThread in_thrd, TJSObject self, TFixedString in_prop, TJSValue *in_v);
slim_bool TJSObject_InvokePutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, TJSValue *in_v);
slim_bool TJSObject_InvokePutIndex(TJSThread in_thrd, TJSObject self, slim_word in_i, TJSValue *in_v);
slim_bool TJSObject_InvokePutIndex_SS(TJSThread in_thrd, TJSObject self, slim_word in_i, slim_char *in_s, slim_int in_l);
slim_bool TJSObject_InvokePutX(TJSThread in_thrd, TJSObject self, TFixedString in_prop, TJSValue *in_v, slim_int in_attr);
slim_bool TJSObject_InvokePutXSS(TJSThread in_thrd, TJSObject self, slim_char *in_prop_s, slim_int in_prop_len, TJSValue *in_v, slim_int in_attr);
slim_bool TJSObject_InvokeHasOwnProperty(TJSThread in_thrd, TJSObject self, TFixedString in_prop);
slim_bool TJSObject_InvokeHasProperty(TJSThread in_thrd, TJSObject self, TFixedString in_prop, slim_int in_attr);
slim_bool TJSObject_InvokeHasProperty_V(TJSThread in_thrd, TJSObject self, TFixedString in_prop, TJSListVisitN *inout_visit);
slim_int TJSObject_InvokeApplyOperator(TJSThread in_thrd, TJSObject self, TFixedString in_prop, js_apply_operator_proc in_proc, slim_opaque in_userdata, TJSValue *out_value);
TJSDirectAccessor TJSObject_InvokePeekDirectAccessor(TJSClass *in_class, TJSObject self);
slim_bool TJSObject_InvokeDelete(TJSThread in_thrd, TJSObject self, TFixedString in_prop);
slim_bool TJSObject_InvokeDeleteIndex(TJSThread in_thrd, TJSObject self, slim_word in_i);
slim_int TJSObject_InvokeDefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
slim_int TJSObject_InvokeFirstEnumObject(TJSThread in_thrd, TJSObject self, TJSObject *out_first_object);
slim_int TJSObject_InvokeEnumerate(TJSThread in_thrd, TJSObject self, TJSEnumCookie *inout_enum, TFixedString *out_next_id);
void TJSObject_InvokeFinalize(TJSClass *in_class, TJSObject self);
slim_bool TJSObject_InvokeIsUndetectable(TJSClass *in_class, TJSObject self);
slim_int TJSObject_InvokeDefineGetterSetter(TJSThread in_thread, TJSObject self, TFixedString in_prop, TJSObject in_getter_object, TJSObject in_setter_object);
void TJSObject_ResetClass(TJSClass *in_class, TJSObject self, slim_bool in_finalize);
slim_char * TJSDormantObject_NameProc(TJSClass *in_class, TJSObject self);
slim_char * TJSDormantObject_TypeofProc(TJSClass *in_class, TJSObject self, slim_int *out_len);
slim_bool TJSDormantObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_bool TJSDormantObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr);
slim_int TJSDormantObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput);
slim_bool TJSDormantObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
slim_bool TJSDormantObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop);
slim_int TJSDormantObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
slim_int TJSDormantObject_Enumerate(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id);
void TJSDormantObject_Finalize(TJSClass *in_class, TJSObject in_obj);
TJSObject JSObject_NewVal(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSValue *in_s);
TJSObject TJSObject_RegisterCConsObj(TJSThread in_thrd, TJSObject self, TJSObject in_context_object, TJSObject in_prototype, TJSCCodeTable *in_tbl);
slim_bool TJSObject_InvokeNewDelayObject(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSDelayObjectBase *in_delay_obj, TJSValue *out_v);
slim_bool JSDelayObject_New(TJSThread in_thrd, TJSObject in_base_obj, TFixedString in_id, TJSDelayObjectBase *in_delay_obj, TJSValue *out_v);
slim_bool JSDelayPrototype_New(TJSThread in_thrd, TJSObject in_function_obj, TFixedString in_id, TJSDelayObjectBase *in_delay_obj, TJSValue *out_v);
slim_bool TJSObject_PutDelayCCodeObj(TJSThread in_thrd, TJSObject self, TJSObject in_context_object, TJSDelayCCodeObject *in_obj, slim_int in_size);
slim_bool JSDelayCCodeObject_New(TJSThread in_thrd, TJSObject in_proto_obj, TFixedString in_id, TJSDelayObjectBase *in_delay_obj, TJSValue *out_v);
slim_bool TJSObject_PutDelayCConsObj(TJSThread in_thrd, TJSObject self, TJSObject in_context_object, TJSDelayCConsObject *in_obj);
slim_bool JSDelayCConsObject_New(TJSThread in_thrd, TJSObject in_gobj, TFixedString in_id, TJSDelayObjectBase *in_delay_obj, TJSValue *out_v);
#if 0
void TJSObject_Display(TJSObject self);
#endif

/* jsparse.c */

void TJSCode_Delete(TJSCode *in_item, slim_int in_func_flag);
TJSFunction JSFunction_NewSS(TJSThread in_thrd, slim_char *in_args_s, slim_int in_args_len, slim_char *in_s, slim_int in_l, slim_int in_line, slim_int in_type, slim_int in_func_flag);
void TJSFunction_GCMark(TJSFunction in_function);
void TJSFunction_SetGCFlag(TJSFunction self);
slim_int TJSFunction_Use(TJSFunction self, slim_int in_count);
slim_int TJSFunction_CodeType(TJSFunction self);
TFixedString TJSFunction_FuncName(TJSFunction self);
void TJSFunction_OrFlag(TJSFunction self, slim_int in_flag);
slim_int TJSFunction_Flag(TJSFunction self);
#ifndef SLIM_CONFIG_JS_DISABLE_SOURCE_TEXT
void TJSFunction_SetSourceOfflen(TJSFunction self, slim_int in_off, slim_int in_len);
TJSString TJSFunction_SourceString(TJSFunction self);
slim_char * TJSFunction_LockSourceString(TJSFunction self, slim_int *out_len);
void TJSFunction_UnlockSourceString(TJSFunction self);
#endif
void TJSFunction_GetItem(TJSFunction self, slim_int in_index, TJSCode *out_code);
slim_int TJSFunction_BeginVisit(TJSFunction self, slim_int in_index, TJSFunctionCodeVisit *out_visit);
void TJSFunction_EndVisit(TJSFunction self, TJSFunctionCodeVisit *in_visit);
TJSIDList * TJSFunction_ArgLock(TJSFunction self);
TJSIDList * TJSFunction_LocalLock(TJSFunction self);
TJSFunctionList * TJSFunction_FunctionLock(TJSFunction self);
TJSIDList * TJSFunction_ArgLocate(TJSFunction self);
TJSIDList * TJSFunction_LocalLocate(TJSFunction self);
TJSFunctionList * TJSFunction_FunctionLocate(TJSFunction self);
TJSString TJSFunction_MakeString(TJSFunction self);
slim_int TJSFunction_NumOfVariables(TJSFunction self);
slim_bool TJSFunction_AddVariablesToBindHash(TJSFunction self, TJSBindHash in_hash, TJSClass *in_class);
slim_int TJSFunction_Serialize(TJSFunction self, slim_char **inout_dst, slim_int *inout_len);
slim_int JSFunction_NewBin(TJSThread in_thrd, slim_char *in_s, slim_int in_len, slim_int in_type, slim_int in_func_flag, TJSFunction *out_function);
#ifdef SLIM_CONFIG_JS_DEBUG
void TJSFunction_DumpCode(TJSClass *in_class, TJSFunction in_function);
#endif
#ifdef JS_CONFIG_CONSOLE
slim_bool TJSString_FormatTJSCode(TJSString self, TJSStringFormatCookie *inout_cookie, TJSFunction in_function, TJSCode *in_v);
#endif /* JS_CONFIG_CONSOLE */
#ifdef JS_CONFIG_CONSOLE
void TJSFunction_Display(TJSClass *in_class, TJSFunction in_function);
#endif /* JS_CONFIG_CONSOLE */
void TJSThread_ParseScript(TJSThread in_thread, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSThread JSThread_NewAndStartProgressiveParse(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line, slim_int in_codetype, slim_int in_func_flag);

/* jsparse_table.c */


/* jsregary.c */

slim_bool TJSRegArray_GetItemRef(TJSRegArray *self, slim_int in_i, TJSObject *out_obj, TFixedString *out_id);
slim_bool TJSRegArray_Initialize(TJSRegArray *self, TJSRegContainerArray in_container, TJSRegArray *in_caller);
slim_int TJSRegArray_Put(TJSThread in_thrd, TJSRegArray *self, TJSValue *in_v);
slim_int TJSRegArray_PutJS(TJSRegArray *self, TJSString in_ts);
slim_int TJSRegArray_PutSS(TJSRegArray *in_reg, slim_char *in_s, slim_int in_l);
TJSValue * TJSRegArray_LockItem(TJSRegArray *self, slim_int in_i);
void TJSRegArray_UnlockItem(TJSRegArray *self, slim_int in_i);
TJSValue * TJSRegArray_LocateItem(TJSRegArray *self, slim_int in_i);
void TJSRegArray_UnlocateItem(TJSRegArray *self, slim_int in_i);
void TJSRegArray_SetItem(TJSRegArray *self, slim_int in_i, TJSValue *in_v);
void TJSRegArray_GetItem(TJSRegArray *self, slim_int in_i, TJSValue *out_v);
void TJSRegArray_TidyLastN(TJSRegArray *self, slim_int in_n);
slim_bool TJSRegArray_SetLength(TJSRegArray *self, slim_int in_l);
slim_bool TJSRegArray_ConcatArg(TJSThread in_thrd, TJSRegArray *in_dst, TJSRegArray *in_src);
void TJSRegArray_TidyArg(TJSRegArray *self);
void TJSRegArray_TidyLast(TJSRegArray *self);
slim_bool TJSRegArray_TidyLastToBoolean(TJSRegArray *self);
slim_bool TJSRegArray_ToPrimitive(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, slim_int in_hint);
TJSString TJSRegArray_ToString(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i);
TJSString TJSRegArray_ToStringDefaultSS(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, slim_char *in_s, slim_int in_l);
TJSString TJSRegArray_ToStringUndefinedSS(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, slim_char *in_s, slim_int in_l);
slim_bool TJSRegArray_ToNumber(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, TJSValue *out_v);
slim_bool TJSRegArray_ToNumberDefault(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, TJSValue *inout_v);
slim_bool TJSRegArray_ToNumberUndefined(TJSThread in_thrd, TJSRegArray *in_reg, slim_int in_i, TJSValue *inout_v);
slim_bool TJSRegArray_ToBoolean(TJSRegArray *in_reg, slim_int in_i);
TJSString TJSRegArray_MakeString(TJSRegArray *in_reg, slim_int in_i);
TJSString TJSRegArray_MakeConcatString(TJSRegArray *in_reg, slim_int in_st, slim_int in_ed, slim_char *in_s, slim_int in_l);
void TJSRegArray_SetResult(TJSThread in_thrd, TJSRegArray *self, TJSValue *in_v);

/* jsregexp.c */

slim_char * TJSRegExpObject_NameProc(TJSClass *in_class, TJSObject self);
void TJSRegExpObject_Finalize(TJSClass *in_class, TJSObject self);
slim_bool JSRegExpObject_UpdateStaticVariables(TJSThread in_thrd, TJSObject in_context_object, TRegExpResult *in_result);
void TJSRegExpPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSRegExpPrototype_compile(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSRegExpPrototype_exec(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSRegExpPrototype_test(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSRegExpPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
void JSRegExpObject_RegExp(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool JSRegExpConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
TRegExp JSRegExp_NewTS(TJSThread in_thrd, TJSString in_pattern, TJSString in_flag);
slim_bool JSRegExpConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj);
TJSObject JSRegExpConstructor_GetPrototype(TJSThread self, TJSObject in_context_object);
TJSObject JSRegExpObject_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TRegExp in_regexp, TJSString in_pattern);
slim_bool TJSRegExpObject_UpdateProperties(TJSThread in_thrd, TJSObject in_this, TRegExp in_regexp, TJSString in_pattern);
TRegExp TJSRegExpObject_RegExp(TJSClass *in_class, TJSObject self);
slim_int TJSRegExpObject_PutLastIndex(TJSThread in_thrd, TJSObject self, slim_int in_i);
slim_int TJSRegExpObject_GetLastIndex(TJSThread in_thrd, TJSObject self);
void TJSRegExpObject_xxx(TJSThread in_thrd, TJSObject in_this, TRegExp in_reg_exp, TJSObject in_function, TJSString in_text, slim_int in_xxx);

/* jsresolve.c */

void JS_SetClassTables(TJSClass *in_class);

/* jsspell.c */


/* jsstr.c */

slim_char * TJSStringObject_NameProc(TJSClass *in_class, TJSObject self);
slim_bool TJSStringObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v);
slim_bool TJSStringObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr);
slim_bool TJSStringObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop);
slim_int TJSStringObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry);
void TJSStringObject_Finalize(TJSClass *in_class, TJSObject self);
void TJSGlobalObject_String(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringConstructor_fromCharCode(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool TJSStringConstructor_Initialize(TJSThread in_thrd, TJSObject self, TJSObject in_context_object);
void TJSStringPrototype_toString(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_valueOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_charAt(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_charCodeAt(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_concat(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_indexOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_lastIndexOf(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_localeCompare(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_slice(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_substring(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_substr(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_split(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_replace(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_match(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_search(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_toLowerCase(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_toLocaleLowerCase(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_toUpperCase(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_toLocaleUpperCase(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_anchor(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_link(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_fontcolor(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_fontsize(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_big(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_blink(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_bold(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_fixed(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_italics(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_small(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_strike(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_sub(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
void TJSStringPrototype_sup(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
TJSObject JSStringPrototype_New(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state);
slim_bool JSStringConstructor_Register(TJSThread in_thrd, TJSObject in_obj, TJSObject in_context_object);
slim_bool JSStringConstructor_Instanceof(TJSClass *in_class, TJSObject in_obj);
TJSObject JSStringConstructor_GetPrototype(TJSThread self, TJSObject in_context_object);
TJSObject JSStringObject_NewJS(TJSThread in_thrd, TJSObject in_context_object, slim_int in_state, TJSString in_js);

/* jsthread.c */

void JSThread_Initialize(TJSClass *in_class);
void JSThread_Finalize(TJSClass *in_class);
void TJSThread_SetCType(TJSThread self, js_ctype in_ctype);
void TJSThread_CValue(TJSThread self, TJSValue *out_v);
void TJSThread_DeleteCValue(TJSThread self);
void TJSThread_SetCallType(TJSThread self, slim_int in_calltype);
void TJSThread_SetFrameUserData(TJSThread self, slim_int in_i, slim_opaque in_data);
slim_opaque TJSThread_FrameUserData(TJSThread self, slim_int in_i);
void TJSThread_SetFrameUserDataDeleteProc(TJSThread self, jsframe_userdata_delete_proc in_delete_proc);
jsframe_userdata_delete_proc TJSThread_FrameUserDataDeleteProc(TJSThread self);
void TJSThread_FrameSetDebugData(TJSThread self, slim_opaque in_ddata);
void TJSThread_SetUserData(TJSThread self, slim_opaque in_opaque);
slim_bool TJSThread_IsProgress(TJSThread self);
slim_int TJSThread_ProgressLimitTime(TJSThread self);
slim_bool TJSThread_CheckError(TJSThread self);
void TJSThread_SetMemoryError(TJSThread self);
void TJSThread_SetUserErrorObject(TJSThread self, TJSObject in_err_obj);
void TJSThread_SetNativeError(TJSThread self, slim_int in_err_type);
void TJSThread_SetSyntaxError_Info(TJSThread self, TJSSyntaxErrorInfo *in_info);
void TJSThread_SetSyntaxError_InvalidAssign(TJSThread self);
void TJSThread_SetTypeError_Function(TJSThread self, TFixedString in_id, TJSValue *in_value);
void TJSThread_SetTypeError_Constructor(TJSThread self, TFixedString in_id, TJSValue *in_value);
void TJSThread_SetTypeError_ToObject(TJSThread self, TJSValue *in_value);
void TJSThread_SetTypeError_NullDot(TJSThread self, TJSValue *in_vp1, TJSValue *in_vp2);
void TJSThread_SetTypeError_In(TJSThread self);
void TJSThread_SetTypeError_Instanceof(TJSThread self);
void TJSThread_SetTypeError_NonGenericMethod(TJSThread self, TJSObject in_obj);
void TJSThread_SetTypeError_PropertyIsNotObject(TJSThread self, slim_char *in_prop);
void TJSThread_SetTypeError_Apply(TJSThread self);
void TJSThread_SetRangeError_Length(TJSThread self);
void TJSThread_SetRangeError_Precision(TJSThread self, slim_int in_p);
void TJSThread_SetRangeError_Radix(TJSThread self, slim_int in_r);
void TJSThread_SetReferenceError_Notdefined(TJSThread self, TFixedString in_id);
void TJSThread_SetURIError_InvalidURI(TJSThread self);
void TJSThread_BeginVisitCode(TJSThread self);
void TJSThread_EndVisitCode(TJSThread self);
TJSThread TJSThread_Next(TJSClass *in_class, TJSThread self);
TJSRegArray * TJSThread_LockReg(TJSThread self);
TJSFrame * TJSThread_LockFrame(TJSThread self);
TJSFrameArray * TJSThread_LockStack(TJSThread self);
void TJSThread_RequestGetter(TJSThread self, TJSObject in_this, TJSObject in_getter);
void TJSThread_RequestSetter(TJSThread self, TJSObject in_this, TJSObject in_setter_object, TJSValue *in_assign_value);
TJSThread JSThread_New(TJSContext in_cnt);
TJSThread JSThread_NewSS(TJSContext in_cnt, slim_char *in_s, slim_int in_len, slim_int in_line, slim_int in_codetype, slim_int in_func_flag, TJSScope in_scope);
void TJSThread_Delete(TJSThread self);
void TJSThread_ObjectPoolSetHash(TJSThread self, TJSObject in_obj, TJSFunction in_function);
TJSObject TJSThread_ObjectPoolGetHash(TJSThread self);
void TJSThread_ObjectPoolMakeEmpty(TJSThread self);
slim_bool TJSThread_ThrowError(TJSThread self);
slim_bool TJSThread_Begin(TJSThread self);
void TJSThread_End(TJSThread self);
slim_bool TJSThread_InvokeCall(TJSThread self, TJSObject in_this, TJSObject in_function);
slim_int TJSThread_Progress(TJSThread self, slim_int in_max_staytime);
slim_bool TJSThread_PushFrame(TJSThread self, TJSFrame *in_state);
void TJSThread_Return(TJSThread self);
void TJSThread_ReturnSet(TJSThread self, TJSValue *in_v);
void TJSThread_ReturnSetBool(TJSThread self, slim_bool in_b);
void TJSThread_ReturnSetObj(TJSThread self, TJSObject in_obj);
void TJSThread_ReturnSetTS(TJSThread self, TJSString in_ts);
void TJSThread_ReturnSetUndefined(TJSThread self);
void TJSThread_ReturnSetNull(TJSThread self);
void TJSThread_ReturnSetNaN(TJSThread self);
void TJSThread_ReturnSetInt(TJSThread self, slim_int in_i);
slim_bool TJSThread_ReturnPutSS(TJSThread self, slim_char *in_s, slim_int in_l);
void TJSThread_WouldBlock(TJSThread self);
void TJSThread_IOSleep(TJSThread self);
void TJSThread_ClearBreakProgress(TJSThread self);
void TJSThread_SetIgnoreTimeout(TJSThread self);
void TJSThread_ResetElapsedTime(TJSThread self);
slim_bool TJSThread_CheckRecursion(TJSThread self, TJSObject in_this, TJSObject in_function);
slim_int TJSThread_Result(TJSThread self, TJSValue *out_v);
TJSObject TJSThread_ContextObject(TJSThread self);
slim_int TJSThread_CurrentLine(TJSThread self);
#ifdef JS_CONFIG_CONSOLE
void TJSThread_Display(TJSClass *in_class, TJSThread self);
#endif /* JS_CONFIG_CONSOLE */
#ifdef JS_CONFIG_CONSOLE
void TJSThread_DisplayResult(TJSClass *in_class, TJSThread self);
#endif /* JS_CONFIG_CONSOLE */

/* jstoken.c */


/* jsutil.c */

slim_int js_i18n_ucs2_ctype(slim_int in_value);
slim_int CharSet_CheckSpace(slim_char *in_s, slim_int in_l, slim_int in_charset);
void CharSet_SkipBlank(slim_char **inout_s, slim_int *inout_l, slim_int in_charset);
void js_i18n_skipspace(slim_char **inout_s, slim_int *inout_len, slim_int in_charset);
void slim_ss_chopchar(slim_char **inout_s, slim_int *inout_l, slim_int in_c);
slim_double js_util_exp10i(slim_int in_n);
void js_util_parseint(slim_char *in_s, slim_int in_l, slim_int in_radix, TJSContext in_cnt, slim_char **out_s, slim_int *out_l, TJSValue *out_v);
void js_util_parsefloat(slim_char *in_s, slim_int in_l, TJSContext in_cnt, slim_char **out_s, slim_int *out_l, TJSValue *out_v);
void js_util_tonumber(slim_char *in_s, slim_int in_l, TJSContext in_cnt, slim_char **out_s, slim_int *out_l, TJSValue *out_v);
slim_double js_double_tointeger(slim_double in_dbl);
slim_char js_itoc(slim_int i);
slim_int js_double_tostring(slim_double in_dbl, slim_int in_radix, slim_char *out_s);
slim_int js_double_tofixed(slim_double in_dbl, slim_int in_count, slim_char *out_s);
slim_int js_double_toexponential(slim_double in_dbl, slim_int in_count, slim_char *out_s);
slim_int js_double_toprecision(slim_double in_dbl, slim_int in_pre, slim_char *out_s);
TJSString js_util_escape(slim_char *in_s, slim_int in_l, slim_int in_charset, TI18NConverterClass *in_conv_class);
TJSString js_util_unescape(slim_char *in_s, slim_int in_l, slim_int in_arch_charset, slim_int in_org_charset, TI18NConverterClass *in_conv_class);
slim_int js_util_encodeuri(slim_char *in_s, slim_int in_l, slim_int in_charset, TI18NConverterClass *in_conv_class, slim_ctype_proc in_none_escape_proc, TJSString *out_encoded);
slim_int js_util_decodeuri(slim_char *in_s, slim_int in_l, slim_int in_charset, TI18NConverterClass *in_conv_class, slim_bool (*in_is_reserved_proc)(slim_int in_c), TJSString *out_decoded);
slim_int js_util_format(slim_char *out_s, slim_int out_l, slim_char *in_format, slim_opaque in_arg);
void slim_jsutil_offlen_union(slim_offlen *in_offlen1, slim_offlen *in_offlen2, slim_offlen *out_offlen);

/* jsval.c */

slim_char * TJSValue_TypeCSLength(TJSValue *self, slim_int *out_len);
void TJSValue_FromDouble(TJSValue *out_dst, slim_int in_type, slim_double in_dbl);
slim_double TJSValue_ToDouble(TJSValue *in_v);
slim_bool TJSValue_IsPositive(TJSValue *in_s);
slim_int TJSValue_Sign(TJSValue *in_s, TJSContext in_cnt);
void TJSValue_ToNumber(TJSValue *in_s, TJSContext in_cnt, TJSValue *out_dst);
void TJSValue_ToInteger(TJSValue *in_s, TJSContext in_cnt, TJSValue *out_dst);
slim_bool TJSValue_IsInteger(TJSValue *in_s);
slim_bool TJSValue_IsOddInteger(TJSValue *in_s);
void TJSValue_AdjustInt(TJSValue *inout_v0, TJSValue *inout_v1, slim_int in_i, TJSContext in_cnt);
slim_int TJSValue_ToInt32(TJSValue *in_s, TJSContext in_cnt);
slim_bool TJSValue_ClipInt32(TJSValue *in_v, slim_int *out_i);
slim_word TJSValue_ToUint32(TJSValue *in_v, TJSContext in_cnt);
slim_int TJSValue_ToUint16(TJSValue *in_v, TJSContext in_cnt);
void TJSValue_SetLength(TJSValue *self, slim_word in_len, TJSContext in_cnt);
slim_bool TJSValue_ToLength(TJSValue *in_v, TJSContext in_cnt, slim_word *out_len);
slim_word TJSValue_NormalizeIndex(TJSValue *in_v, slim_word in_l);
slim_word TJSValue_NormalizeLength(TJSValue *in_v, slim_word in_max);
slim_bool TJSValue_ToBoolean(TJSValue *in_s);
TJSString TJSValue_MakeString(TJSValue *in_v);
TJSString TJSValue_ToString(TJSValue *in_v);
#ifdef SLIM_CONFIG_USE_HBBTV
TString TJSValueString_ToTString(TJSValue *in_v);
#endif
void TJSValue_SetNTS(TJSValue *self, TJSString in_js);
slim_bool TJSValue_DeleteNTS(TJSValue *self);
TJSObject TJSValue_FObj(TJSValue *in_s);
slim_bool TJSValue_Use(TJSValue *in_item, TJSValue *out_item);
void TJSValue_Delete(TJSValue *in_item);
void TJSValue_additionNumber(TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst);
slim_bool TJSValue_addition(TJSThread in_thrd, TJSValue *in_s0, TJSValue *in_s1, TJSValue *out_dst);
slim_bool TJSValue_strictEqual(TJSValue *in_s0, TJSValue *in_s1, TJSValue *out_dst);
void TJSValue_abstractLess(TJSThread in_thrd, TJSValue *in_s0, TJSValue *in_s1, TJSContext in_cnt, TJSValue *out_dst);
void TJSValue_unaryMinus(TJSValue *in_s0, TJSContext in_cnt, TJSValue *out_dst);
void TJSValue_floor(TJSValue *in_s, TJSContext in_cnt, TJSValue *out_dst);
slim_int TJSValue_abs1(TJSValue *in_s);
slim_bool TJSValue_ApplyBinaryOperator(TJSThread in_thrd, slim_int in_type, TJSValue *in_s0, TJSValue *in_s1, TJSValue *out_dst);
slim_bool TJSValue_ApplyUnaryOperator(slim_int in_type, TJSValue *in_s0, TJSContext in_cnt, TJSValue *out_dst);
slim_int js_format_jsvalue(slim_char *out_s, TJSValue *in_value);
slim_int js_format_jstoken(slim_char *out_s, TJSToken *in_token);
slim_char * JSToken_IDToCS(slim_int in_type);
