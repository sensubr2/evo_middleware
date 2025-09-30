/*
	slim_dom_ext_util.h
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_DOM_EXT_UTIL_H
#define SLIM_DOM_EXT_UTIL_H

#define HBBTV_PLUGIN_UPDATE_RECT_INTERVAL (50)

slim_bool
TDOMUtil_processDOMArg_Bool(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, slim_bool *out_result);

slim_bool
TDOMUtil_processDOMArg_Int(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, slim_int *out_result);

slim_bool
TDOMUtil_processDOMArg_Double(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, slim_double *out_result);

slim_bool
TDOMUtil_processDOMArg_String(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, slim_char **out_result);

slim_bool
TDOMUtil_processDOMArg_TString(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, TString *out_result);

slim_bool
TDOMUtil_processDOMArg_DOMString(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, TDOMString *out_result);

slim_bool
TDOMUtil_processDOMArg_DOMObj(TScriptEngine in_engine, TDOMArgs *in_argv, slim_bool in_mandatory, slim_int in_position, TDOMObj *out_result);

slim_bool
TDOMUtil_checkDOMArgCount(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_expectedCount);

slim_bool
TDOMUtil_checkDOMArgCountRange(TScriptEngine in_engine, TDOMArgs *in_argv, slim_int in_minCount, slim_int in_maxCount, slim_int *out_paramcount);

slim_bool
APA_GetPluginRectByViewPort(NPP instance, TRect *out_rect);

#endif
