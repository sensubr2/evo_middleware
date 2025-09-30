/*
	slim_jil_jsresolve.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_SILVER
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widgetjsglue.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#ifdef SLIM_CONFIG_LOOM
#include <slim/private/widget/widgetplayer/jil/loom_vocab_jilobjid.h>
#endif /* SLIM_CONFIG_LOOM */

#ifdef SLIM_CONFIG_LOOM

SII_ROM jsbFNativeFunctionProc nivFJSCustomCCode_JSJilWidgetObjec__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	JSCustom_ToStringProgressive0,
	JSCustom_ToStringProgressive1,
	JSCustom_ToStringProgressive2,
	jsbFBindObject_CCodeProcCommon_Call
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSJilWidgetObject_BindFunction[] =
{
	{JSDelayCCodeObject_New, LOOM_VCNAM_JILOBJID_openURL, LOOM_VCLEN_JILOBJID_openURL, JS_A_DONTENUM,
		{LOOM_VCNAM_JILOBJID_openURL, TJSWidgetObject_openURL, 1, slim_nil, nivFJSCustomCCode_JSJilWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSJilWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, LOOM_VCNAM_JILOBJID_preferenceForKey, LOOM_VCLEN_JILOBJID_preferenceForKey, JS_A_DONTENUM,
		{LOOM_VCNAM_JILOBJID_preferenceForKey, TJSWidgetObject_preferenceForKey, 1, slim_nil, nivFJSCustomCCode_JSJilWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSJilWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, LOOM_VCNAM_JILOBJID_setPreferenceForKey, LOOM_VCLEN_JILOBJID_setPreferenceForKey, JS_A_DONTENUM,
		{LOOM_VCNAM_JILOBJID_setPreferenceForKey, TJSWidgetObject_setPreferenceForKey, 1, slim_nil, nivFJSCustomCCode_JSJilWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSJilWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, slim_nil, 0, JS_A_DONTENUM,
		{slim_nil, slim_nil, 1, slim_nil, nivFJSCustomCCode_JSJilWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSJilWidgetObjec__construct__ProcArray}}
};

#else /* start !SLIM_CONFIG_LOOM */

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSJilWidgetObject_BindFunction[] =
{
	{JSDelayCCodeObject_New, SLIM_T("openURL"), 7, JS_A_DONTENUM,
		{SLIM_T("openURL"), TJSWidgetObject_openURL, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_T("preferenceForKey"), 16, JS_A_DONTENUM,
		{SLIM_T("preferenceForKey"), TJSWidgetObject_preferenceForKey, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_T("setPreferenceForKey"), 19, JS_A_DONTENUM,
		{SLIM_T("setPreferenceForKey"), TJSWidgetObject_setPreferenceForKey, 2, slim_nil}}
};

#endif /* end !SLIM_CONFIG_LOOM */

SLIM_PRIVATE SLIM_ROM TJSCCodeInfo cSlim_JSCCodeInfo_JilException =
{
#ifdef SLIM_CONFIG_LOOM
	LOOM_VCNAM_JILOBJID_Exception,
#else /* start !SLIM_CONFIG_LOOM */
	SLIM_JIL_EXCEPTION_OBJECT_NAME,
#endif /* end !SLIM_CONFIG_LOOM */
	TJSJilObject_Exception,
	1,
	slim_nil
#ifdef SLIM_CONFIG_LOOM
	,
	nivFJSCustomCCode__construct__ProcArray,
	nivFJSCustomCCode__construct__ProcArray
#endif /* SLIM_CONFIG_LOOM */
};

void
WidgetJSJil_InitializeClassTables(TWidgetJSJilClass *in_class)
{
	in_class->fJSJilWidgetObjectClass.fJSWidgetObject_BindFunction = (TJSDelayCCodeObject *)&cSlim_JSJilWidgetObject_BindFunction;
	in_class->fJSJilWidgetObjectClass.fJSWidgetObject_Size_BindFunction = SLIM_ARRAYSIZE(cSlim_JSJilWidgetObject_BindFunction);
	in_class->fJSCCodeInfo_Exception = (TJSCCodeInfo *)&cSlim_JSCCodeInfo_JilException;
}

void
WidgetJSJil_FinalizeClassTables(TWidgetJSJilClass *in_class)
{
}

#else /* SLIM_CONFIG_USE_JIL_SILVER */
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
