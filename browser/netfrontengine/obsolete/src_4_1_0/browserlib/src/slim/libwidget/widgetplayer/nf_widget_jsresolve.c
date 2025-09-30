/*
	nf_widget_jsresolve.c
	Copyright(c) 2007-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  nf_widget_jsresolve.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>

#ifdef SLIM_CONFIG_LOOM
#include <slim/private/widget/widgetplayer/widget/loom_vocab_widgetobjid.h>
#endif /* SLIM_CONFIG_LOOM */

#ifdef SLIM_CONFIG_LOOM

SII_ROM jsbFNativeFunctionProc nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	JSCustom_ToStringProgressive0,
	JSCustom_ToStringProgressive1,
	JSCustom_ToStringProgressive2,
	jsbFBindObject_CCodeProcCommon_Call
};

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSWidgetObject_BindFunction[] =
{
	{JSDelayCCodeObject_New, LOOM_VCNAM_WIDGETOBJID_openURL, LOOM_VCLEN_WIDGETOBJID_openURL, JS_A_DONTENUM,
		{LOOM_VCNAM_WIDGETOBJID_openURL, TJSWidgetObject_openURL, 1, slim_nil, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, LOOM_VCNAM_WIDGETOBJID_preferenceForKey, LOOM_VCLEN_WIDGETOBJID_preferenceForKey, JS_A_DONTENUM,
		{LOOM_VCNAM_WIDGETOBJID_preferenceForKey, TJSWidgetObject_preferenceForKey, 1, slim_nil, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, LOOM_VCNAM_WIDGETOBJID_setPreferenceForKey, LOOM_VCLEN_WIDGETOBJID_setPreferenceForKey, JS_A_DONTENUM,
		{LOOM_VCNAM_WIDGETOBJID_setPreferenceForKey, TJSWidgetObject_setPreferenceForKey, 1, slim_nil, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, LOOM_VCNAM_WIDGETOBJID_savePreferences, LOOM_VCLEN_WIDGETOBJID_savePreferences, JS_A_DONTENUM,
		{LOOM_VCNAM_WIDGETOBJID_savePreferences, TJSWidgetObject_savePreferences, 1, slim_nil, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, LOOM_VCNAM_WIDGETOBJID_maximize, LOOM_VCLEN_WIDGETOBJID_maximize, JS_A_DONTENUM,
		{LOOM_VCNAM_WIDGETOBJID_maximize, TJSWidgetObject_maximize, 1, slim_nil, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, LOOM_VCNAM_WIDGETOBJID_restore, LOOM_VCLEN_WIDGETOBJID_restore, JS_A_DONTENUM,
		{LOOM_VCNAM_WIDGETOBJID_restore, TJSWidgetObject_restore, 1, slim_nil, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, LOOM_VCNAM_WIDGETOBJID_dock, LOOM_VCLEN_WIDGETOBJID_dock, JS_A_DONTENUM,
		{LOOM_VCNAM_WIDGETOBJID_dock, TJSWidgetObject_dock, 1, slim_nil, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray}},
	{JSDelayCCodeObject_New, slim_nil, 0, JS_A_DONTENUM,
		{slim_nil, slim_nil, 1, slim_nil, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray, nivFJSCustomCCode_JSWidgetObjec__construct__ProcArray}}
};

#else /* start !SLIM_CONFIG_LOOM */

SLIM_PRIVATE SLIM_ROM TJSDelayCCodeObject cSlim_JSWidgetObject_BindFunction[] =
{
	{JSDelayCCodeObject_New, SLIM_T("openURL"), 7, JS_A_DONTENUM,
		{SLIM_T("openURL"), TJSWidgetObject_openURL, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_T("preferenceForKey"), 16, JS_A_DONTENUM,
		{SLIM_T("preferenceForKey"), TJSWidgetObject_preferenceForKey, 1, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_T("setPreferenceForKey"), 19, JS_A_DONTENUM,
		{SLIM_T("setPreferenceForKey"), TJSWidgetObject_setPreferenceForKey, 2, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_T("savePreferences"), 15, JS_A_DONTENUM,
		{SLIM_T("savePreferences"), TJSWidgetObject_savePreferences, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_T("maximize"), 8, JS_A_DONTENUM,
		{SLIM_T("maximize"), TJSWidgetObject_maximize, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_T("restore"), 7, JS_A_DONTENUM,
		{SLIM_T("restore"), TJSWidgetObject_restore, 0, slim_nil}},
	{JSDelayCCodeObject_New, SLIM_T("dock"), 4, JS_A_DONTENUM,
		{SLIM_T("dock"), TJSWidgetObject_dock, 0, slim_nil}}
};

#endif /* end !SLIM_CONFIG_LOOM */

void
WidgetJSWidget_InitializeClassTables(TWidgetJSClass *in_class)
{
	in_class->fJSWidgetObject_BindFunction = (TJSDelayCCodeObject *)&cSlim_JSWidgetObject_BindFunction;
	in_class->fJSWidgetObject_Size_BindFunction = SLIM_ARRAYSIZE(cSlim_JSWidgetObject_BindFunction);
}

void
WidgetJSWidget_FinalizeClassTables(TWidgetJSClass *in_class)
{
}

#else
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_WIDGET */
