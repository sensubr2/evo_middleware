/*
	slim_jscustom.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/private/widget/widgetplayer/bondi/bondi.h>
#endif /* SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
#include <slim/private/widget/widgetplayer/jil/jil.h>
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

SLIM_API TJSProxyInterface *
TBrowser_JSProxyInterface(TBrowser *self)
{
	TWidgetClass *widget_class;

	widget_class = TBrowser_WidgetClass(self);
	SLIM_ASSERT(widget_class != slim_nil);

	return &widget_class->fJSCustomClass.fJSProxyObjectClass.fInterface;
}

SLIM_API slim_int
TBrowser_RegisterJSCustomProperty(TBrowser *self, slim_char *in_path, TJSCustomObjectInfo *in_info)
{
	TWidgetClass *widget_class;

	SLIM_ASSERT(in_path != slim_nil);
	SLIM_ASSERT(in_info != slim_nil);

	widget_class = TBrowser_WidgetClass(self);
	SLIM_ASSERT(widget_class != slim_nil);

	return TJSCustomManager_RegisterProperty(&widget_class->fJSCustomClass.fJSCustomManager, in_path, in_info);
}

static slim_bool
Widget_RegisterBuiltinJSCustomProperties(TWidgetClass *in_class, slim_opaque in_user_data)
{
	TJSCustomManager *custom_manager;

	custom_manager = &in_class->fJSCustomClass.fJSCustomManager;

	if (!JSCustom_Widget_Register(custom_manager, in_user_data)) {
		return slim_false;
	}

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_SYSTEM
	if (!JSCustom_System_Register(custom_manager, in_user_data)) {
		return slim_false;
	}
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_POWER
	if (!JSCustom_Power_Register(custom_manager, in_user_data)) {
		return slim_false;
	}
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_WIRELESS
	if (!JSCustom_Wireless_Register(custom_manager, in_user_data)) {
		return slim_false;
	}
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_SOUND
	if (!JSCustom_Sound_Register(custom_manager, in_user_data)) {
		return slim_false;
	}
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_DATA_FOLDER
	if (!JSCustom_DataFolder_Register(custom_manager, in_user_data)) {
		return slim_false;
	}
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_CALENDAR
	if (!JSCustom_Calendar_Register(custom_manager, in_user_data)) {
		return slim_false;
	}
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_LOCATION
	in_class->fJSCustomLocationObjectClass.fNextSerialNumber = 0;
	in_class->fJSCustomLocationObjectClass.fUserData = in_user_data;
	if (!JSCustom_Location_Register(custom_manager, (slim_opaque)&in_class->fJSCustomLocationObjectClass)) {
		return slim_false;
	}
#endif

	return slim_true;
}

SLIM_API slim_bool
TBrowser_RegisterBuiltinJSCustomProperties(TBrowser *self, slim_opaque in_user_data)
{
	TWidgetClass *widget_class;
	slim_bool ok;

	widget_class = TBrowser_WidgetClass(self);
	SLIM_ASSERT(widget_class != slim_nil);
	if (widget_class == slim_nil) {
		return slim_false;
	}

	ok = Widget_RegisterBuiltinJSCustomProperties(widget_class, in_user_data);
#ifdef SLIM_CONFIG_USE_BONDI
	ok = ok && Bondi_RegisterBuiltinJSCustomProperties(widget_class, in_user_data);
#endif /* SLIM_CONFIG_USE_BONDI */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
	ok = ok && Jil_RegisterBuiltinJSCustomProperties(widget_class, in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

	return ok;
}

/* TJSCustomFunction */

struct TJSCustomFunction_ {
	TPageDepot *fPageDepot;
	TPageDepotScriptEngine *fScriptEngine;
	TJSObject fGlobalObject;
	TJSObject fThisObject;
	TJSObject fFunctionObject;
	TJSCustomValue *fArgument;
	slim_int fArgumentLen;
};
typedef struct TJSCustomFunction_ TJSCustomFunction;

/**
 * @brief  Initialize TJSCustomFunction instance.
 *
 * @param[in] self         Instance of TJSCustomFunction
 * @param[in] in_window    Target Browser Window
 *
 * @retval SLIM_E_OK       Initialization succeeded
 * @retval SLIM_E_INVAL    Argument invalid
 * @retval SLIM_E_GENERIC  Other errors
 */
static slim_int
TJSCustomFunction_Initialize(TJSCustomFunction *self, TBrowserPane *in_pane)
{
	TJSContext context;

	SLIM_ASSERT(self != slim_nil);

	slim_memset(self, 0, sizeof(TJSCustomFunction));

	if (in_pane == slim_nil) {
		return SLIM_E_INVAL;
	}

	self->fPageDepot = TBrowserPane_PageDepot(in_pane);
	if (self->fPageDepot == slim_nil) {
		return SLIM_E_GENERIC;
	}

	self->fScriptEngine = TPageDepot_FindScriptEngine(self->fPageDepot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if (self->fScriptEngine == slim_nil) {
		return SLIM_E_GENERIC;
	}

	context = (TJSContext)self->fScriptEngine->fContext;
	if (context == slim_nil) {
		return SLIM_E_GENERIC;
	}

	self->fGlobalObject = TJSContext_GObj(context);
	if (self->fGlobalObject == slim_nil) {
		return SLIM_E_GENERIC;
	}

	self->fThisObject = slim_nil;
	self->fFunctionObject = slim_nil;
	self->fArgument = slim_nil;
	self->fArgumentLen = 0;

	return SLIM_E_OK;
}

/**
 * @brief  Finalize TJSCustomFunction instance.
 *
 * @param[in] self  Instance of TJSCustomFunction
 */
static void
TJSCustomFunction_Finalize(TJSCustomFunction *self)
{
	slim_int i, len;
	TJSCustomValue *value;

	SLIM_ASSERT(self != slim_nil);

	value = self->fArgument;
	len = self->fArgumentLen;
	if (value != slim_nil && len > 0) {
		for (i = 0; i < len; i++) {
			TJSCustomValue_Finalize(&value[i]);
		}

		slim_memory_free(self->fArgument);
	}
}

/**
 * @brief  Gets TJSContext instance
 *
 * @param[in] self  Instance of TJSCustomFunction
 *
 * @return  Instance of TJSContext
 */
static TJSContext
TJSCustomFunction_JSContext(TJSCustomFunction *self)
{
	SLIM_ASSERT(self != slim_nil);

	if (self->fScriptEngine == slim_nil) {
		return slim_nil;
	} else {
		return (TJSContext)self->fScriptEngine->fContext;
	}
}

/**
 * @brief  Add Arguments of JS Function.
 *
 * @param[in] self       Instance of TJSCustomFunction
 * @param[in] in_argv    Adding arguments
 * @param[in] in_argc    The number of the elements of in_argv
 *
 * @retval SLIM_E_OK     Adding succeeded
 * @retval SLIM_E_INVAL  Argument invalid
 * @retval SLIM_E_NOMEM  Memory shortage
 *
 * @note  The in_argv is deleted by TJSCustomFunction_Finalize().
 */
static slim_int
TJSCustomFunction_AddFunctionArguments(TJSCustomFunction *self, TJSCustomValue *in_argv, slim_int in_argc)
{
	slim_int i, j, max_len;
	void *new_addr;

	SLIM_ASSERT(self != slim_nil);

	if (in_argv == slim_nil || in_argc <= 0) {
		return SLIM_E_INVAL;
	}

	max_len = self->fArgumentLen + in_argc;
	new_addr = slim_memory_realloc(self->fArgument, sizeof(TJSCustomValue) * max_len);
	if (new_addr == slim_nil) {
		return SLIM_E_NOMEM;
	}
	self->fArgument = new_addr;

	for (i = self->fArgumentLen, j = 0; i < max_len; i++, j++) {
		TJSCustomValue_ShallowCopy(&in_argv[j], &self->fArgument[i], slim_true);
	}
	self->fArgumentLen = max_len;

	return SLIM_E_OK;
}

/**
 * @brief  Set JS Function by function object.
 *
 * @param[in] self              Instance of TJSCustomFunction
 * @param[in] in_thread         Instance of TJSThread
 * @param[in] in_fobj           function object
 *
 * @retval SLIM_E_OK            Setting succeeded
 * @retval SLIM_E_INVAL         Argument invalid
 */
static slim_int
TJSCustomFunction_SetFunctionByFObject(TJSCustomFunction *self, TJSObject in_fobj)
{
	SLIM_ASSERT(self != slim_nil);

	if (in_fobj == js_obj_nil) {
		SLIM_ASSERT(slim_false);
		return SLIM_E_INVAL;
	}

	self->fThisObject = self->fGlobalObject;
	self->fFunctionObject = in_fobj;

	return SLIM_E_OK;
}

/**
 * @brief  Invoke JS Function.
 *
 * @param[in] self                Instance of TJSCustomFunction
 * @param[in] in_thread           Instance of TJSThread
 * @param[in] in_timer_done_proc  Callback procedure to be called when the script was finished
 * @param[in] in_user_data        User expansion data that is passed to in_timer_done_proc
 *
 * @retval SLIM_E_OK              Invoking succeeded
 * @retval SLIM_E_INVAL           Invalid arguments were added by TJSCustomFunction_AddFunctionArguments
 * @retval SLIM_E_NOMEM           Memory shortage
 * @retval SLIM_E_GENERIC         Other errors
 *
 * @note  This function must be called after calling TJSCustomFunction_SetFunction().
 */
static slim_int
TJSCustomFunction_InvokeFunction(TJSCustomFunction *self, TJSThread in_thread, PageDepot_NotifyTimerDoneProc in_timer_done_proc, slim_opaque in_user_data)
{
	TBrowser *browser;
	slim_bool ok;
	slim_pix page_thread_pix;
	slim_int ret;

	SLIM_ASSERT(self != slim_nil);

	if (in_thread == slim_nil) {
		return SLIM_E_INVAL;
	}

	if (self->fThisObject == slim_nil || self->fFunctionObject == slim_nil) {
		return SLIM_E_GENERIC;
	}

	browser = WidgetJS_Browser(in_thread);
	if (browser == slim_nil) {
		return SLIM_E_GENERIC;
	}

	ok = TJSThread_Begin(in_thread);
	if (!ok) {
		return SLIM_E_GENERIC;
	}

	ok = TJSThread_DoCall(in_thread, self->fThisObject, self->fFunctionObject, self->fArgument, self->fArgumentLen);
	if (!ok) {
		TJSThread_End(in_thread);
		return SLIM_E_GENERIC;
	}

	ret = TPageDepot_NewPageThread_Timer(self->fPageDepot, self->fScriptEngine, (slim_opaque)in_thread, in_user_data, 
		in_timer_done_proc, slim_nil, &page_thread_pix);
	if (ret != SLIM_E_OK) {
		TJSThread_End(in_thread);
		return ret;
	}

	TBrowser_WakeUpApplication(browser);
	return SLIM_E_OK;
}

slim_bool
TString_JSCustom_FormatTime(TString self, TStringFormatCookie *inout_cookie, slim_time *in_time)
{
	slim_int len;
	slim_char *format;
	slim_date date;

	/* UTC */
	format = SLIM_T("new Date(\"%Y/%m/%d %H:%M:%S UTC%Z\")");

	/* UTC (slim_time) -> REGION (slim_date) */
	slim_time_regiondate(in_time, &date);

	len = slim_time_format(slim_nil, 0, format, &date);
	if (!TString_FormatReserve(self, inout_cookie, len)) {
		return slim_false;
	}

	slim_time_format(inout_cookie->fBuf + inout_cookie->fOffset, len, format, &date);
	inout_cookie->fOffset += len;

	return slim_true;
}

static slim_bool
JSCustom_GetTimeByInt(slim_int in_n, slim_time *out_time)
{
	slim_char s[11]; /* yyyy/mm/dd */
	slim_int year, mon, day, len;
	slim_date date;

	/* todo : yyyymmdd */
	if (in_n > 99991231 || in_n < 10000101) {
		return slim_false;
	}

	year = in_n / 10000;
	mon = (in_n % 10000) / 100;
	if (mon > 12) {
		return slim_false;
	}
	day = (in_n % 10000) % 100;
	if (day > 31) {
		return slim_false;
	}

	len = slim_format_int(s, year);
	s[len++] = SLIM_C('/');

	len += slim_format_int(s + len, mon);
	s[len++] = SLIM_C('/');

	len += slim_format_int(s + len, day);
	s[len] = SLIM_C('\0');

	slim_memset(&date, 0, sizeof(slim_date));
	date.year = year;
	date.mon = mon - 1;
	date.yday = day;

	slim_time_utctime(&date, out_time);

	return slim_time_parse(s, len, SLIM_TIME_YEAR_CORRECT_STATIC, out_time);
}

slim_bool
JSCustom_GetTime(slim_opaque in_thread, TJSCustomValue *in_value, slim_time *out_time)
{
	slim_time *time;
	slim_char *str;
	slim_bool ok;

	switch (TJSCustomValue_Type(in_value)) {
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		ok = JSCustom_GetTimeByInt(TJSCustomValue_Integer(in_value), out_time);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		str = TJSCustomValue_String(in_value);
		ok = slim_time_parse(str, slim_strlen(str), SLIM_TIME_YEAR_CORRECT_STATIC, out_time);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_TIME:
		time = TJSCustomValue_Time(in_value);
		*out_time = *time;
		ok = slim_true;
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
	default:
		return slim_false;
	}

	return ok;
}

slim_int
JSCustom_GetJSObjectProperty(slim_opaque in_obj, slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_thread, TJSCustom_UserObjectProperty *in_property, slim_bool in_convert,
	TJSCustom_UserObjectBase *out_obj)
{
	TJSGlueValue value, value1;
	slim_byte *p;
	slim_bool ok;
	TJSString jsstr;
	slim_char *str;
	slim_int len, type;
	TJSCustomString *p_ss;
	slim_time *p_time;

	ok = TJSObject_InvokeGetSS((TJSThread)in_thread, (TJSObject)in_obj, in_property->fName, in_property->fNameLen, &value);
	if (!ok) {
		return SLIM_E_OK;
	}

	type = TJSGlueValue_Type(&value);

	if (in_property->fIsReadOnly && type == SLIM_JSCUSTOMGLUEVALUE_TYPE_UNDEFINED) {
		return SLIM_E_OK;
	}

	/* p is member address */
	p = (slim_byte*)out_obj + in_property->fOffSet;

	switch (in_property->fDataType) {
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
		out_obj->fFlag |= in_property->fEnableFlag;
		*(slim_bool *)p = TJSGlueValue_ToBoolean(&value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		out_obj->fFlag |= in_property->fEnableFlag;
		if (TJSGlueValue_IsNull(&value) || TJSGlueValue_IsUndefined(&value)) {
			*(slim_int *)p = 0;
		} else {
			if (!TJSGlueValue_ToInt32(&value, (TJSThread)in_thread, (slim_int*)p)) {
				return SLIM_E_NOMEM;
			}
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
		out_obj->fFlag |= in_property->fEnableFlag;
		if (TJSGlueValue_IsNull(&value) || TJSGlueValue_IsUndefined(&value)) {
			*(slim_double *)p = 0;
		} else {
			if (!TJSGlueValue_ToNumber((TJSThread)in_thread, &value, &value1)) {
				return SLIM_E_NOMEM;
			}
			*(slim_double *)p = TJSGlueValue_ToDouble(&value1);
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		p_ss = (TJSCustomString *)p;
		if (TJSGlueValue_IsNull(&value) || TJSGlueValue_IsUndefined(&value)) {
			break;
		}
		jsstr = TJSGlueValue_MakeString((TJSThread)in_thread, &value);
		if (jsstr == slim_nil) {
			TJSGlueValue_DeleteNTS(&value);
			return SLIM_E_NOMEM;
		}

		if (in_convert) {
			str = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread,
								TJSString_Lock(jsstr), TJSString_Length(jsstr), &len);
			if (str == slim_nil) {
				TJSString_Unlock(jsstr);
				TJSString_Delete(jsstr);
				TJSGlueValue_DeleteNTS(&value);
				return SLIM_E_NOMEM;
			}
		} else {
			len = TJSString_Length(jsstr);
			str = slim_memory_alloc(sizeof(slim_char) * len + 1);
			if (str == slim_nil) {
				TJSString_Delete(jsstr);
				TJSGlueValue_DeleteNTS(&value);
				return SLIM_E_NOMEM;
			}
			slim_memcpy(str, TJSString_Lock(jsstr), len);
			str[len] = SLIM_C('\0');
		}

		TJSString_Unlock(jsstr);
		TJSString_Delete(jsstr);

		TJSCustomString_SetAllocString(p_ss, str);
		out_obj->fFlag |= in_property->fEnableFlag;
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
		if (!TJSGlueValue_IsObj(&value)) {
			break;
		}
		out_obj->fFlag |= in_property->fEnableFlag;
		*(slim_opaque *)p = (slim_opaque)TJSGlueValue_Obj(&value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_TIME:
		if (!TJSGlueValue_IsObj(&value)) {
			break;
		}
		p_time = (slim_time *)p;
		ok = TJSGlueValue_GetDate((TJSThread)in_thread, &value, p_time);
		if (!ok) {
			break;
		}
		out_obj->fFlag |= in_property->fEnableFlag;
		break;
	default:
		SLIM_ASSERT(slim_false);
		TJSGlueValue_DeleteNTS(&value);
		return SLIM_E_GENERIC;
	}

	TJSGlueValue_DeleteNTS(&value);

	return SLIM_E_OK;
}

slim_int
JSCustom_SetJSObjectProperty(TJSCustom_UserObjectBase *in_obj, slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_opaque in_thread, TJSCustom_UserObjectProperty *in_property,
	slim_opaque *out_obj)
{
	TJSGlueValue value;
	slim_byte *p;
	slim_bool ok;
	slim_char *str, *conv_str;
	slim_int len, attr;
	TJSCustomString *p_ss;
	TJSString js;
	TJSObject obj;
	slim_time *time;

	js = slim_nil;
	obj = js_obj_nil;
	if (!(in_obj->fFlag & in_property->fEnableFlag))
		return SLIM_E_OK;

	/* p is member address */
	p = (slim_byte*)in_obj + in_property->fOffSet;

	switch (in_property->fDataType) {
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
		TJSGlueValue_SetBool(&value, *(slim_bool*)p);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		ok = TJSGlueValue_SetInt((TJSThread)in_thread, &value, *(slim_int*)p);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
		ok = TJSGlueValue_SetDouble((TJSThread)in_thread, &value, *(slim_double*)p);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		p_ss = (TJSCustomString *)p;
		str = TJSCustomString_String(p_ss);
		if (str == slim_nil) {
			TJSGlueValue_SetNull(&value);
			break;
		}

		conv_str = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread,
							str, slim_strlen(str), &len);
		if (conv_str == slim_nil) {
			return SLIM_E_NOMEM;
		}
		js = JSString_NewSS(conv_str, len);
		slim_memory_free(conv_str);
		if (js == slim_nil) {
			return SLIM_E_NOMEM;
		}

		ok = TJSGlueValue_SetJS((TJSThread)in_thread, &value, js);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
		return SLIM_E_OK;
	case SLIM_JSCUSTOMVALUE_TYPE_TIME:
		time = (slim_time *)p;
		SLIM_ASSERT(time != slim_nil);
		ok = TJSGlueValue_SetNewDateObj((TJSThread)in_thread, &value, time);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	attr = JS_A_NORMAL;
	if (in_property->fIsReadOnly) {
		attr = JS_A_READONLY;
	}
	ok = JSCustom_JSObject_PutSS((TJSThread)in_thread, (TJSObject)*out_obj, in_property->fName, in_property->fNameLen, &value, attr);

	if (js != slim_nil) {
		TJSString_Delete(js);
	}
	if (obj != js_obj_nil) {
		TJSObject_GCUnlock(TJSThread_JSClass((TJSThread)in_thread), obj);
	}
	return ok ? SLIM_E_OK : SLIM_E_GENERIC;
}

static slim_int
TJSGlueValue_GetCustomType(TJSGlueValue *self, slim_opaque in_thread, slim_int *out_type)
{
	slim_int type;

	switch (TJSGlueValue_Type(self)) {
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_INTGER:
		type = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
		break;
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_DOUBLE:
		type = SLIM_JSCUSTOMVALUE_TYPE_DOUBLE;
		break;
#ifdef SLIM_CONFIG_LOOM
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_BOOLEAN_TRUE:
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_BOOLEAN_FALSE:
#else /* */
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_BOOLEAN:
#endif /* !SLIM_CONFIG_LOOM */
		type = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
		break;
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_STRING:
		type = SLIM_JSCUSTOMVALUE_TYPE_STRING;
		break;
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_OBJECT:
		if (TJSGlueValue_IsDate((TJSThread)in_thread, self)) {
			type = SLIM_JSCUSTOMVALUE_TYPE_TIME;
			break;
		}
		type = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
		break;
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_UNDEFINED:
		type = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
		break;
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_NAN:
		type = SLIM_JSCUSTOMVALUE_TYPE_NAN;
		break;
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_POSITIVEINFINITY:
		type = SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY;
		break;
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_NEGATIVEINFINITY:
		type = SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY;
		break;
	case SLIM_JSCUSTOMGLUEVALUE_TYPE_NULL:
		type = SLIM_JSCUSTOMVALUE_TYPE_NULL;
		break;
	default:
		return SLIM_E_GENERIC;
	}

	*out_type = type;

	return SLIM_E_OK;
}

/**
 * Converts a TJSCustomValue to a TJSGlueValue according to a required value type
 *
 * @param[in]   in_value_type  Required value type
 * @param[in]   in_value       TJSCustomValue instance to be converted
 * @param[in]   in_thread      Executing thread
 * @param[in]   in_getter      Called from Getter or not
 * @param[out]  out_value      TJSGlueValue instance
 */
slim_int
JSCustom_CustomValueToJSGlueValue(slim_int in_value_type, TJSCustomValue *in_value, TJSThread in_thread, 
	slim_bool in_getter, TJSGlueValue *out_value)
{
	slim_int type, result;
	TJSString str;
	slim_time *stime;
	slim_bool ok;

	SLIM_ASSERT(out_value != slim_nil);

	result = SLIM_E_OK;
	TJSGlueValue_SetUndefined(out_value);

	type = TJSCustomValue_Type(in_value);

	switch (type) {
	case SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED:
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NAN:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER &&
			in_value_type != SLIM_JSCUSTOMVALUE_TYPE_DOUBLE) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		TJSGlueValue_SetNaN(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER &&
			in_value_type != SLIM_JSCUSTOMVALUE_TYPE_DOUBLE) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		TJSGlueValue_SetNegativeInfinity(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER &&
			in_value_type != SLIM_JSCUSTOMVALUE_TYPE_DOUBLE) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		TJSGlueValue_SetPositiveInfinity(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NULL:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_STRING &&
			in_value_type != SLIM_JSCUSTOMVALUE_TYPE_OBJECT &&
			in_value_type != SLIM_JSCUSTOMVALUE_TYPE_TIME &&
			in_value_type != SLIM_JSCUSTOMVALUE_TYPE_NULL) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		TJSGlueValue_SetNull(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		TJSGlueValue_SetBool(out_value, in_value->u.Boolean);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		ok = TJSGlueValue_SetInt((TJSThread)in_thread, out_value, in_value->u.Integer);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_DOUBLE) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		ok = TJSGlueValue_SetDouble((TJSThread)in_thread, out_value, in_value->u.Double);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		if (in_value->u.String == slim_nil) {
			TJSGlueValue_SetNull(out_value);
			break;
		}
		str = JSString_NewCS(in_value->u.String);
		if (str == slim_nil) {
			result = SLIM_E_NOMEM;
			break;
		}
		if (in_getter) {
			ok = TJSGlueValue_SetNTS(in_thread, out_value, str);
		} else {
			ok = TJSGlueValue_SetJS(in_thread, out_value, str);
		}
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_TIME:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_TIME) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		stime = TJSCustomValue_Time(in_value);
		SLIM_ASSERT(stime != slim_nil);
		ok = TJSGlueValue_SetNewDateObj(in_thread, out_value, stime);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
		if (in_value_type != SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
			SLIM_ASSERT(slim_false);
			result = SLIM_E_INVAL;
			break;
		}
		TJSGlueValue_SetObj(out_value, TJSThread_JSClass(in_thread), (TJSObject)in_value->u.Object);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_EVAL:
	case SLIM_JSCUSTOMVALUE_TYPE_ERROR:
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_INVAL;
		break;
	}

	return result;
}

/*
 * Converts a JavaScript value to a custom value
 *
 * We assume that Object.valueOf() and Object.toString() have already been applied to the value.
 */
slim_bool
JSCustom_JSGlueValueToCustomValue(TJSThread in_thread, slim_int in_value_type, TJSGlueValue *in_value,
	TJSCustomValue *out_value)
{
	slim_bool result, boolean, ok;
	slim_int integer;
	slim_double dbl;
	slim_char *string;
	slim_time time;
	TJSString str;
	TJSGlueValue value;

	result = slim_true;

	if (TJSGlueValue_IsNull(in_value)) {
		TJSCustomValue_SetNull(out_value);
		return result;
	} else if (TJSGlueValue_IsUndefined(in_value)) {
		TJSCustomValue_SetUndefined(out_value);
		return result;
	}

	switch (in_value_type) {
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
		boolean = TJSGlueValue_ToBoolean(in_value);
		TJSCustomValue_SetBoolean(out_value, boolean);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		if (!TJSGlueValue_ToNumber(in_thread, in_value, &value)) {
			TJSThread_SetMemoryError(in_thread);
			result = slim_false;
			break;
		}
		if (TJSGlueValue_IsNaN(&value)) {
			TJSCustomValue_SetNaN(out_value);
		} else if (TJSGlueValue_IsNegativeInfinity(&value)) {
			TJSCustomValue_SetNegativeInfinity(out_value);
		} else if (TJSGlueValue_IsPositiveInfinity(&value)) {
			TJSCustomValue_SetPositiveInfinity(out_value);
		} else {
			if (!TJSGlueValue_ToInt32(&value, in_thread, &integer)) {
				TJSThread_SetMemoryError(in_thread);
				result = slim_false;
				break;
			}
			TJSCustomValue_SetInteger(out_value, integer);
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
		if (!TJSGlueValue_ToNumber(in_thread, in_value, &value)) {
			TJSThread_SetMemoryError(in_thread);
			result = slim_false;
			break;
		}
		if (TJSGlueValue_IsNaN(&value)) {
			TJSCustomValue_SetNaN(out_value);
		} else if (TJSGlueValue_IsNegativeInfinity(&value)) {
			TJSCustomValue_SetNegativeInfinity(out_value);
		} else if (TJSGlueValue_IsPositiveInfinity(&value)) {
			TJSCustomValue_SetPositiveInfinity(out_value);
		} else {
			dbl = TJSGlueValue_ToDouble(&value);
			TJSCustomValue_SetDouble(out_value, dbl);
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		str = TJSGlueValue_MakeString(in_thread, in_value);
		if (str == slim_nil) {
			TJSThread_SetMemoryError(in_thread);
			result = slim_false;
			break;
		}
		string = TJSString_Lock(str);
		TJSCustomValue_SetString(out_value, string);
		TJSString_Unlock(str);
		TJSString_Delete(str);
		if (TJSCustomValue_Type(out_value) == SLIM_JSCUSTOMVALUE_TYPE_ERROR) {
			TJSThread_SetMemoryError(in_thread);
			result = slim_false;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_TIME:
		if (!TJSGlueValue_IsObj(in_value)) {
			if (TJSGlueValue_IsNull(in_value)) {
				TJSCustomValue_SetNull(out_value);
			} else {
				TJSCustomValue_SetUndefined(out_value);
			}
			break;
		}
		ok = TJSGlueValue_GetDate(in_thread, in_value, &time);
		if (!ok) {
			result = slim_false;
			break;
		}
		TJSCustomValue_SetTime(out_value, &time);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
		if (!TJSGlueValue_IsObj(in_value)) {
			if (TJSGlueValue_IsNull(in_value)) {
				TJSCustomValue_SetNull(out_value);
			} else {
				TJSCustomValue_SetUndefined(out_value);
			}
			break;
		}
		TJSCustomValue_SetObject(out_value, (slim_opaque)TJSGlueValue_Obj(in_value));
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NAN:
		TJSCustomValue_SetNaN(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY:
		TJSCustomValue_SetPositiveInfinity(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY:
		TJSCustomValue_SetNegativeInfinity(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NULL:
		TJSCustomValue_SetNull(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED:
		TJSCustomValue_SetUndefined(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_EVAL:
	case SLIM_JSCUSTOMVALUE_TYPE_ERROR:
	case SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION:
	case SLIM_JSCUSTOMVALUE_TYPE_DEFAULT:
	default:
		SLIM_ASSERT(slim_false);
		TJSThread_SetFatalError(in_thread);
		result = slim_false;
		break;
	}

	return result;
}

slim_int
JSCustomFlagNameInfo_GetName(slim_int in_flag, TJSCustomFlagNameInfo *in_info, TJSCustomValue *out_value)
{
	if (!(in_flag & in_info->fFlag)) {
		return SLIM_E_NOTFOUND;
	}

	TJSCustomValue_SetConstString(out_value, in_info->fName);

	return SLIM_E_OK;
}

slim_int
JSCusstomFlagNameInfo_AppendArrayObject(slim_opaque in_thread, slim_int in_flag, slim_int in_num, TJSCustomFlagNameInfo *in_info, slim_opaque out_array_obj)
{
	slim_int i, result;
	TJSCustomValue value;

	for (i = 0; i < in_num; i++) {
		TJSCustomValue_Initialize(&value);
		result = JSCustomFlagNameInfo_GetName(in_flag, &in_info[i], &value);
		/* Even if JSCustomFlagNameInfo_GetName() returns SLIM_E_NOTFOUND, proccess of loop continue */
		if (result == SLIM_E_OK) {
			result = JSCustom_ArrayObject_Append(out_array_obj, in_thread, &value, slim_nil);
			if (result != SLIM_E_OK) {
				TJSCustomValue_Finalize(&value);
				return result;
			}
		}
		TJSCustomValue_Finalize(&value);
	}

	return SLIM_E_OK;
}

slim_int
JSCustom_SetConstAttribute(slim_opaque in_obj, slim_opaque in_thread, TJSCustomConstAttributeInfo *in_info)
{
	TJSGlueValue js_value;
	slim_opaque value;
	TJSString js_str;
	slim_char *name;
	slim_int len;
	slim_bool ok;

	SLIM_ASSERT(in_info != slim_nil);

	js_str = slim_nil;

	name = in_info->fName;
	len = in_info->fNameLen;
	value = in_info->fValue;

	switch (in_info->fType) {
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
		TJSGlueValue_SetBool(&js_value, (slim_bool)value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		ok = TJSGlueValue_SetInt((TJSThread)in_thread, &js_value, (slim_int)value);
		if (!ok) {
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		js_str = JSString_NewCS((slim_char*)value);
		if (js_str == slim_nil) {
			return SLIM_E_NOMEM;
		}

		ok = TJSGlueValue_SetJS((TJSThread)in_thread, &js_value, js_str);
		if(!ok) {
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
	case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
	case SLIM_JSCUSTOMVALUE_TYPE_TIME:
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	ok = JSCustom_JSObject_PutSS((TJSThread)in_thread, (TJSObject)in_obj, name, len, &js_value, JS_A_READONLY);
	if (js_str != slim_nil) {
		TJSString_Delete(js_str);
	}
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_char*
JSCustom_CharSet_Convert(slim_char *in_str, slim_int in_str_len, slim_int in_to_chset, slim_int in_from_chset, slim_int *out_len)
{
	slim_split_ss ss;
	slim_char *ret;
	slim_int len;

	SLIM_ASSERT(in_str != slim_nil && in_str_len >= 0);

	SLIM_SPLIT_SS_SET(ss, in_str, in_str_len);
	len = CharSet_Convert(slim_nil, &ss, in_to_chset, in_from_chset);
	ret = slim_memory_alloc(len + 1);
	if (ret == slim_nil) {
		return slim_nil;
	}
	
	len = CharSet_Convert(ret, &ss, in_to_chset, in_from_chset);
	ret[len] = SLIM_C('\0');
	*out_len = len;

	return ret;
}

slim_char*
JSCustom_ConvertToPlatformChar(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_thread,
							 slim_char *in_str, slim_int in_str_len, slim_int *out_len)
{
	slim_int to_chset, from_chset;

	SLIM_ASSERT(in_str != slim_nil && in_str_len >= 0);

	to_chset = slimJSCustomPlatformCharSetPeer(in_user_data, in_instance_id);
	from_chset = TJSThread_CharSet((TJSThread)in_thread);

	return JSCustom_CharSet_Convert(in_str, in_str_len, to_chset, from_chset, out_len);
}

slim_char*
JSCustom_ConvertToThreadChar(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_thread,
							 slim_char *in_str, slim_int in_str_len, slim_int *out_len)
{
	slim_int to_chset, from_chset;

	SLIM_ASSERT(in_str != slim_nil && in_str_len >= 0);

	from_chset = slimJSCustomPlatformCharSetPeer(in_user_data, in_instance_id);
	to_chset = TJSThread_CharSet((TJSThread)in_thread);

	return JSCustom_CharSet_Convert(in_str, in_str_len, to_chset, from_chset, out_len);
}

slim_opaque
JSCustom_GetArrayObject(slim_opaque in_thread, TJSCustomValue *in_value)
{
	TJSThread thread;
	slim_int type;
	TJSObject obj;
	slim_bool ok;

	thread = (TJSThread)in_thread;

	type = TJSCustomValue_Type(in_value);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		return slim_nil;
	}

	obj = (TJSObject)TJSCustomValue_Object(in_value);
	SLIM_ASSERT(obj != js_obj_nil);
	if (obj == js_obj_nil) {
		return slim_nil;
	}
	ok = JSGlueArrayConstructor_Instanceof(thread, obj);
	if (!ok) {
		return slim_nil;
	}
	
	return (slim_opaque)obj;
}

slim_opaque
JSCustom_ArrayObject_New(slim_opaque in_thread)
{
	TJSThread thread;
	TJSObject obj;

	thread = (TJSThread)in_thread;
	obj = JSGlueArrayObject_New(thread);
	if (obj == js_obj_nil) {
		return js_obj_nil;
	}

	return (slim_opaque)obj;
}

slim_int
JSCustom_ArrayObject_Put(slim_opaque in_array_obj, slim_opaque in_thread, slim_char *in_prop, slim_int in_prop_len, TJSCustomValue *in_value)
{
	TJSThread thread;
	TJSGlueValue value;
	slim_int result;
	slim_bool ok;

	SLIM_ASSERT(in_array_obj != js_obj_nil);

	thread = (TJSThread)in_thread;
	if (!JSGlueArrayConstructor_Instanceof(thread, (TJSObject)in_array_obj)) {
		return SLIM_E_GENERIC;
	}

	result = TJSCustomValue_ToJSGlueValue(in_value, thread, &value);
	if (result != SLIM_E_OK) {
		return result;
	}

	ok = TJSObject_InvokePutSS(thread, (TJSObject)in_array_obj, in_prop, in_prop_len, &value);
	TJSGlueValue_Delete(&value);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
JSCustom_ArrayObject_Append(slim_opaque in_array_obj, slim_opaque in_thread,
							TJSCustomValue *in_value, slim_word *out_index)
{
	TJSThread thread;
	TJSGlueValue value;
	slim_int result;
	slim_bool ok;
	slim_word len;

	SLIM_ASSERT(in_array_obj != js_obj_nil);

	thread = (TJSThread)in_thread;
	if (!JSGlueArrayConstructor_Instanceof(thread, (TJSObject)in_array_obj)) {
		return SLIM_E_GENERIC;
	}

	len = TJSGlueArrayObject_GetLength(thread, (TJSObject)in_array_obj);

	result = TJSCustomValue_ToJSGlueValue(in_value, thread, &value);
	if (result != SLIM_E_OK) {
		goto exit;
	}

	ok = TJSGlueArrayObject_PutIndex(thread, (TJSObject)in_array_obj, len++, &value);
	TJSGlueValue_Delete(&value);
	if (!ok) {
		result = SLIM_E_NOMEM;
		goto exit;
	}

	ok = TJSGlueArrayObject_PutLength(thread, (TJSObject)in_array_obj, len);
	if (!ok) {
		result = SLIM_E_NOMEM;
	}

	if (out_index != slim_nil) {
		*out_index = len - 1;
	}

exit:
	return result;
}

slim_int
JSCustom_ArrayObject_Find(slim_opaque in_array_obj, slim_opaque in_thread, slim_int in_value_type,
			JSCustom_ArrayObject_FindProc in_proc, slim_opaque in_arg, TJSCustomFoundInfo *out_found_info)
{
	TJSThread thread;
	TJSObject obj;
	TJSCustomValue value;
	TJSGlueValue js_value;
	slim_int result;
	slim_word i, len;
	slim_bool ok;
	slim_opaque user_data;

	SLIM_ASSERT(in_array_obj != js_obj_nil);

	thread = (TJSThread)in_thread;
	obj = (TJSObject)in_array_obj;
	if (!JSGlueArrayConstructor_Instanceof(thread, (TJSObject)in_array_obj)) {
		return SLIM_E_GENERIC;
	}

	len = TJSGlueArrayObject_GetLength(thread, obj);

	/* @todo blocking... */
	for (i = 0; i < len; i++) {
		ok = TJSGlueArrayObject_GetIndex(thread, obj, i, &js_value);
		if (!ok) {
			return SLIM_E_GENERIC;
		}
		TJSCustomValue_Initialize(&value);
		ok = JSCustom_JSGlueValueToCustomValue(thread, in_value_type, &js_value, &value);
		if (!ok) {
			TJSCustomValue_Finalize(&value);
			return SLIM_E_GENERIC;
		}

		result = (*in_proc)(in_array_obj, in_thread, &value, in_arg, &user_data);
		TJSCustomValue_Finalize(&value);
		if (result == SLIM_E_OK) {
			if (out_found_info != slim_nil) {
				out_found_info->fIndex = i;
				out_found_info->fUserData = user_data;
			}
			return result;
		}
		if (result != SLIM_E_NOTFOUND) {
			return result;
		}
	}

	return SLIM_E_NOTFOUND;
}

slim_int
JSCustom_ArrayObject_RemoveIndex(slim_opaque in_array_obj, slim_opaque in_thread, slim_word in_index)
{
	TJSThread thread;
	TJSObject obj;
	slim_word len;

	SLIM_ASSERT(in_array_obj != js_obj_nil);

	thread = (TJSThread)in_thread;
	obj = (TJSObject)in_array_obj;

	len = TJSGlueArrayObject_GetLength(thread, obj);

	if (0 > in_index || in_index >= len) {
		return SLIM_E_GENERIC;
	}

	return TJSGlueArrayObject_RemoveIndex(thread, obj, in_index);
}

slim_int
JSCustom_ArrayObject_RemoveAll(slim_opaque in_array_obj, slim_opaque in_thread)
{
	slim_word len, i;
	slim_int result;

	len = TJSGlueArrayObject_GetLength((TJSThread)in_thread, (TJSObject)in_array_obj);

	for (i = 0; i < len; i++) {
		result = TJSGlueArrayObject_RemoveIndex((TJSThread)in_thread, (TJSObject)in_array_obj, i);
		if (result != SLIM_E_OK) {
			return result;
		}
	}
	return SLIM_E_OK;
}

slim_int
JSCustom_ArrayObject_GetCustomValue(slim_opaque in_array_obj, slim_opaque in_thread,
							slim_word in_index, slim_int in_type, TJSCustomValue *out_value)
{
	TJSGlueValue js_value;
	slim_word len;
	slim_bool ok;

	len = TJSGlueArrayObject_GetLength((TJSThread)in_thread, (TJSObject)in_array_obj);

	if ( 0 > in_index || in_index >= len) {
		return SLIM_E_GENERIC;
	}
	ok = TJSGlueArrayObject_GetIndex((TJSThread)in_thread, (TJSObject)in_array_obj, in_index, &js_value);
	SLIM_ASSERT(ok);

	ok = JSCustom_JSGlueValueToCustomValue((TJSThread)in_thread, in_type, &js_value, out_value);
	TJSGlueValue_DeleteNTS(&js_value);
	if (!ok) {
		return SLIM_E_GENERIC;
	}
	return SLIM_E_OK;
}

static TJSObject
JSCustomObject_NewX(TJSThread in_thread, slim_pix in_pix, slim_opaque in_custom_data)
{
	TJSThread thread;
	TJSClass *js_class;
	TWidgetClass *widget_class;
	TJSCustomManager *manager;
	TJSObject js_obj;
	TJSValue value;
	TJSCustomProperty_Object *property;
	TWidget widget;
	slim_int result;
	slim_opaque custom_object;
#ifdef SLIM_CONFIG_LOOM
	jsFCellObject_vtbl *vtbl;
#else /* start !SLIM_CONFIG_LOOM */
	TJSObject prototype_obj;
#endif /* end !SLIM_CONFIG_LOOM */
	custom_object = slim_nil;

	thread = (TJSThread)in_thread;

	js_class = TJSThread_JSClass(thread);

	widget = WidgetJS_Widget(thread);
	SLIM_ASSERT(widget != slim_nil);

	widget_class = TWidget_Class(widget);
	SLIM_ASSERT(widget_class != slim_nil);

	manager = &widget_class->fJSCustomClass.fJSCustomManager;

	js_obj = JSObjectObject_New(thread, TJSThread_ContextObject(thread), JS_OBJ_GCLOCK);
	if (js_obj == slim_nil) {
		return slim_nil;
	}

#ifdef SLIM_CONFIG_LOOM
	TJSObject_SetClass(TJSThread_JSClass(in_thread), js_obj, (TJSObjectClass *)&widget_class->fJSCustomClass.fJSProxyObjectClass);
	vtbl = widget_class->fJSCustomClass.fJSProxyObjectClass.fVTable;
	SLIM_ASSERT(vtbl != slim_nil);
	jsFCell_SetVTable(&iTJSObject_CellObject(js_obj)->b, &vtbl->b);
#else /* start !SLIM_CONFIG_LOOM */
	prototype_obj = TJSContextObject_ObjectPrototype(js_class, TJSThread_ContextObject(thread));
	TJSObject_SetPrototype(js_class, js_obj, prototype_obj);
	TJSObject_SetClass(js_class, js_obj, (TJSObjectClass *)&widget_class->fJSCustomClass.fJSProxyObjectClass);
#endif /* end !SLIM_CONFIG_LOOM */
	value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_PROPERTY;
	value.uUserData.fUserData2 = (slim_opaque)in_pix;
	TJSObject_SetValue(js_class, js_obj, &value);

	property = TJSCustomManager_LockItem(manager, in_pix);
	if (property->fNewProc != slim_nil) {
		result = (*property->fNewProc)(property->fUserData, TWidget_InstanceID(widget), (slim_opaque)js_obj,
										in_custom_data, (slim_opaque)in_thread, &custom_object);
		if (result != SLIM_E_OK) {
			value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_NONE;
			TJSObject_SetValue(js_class, js_obj, &value);
			TJSCustomManager_UnlockItem(manager, in_pix);
			TJSObject_GCUnlock(js_class, js_obj);
			return slim_nil;
		}
	}
	TJSCustomManager_UnlockItem(manager, in_pix);
	value.uUserData.fType = SLIM_JSPROXYOBJECT_TYPE_PROPERTY;
	value.uUserData.fUserData = (slim_opaque)custom_object;
	value.uUserData.fUserData2 = (slim_opaque)in_pix;
	TJSObject_SetValue(js_class, js_obj, &value);

	return js_obj;
}

slim_opaque
JSCustomObject_New(slim_opaque in_thread, slim_char *in_name, slim_opaque in_custom_data)
{
	TJSThread thread;
	TWidget widget;
	TWidgetClass *widget_class;
	TJSCustomManager *manager;
	slim_pix pix;

	thread = (TJSThread)in_thread;

	widget = WidgetJS_Widget(thread);
	SLIM_ASSERT(widget != slim_nil);

	widget_class = TWidget_Class(widget);
	SLIM_ASSERT(widget_class != slim_nil);

	manager = &widget_class->fJSCustomClass.fJSCustomManager;

	pix = TJSCustomManager_FindPropertyCS(manager, slim_pix_nil, in_name);
	SLIM_ASSERT(pix != slim_pix_nil);

	return (slim_opaque)JSCustomObject_NewX(thread, pix, in_custom_data);
}

slim_opaque
TJSCustomObject_CustomObject(slim_opaque in_thread, slim_opaque in_object)
{
	TJSClass *js_class;
	slim_opaque obj;
	slim_bool ok;

	js_class = TJSThread_JSClass((TJSThread)in_thread);
	ok = TJSProxyObject_UserData(js_class, (TJSObject)in_object, &obj, slim_nil);
	SLIM_ASSERT(ok);
	if (!ok) {
		return slim_nil;
	}

	return obj;
}

slim_opaque
JSCustom_NewJSObject(slim_opaque in_thread)
{
	TJSObject obj;

	obj = JSObjectObject_New((TJSThread)in_thread, TJSThread_ContextObject((TJSThread)in_thread), JS_OBJ_GCLOCK);
	if (obj == js_obj_nil) {
		return slim_nil;
	}

	return (slim_opaque)obj;
}

void
JSCustom_JSObjectGCUnlock(slim_opaque in_thread, slim_opaque in_obj)
{
	TJSClass *js_class;

	js_class = TJSThread_JSClass((TJSThread)in_thread);
	TJSObject_GCUnlock(js_class, (TJSObject)in_obj);
}

slim_opaque
JSCustomObject_UserDataByPathCS(slim_opaque in_thread, slim_pix in_object_pix, slim_char *in_path)
{
	TWidgetClass *widget_class;

	widget_class = WidgetJS_WidgetClass((TJSThread)in_thread);
	SLIM_ASSERT(widget_class != slim_nil);

	return TJSCustomManager_ObjectUserDataCS(&widget_class->fJSCustomClass.fJSCustomManager, in_object_pix, in_path);
}

slim_opaque
JSCustom_NewAsyncPendingObject(slim_opaque in_thread, slim_opaque in_data)
{
	TJSThread thread;
	TWidgetClass *widget_class;
	TJSObject context_object;

	thread = (TJSThread)in_thread;

	widget_class = WidgetJS_WidgetClass(thread);
	context_object = TJSThread_ContextObject(thread);
	SLIM_ASSERT(context_object != js_obj_nil);

	return (slim_opaque)JSCCodeObject_New(thread, context_object, JS_OBJ_PERMANENT, slim_nil, slim_nil,
		&widget_class->fJSCustomClass.fJSProxyObjectClass.fAsyncPendingCCodeInfo, in_data);
}

static TJSObject
JSCustom_NewErrorObject(TJSThread in_thread, slim_char *in_name, slim_char *in_message, slim_int in_code)
{
	TJSClass *js_class;
	TJSObject error_obj;
	TJSGlueValue value;
	slim_bool ok;

	ok = slim_true;
	js_class = TJSThread_JSClass(in_thread);
	error_obj = JSUserErrorObject_New(in_thread, TJSThread_ContextObject(in_thread), JS_OBJ_GCLOCK);
	if (error_obj == js_obj_nil) {
		return js_obj_nil;
	}

	if (in_code >= 0) {
		ok = TJSGlueValue_SetInt(in_thread, &value, in_code);
		ok = ok && JSCustom_JSObject_PutSS(in_thread, error_obj, SLIM_T("code"), 4, &value, JS_A_NORMAL);
	}
	ok = ok && JSCustom_JSObject_PutSS_SS(in_thread, error_obj, SLIM_T("name"), 4, in_name, slim_strlen(in_name), JS_A_NORMAL);
	ok = ok && JSCustom_JSObject_PutSS_SS(in_thread, error_obj, SLIM_T("message"), 7, in_message, slim_strlen(in_message), JS_A_NORMAL);

	TJSObject_GCUnlock(js_class, error_obj);

	if (!ok) {
		return js_obj_nil;
	}

	return error_obj;
}

slim_int
TBrowserPane_InvokeErrorCallback(TBrowserPane *self, slim_opaque in_fobj, slim_char *in_name,
				slim_char *in_message, slim_int in_code)
{
	TJSClass *js_class;
	TJSCustomFunction handler_info;
	TJSContext context;
	TJSThread thread;
	TJSObject error_obj;
	TJSCustomValue value;
	slim_int ret;

	js_class = &self->fClass->fBrowser->fJavaScriptCoreClass;
	if (!TJSObject_IsFunction(js_class, (TJSObject)in_fobj)) {
		/* Not do anything. */
		return SLIM_E_OK;
	}

	ret = TJSCustomFunction_Initialize(&handler_info, self);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	context = TJSCustomFunction_JSContext(&handler_info);
	thread = JSThread_New(context);
	if (thread == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error;
	}

	ret = TJSCustomFunction_SetFunctionByFObject(&handler_info, (TJSObject)in_fobj);
	if (ret != SLIM_E_OK) {
		goto error;
	}

	error_obj = JSCustom_NewErrorObject(thread, in_name, in_message, in_code);
	if (error_obj == js_obj_nil) {
		ret = SLIM_E_NOMEM;
		goto error;
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, (slim_opaque)error_obj);
	ret = TJSCustomFunction_AddFunctionArguments(&handler_info, &value, 1);
	TJSCustomValue_Finalize(&value);
	if (ret != SLIM_E_OK) {
		goto error;
	}

	ret = TJSCustomFunction_InvokeFunction(&handler_info, thread, slim_nil, slim_nil);
	if (ret != SLIM_E_OK) {
		goto error;
	}

	TJSCustomFunction_Finalize(&handler_info);
	return SLIM_E_OK;

error:
	TJSThread_Delete(thread);

	TJSCustomFunction_Finalize(&handler_info);
	return ret;
}

slim_int
TBrowserWindow_InvokeErrorCallback(TBrowserWindow *self, slim_opaque in_fobj, slim_char *in_name,
				slim_char *in_message, slim_int in_code)
{
	return TBrowserPane_InvokeErrorCallback(TBrowserWindow_RootPane(self), in_fobj, in_name, in_message, in_code);
}

slim_bool
JSCustom_IsFunctionObject(slim_opaque in_thread, slim_opaque in_fobj)
{
	TJSClass *js_class;

	js_class = TJSThread_JSClass((TJSThread)in_thread);

	return TJSObject_IsFunction(js_class, (TJSObject)in_fobj);
}

slim_int
TBrowserPane_InvokeCallback(TBrowserPane *self, slim_opaque in_fobj, TJSCustomValue *in_argv, slim_int in_argc)
{
	TJSClass *js_class;
	TJSCustomFunction handler_info;
	TJSThread thread;
	slim_int ret;

	js_class = &self->fClass->fBrowser->fJavaScriptCoreClass;
	if (in_fobj == slim_nil || !TJSObject_IsFunction(js_class, (TJSObject)in_fobj)) {
		/* Not do anything. */
		return SLIM_E_OK;
	}

	ret = TJSCustomFunction_Initialize(&handler_info, self);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	thread = (TJSThread)JSCustom_NewJSThread(self);
	if (thread == slim_nil) {
		TJSCustomFunction_Finalize(&handler_info);
		return SLIM_E_NOMEM;
	}

	ret = TJSCustomFunction_SetFunctionByFObject(&handler_info, (TJSObject)in_fobj);
	if (ret != SLIM_E_OK) {
		goto error;
	}

	if (in_argc > 0 && in_argv != slim_nil) {
		ret = TJSCustomFunction_AddFunctionArguments(&handler_info, in_argv, in_argc);
		if (ret != SLIM_E_OK) {
			goto error;
		}
	}

	ret = TJSCustomFunction_InvokeFunction(&handler_info, thread, slim_nil, slim_nil);
	if (ret != SLIM_E_OK) {
		goto error;
	}

	TJSCustomFunction_Finalize(&handler_info);
	return SLIM_E_OK;

error:
	TJSThread_Delete(thread);

	TJSCustomFunction_Finalize(&handler_info);
	return ret;
}

slim_int
TBrowserWindow_InvokeCallback(TBrowserWindow *self, slim_opaque in_fobj, TJSCustomValue *in_argv, slim_int in_argc)
{
	return TBrowserPane_InvokeCallback(TBrowserWindow_RootPane(self), in_fobj, in_argv, in_argc);
}

slim_int
JSCustom_JSObject_PutCS_CustomValue(slim_opaque in_object, slim_opaque in_thread,
					slim_char *in_prop, TJSCustomValue *in_value, slim_bool in_readonly)
{
	TJSGlueValue js_value;
	slim_int result, len, attr;
	slim_bool ok;

	len = slim_strlen(in_prop);
	if (in_readonly) {
		attr = JS_A_READONLY;
	} else {
		attr = JS_A_NORMAL;
	}

	result = TJSCustomValue_ToJSGlueValue(in_value, (TJSThread)in_thread, &js_value);
	if (result != SLIM_E_OK) {
		return result;
	}
	ok = JSCustom_JSObject_PutSS((TJSThread)in_thread, (TJSObject)in_object, in_prop, len, &js_value, attr);
	TJSGlueValue_Delete(&js_value);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
JSCustom_JSObject_PutCS_CS(slim_opaque in_object, slim_opaque in_thread, slim_char *in_prop,
					slim_char *in_value, slim_bool in_readonly)
{
	slim_int len1, len2, attr;
	slim_bool ok;

	len1 = slim_strlen(in_prop);
	len2 = slim_strlen(in_value);

	if (in_readonly) {
		attr = JS_A_READONLY;
	} else {
		attr = JS_A_NORMAL;
	}

	ok = JSCustom_JSObject_PutSS_SS((TJSThread)in_thread, (TJSObject)in_object, in_prop, len1, in_value, len2, attr);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
JSCustom_JSObject_PutCS_JSObject(slim_opaque in_object, slim_opaque in_thread, slim_char *in_prop,
					slim_opaque in_src_obj, slim_bool in_readonly)
{
	TJSGlueValue value;
	slim_int len, attr;
	slim_bool ok;

	len = slim_strlen(in_prop);

	ok = TJSObject_InvokeGetSS((TJSThread)in_thread, (TJSObject)in_src_obj, in_prop, len, &value);
	if (!ok) {
		return SLIM_E_OK;
	}

	if (in_readonly) {
		attr = JS_A_READONLY;
	} else {
		attr = JS_A_NORMAL;
	}

	ok = JSCustom_JSObject_PutSS((TJSThread)in_thread, (TJSObject)in_object, in_prop, len, &value, attr);
	TJSGlueValue_DeleteNTS(&value);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
JSCustom_JSObject_Get(slim_opaque in_object, slim_opaque in_thread, slim_char *in_prop,
					TJSCustomValue *out_value)
{
	TFixedString prop;
	TJSGlueValue value;
	slim_int type, ret;
	slim_bool ok;

	prop = FixedString_NewCS(in_prop);
	if (prop == slim_nil) {
		return SLIM_E_NOMEM;
	}

	ok = TJSObject_InvokeGet((TJSThread)in_thread, (TJSObject)in_object, prop, JS_OBJECTGET_FLAG_NONE, &value);
	TFixedString_Delete(prop);
	if (!ok) {
		return SLIM_E_NOTFOUND;
	}

	ret = TJSGlueValue_GetCustomType(&value, in_thread, &type);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	ok = JSCustom_JSGlueValueToCustomValue((TJSThread)in_thread, type, &value, out_value);
	TJSGlueValue_DeleteNTS(&value);
	if (!ok) {
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

slim_int
TJSCustomEnumInfo_Initialize(TJSCustomEnumInfo *self, slim_opaque in_thread, slim_opaque in_obj)
{
	TJSObject obj;
	slim_int result;

	result = TJSObject_InvokeFirstEnumObject((TJSThread)in_thread, (TJSObject)in_obj, &obj);
	if (result != SLIM_E_OK) {
		return result;
	}
	self->fThread = in_thread;
	self->fJSObject = in_obj;
	self->fFirstJSObject = (slim_opaque)obj;
	self->fCookie.fCurrentObj = obj;
	self->fCookie.fCurrentPix = slim_pix_nil;
	self->fCookie.fEnumData = 0;

	return SLIM_E_OK;
}

void
TJSCustomEnumInfo_Finalize(TJSCustomEnumInfo *self)
{
	JSCustom_JSObjectGCUnlock(self->fThread, self->fFirstJSObject);
}

slim_int
TJSCustomEnumInfo_Enumerate(TJSCustomEnumInfo *self, TFixedString *out_id, TJSCustomValue *out_value)
{
	TJSThread thread;
	TJSObject obj;
	TJSEnumCookie cookie;
	TJSGlueValue js_value;
	TFixedString id;
	slim_int result, type;
	slim_bool ok;

	SLIM_ASSERT(out_id != slim_nil);
	SLIM_ASSERT(out_value != slim_nil);

	thread = (TJSThread)self->fThread;
	obj = (TJSObject)self->fJSObject;
	cookie.fCurrentObj = self->fCookie.fCurrentObj;
	cookie.fCurrentPix = self->fCookie.fCurrentPix;
	cookie.fEnumData = self->fCookie.fEnumData;

	result = TJSObject_InvokeEnumerate(thread, obj, &cookie, &id);
	if (result == SLIM_E_NOTFOUND) {
		return SLIM_E_NOTFOUND;
	}
	if (result != SLIM_E_OK) {
		return SLIM_E_INVAL;
	}

	ok = TJSObject_InvokeGet(thread, obj, id, JS_OBJECTGET_FLAG_NONE, &js_value);
	if (!ok) {
		TFixedString_Delete(id);
		return SLIM_E_INVAL;
	}

	result = TJSGlueValue_GetCustomType(&js_value, self->fThread, &type);
	if (result != SLIM_E_OK) {
		TFixedString_Delete(id);
		TJSGlueValue_DeleteNTS(&js_value);
		return result;
	}

	ok = JSCustom_JSGlueValueToCustomValue(thread, type, &js_value, out_value);
	TJSGlueValue_DeleteNTS(&js_value);
	if (!ok) {
		TFixedString_Delete(id);
		return SLIM_E_GENERIC;
	}

	type = TJSCustomValue_Type(out_value);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_NAN ||
		type == SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY ||
		type == SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY) {
		TJSCustomValue_SetNull(out_value);
	}

	self->fCookie.fCurrentObj = cookie.fCurrentObj;
	self->fCookie.fCurrentPix = cookie.fCurrentPix;
	self->fCookie.fEnumData = cookie.fEnumData;

	*out_id = id;

	return SLIM_E_OK;
}

TJSCustomAsyncInfo
JSCustomAsyncInfo_New(TJSCustomAsyncParam *in_param)
{
	TJSCustomAsyncInfo self;
	iTJSCustomAsyncInfo *iself;
	slim_handle func_list;
	TJSObject *func_obj;
	slim_int i;

	SLIM_ASSERT(in_param != slim_nil);
	SLIM_ASSERT(in_param->fNotifyProc != slim_nil);

	self = (TJSCustomAsyncInfo)slim_handle_alloc(sizeof(iTJSCustomAsyncInfo));
	if (self == slim_nil) {
		return slim_nil;
	}

	func_list = slim_nil;
	if (in_param->fFuncObjs > 0) {
		func_list = slim_handle_alloc(sizeof(TJSObject) * in_param->fFuncObjs);
		if (func_list == slim_nil) {
			slim_handle_free((slim_handle)self);
			return slim_nil;
		}
	}

	iself = TJSCustomAsyncInfo_Locate(self);
	iself->fAsyncMethodType = in_param->fAsyncMethodType;
	iself->fIsNotified = slim_false;
	iself->fItemPix = slim_pix_nil;
	iself->fCustomObject = in_param->fCustomObject;
	iself->fCustomJSObject = (TJSObject)in_param->fCustomJSObject;
	iself->fAppHandle = in_param->fAppHandle;
	iself->fUserData = in_param->fUserData;
	iself->fUserDataDeleteProc = in_param->fUserDataDeleteProc;
	iself->fFuncObjs = in_param->fFuncObjs;
	iself->fFuncObjList = func_list;
	if (func_list != slim_nil) {
		func_obj = slim_handle_lock(iself->fFuncObjList);
		for (i = 0; i < in_param->fFuncObjs; i++) {
			func_obj[i] = (TJSObject)in_param->fFuncObj[i];
		}
		slim_handle_unlock(iself->fFuncObjList);
	}
	iself->fPane = in_param->fPane;
	iself->fNotifyProc = in_param->fNotifyProc;
	iself->fPendingProc = in_param->fPendingProc;
	iself->fAsyncUserData = slim_nil;
	iself->fAsyncUserDataCancelProc = slim_nil;
	iself->fAsyncUserDataDeleteProc = slim_nil;
	TJSCustomAsyncInfo_Unlocate(self);

	return self;
}

void
TJSCustomAsyncInfo_Delete(TJSCustomAsyncInfo self)
{
	iTJSCustomAsyncInfo *iself;

	iself = TJSCustomAsyncInfo_Lock(self);
	if (iself->fFuncObjs != 0 && iself->fFuncObjList != slim_nil) {
		slim_handle_free(iself->fFuncObjList);
	}
	if (!iself->fIsNotified && iself->fAsyncUserDataCancelProc != slim_nil) {
		(*iself->fAsyncUserDataCancelProc)(iself->fAsyncUserData);
	}
	if (iself->fUserDataDeleteProc != slim_nil) {
		(*iself->fUserDataDeleteProc)(iself->fUserData);
	}
	if (iself->fAsyncUserDataDeleteProc != slim_nil) {
		(*iself->fAsyncUserDataDeleteProc)(iself->fAsyncUserData);
	}
	TJSCustomAsyncInfo_Unlock(self);

	slim_handle_free((slim_handle)self);
}

void
TJSCustomAsyncInfo_SetNotified(TJSCustomAsyncInfo self)
{
	iTJSCustomAsyncInfo *iself;

	iself = TJSCustomAsyncInfo_Locate(self);
	iself->fIsNotified = slim_true;
	TJSCustomAsyncInfo_Unlocate(self);
}

void
TJSCustomAsyncInfo_SetItemPix(TJSCustomAsyncInfo self, slim_pix in_pix)
{
	iTJSCustomAsyncInfo *iself;

	iself = TJSCustomAsyncInfo_Locate(self);
	iself->fItemPix = in_pix;
	TJSCustomAsyncInfo_Unlocate(self);
}

void
TJSCustomAsyncInfo_SetAsyncUserData(TJSCustomAsyncInfo self, slim_opaque in_async_userdata)
{
	iTJSCustomAsyncInfo *iself;

	iself = TJSCustomAsyncInfo_Locate(self);
	iself->fAsyncUserData = in_async_userdata;
	TJSCustomAsyncInfo_Unlocate(self);
}

void
TJSCustomAsyncInfo_SetAsyncUserDataDeleteProc(TJSCustomAsyncInfo self, JSCustomAsyncUserData_DeleteProc in_proc)
{
	iTJSCustomAsyncInfo *iself;

	iself = TJSCustomAsyncInfo_Locate(self);
	iself->fAsyncUserDataDeleteProc = in_proc;
	TJSCustomAsyncInfo_Unlocate(self);
}

void
TJSCustomAsyncInfo_SetAsyncUserDataCancelProc(TJSCustomAsyncInfo self, JSCustomAsyncUserData_CancelProc in_proc)
{
	iTJSCustomAsyncInfo *iself;

	iself = TJSCustomAsyncInfo_Locate(self);
	iself->fAsyncUserDataCancelProc = in_proc;
	TJSCustomAsyncInfo_Unlocate(self);
}

JSCustomAsyncPendingProc
TJSCustomAsyncInfo_PendingProc(TJSCustomAsyncInfo self)
{
	iTJSCustomAsyncInfo *iself;
	JSCustomAsyncPendingProc proc;

	iself = TJSCustomAsyncInfo_Locate(self);
	proc = iself->fPendingProc;
	TJSCustomAsyncInfo_Unlocate(self);
	return proc;
}

JSCustomAsyncNotifyProc
TJSCustomAsyncInfo_NotifyProc(TJSCustomAsyncInfo self)
{
	iTJSCustomAsyncInfo *iself;
	JSCustomAsyncNotifyProc proc;

	iself = TJSCustomAsyncInfo_Locate(self);
	proc = iself->fNotifyProc;
	TJSCustomAsyncInfo_Unlocate(self);
	return proc;
}

JSCustomAsyncInfoUserDataDeleteProc
TJSCustomAsyncInfo_UserDataDeleteProc(TJSCustomAsyncInfo self)
{
	iTJSCustomAsyncInfo *iself;
	JSCustomAsyncInfoUserDataDeleteProc proc;

	iself = TJSCustomAsyncInfo_Locate(self);
	proc = iself->fUserDataDeleteProc;
	TJSCustomAsyncInfo_Unlocate(self);
	return proc;
}

JSCustomAsyncUserData_CancelProc
TJSCustomAsyncInfo_AsyncUserDataCancelProc(TJSCustomAsyncInfo self)
{
	iTJSCustomAsyncInfo *iself;
	JSCustomAsyncUserData_CancelProc proc;

	iself = TJSCustomAsyncInfo_Locate(self);
	proc = iself->fAsyncUserDataCancelProc;
	TJSCustomAsyncInfo_Unlocate(self);
	return proc;
}

JSCustomAsyncUserData_DeleteProc
TJSCustomAsyncInfo_AsyncUserDataDeleteProc(TJSCustomAsyncInfo self)
{
	iTJSCustomAsyncInfo *iself;
	JSCustomAsyncUserData_DeleteProc proc;

	iself = TJSCustomAsyncInfo_Locate(self);
	proc = iself->fAsyncUserDataDeleteProc;
	TJSCustomAsyncInfo_Unlocate(self);
	return proc;
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
JSCustom_PaneIsInvalid(TBrowserPane *in_pane)
{
	TJSContext context;
	TJSObject gobj;
	TJSClass *js_class;
	TDOMBindClass *bind_class;
	slim_pix window_pix;
	TDOMBindWindow *window;
	slim_bool invalid;

	context = TBrowserPane_JSContext(in_pane);
	SLIM_ASSERT(context != slim_nil);

	gobj = TJSContext_GObj(context);
	SLIM_ASSERT(gobj != js_obj_nil);
	js_class = TJSContext_JSClass(context);
	SLIM_ASSERT(TDOMObj_IsDOMObj(js_class, gobj));

	bind_class = TScriptEngineClass_GetBindClass(js_class);
	window_pix = TDOMObj_GetWindowPix(js_class, gobj);

	window = DOMBind_LocateItem(bind_class, window_pix);
	invalid = TDOMBindWindow_IsInvalid(window);
	DOMBind_UnlocateItem(bind_class, window_pix);

	return invalid;
}
#endif /* SLIM_CONFIG_DEBUG */

void
TJSCustomAsyncInfo_GCMark(TJSCustomAsyncInfo self, TJSClass *in_class)
{
	TBrowserPane *pane;
	iTJSCustomAsyncInfo *iself;
	TJSObject *obj;
	slim_int i;

	pane = TJSCustomAsyncInfo_Pane(self);
	SLIM_ASSERT(pane != slim_nil);

	SLIM_ASSERT(!JSCustom_PaneIsInvalid(pane));

	iself = TJSCustomAsyncInfo_Locate(self);
	if (iself->fCustomJSObject != slim_nil) {
#ifdef SLIM_CONFIG_LOOM
		/* todo */
		TJSObject_SetGCGray(in_class, iself->fCustomJSObject, slim_nil);
#else /* start !SLIM_CONFIG_LOOM */
		TJSObject_SetGCGray(in_class, iself->fCustomJSObject);
#endif /* end !SLIM_CONFIG_LOOM */
	}
	if (iself->fFuncObjList != slim_nil) {
		obj = (TJSObject *)slim_handle_locate(iself->fFuncObjList);
		for (i = 0; i < iself->fFuncObjs; i++) {
			if (obj[i] != js_obj_nil) {
#ifdef SLIM_CONFIG_LOOM
				/* todo */
				TJSObject_SetGCGray(in_class, obj[i], slim_nil);
#else /* start !SLIM_CONFIG_LOOM */
				TJSObject_SetGCGray(in_class, obj[i]);
#endif /* end !SLIM_CONFIG_LOOM */
			}
		}
		slim_handle_unlocate(iself->fFuncObjList);
	}
	TJSCustomAsyncInfo_Unlocate(self);
}

static TJSCustomClass *
TBrowser_JSCustomClass(TBrowser *self)
{
	slim_pix pix;
	TBRLocalParam_JSCustom *param_jscustom;
	TJSCustomClass *jscustom_class;

	pix = TBrowser_FindLocalParam(self, SLIM_BRLCPRM_JSCUSTOM);
	if (pix == slim_pix_nil) {
		/* for safety */
		return slim_nil;
	}

	param_jscustom = TBrowser_LocateLocalParam(self, pix);
	jscustom_class= param_jscustom->fJSCustomClass;
	TBrowser_UnlocateLocalParam(self, pix);
	SLIM_ASSERT(jscustom_class != slim_nil);

	return jscustom_class;
}

static TJSCustomManager *
TBrowser_JSCustomManager(TBrowser *self)
{
	TJSCustomClass *jscustom_class;

	jscustom_class = TBrowser_JSCustomClass(self);

	return &jscustom_class->fJSCustomManager;
}

TJSCustomManager *
WidgetJS_CustomManager(TJSThread in_thread)
{
	TWidgetClass *widget_class;

	widget_class = WidgetJS_WidgetClass(in_thread);
	SLIM_ASSERT(widget_class != slim_nil);

	return &widget_class->fJSCustomClass.fJSCustomManager;
}

slim_pix
JSCustom_NewAsyncInfo(slim_opaque in_thread, TJSCustomAsyncParam *in_param, slim_int *out_index)
{
	TJSCustomManager *manager;

	manager = WidgetJS_CustomManager((TJSThread)in_thread);
	SLIM_ASSERT(manager != slim_nil);

	in_param->fPane = WidgetJS_BrowserPane((TJSThread)in_thread);
	SLIM_ASSERT(in_param->fPane != slim_nil);

	return TJSCustomManager_AddAsyncInfo(manager, in_param, out_index);
}

void
JSCustom_DeleteAsyncInfo(slim_opaque in_thread, slim_pix in_pix)
{
	TJSCustomManager *manager;

	manager = WidgetJS_CustomManager((TJSThread)in_thread);
	SLIM_ASSERT(manager != slim_nil);

	TJSCustomManager_RemoveAsyncInfo(manager, in_pix);
}

slim_bool
JSCustom_DeleteAsyncInfoByIndex(slim_opaque in_thread, slim_int in_index)
{
	TJSCustomManager *manager;
	slim_pix pix;

	manager = WidgetJS_CustomManager((TJSThread)in_thread);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, in_index);
	if (pix == slim_pix_nil) {
		return slim_false;
	}

	TJSCustomManager_RemoveAsyncInfo(manager, pix);
	return slim_true;
}

TJSCustomAsyncInfo
JSCustom_GetAsyncInfo(slim_opaque in_thread, slim_pix in_pix)
{
	TJSCustomManager *manager;

	manager = WidgetJS_CustomManager((TJSThread)in_thread);
	SLIM_ASSERT(manager != slim_nil);

	return TJSCustomManager_AsyncInfo(manager, in_pix);
}

slim_int
JSCustom_GetAsyncInfoIndex(slim_opaque in_thread, slim_pix in_pix)
{
	TJSCustomManager *manager;

	manager = WidgetJS_CustomManager((TJSThread)in_thread);
	SLIM_ASSERT(manager != slim_nil);

	return TJSCustomManager_AsyncInfoIndex(manager, in_pix);
}

SLIM_API slim_bool
TBrowser_JSCustomAsyncIsDeleted(TBrowser *self, slim_opaque in_info)
{
	TJSCustomManager *manager;
	slim_pix pix;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix != slim_pix_nil) {
		return slim_false;
	}
	return slim_true;
}

SLIM_API slim_opaque
TBrowser_JSCustomGetAsyncAppHandle(TBrowser *self, slim_opaque in_info)
{
	TJSCustomManager *manager;
	slim_pix pix;
	TJSCustomAsyncInfo info;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix == slim_pix_nil) {
		return slim_nil;
	}

	info = TJSCustomManager_AsyncInfo(manager, pix);
	SLIM_ASSERT(info != slim_nil);

	return (slim_opaque)TJSCustomAsyncInfo_AppHandle(info);
}

SLIM_API TBrowserWindow *
TBrowser_JSCustomGetAsyncWindow(TBrowser *self, slim_opaque in_info)
{
	TJSCustomManager *manager;
	slim_pix pix;
	TJSCustomAsyncInfo info;
	TBrowserPane *pane;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix == slim_pix_nil) {
		return slim_nil;
	}

	info = TJSCustomManager_AsyncInfo(manager, pix);
	SLIM_ASSERT(info != slim_nil);

	pane = TJSCustomAsyncInfo_Pane(info);

	return TBrowserPane_BrowserWindow(pane);
}

SLIM_API slim_opaque
TBrowser_JSCustomGetAsyncUserData(TBrowser *self, slim_opaque in_info)
{
	TJSCustomManager *manager;
	slim_pix pix;
	TJSCustomAsyncInfo info;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix == slim_pix_nil) {
		return slim_nil;
	}

	info = TJSCustomManager_AsyncInfo(manager, pix);
	SLIM_ASSERT(info != slim_nil);

	return TJSCustomAsyncInfo_AsyncUserData(info);
}

SLIM_API void
TBrowser_JSCustomSetAsyncUserData(TBrowser *self, slim_opaque in_info, slim_opaque in_async_userdata)
{
	TJSCustomManager *manager;
	slim_pix pix;
	TJSCustomAsyncInfo info;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix == slim_pix_nil) {
		return;
	}

	info = TJSCustomManager_AsyncInfo(manager, pix);
	SLIM_ASSERT(info != slim_nil);

	TJSCustomAsyncInfo_SetAsyncUserData(info, in_async_userdata);
}

SLIM_API JSCustomAsyncUserData_DeleteProc
TBrowser_JSCustomGetAsyncUserDataDeleteProc(TBrowser *self, slim_opaque in_info)
{
	TJSCustomManager *manager;
	slim_pix pix;
	TJSCustomAsyncInfo info;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix == slim_pix_nil) {
		return slim_nil;
	}

	info = TJSCustomManager_AsyncInfo(manager, pix);
	SLIM_ASSERT(info != slim_nil);

	return TJSCustomAsyncInfo_AsyncUserDataDeleteProc(info);
}

SLIM_API void
TBrowser_JSCustomSetAsyncUserDataDeleteProc(TBrowser *self, slim_opaque in_info, JSCustomAsyncUserData_DeleteProc in_proc)
{
	TJSCustomManager *manager;
	slim_pix pix;
	TJSCustomAsyncInfo info;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix == slim_pix_nil) {
		return;
	}

	info = TJSCustomManager_AsyncInfo(manager, pix);
	SLIM_ASSERT(info != slim_nil);

	TJSCustomAsyncInfo_SetAsyncUserDataDeleteProc(info, in_proc);
}

SLIM_API JSCustomAsyncUserData_CancelProc
TBrowser_JSCustomGetAsyncUserDataCancelProc(TBrowser *self, slim_opaque in_info)
{
	TJSCustomManager *manager;
	slim_pix pix;
	TJSCustomAsyncInfo info;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix == slim_pix_nil) {
		return slim_nil;
	}

	info = TJSCustomManager_AsyncInfo(manager, pix);
	SLIM_ASSERT(info != slim_nil);

	return TJSCustomAsyncInfo_AsyncUserDataCancelProc(info);
}

SLIM_API void
TBrowser_JSCustomSetAsyncUserDataCancelProc(TBrowser *self, slim_opaque in_info, JSCustomAsyncUserData_CancelProc in_proc)
{
	TJSCustomManager *manager;
	slim_pix pix;
	TJSCustomAsyncInfo info;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix == slim_pix_nil) {
		return;
	}

	info = TJSCustomManager_AsyncInfo(manager, pix);
	SLIM_ASSERT(info != slim_nil);

	TJSCustomAsyncInfo_SetAsyncUserDataCancelProc(info, in_proc);
}

SLIM_API slim_int
TBrowser_JSCustomNotifyAsync(TBrowser *self, slim_opaque in_info, slim_int in_notify_type,
			slim_opaque in_result_data, JSCustomNotifyAsyncResultData_DeleteProc in_proc)
{
	TJSCustomManager *manager;
	TJSCustomAsyncInfo info;
	JSCustomAsyncNotifyProc proc;
	slim_opaque custom_obj;
	slim_pix pix;
	slim_int result;

	manager = TBrowser_JSCustomManager(self);
	SLIM_ASSERT(manager != slim_nil);

	pix = TJSCustomManager_FindAsyncInfo(manager, (slim_int)in_info);
	if (pix == slim_pix_nil) {
		return SLIM_E_OK;
	}

	if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_CANCEL) {
		/* The event handler is not executed.  */
		TJSCustomManager_RemoveAsyncInfo(manager, pix);
		return SLIM_E_OK;
	}

	info = TJSCustomManager_AsyncInfo(manager, pix);
	SLIM_ASSERT(info != slim_nil);

	custom_obj = TJSCustomAsyncInfo_CustomObject(info);

	proc = TJSCustomAsyncInfo_NotifyProc(info);
	if (proc == slim_nil) {
		return SLIM_E_INVAL;
	}
	result = (*proc)(custom_obj, info, in_notify_type, in_result_data, in_proc);
	TJSCustomAsyncInfo_SetNotified(info);

	TJSCustomManager_RemoveAsyncInfo(manager, pix);

	return result;
}

slim_pix
JSCustom_AddMarkObject(slim_opaque in_thread, slim_opaque in_obj)
{
	TJSCustomManager *manager;
	TJSCustomMarkItem item;

	manager = WidgetJS_CustomManager((TJSThread)in_thread);
	SLIM_ASSERT(manager != slim_nil);

	item.fJSObject = (TJSObject)in_obj;
	item.fPane = WidgetJS_BrowserPane((TJSThread)in_thread);

	return TJSCustomManager_AddMarkItem(manager, &item);
}

void
JSCustom_RemoveMarkObject(slim_opaque in_thread, slim_pix in_pix)
{
	TJSCustomManager *manager;

	manager = WidgetJS_CustomManager((TJSThread)in_thread);
	SLIM_ASSERT(manager != slim_nil);

	TJSCustomManager_RemoveMarkItem(manager, in_pix);
}

slim_opaque
JSCustom_GetMarkObject(slim_opaque in_thread, slim_pix in_pix)
{
	TJSCustomManager *manager;

	manager = WidgetJS_CustomManager((TJSThread)in_thread);
	SLIM_ASSERT(manager != slim_nil);

	return (slim_opaque)TJSCustomManager_MarkItemObject(manager, in_pix);
}

slim_opaque
TBrowserWindow_GetMarkObject(TBrowserWindow *self, slim_pix in_pix)
{
	TJSCustomManager *manager;

	manager = TBrowser_JSCustomManager(TBrowserWindow_Browser(self));
	SLIM_ASSERT(manager != slim_nil);

	return (slim_opaque)TJSCustomManager_MarkItemObject(manager, in_pix);
}

void
TBrowserWindow_JSCustomRemoveMarkObject(TBrowserWindow *self, slim_pix in_pix)
{
	TJSCustomManager *manager;

	manager = TBrowser_JSCustomManager(TBrowserWindow_Browser(self));
	SLIM_ASSERT(manager != slim_nil);

	TJSCustomManager_RemoveMarkItem(manager, in_pix);
}

slim_opaque
TBrowserPane_GetMarkObject(TBrowserPane *self, slim_pix in_pix)
{
	TJSCustomManager *manager;

	manager = TBrowser_JSCustomManager(TBrowserPane_Browser(self));
	SLIM_ASSERT(manager != slim_nil);

	return (slim_opaque)TJSCustomManager_MarkItemObject(manager, in_pix);
}

void
TBrowserPane_JSCustomRemoveMarkObject(TBrowserPane *self, slim_pix in_pix)
{
	TJSCustomManager *manager;

	manager = TBrowser_JSCustomManager(TBrowserPane_Browser(self));
	SLIM_ASSERT(manager != slim_nil);

	TJSCustomManager_RemoveMarkItem(manager, in_pix);
}

slim_opaque
JSCustom_NewJSThread(TBrowserPane *in_pane)
{
	TPageDepot *pagedepot;
	TPageDepotScriptEngine *script_engine;
	TJSContext context;
	TJSThread thread;

	pagedepot = TBrowserPane_PageDepot(in_pane);
	script_engine = TPageDepot_FindScriptEngine(pagedepot, SLIM_MIME_TEXT_JAVASCRIPT, slim_true);
	if (script_engine == slim_nil) {
		return slim_nil; /* pane has not started yet or script is disable or no memory */
	}

	/* getting global object */
	context = (TJSContext)script_engine->fContext;
	SLIM_ASSERT(context != slim_nil);

	thread = JSThread_New(context);
	if (thread == slim_nil) {
		return slim_nil;
	}
#ifdef SLIM_CONFIG_LOOM_DEBUG
	
	if(thread)
	{
		thread->fPageDepotScriptEngine = (slim_opaque)script_engine;
	}
#endif

	return (slim_opaque)thread;
}

slim_opaque
JSCustom_GetObjectSS(slim_opaque in_thread, slim_char *in_path, slim_int in_len)
{
	return (slim_opaque)WidgetJS_GetObjectSS((TJSThread)in_thread, in_path, in_len);
}

slim_int
JSCustom_InvokeCallback(slim_opaque in_thread, slim_opaque in_fobj,
						TJSCustomValue *in_argv, slim_int in_argc)
{
	TJSThread thread;
	TBrowserPane *pane;
	TJSClass *js_class;
	TJSCustomFunction handler_info;
	slim_int ret;

	thread = (TJSThread)in_thread;
	pane = WidgetJS_BrowserPane(thread);
	SLIM_ASSERT(pane != slim_nil);

	js_class = TJSThread_JSClass(thread);
	if (!TJSObject_IsFunction(js_class, (TJSObject)in_fobj)) {
		return SLIM_E_NOTFOUND;
	}

	ret = TJSCustomFunction_Initialize(&handler_info, pane);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	ret = TJSCustomFunction_SetFunctionByFObject(&handler_info, (TJSObject)in_fobj);
	if (ret != SLIM_E_OK) {
		return ret;
	}

	if (in_argc > 0 && in_argv != slim_nil) {
		ret = TJSCustomFunction_AddFunctionArguments(&handler_info, in_argv, in_argc);
		if (ret != SLIM_E_OK) {
			goto error;
		}
	}

	ret = TJSCustomFunction_InvokeFunction(&handler_info, thread, slim_nil, slim_nil);
	if (ret != SLIM_E_OK) {
		goto error;
	}

	TJSCustomFunction_Finalize(&handler_info);
	return SLIM_E_OK;

error:
	TJSCustomFunction_Finalize(&handler_info);
	return ret;
}

slim_int
JSCustom_InvokeCallbackCS(slim_opaque in_thread, slim_char *in_path, slim_char *in_method,
						TJSCustomValue *in_argv, slim_int in_argc)
{
	TJSObject obj, fobj;
	TJSGlueValue value;
	slim_bool ok;

	obj = (TJSObject)JSCustom_GetObjectSS(in_thread, in_path, slim_strlen(in_path));
	SLIM_ASSERT(obj != js_obj_nil);
	if (obj == slim_nil) {
		return SLIM_E_GENERIC;
	}

	ok = TJSObject_InvokeGetSS((TJSThread)in_thread, obj, in_method, slim_strlen(in_method), &value);
	if (!ok) {
		return SLIM_E_NOTFOUND;
	}

	fobj = TJSGlueValue_FObj(&value);
	if (fobj == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	return JSCustom_InvokeCallback(in_thread, (slim_opaque)fobj, in_argv, in_argc);
}

slim_int
JSCustom_InvokeCallbackByMethodName(slim_opaque in_thread, slim_opaque in_obj, slim_char *in_method,
						TJSCustomValue *in_argv, slim_int in_argc)
{
	TJSObject fobj;
	TJSGlueValue value;
	slim_bool ok;

	ok = TJSObject_InvokeGetSS((TJSThread)in_thread, (TJSObject)in_obj, in_method, slim_strlen(in_method), &value);
	if (!ok) {
		return SLIM_E_NOTFOUND;
	}

	fobj = TJSGlueValue_FObj(&value);
	if (fobj == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	return JSCustom_InvokeCallback(in_thread, (slim_opaque)fobj, in_argv, in_argc);
}

static TPageDepotScriptEngine *
TBrowserPane_PageDepotScriptEngine(TBrowserPane *in_pane)
{
	TPageDepot *depot;

	depot = TBrowserPane_PageDepot(in_pane);
	if (depot == slim_nil) {
		return slim_nil;
	}

	return TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
}

static slim_int
TDOMBind_JSCustomProgressEntryProgress(TDOMBind *self, slim_pix in_entry_pix, 
			TDOMBindProgressEntry *in_entry, slim_int in_limit_time, slim_int *out_sleep)
{
	TJSCustomProgressEntry *entry;
	JSCustom_ProgressEntryProgressProc proc;
	slim_int result;

	entry = (TJSCustomProgressEntry *)in_entry;
	proc = entry->fParam.fProgressProc;

	if (proc != slim_nil) {
		result = (*proc)(entry->fParam.fUserData, in_limit_time, out_sleep);
		return result;
	}

	*out_sleep = SLIM_INT_MAX;
	return SLIM_E_OK;

}

static void
TDOMBind_JSCustomProgressEntryFinalize(TDOMBind *self, slim_pix in_entry_pix, 
			TDOMBindProgressEntry *in_entry, slim_int in_err)
{
	TJSCustomProgressEntry *entry;
	JSCustom_ProgressEntryFinalizeProc proc;

	entry = (TJSCustomProgressEntry *)in_entry;
	proc = entry->fParam.fFinalizeProc;

	if (proc != slim_nil) {
		(*proc)(entry->fParam.fUserData, in_err);
	}
}

slim_int
JSCustom_AddProgressEntry(TBrowserPane *in_pane, TJSCustomProgressEntryParam *in_param)
{
	slim_pix pix;
	TJSCustomProgressEntry *entry;
	TPageDepotScriptEngine *script_engine;
	TDOMBind *dom_bind;

	script_engine = TBrowserPane_PageDepotScriptEngine(in_pane);
	if (script_engine == slim_nil) {
		return SLIM_E_GENERIC;
	}
	dom_bind = &script_engine->fDOMBind;

	pix = TDOMBind_NewProgressEntry(dom_bind, TDOMBind_JSCustomProgressEntryProgress, 
				TDOMBind_JSCustomProgressEntryFinalize, sizeof(TJSCustomProgressEntry));
	if (pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}

	entry = DOMBind_LocateItem(dom_bind->fClass, pix);
	slim_memcpy(&entry->fParam, in_param, sizeof(TJSCustomProgressEntryParam));
	DOMBind_UnlocateItem(dom_bind->fClass, pix);

	TBrowser_WakeUpApplication(TBrowserPane_Browser(in_pane));

	return SLIM_E_OK;
}

slim_int
JSCustom_GetMaxStayTime(slim_opaque in_thread)
{
	TBrowser *browser;

	browser = WidgetJS_Browser((TJSThread)in_thread);
	return browser->fJavaScriptClass.fMaxStayTime;
}

/*
 * See also JSDelayCCodeObject_New in jsobjobj.c
 */
slim_bool
JSCustom_NewCCodeObject(TJSThread in_thread, TJSObject in_object, slim_pix in_pix,
			TJSCustomProperty *in_property, TJSCCodeInfo *in_ccode_info, TJSGlueValue *out_value)
{
	slim_bool ok;
	TJSClass *js_class;
	TJSObject context_object, object;

	js_class = TJSThread_JSClass(in_thread);

	/**
	 * @todo  We must confirm whether the following assumption is true or false.
	 *
	 *          TJSThread_ContextObject(in_thread) == "context object in which in_object is created"
	 */
	context_object = TJSThread_ContextObject(in_thread);

	TJSGlueValue_SetUndefined(out_value);

	object = JSCCodeObject_New(in_thread, context_object, JS_OBJ_PERMANENT, slim_nil, slim_nil,
						in_ccode_info, (slim_opaque)in_pix);
	if (object == js_obj_nil) {
		return slim_false;
	}

	TJSGlueValue_SetObj(out_value, js_class, object);
	ok = TJSObject_Put(in_thread, in_object, in_property->uCommon.fName, out_value, JS_A_READONLY | JS_A_DONTDELETE);
	TJSObject_GCUnlock(js_class, object);

	return ok;
}

void
JSCustom_InvokeJSCustomCCons(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSGlueRegArray *in_arg)
{
	TJSClass *classe;
	slim_pix pix;

	classe = TJSThread_JSClass(in_thrd);

	pix = (slim_pix)TJSCCodeObject_PreCheckData(classe, in_function);
	SLIM_ASSERT(pix != slim_pix_nil);

	/*
	 * todo ConvertArgv
	 */

	in_this = JSCustomObject_NewX(in_thrd, pix, slim_nil);
	if (in_this == js_obj_nil) {
		TJSThread_SetMemoryError(in_thrd);
		return;
	}

	TJSThread_ReturnSetObj(in_thrd, in_this);
	TJSObject_GCUnlock(classe, in_this);
}


static void
TBRLocalParam_JSCustom_Tidy(TBRLocalParam *self)
{
}

static void
TBRLocalParam_JSCustom_Init(TBRLocalParam_JSCustom *self, TBrowser *in_browser,
							TJSCustomClass *in_custom_class)
{
	TBRLocalParam_Init(&self->fBase, SLIM_BRLCPRM_JSCUSTOM, TBRLocalParam_JSCustom_Tidy);
	self->fJSCustomClass = in_custom_class;
}

static slim_bool
JSBind_JSCustom_PutBaseObject(TJSProxyObjectClass *in_proxy_class, TJSThread in_thread, TJSObject in_global_object, slim_pix in_object_pix, TJSCustomProperty *in_property)
{
	TJSObject object;
	slim_char *name;
	slim_int result;
	slim_opaque custom_object; 

	name = TFixedString_Lock(in_property->uCommon.fName);
	object = TJSProxyObjectClass_PutBaseObject(in_proxy_class, in_thread, in_global_object, name, in_object_pix);
	TFixedString_Unlock(in_property->uCommon.fName);
	if (object == slim_nil) {
		return slim_false;
	}

	if (in_property->uObject.fNewProc != slim_nil) {
		SLIM_ASSERT(WidgetJS_Widget(in_thread) != slim_nil);
		result = (*in_property->uObject.fNewProc)(in_property->uObject.fUserData, TWidget_InstanceID(WidgetJS_Widget(in_thread)),
										(slim_opaque)object, slim_nil, (slim_opaque)in_thread, &custom_object);
		/* Ugh! custom_object is necessary? */
		/* Ugh! handling error case? */
		SLIM_ASSERT(result == SLIM_E_OK);
	}

	return slim_true;
}

slim_bool
TJSCustomClass_NewContext(TJSCustomClass *self, TPageDepotScriptEngine *in_script)
{
	slim_bool ok;
	TJSContext context;
	TJSObject global_object;
	TJSThread thread;
	TJSCustomManager *jscustom_manager;
	TJSCustomProperty *property;
	slim_pix pix;

	context = (TJSContext)in_script->fContext;
	SLIM_ASSERT(context != slim_nil);
	
	global_object = TJSContext_GObj(context);
	SLIM_ASSERT(global_object != slim_nil);

	if (!TJSCustomManager_NewContext(&self->fJSCustomManager, in_script)) {
		SLIM_ASSERT_MSG(slim_false, "TJSCustomClass_NewContext : fail to TJSCustomManager_NewContext");
		return slim_false;
	}

	thread = JSThread_New(context);
	if (thread == slim_nil) {
		SLIM_ASSERT_MSG(slim_false, "TJSCustomClass_NewContext : fail to allocate TJSThread");
		return slim_false;
	}

#ifdef SLIM_CONFIG_LOOM
		
		if(thread)
		{
			thread->fPageDepotScriptEngine = (slim_opaque)in_script;
		}
#endif

	jscustom_manager = &self->fJSCustomManager;
	SLIM_ASSERT(jscustom_manager != slim_nil);

	pix = TJSCustomManager_FirstChild(jscustom_manager, jscustom_manager->fCustomObjRoot);
	while (pix != slim_pix_nil) {
		property = TJSCustomManager_LockItem(jscustom_manager, pix);
		SLIM_ASSERT(property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT);
		ok = JSBind_JSCustom_PutBaseObject(&self->fJSProxyObjectClass, thread, global_object, pix, property);
		TJSCustomManager_UnlockItem(jscustom_manager, pix);
		if(!ok) {
			TJSThread_Delete(thread);
			return slim_false;
		}
		pix = TJSCustomManager_NextItem(jscustom_manager, pix);
	}

	TJSThread_Delete(thread);
	return slim_true;
}

void
TJSCustomClass_DeleteContext(TJSCustomClass *self, TPageDepotScriptEngine *in_script)
{
	TJSCustomManager_DeleteContext(&self->fJSCustomManager, in_script);
}

void
TJSCustomClass_Initialize(TJSCustomClass *self, TBrowser *in_browser)
{
	slim_pix pix;
	slim_bool ok;
	TBRLocalParam_JSCustom param;

	ok = TDataArena_Initialize(&self->fDataArena);
	SLIM_ASSERT(ok);
	if (!ok) {
		return;
	}

	ok = TJSCustomManager_Initialize(&self->fJSCustomManager, &self->fDataArena, &in_browser->fJavaScriptCoreClass);
	if (!ok) {
		TDataArena_Finalize(&self->fDataArena);
		return;
	}

	JSProxyObject_Initialize(&self->fJSProxyObjectClass, in_browser, &self->fJSCustomManager);

	TBRLocalParam_JSCustom_Init(&param, in_browser, self);

	pix = TBrowser_AppendLocalParam(in_browser, &param.fBase, sizeof(TBRLocalParam_JSCustom));
	if (pix == slim_pix_nil) {
		SLIM_ASSERT_MSG(slim_false, "TBrowser_WidgetInitialize : Fail to add a widget class parameter");
		JSProxyObject_Finalize(&self->fJSProxyObjectClass);		TBRLocalParam_JSCustom_Tidy(&param.fBase);
		TJSCustomManager_Finalize(&self->fJSCustomManager);
		TDataArena_Finalize(&self->fDataArena);
		return;
	}
}

void
TJSCustomClass_Finalize(TJSCustomClass *self)
{
	JSProxyObject_Finalize(&self->fJSProxyObjectClass);	TJSCustomManager_Finalize(&self->fJSCustomManager);
	TDataArena_Finalize(&self->fDataArena);
}

/*
 * Throws SecurityException
 */
void
JSCustom_ThrowSecurityException(TJSThread in_thread, TJSCustomManager *in_manager, slim_pix in_object_pix)
{
	TJSObject obj;
	TJSCustomExceptionItem *item;
	slim_pix pix;
	slim_int object_type;
	TJSCustomNewErrorObjectProc proc;

	object_type = TJSCustomManager_GetObjectType(in_manager, in_object_pix);
	obj = js_obj_nil;

	pix = TJSCustomManager_FirstChild(in_manager, in_manager->fSecurityExceptionRoot);
	while (pix != slim_pix_nil) {
		item = TJSCustomManager_LockItem(in_manager, pix);
		if (object_type == item->fObjectType) {
			proc = item->fNewErrorObjectProc;
			SLIM_ASSERT(proc != slim_nil);
			obj = (TJSObject)((*proc)((slim_opaque)in_thread));
			TJSCustomManager_UnlockItem(in_manager, pix);
			break;
		}
		TJSCustomManager_UnlockItem(in_manager, pix);
		pix = TJSCustomManager_NextItem(in_manager, pix);
	}

	if (obj != js_obj_nil) {
#ifdef SLIM_CONFIG_LOOM
		jsFState_PushObject(sii_reint_cast(jsbFThread *, in_thread->fThread), &obj->u.CellObject);
		jsFState_SetLastError(sii_reint_cast(jsbFThread *, in_thread->fThread), jsFState_E_EXCEPTION);
#else /* start !SLIM_CONFIG_LOOM */
		TJSThread_SetUserErrorObject(in_thread, obj);
#endif /* end !SLIM_CONFIG_LOOM */
	}

}

slim_int
JSCustom_InvokeCustomMethod_CheckFeature(TJSThread in_thread, TJSCustomManager *in_custom_manager,
										 slim_pix in_object_pix, slim_pix in_method_pix)
{
	TJSCustomProperty *property;
	TWidgetContent widgetcontent;
	iTWidgetContent *iwidgetcontent;
	TWidgetConfigFeatureXMLInfo *feature_info;
	TURLString feature;
	slim_char *feature_c;
	slim_int i, result;
	slim_bool ok;
	slim_pix pix, parent_pix;

	SLIM_ASSERT(in_custom_manager != slim_nil);
	SLIM_ASSERT(in_object_pix != slim_pix_nil);

	SLIM_ASSERT(WidgetJS_Widget(in_thread) != slim_nil);
	SLIM_ASSERT(TWidget_WidgetContent(WidgetJS_Widget(in_thread)) != slim_nil);
	widgetcontent = TWidget_WidgetContent(WidgetJS_Widget(in_thread));

	iwidgetcontent = TWidgetContent_Lock(widgetcontent);
	if (iwidgetcontent->fConfigXMLInfo.fFeatures <= 0) {
		result = SLIM_E_NOTFOUND;
		goto exit;
	}

	pix = in_method_pix;

	result = SLIM_E_NOTFOUND;
	while (result == SLIM_E_NOTFOUND && pix != slim_pix_nil) {
		parent_pix = TJSCustomManager_ParentItem(in_custom_manager, pix);
		if (parent_pix == in_custom_manager->fCustomObjRoot) {
			/* SLIM_E_NOTFOUND */
			break;
		}
		property = TJSCustomManager_LockItem(in_custom_manager, pix);
		switch (property->uCommon.fType) {
		case SLIM_JSCUSTOMPROPERTY_TYPE_ROOT:
		case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
			TJSCustomManager_UnlockItem(in_custom_manager, pix);
			goto exit;
		case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
			feature = property->uObject.fFeature;
			break;
		case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
			feature = property->uMethod.fFeature;
			break;
		default:
			SLIM_ASSERT(slim_false);
			TJSCustomManager_UnlockItem(in_custom_manager, pix);
			goto exit;
		}
		if (feature == slim_nil) {
			/* for safety */
			TJSCustomManager_UnlockItem(in_custom_manager, pix);
			result = SLIM_E_OK;
			break;
		}
		feature_c = TURLString_Lock(feature);
		feature_info = slim_vhandle_lock(iwidgetcontent->fConfigXMLInfo.fFeatureList);
		for (i = 0; i < iwidgetcontent->fConfigXMLInfo.fFeatures; i++) {
			ok = TString_EqualSS(feature_info->fName, feature_c, TURLString_Length(feature));
			if (ok) {
				result = SLIM_E_OK;
				break;
			}
			feature_info++;
		}
		slim_vhandle_unlock(iwidgetcontent->fConfigXMLInfo.fFeatureList);
		TURLString_Unlock(feature);
		TJSCustomManager_UnlockItem(in_custom_manager, pix);
		if (result == SLIM_E_OK) {
			break;
		}
		pix = parent_pix;
	}

exit:
	TWidgetContent_Unlock(widgetcontent);
	return result;
}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
/* return value:
 *	SLIM_E_OK
 *	SLIM_E_GENERIC
 *	SLIM_E_NOMEM
 *	SLIM_E_NOTFOUND
 */
slim_int
JSCustom_InvokeCustomMethod_CheckBONDI(TJSThread in_thread, TJSCustomManager *in_manager, slim_pix in_object_pix,
					slim_pix in_method_pix, TJSCustomValue *in_argv, slim_int in_argc, slim_int *out_policy) 
{
	slim_int result;

	result = SLIM_E_NOTFOUND;
	*out_policy = SLIM_BONDI_SECURITYPOLICY_DENY;

	result = TJSCustomManager_CheckSecurityPolicy(in_manager, WidgetJS_Widget(in_thread),
								in_method_pix, in_argv, in_argc, out_policy);
	if (result != SLIM_E_OK) {
		return result;
	}
	if (*out_policy != SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW) {
		JSCustom_ThrowSecurityException(in_thread, in_manager, in_object_pix);
	}
	return result;
}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */


#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
