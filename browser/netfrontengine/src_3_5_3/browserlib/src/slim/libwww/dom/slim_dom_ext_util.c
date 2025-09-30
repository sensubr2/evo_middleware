/*
	slim_dom_ext_util.c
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

slim_bool
TDOMUtil_processDOMArg_Bool(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, slim_bool *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	
	if (!TDOMValue_IsBool(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_ToBoolean(&v);
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_Int(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, slim_int *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);

	if (!TDOMValue_IsInt(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_ToInt32(&v, TScriptEngine_GetContext(in_engine));
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_Double(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, slim_double *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsDouble(&v) && !TDOMValue_IsInt(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_ToDouble(&v);
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_String(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, slim_char **out_result)
{
	TDOMValue v;
	TDOMString dstr = slim_nil;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsDOMString(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
 		dstr = TDOMValue_ToDOMString(&v);
		if (!dstr) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
 		*out_result = TDOMString_Lock(dstr);
 		TDOMString_Unlock(dstr);
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_TString(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, TString *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsDOMString(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValueString_ToTString(&v);
		if (*out_result == slim_nil) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_DOMString(TScriptEngine in_engine, TDOMArgs* in_argv, slim_bool in_mandatory, slim_int in_position, TDOMString *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsDOMString(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_ToDOMString(&v);
		
		if (!*out_result) {
			TScriptEngine_SetMemoryError(in_engine);
			return slim_false;
		}
	}
	return slim_true;
}

slim_bool
TDOMUtil_processDOMArg_DOMObj(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, TDOMObj *out_result)
{
	TDOMValue v;
	
	TDOMArgs_GetItem(in_argv, in_position, &v);
	if (!TDOMValue_IsObj(&v)) {
		if (in_mandatory) {
			TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		}
		return slim_false;
	}
	if (out_result) {
		*out_result = TDOMValue_GetObj(&v);
	}
	return slim_true;
}

slim_bool
TDOMUtil_checkDOMArgCount(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_expectedCount) 
{
	slim_int paramcount = in_expectedCount;
	
	paramcount = TDOMArgs_Length(in_argv);
	if (paramcount != in_expectedCount)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return slim_false;
	}
	return slim_true;
}

slim_bool
TDOMUtil_checkDOMArgCountRange(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_minCount, slim_int in_maxCount, slim_int *out_paramcount) 
{
	slim_int paramcount = 0;
	
	paramcount = TDOMArgs_Length(in_argv);
	if (in_minCount > paramcount || paramcount > in_maxCount)
	{
		TScriptEngine_ThrowException(in_engine, SLIM_DOM_EXCEPTION_SYNTAX_ERR);
		return slim_false;
	}
	if (!out_paramcount) {
		TScriptEngine_SetMemoryError(in_engine);
		return slim_false;
	}
	*out_paramcount = paramcount;
	return slim_true;
}

slim_bool
APA_GetPluginRectByViewPort(NPP instance, TRect *out_rect)
{
	TRect plugin_r, view_r;

	if (out_rect == slim_nil) {
		return slim_false;
	}

	if (!APA_GetWindowRect(instance, &plugin_r)) {
		return slim_false;
	}
	APA_GetViewportRect(instance, &view_r);

	TRect_SetRect(out_rect, &plugin_r);
	TRect_Offset(out_rect, -view_r.fX, -view_r.fY);

	return slim_true;
}

#endif /*SLIM_CONFIG_USE_HBBTV*/
