/*
	widgetjsglue.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_WIDGETJSGLUE_H_PRIVATE
#define SLIM_WIDGETJSGLUE_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#include <slim/widget/widgetplayer/widget/jscustom.h>

#ifdef SLIM_CONFIG_LOOM

extern SII_ROM jsbFNativeFunctionProc nivFJSCustomCCode__construct__ProcArray[];

#define SLIM_JSCUSTOMGLUEVALUE_TYPE_INTGER				jsFValue_TYPE_NUMBER_INTEGER
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_DOUBLE				jsFValue_TYPE_NUMBER_DOUBLE
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_BOOLEAN_TRUE		jsFValue_TYPE_BOOLEAN_TRUE
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_BOOLEAN_FALSE		jsFValue_TYPE_BOOLEAN_FALSE
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_STRING				jsFValue_TYPE_STRING
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_OBJECT				jsFValue_TYPE_OBJECT
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_UNDEFINED			jsFValue_TYPE_UNDEFINED
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_NAN					jsFValue_TYPE_NUMBER_NAN
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_POSITIVEINFINITY	jsFValue_TYPE_NUMBER_POSITIVE_INFINITY
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_NEGATIVEINFINITY	jsFValue_TYPE_NUMBER_NEGATIVE_INFINITY
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_NULL				jsFValue_TYPE_NULL

#define TJSGlueValue jsFValue
#define TJSGlueValue_Type(val)						jsFValue_Type(*val)
#define TJSGlueValue_SetNull(val)					TDOMValue_SetNull(val)
#define TJSGlueValue_IsNull(val)					TDOMValue_IsNull(val)
#define TJSGlueValue_SetBool(val,bool)				TDOMValue_SetBool(val,bool)
#define TJSGlueValue_Bool(val)						TDOMValue_GetBool(val)
#define TJSGlueValue_IsBool(val)					TDOMValue_IsBool(val)
#define TJSGlueValue_IsTrue(val)					TDOMValue_IsTrue(val)
#define TJSGlueValue_IsFalse(val)					TDOMValue_IsFalse(val)
#define TJSGlueValue_Int(val)						TDOMValue_GetInt(val)
#define TJSGlueValue_IsInt(val)						TDOMValue_IsInt(val)
#define TJSGlueValue_Double(val)					TDOMValue_GetDouble(val)
#define TJSGlueValue_IsDouble(val)					TDOMValue_IsDouble(val)
#define TJSGlueValue_IsFinite(val)					TDOMValue_IsFinite(val)
#define TJSGlueValue_IsNumber(val)					TDOMValue_IsNumber(val)
#define TJSGlueValue_SetObj(val,classe,obj)			TDOMValue_SetObj(val,classe,obj)
#define TJSGlueValue_Obj(val)						TDOMValue_GetObj(val)
#define TJSGlueValue_ObjClass(value)				TDOMValue_GetObjClass(value)
#define TJSGlueValue_IsObj(val)						TDOMValue_IsObj(val)
#define TJSGlueValue_IsString(val)					TDOMValue_IsDOMString(val)
#define TJSGlueValue_JS(thread,val)					TDOMValue_ToDOMString(thread,val)
#define TJSGlueValue_SetUndefined(val)				TDOMValue_SetUndefined(val)
#define TJSGlueValue_IsUndefined(val)				TDOMValue_IsUndefined(val)
#define TJSGlueValue_Delete(val)					TDOMValue_Delete(val)
#define TJSGlueValue_IsNaN(val)						jsFValue_IsNumberNaN(*val)
#define TJSGlueValue_SetNaN(val)					*((jsFValue*)val)=jsFValue_ValueOfNumberNaN();
#define TJSGlueValue_IsNegativeInfinity(val)		jsFValue_IsNumberNegativeInfinity(*val)
#define TJSGlueValue_SetNegativeInfinity(val)		*((jsFValue*)val)=jsFValue_ValueOfNumberNegativeInfinity()
#define TJSGlueValue_IsPositiveInfinity(val)		jsFValue_IsNumberPositiveInfinity(*val)
#define TJSGlueValue_SetPositiveInfinity(val)		*((jsFValue*)val)=jsFValue_ValueOfNumberPositiveInfinity()
#define TJSGlueValue_FObj(val)						TDOMValue_FObj(val)
#define TJSGlueValue_Delete(val)					TDOMValue_Delete(val)
#define TJSGlueValue_DeleteNTS(val)					TDOMValue_DeleteNewDOMString(val)
#define TJSGlueValue_MakeString(thread,val)			TDOMValue_MakeDOMString(thread,val)
#define TJSGlueValue_ToString(val)					TDOMValue_ToDOMString(val)
#define TJSGlueValue_ToBoolean(value)				TDOMValue_ToBoolean(value)
#define TJSGlueValue_ToInt32(value, cnt)			TDOMValue_ToInt32(value, cnt)
#define TJSGlueValue_ToDouble(value)				TDOMValue_ToDouble(value)
#define TJSGlueValue_RawValue(value)				sii_reint_cast(jsFValue *, value)

#define TJSObject_IsFunction(js_class,obj)			jsFCellObject_ImplementsCall((jsFCellObject*)obj)
#define JSObject_NewY(js_class,context,state)		JSObject_NewX(js_class,sii_reint_cast(jsbFHostContext*,context->fHostContext))

#define TJSGlueRegArray jsFState
#define TJSGlueRegArray_Length(reg)					TDOMArgs_Length(reg)
#define TJSGlueRegArray_GetItem(reg,i,val)			TDOMArgs_GetItem(reg,i,val)
#define TJSGlueRegArray_ToString(thread,reg,i)		TDOMArgs_ToString(thread,reg,i)
#define TJSGlueRegArray_ToBoolean(thread,reg,i)		TDOMArgs_ToBoolean(thread,reg,i)
#define TJSGlueRegArray_ToNumber(thread,reg,i,num)	TDOMArgs_ToNumber(thread,reg,i,num)
#define TJSGlueRegArray_MakeEmpty(reg)				/* todo */
#define TJSGlueRegArray_PutSS(reg,str,len)			/* todo */

#define js_double_tostring(dbl,radix,s)				jsutil_finite_toString(dbl,radix,s)

slim_int TJSObject_InvokeFirstEnumObject(TJSThread in_thrd, TJSObject self, TJSObject *out_first_object);
slim_int TJSObject_InvokeEnumerate(TJSThread in_thrd, TJSObject self, TJSEnumCookie *inout_enum, TFixedString *out_next_id);

sii_bool JSCustom_ToStringProgressiveNth(jsFState *in_js, jsFValue *in_this, sii_int in_nargs, sii_int in_index);
sii_bool JSCustom_ToStringProgressive0(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool JSCustom_ToStringProgressive1(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);
sii_bool JSCustom_ToStringProgressive2(jsFState *in_js, jsFValue *in_this, sii_int in_nargs);

#else /* start !SLIM_CONFIG_LOOM */

#define SLIM_JSCUSTOMGLUEVALUE_TYPE_INTGER				JS_PRM_INT
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_DOUBLE				JS_PRM_DOUBLE
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_BOOLEAN				JS_PRM_BOOL
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_STRING				JS_PRM_STRING
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_OBJECT				JS_PRM_OBJECT
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_UNDEFINED			JS_PRM_UNDEFINED
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_NAN					JS_PRM_NAN
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_POSITIVEINFINITY	JS_PRM_POSITIVEINFINITY
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_NEGATIVEINFINITY	JS_PRM_NEGATIVEINFINITY
#define SLIM_JSCUSTOMGLUEVALUE_TYPE_NULL				JS_PRM_NULL

#define TJSGlueValue TJSValue
#define TJSGlueValue_Type(val)						TJSValue_Type(val)
#define TJSGlueValue_SetNull(val)					TJSValue_SetNull(val)
#define TJSGlueValue_IsNull(val)					TJSValue_IsNull(val)
#define TJSGlueValue_SetBool(val,bool)				TJSValue_SetBool(val,bool)
#define TJSGlueValue_Bool(val)						TJSValue_GetBool(val)
#define TJSGlueValue_IsBool(val)					TJSValue_IsBool(val)
#define TJSGlueValue_IsTrue(val)					TJSValue_IsTrue(val)
#define TJSGlueValue_IsFalse(val)					TJSValue_IsFalse(val)
#define TJSGlueValue_Int(val)						TJSValue_Int(val)
#define TJSGlueValue_IsInt(val)						TJSValue_IsInt(val)
#define TJSGlueValue_Double(val)					TJSValue_GetDouble(val)
#define TJSGlueValue_IsDouble(val)					TJSValue_IsDouble(val)
#define TJSGlueValue_IsFinite(val)					TJSValue_IsFinite(val)
#define TJSGlueValue_IsNumber(val)					TJSValue_IsNumber(val)
#define TJSGlueValue_SetObj(val,classe,obj)			TJSValue_SetObj(val,classe,obj)
#define TJSGlueValue_Obj(val)						TJSValue_Obj(val)
#define TJSGlueValue_ObjClass(value)				TJSValue_ObjClass(value)
#define TJSGlueValue_IsObj(val)						TJSValue_IsObj(val)
#define TJSGlueValue_IsString(val)					TJSValue_IsString(val)
#define TJSGlueValue_JS(thread,val)					TJSValue_JS(val)
#define TJSGlueValue_SetUndefined(val)				TJSValue_SetUndefined(val)
#define TJSGlueValue_IsUndefined(val)				TJSValue_IsUndefined(val)
#define TJSGlueValue_Delete(val)					TJSValue_Delete(val)
#define TJSGlueValue_IsNaN(val)						TJSValue_IsNaN(val)
#define TJSGlueValue_SetNaN(val)					TJSValue_SetNaN(val)
#define TJSGlueValue_IsNegativeInfinity(val)		TJSValue_IsNegativeInfinity(val)
#define TJSGlueValue_SetNegativeInfinity(val)		TJSValue_SetNegativeInfinity(val)
#define TJSGlueValue_IsPositiveInfinity(val)		TJSValue_IsPositiveInfinity(val)
#define TJSGlueValue_SetPositiveInfinity(val)		TJSValue_SetPositiveInfinity(val)
#define TJSGlueValue_FObj(val)						TJSValue_FObj(val)
#define TJSGlueValue_Delete(val)					TJSValue_Delete(val)
#define TJSGlueValue_DeleteNTS(val)					TJSValue_DeleteNTS(val)
#define TJSGlueValue_MakeString(thread,val)			TJSValue_MakeString(val)
#define TJSGlueValue_ToString(val)					TJSValue_ToString(val)
#define TJSGlueValue_ToBoolean(value)				TJSValue_ToBoolean(value)
#define TJSGlueValue_ToInt32(value, cnt)			TJSValue_ToInt32(value, cnt)
#define TJSGlueValue_ToDouble(value)			    TJSValue_ToDouble(value)

#define JSObject_NewY(js_class,context,state)		JSObject_NewX(js_class,context,state)

#define TJSGlueRegArray TJSRegArray
#define TJSGlueRegArray_Length(reg)					TJSRegArray_Length(reg)
#define TJSGlueRegArray_GetItem(reg,i,val)			TJSRegArray_GetItem(reg,i,val)
#define TJSGlueRegArray_Put(thread,reg,val)			TJSRegArray_Put(thread,reg,val)
#define TJSGlueRegArray_SetArgc(reg,argc)			TJSRegArray_SetArgc(reg,argc)
#define TJSGlueRegArray_ToString(thread,reg,i)		TJSRegArray_ToString(thread,reg,i)
#define TJSGlueRegArray_ToBoolean(thread,reg,i)		TJSRegArray_ToBoolean(reg,i)
#define TJSGlueRegArray_ToNumber(thread,reg,i,num)	TJSRegArray_ToNumber(thread,reg,i,num)
#define TJSGlueRegArray_MakeEmpty(reg)				TJSRegArray_MakeEmpty(reg)
#define TJSGlueRegArray_PutSS(reg,str,len)			TJSRegArray_PutSS(reg,str,len)

#endif /* end !SLIM_CONFIG_LOOM */

slim_bool TJSGlueValue_SetJS(TJSThread in_thread, TJSGlueValue *self, TJSString in_str);
slim_bool TJSGlueValue_SetNTS(TJSThread in_thread, TJSGlueValue *self, TJSString in_str);
slim_bool TJSGlueValue_SetInt(TJSThread in_thread, TJSGlueValue *self, slim_int in_int);
slim_bool TJSGlueValue_SetDouble(TJSThread in_thread, TJSGlueValue *self, slim_double in_double);
slim_bool TJSGlueValue_SetNewDateObj(TJSThread in_thread, TJSGlueValue *out_value, slim_time *in_time);
slim_bool TJSGlueValue_GetDate(TJSThread in_thread, TJSGlueValue *self, slim_time *out_time);
slim_bool TJSGlueValue_IsDate(TJSThread in_thread, TJSGlueValue *self);

void TJSGlueValue_ToNumber(TJSThread in_thread, TJSGlueValue *self, TJSGlueValue *out_value);

slim_bool TJSThread_DoCall(TJSThread in_thread, TJSObject in_this, TJSObject in_function,
						   TJSCustomValue *in_argv, slim_int in_argc);

TJSObject JSGlueArrayObject_New(TJSThread in_thread);
slim_bool JSGlueArrayConstructor_Instanceof(TJSThread in_thread, TJSObject in_obj);
slim_bool TJSGlueArrayObject_PutLength(TJSThread in_thread, TJSObject self, slim_word in_len);
slim_word TJSGlueArrayObject_GetLength(TJSThread in_thread, TJSObject self);
slim_bool TJSGlueArrayObject_PutIndex(TJSThread in_thread, TJSObject self, slim_word in_i, TJSGlueValue *out_v);
slim_bool TJSGlueArrayObject_GetIndex(TJSThread in_thread, TJSObject self, slim_word in_i, TJSGlueValue *out_v);
slim_int TJSGlueArrayObject_RemoveIndex(TJSThread in_thread, TJSObject self, slim_word in_i);

slim_bool JSCustom_JSObject_PutSS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, TJSGlueValue *in_v, slim_int in_attr);
slim_bool JSCustom_JSObject_PutSS_SS(TJSThread in_thrd, TJSObject self, slim_char *in_s, slim_int in_l, slim_char *in_s2, slim_int in_l2, slim_int in_attr);

SLIM_END_C_LINKAGE

#endif /* SLIM_WIDGETJSGLUE_H_PRIVATE */
