/*
	slim_jscustom_value.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

/* TJSCustomValue */

void
TJSCustomValue_Initialize(TJSCustomValue *self)
{
	slim_memset(self, 0, sizeof(TJSCustomValue));

	self->fType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
}

void
TJSCustomValue_Finalize(TJSCustomValue *self)
{
	switch (self->fType) {
	case SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED:
	case SLIM_JSCUSTOMVALUE_TYPE_NAN:
	case SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY:
	case SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY:
	case SLIM_JSCUSTOMVALUE_TYPE_NULL:
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
	case SLIM_JSCUSTOMVALUE_TYPE_ERROR:
	case SLIM_JSCUSTOMVALUE_TYPE_TIME:
	case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
	case SLIM_JSCUSTOMVALUE_TYPE_DEFAULT:
	case SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION:
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
	case SLIM_JSCUSTOMVALUE_TYPE_EVAL:
		if (self->fNeedRelease && self->u.String != slim_nil) {
			slim_memory_free(self->u.String);
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static void
TJSCustomValue_Clear(TJSCustomValue *self)
{
	TJSCustomValue_Finalize(self);
	TJSCustomValue_Initialize(self);
}

void
TJSCustomValue_ShallowCopy(TJSCustomValue *self, TJSCustomValue *out_value, slim_bool in_release)
{
	slim_memcpy(out_value, self, sizeof(TJSCustomValue));
	if (in_release) {
		self->fNeedRelease = slim_false;
	} else {
		out_value->fNeedRelease = slim_false;
	}
}

slim_int
TJSCustomValue_Type(TJSCustomValue *self)
{
	return self->fType;
}

slim_bool
TJSCustomValue_Boolean(TJSCustomValue *self)
{
	SLIM_ASSERT(self->fType == SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN);
	return self->u.Boolean;
}

slim_int
TJSCustomValue_Integer(TJSCustomValue *self)
{
	SLIM_ASSERT(self->fType == SLIM_JSCUSTOMVALUE_TYPE_INTEGER);
	return self->u.Integer;
}

slim_double
TJSCustomValue_Double(TJSCustomValue *self)
{
	SLIM_ASSERT(self->fType == SLIM_JSCUSTOMVALUE_TYPE_DOUBLE);
	return self->u.Double;
}

slim_char *
TJSCustomValue_String(TJSCustomValue *self)
{
	SLIM_ASSERT(self->fType == SLIM_JSCUSTOMVALUE_TYPE_STRING || self->fType == SLIM_JSCUSTOMVALUE_TYPE_EVAL);
	return self->u.String;
}

slim_opaque
TJSCustomValue_Object(TJSCustomValue *self)
{
	SLIM_ASSERT(self->fType == SLIM_JSCUSTOMVALUE_TYPE_OBJECT);
	return self->u.Object;
}

slim_time*
TJSCustomValue_Time(TJSCustomValue *self)
{
	SLIM_ASSERT(self->fType == SLIM_JSCUSTOMVALUE_TYPE_TIME);
	return &self->u.Time;
}

static void
TJSCustomValue_SetError(TJSCustomValue *self)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_ERROR;
}

void
TJSCustomValue_SetUndefined(TJSCustomValue *self)
{
	TJSCustomValue_Clear(self);
}

void
TJSCustomValue_SetNaN(TJSCustomValue *self)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_NAN;
}

void
TJSCustomValue_SetPositiveInfinity(TJSCustomValue *self)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY;
}

void
TJSCustomValue_SetNegativeInfinity(TJSCustomValue *self)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY;
}

void
TJSCustomValue_SetNull(TJSCustomValue *self)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_NULL;
}

void
TJSCustomValue_SetBoolean(TJSCustomValue *self, slim_bool in_boolean)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	self->u.Boolean = in_boolean;
}

void
TJSCustomValue_SetInteger(TJSCustomValue *self, slim_int in_integer)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	self->u.Integer = in_integer;
}

void
TJSCustomValue_SetDouble(TJSCustomValue *self, slim_double in_double)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_DOUBLE;
	self->u.Double = in_double;
}

void
TJSCustomValue_SetString(TJSCustomValue *self, slim_char *in_string)
{
	slim_char *str;
	slim_int len;

	if (in_string == slim_nil) {
		TJSCustomValue_SetNull(self);
		return;
	}

	len = slim_strlen(in_string);
	str = slim_memory_alloc(sizeof(slim_char) * (len + 1));
	if (str == slim_nil) {
		TJSCustomValue_SetError(self);
		return;
	}

	slim_memcpy(str, in_string, len);
	str[len] = SLIM_C('\0');

	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	self->fNeedRelease = slim_true;
	self->u.String = str;
}

void
TJSCustomValue_SetAllocString(TJSCustomValue *self, slim_char *in_string)
{
	if (in_string == slim_nil) {
		TJSCustomValue_SetNull(self);
		return;
	}

	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	self->fNeedRelease = slim_true;
	self->u.String = in_string;
}

void
TJSCustomValue_SetConstString(TJSCustomValue *self, slim_char *in_string)
{
	if (in_string == slim_nil) {
		TJSCustomValue_SetNull(self);
		return;
	}

	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	self->fNeedRelease = slim_false;
	self->u.String = in_string;
}

void
TJSCustomValue_SetEval(TJSCustomValue *self, slim_char *in_string)
{
	slim_char *str;
	slim_int len;

	if (in_string == slim_nil) {
		TJSCustomValue_SetNull(self);
		return;
	}

	len = slim_strlen(in_string);
	str = slim_memory_alloc(sizeof(slim_char) * (len + 1));
	if (str == slim_nil) {
		TJSCustomValue_SetError(self);
		return;
	}

	slim_memcpy(str, in_string, len);
	str[len] = SLIM_C('\0');

	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_EVAL;
	self->fNeedRelease = slim_true;
	self->u.String = str;
}

void
TJSCustomValue_SetObject(TJSCustomValue *self, slim_opaque in_arg)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	self->u.Object = in_arg;

}

void
TJSCustomValue_SetException(TJSCustomValue *self, slim_opaque in_arg)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION;
	self->u.Object = in_arg;
}

void
TJSCustomValue_SetTime(TJSCustomValue *self, slim_time *in_time)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_TIME;
	self->u.Time = *in_time;
}

void
TJSCustomValue_SetDefault(TJSCustomValue *self)
{
	TJSCustomValue_Clear(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_DEFAULT;
}

/* TJSCustomString */

void
TJSCustomString_Initialize(TJSCustomString *self)
{
	TJSCustomValue_Initialize(self);
	self->fType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
}

void
TJSCustomString_Finalize(TJSCustomString *self)
{
	TJSCustomValue_Finalize(self);
}

slim_int
TJSCustomString_SetString(TJSCustomString *self, slim_char *in_string)
{
	TJSCustomValue_SetString(self, in_string);
	if (TJSCustomValue_Type(self) == SLIM_JSCUSTOMVALUE_TYPE_ERROR) {
		return SLIM_E_NOMEM;
	}
	SLIM_ASSERT(TJSCustomValue_Type(self) == SLIM_JSCUSTOMVALUE_TYPE_STRING ||
				TJSCustomValue_Type(self) == SLIM_JSCUSTOMVALUE_TYPE_NULL);

	return SLIM_E_OK;
}

void
TJSCustomString_SetAllocString(TJSCustomString *self, slim_char *in_string)
{
	TJSCustomValue_SetAllocString(self, in_string);
}

void
TJSCustomString_SetConstString(TJSCustomString *self, slim_char *in_string)
{
	TJSCustomValue_SetConstString(self, in_string);
}

slim_char *
TJSCustomString_String(TJSCustomString *self)
{
	if (TJSCustomValue_Type(self) == SLIM_JSCUSTOMVALUE_TYPE_NULL) {
		return slim_nil;
	}
	return TJSCustomValue_String(self);
}

slim_bool
TJSCustomValue_ConvertToInteger(TJSCustomValue *self)
{
	slim_int len, value_int;

	switch (self->fType) {
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		len = slim_strlen(TJSCustomValue_String(self));
		value_int = slim_ss_atoi(TJSCustomValue_String(self), len, slim_nil, slim_nil);
		if (value_int == SLIM_INT_MAX || value_int == SLIM_INT_MIN) {
			return slim_false;
		}
		TJSCustomValue_SetInteger(self, value_int);
		return slim_true;
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		return slim_true;
	default:
		return slim_false;
	}
}

slim_bool
TJSCustomValue_ConvertToBoolean(TJSCustomValue *self)
{
	slim_int ret;
	
	switch (self->fType) {
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		ret = slim_strcmp(TJSCustomValue_String(self), SLIM_T("false"));
		TJSCustomValue_SetBoolean(self, ret != 0);
		return slim_true;
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		TJSCustomValue_SetBoolean(self, TJSCustomValue_Integer(self) != 0);
		return slim_true;
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
		return slim_true;
	default:
		return slim_false;
	}
}

slim_bool
TJSCustomValue_ConvertToString(TJSCustomValue *self)
{
	slim_int len;
	slim_char *s;

	switch (self->fType) {
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		len = slim_format_int(slim_nil, TJSCustomValue_Integer(self));
		s = slim_memory_alloc((len + 1) * sizeof(slim_char));
		if (s == slim_nil) {
			return slim_false;
		}
		len = slim_format_int(s, TJSCustomValue_Integer(self));
		s[len] = SLIM_C('\0');
		TJSCustomValue_SetAllocString(self, s);
		return slim_true;
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
		if (TJSCustomValue_Boolean(self)) {
			TJSCustomValue_SetString(self, SLIM_T("true"));
		} else {
			TJSCustomValue_SetString(self, SLIM_T("false"));
		}
		return slim_true;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		return slim_true;
	default:
		return slim_false;
	}
}

/**
 * Converts a TJSCustomValue to a TJSGlueValue according
 *
 * @param[in]   self       TJSCustomValue instance to be converted
 * @param[out]  out_value  TJSGlueValue instance
 */
slim_int
TJSCustomValue_ToJSGlueValue(TJSCustomValue *self, TJSThread in_thread, TJSGlueValue *out_value)
{
	slim_int type, result;
	TJSString str;
	slim_time *stime;
	slim_bool ok;

	SLIM_ASSERT(out_value != slim_nil);

	result = SLIM_E_OK;
	TJSGlueValue_SetUndefined(out_value);

	type = TJSCustomValue_Type(self);

	switch (type) {
	case SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED:
		TJSGlueValue_SetUndefined(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NAN:
		TJSGlueValue_SetNaN(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY:
		TJSGlueValue_SetNegativeInfinity(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY:
		TJSGlueValue_SetPositiveInfinity(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NULL:
		TJSGlueValue_SetNull(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
		TJSGlueValue_SetBool(out_value, self->u.Boolean);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		ok = TJSGlueValue_SetInt(in_thread, out_value, self->u.Integer);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
		ok = TJSGlueValue_SetDouble(in_thread, out_value, self->u.Double);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		if (self->u.String == slim_nil) {
			TJSGlueValue_SetNull(out_value);
			break;
		}
		str = JSString_NewCS(self->u.String);
		if (str == slim_nil) {
			result = SLIM_E_NOMEM;
			break;
		}
		ok = TJSGlueValue_SetJS(in_thread, out_value, str);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_TIME:
		stime = TJSCustomValue_Time(self);
		SLIM_ASSERT(stime != slim_nil);
		ok = TJSGlueValue_SetNewDateObj(in_thread, out_value, stime);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
		TJSGlueValue_SetObj(out_value, TJSThread_JSClass(in_thread), (TJSObject)self->u.Object);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_EVAL:
	case SLIM_JSCUSTOMVALUE_TYPE_ERROR:
	case SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION:
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_INVAL;
		break;
	}

	return result;
}

/* TJSCustomMapItemInfo */

void
TJSCustomMapItemInfo_Initialize(TJSCustomMapItemInfo *self)
{
	self->fName = slim_nil;
	self->fNeedRelease = slim_false;
	self->fIsSet = slim_false;
	TJSCustomValue_Initialize(&self->fValue);
}

void
TJSCustomMapItemInfo_Finalize(TJSCustomMapItemInfo *self)
{
	if (self->fNeedRelease && self->fName != slim_nil) {
		slim_memory_free(self->fName);
	}
	TJSCustomValue_Finalize(&self->fValue);
}

slim_int
TJSCustomMapItemInfo_Type(TJSCustomMapItemInfo *self)
{
	return TJSCustomValue_Type(&self->fValue);
}

slim_int
TJSCustomMapItemInfo_SetName(TJSCustomMapItemInfo *self, slim_char *in_name)
{
	slim_char *name;
	slim_int len;

	len = slim_strlen(in_name);
	name = slim_memory_alloc(sizeof(slim_char) * (len + 1));
	if (name == slim_nil) {
		return SLIM_E_NOMEM;
	}
	slim_memcpy(name, in_name, len);
	name[len] = SLIM_C('\0');
	self->fName = name;
	self->fNeedRelease = slim_true;

	return SLIM_E_OK;
}

void
TJSCustomMapItemInfo_SetAllocName(TJSCustomMapItemInfo *self, slim_char *in_name)
{
	self->fName = in_name;
	self->fNeedRelease = slim_true;
}

void
TJSCustomMapItemInfo_SetConstName(TJSCustomMapItemInfo *self, slim_char *in_name)
{
	self->fName = in_name;
	self->fNeedRelease = slim_false;
}

void
TJSCustomMapItemInfo_SetValueInt(TJSCustomMapItemInfo *self, slim_int in_value)
{
	TJSCustomValue_SetInteger(&self->fValue, in_value);
	self->fIsSet = slim_true;
}

void
TJSCustomMapItemInfo_SetValueBool(TJSCustomMapItemInfo *self, slim_bool in_value)
{
	TJSCustomValue_SetBoolean(&self->fValue, in_value);
	self->fIsSet = slim_true;
}

slim_int
TJSCustomMapItemInfo_SetValueString(TJSCustomMapItemInfo *self, slim_char *in_value)
{
	TJSCustomValue_SetString(&self->fValue, in_value);
	if (TJSCustomValue_Type(&self->fValue) == SLIM_JSCUSTOMVALUE_TYPE_ERROR) {
		return SLIM_E_NOMEM;
	}

	self->fIsSet = slim_true;

	return SLIM_E_OK;
}

void
TJSCustomMapItemInfo_SetValueAllocString(TJSCustomMapItemInfo *self, slim_char *in_value)
{
	TJSCustomValue_SetAllocString(&self->fValue, in_value);
	self->fIsSet = slim_true;
}

void
TJSCustomMapItemInfo_SetValueConstString(TJSCustomMapItemInfo *self, slim_char *in_value)
{
	TJSCustomValue_SetConstString(&self->fValue, in_value);
	self->fIsSet = slim_true;
}

void
TJSCustomMapItemInfo_SetValueTime(TJSCustomMapItemInfo *self, slim_time *in_time)
{
	TJSCustomValue_SetTime(&self->fValue, in_time);
	self->fIsSet = slim_true;
}

void
TJSCustomMapItemInfo_SetValueDouble(TJSCustomMapItemInfo *self, slim_double in_double)
{
	TJSCustomValue_SetDouble(&self->fValue, in_double);
	self->fIsSet = slim_true;
}

void
TJSCustomMapItemInfo_SetValue(TJSCustomMapItemInfo *self, TJSCustomValue *in_value)
{
	TJSCustomValue_ShallowCopy(in_value, &self->fValue, slim_true);
	self->fIsSet = slim_true;
}

slim_char *
TJSCustomMapItemInfo_Name(TJSCustomMapItemInfo *self)
{
	return self->fName;
}

slim_int
TJSCustomMapItemInfo_ValueInt(TJSCustomMapItemInfo *self)
{
	SLIM_ASSERT(self->fIsSet);
	return TJSCustomValue_Integer(&self->fValue);
}

slim_bool
TJSCustomMapItemInfo_ValueBool(TJSCustomMapItemInfo *self)
{
	SLIM_ASSERT(self->fIsSet);
	return TJSCustomValue_Boolean(&self->fValue);
}

slim_char *
TJSCustomMapItemInfo_ValueString(TJSCustomMapItemInfo *self)
{
	SLIM_ASSERT(self->fIsSet);
	if (TJSCustomValue_Type(&self->fValue) == SLIM_JSCUSTOMVALUE_TYPE_NULL) {
		return slim_nil;
	}
	return TJSCustomValue_String(&self->fValue);
}

slim_time *
TJSCustomMapItemInfo_ValueTime(TJSCustomMapItemInfo *self)
{
	SLIM_ASSERT(self->fIsSet);
	return TJSCustomValue_Time(&self->fValue);
}

slim_double
TJSCustomMapItemInfo_ValueDouble(TJSCustomMapItemInfo *self)
{
	SLIM_ASSERT(self->fIsSet);
	return TJSCustomValue_Double(&self->fValue);
}

#else

#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

slim_int
TJSCustomValue_Type(TJSCustomValue *self)
{
	return self->fType;
}

slim_time*
TJSCustomValue_Time(TJSCustomValue *self)
{
	SLIM_ASSERT(self->fType == SLIM_JSCUSTOMVALUE_TYPE_TIME);
	return &self->u.Time;
}

/**
 * Converts a TJSCustomValue to a TJSGlueValue according
 *
 * @param[in]   self       TJSCustomValue instance to be converted
 * @param[out]  out_value  TJSGlueValue instance
 */
slim_int
TJSCustomValue_ToJSGlueValue(TJSCustomValue *self, TJSThread in_thread, TJSGlueValue *out_value)
{
	slim_int type, result;
	TJSString str;
	slim_time *stime;
	slim_bool ok;

	SLIM_ASSERT(out_value != slim_nil);

	result = SLIM_E_OK;
	TJSGlueValue_SetUndefined(out_value);

	type = TJSCustomValue_Type(self);

	switch (type) {
	case SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED:
		TJSGlueValue_SetUndefined(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NAN:
		TJSGlueValue_SetNaN(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY:
		TJSGlueValue_SetNegativeInfinity(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY:
		TJSGlueValue_SetPositiveInfinity(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_NULL:
		TJSGlueValue_SetNull(out_value);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
		TJSGlueValue_SetBool(out_value, self->u.Boolean);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
		ok = TJSGlueValue_SetInt(in_thread, out_value, self->u.Integer);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_DOUBLE:
		ok = TJSGlueValue_SetDouble(in_thread, out_value, self->u.Double);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		if (self->u.String == slim_nil) {
			TJSGlueValue_SetNull(out_value);
			break;
		}
		str = JSString_NewCS(self->u.String);
		if (str == slim_nil) {
			result = SLIM_E_NOMEM;
			break;
		}
		ok = TJSGlueValue_SetJS(in_thread, out_value, str);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_TIME:
		stime = TJSCustomValue_Time(self);
		SLIM_ASSERT(stime != slim_nil);
		ok = TJSGlueValue_SetNewDateObj(in_thread, out_value, stime);
		if (!ok) {
			result = SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_OBJECT:
		TJSGlueValue_SetObj(out_value, TJSThread_JSClass(in_thread), (TJSObject)self->u.Object);
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_EVAL:
	case SLIM_JSCUSTOMVALUE_TYPE_ERROR:
	case SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION:
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_INVAL;
		break;
	}

	return result;
}
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
