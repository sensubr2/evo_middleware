/*
	slim_jil_js.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_jil_js.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_SILVER
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

void
WidgetJSJil_Initialize(TWidgetJSJilClass *in_class)
{
	WidgetJSJil_InitializeClassTables(in_class);
}

void
WidgetJSJil_Finalize(TWidgetJSJilClass *in_class)
{
	WidgetJSJil_FinalizeClassTables(in_class);
}

static slim_opaque
JilJSSecurityErrorObject_New(slim_opaque in_thrd)
{
	TJSThread thread;
	TJSClass *classe;
	TJSObject obj;
	slim_bool ok;

	classe = TJSThread_JSClass((TJSThread)in_thrd);

	thread = (TJSThread)in_thrd;
	obj = (TJSObject)(JilJSErrorObject_New(in_thrd, SLIM_JIL_EXCEPTIONTYPES_SECURITY, SLIM_T("operation is inhibited")));
	if (obj == js_obj_nil) {
		return js_obj_nil;
	}
	ok = JSCustom_JSObject_PutSS_SS(thread, obj, SLIM_T("name"), 4, SLIM_T("SecurityError"), 5, JS_A_NORMAL);
	if (!ok) {
		TJSObject_GCUnlock(classe, obj);
		return js_obj_nil;
	}

	return (slim_opaque)obj;
}

static slim_int
JSCustom_JilWidget_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
					slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TJSThread thread;
	TJSObject context_object, widget_obj;
	TWidgetClass *widget_class;

	*out_object = (slim_opaque)0;
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_JilWidget_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	thread = (TJSThread)in_thread;
	context_object = TJSThread_ContextObject(thread);
	widget_obj = (TJSObject)in_js_object;
	widget_class = WidgetJS_WidgetClass(thread);

	TJSObject_PutDelayCCodeObj(thread, widget_obj, context_object,
		widget_class->fJSJilClass.fJSJilWidgetObjectClass.fJSWidgetObject_BindFunction, widget_class->fJSJilClass.fJSJilWidgetObjectClass.fJSWidgetObject_Size_BindFunction);

	if (!JSJilExceptionConstructor_Register((TJSThread)in_thread, (TJSObject)in_js_object, context_object)) {
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_bool
JSCustom_Jil_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo obj_info;

	slim_memset(&obj_info, 0, sizeof(TJSCustomObjectInfo));

	obj_info.fReferableFromGlobal = slim_true;
	obj_info.fNewProc = JSCustom_JilWidget_New;
	obj_info.fDeleteProc = slim_nil;
	obj_info.fMethods = 0;
	obj_info.fMethodList = slim_nil;
	obj_info.fAttributes = 0;
	obj_info.fAttributeList = slim_nil;
	obj_info.fUserData = slim_nil;
	obj_info.fFeature = slim_nil;
	obj_info.fName = SLIM_T("Widget");

	result = TJSCustomManager_AddCustomObject(in_manager, in_manager->fCustomObjRoot, SLIM_T("Widget"), 6,
								&obj_info, SLIM_WIDGET_JSOBJECT_TYPE_JIL);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Jil_Register", "Failed");
		return slim_false;
	}

	result = TJSCustomManager_AddExceptionItem(in_manager, SLIM_WIDGET_JSOBJECT_TYPE_JIL, &JilJSSecurityErrorObject_New);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Jil_Register", "Failed");
		return slim_false;
	}

	return slim_true;
}

#else
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_SILVER */
