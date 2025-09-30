/*
	slim_bondi_js.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  slim_bondi_js.c
 */
 
#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

void
WidgetJSBondi_Initialize(TWidgetJSBondiClass *in_class)
{
	WidgetJSBondi_InitializeClassTables(in_class);
}

void
WidgetJSBondi_Finalize(TWidgetJSBondiClass *in_class)
{
	WidgetJSBondi_FinalizeClassTables(in_class);
}

static slim_opaque
BondiJSSecurityErrorObject_New(slim_opaque in_thrd)
{
	TJSThread thread;
	TJSClass *classe;
	TJSObject obj;

	classe = TJSThread_JSClass((TJSThread)in_thrd);

	thread = (TJSThread)in_thrd;
	obj = (TJSObject)(BondiJSErrorObject_New(in_thrd, JS_BONDI_ERR_SECURITYERROR, JS_BONDI_SECURITYERROR_PERMISSION_DENIED_ERROR));
	if (obj != js_obj_nil) {
		JSCustom_JSObject_PutSS_SS(thread, obj, SLIM_T("name"), 4, SLIM_T("SecurityError"), 5, JS_A_NORMAL);
		JSCustom_JSObject_PutSS_SS(thread, obj, SLIM_T("message"), 7, SLIM_T("operation is inhibited"),
			22, JS_A_NORMAL);
	}

	return (slim_opaque)obj;
}

static slim_int
JSCustom_Bondi_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
					slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TJSContext context;
	TJSObject gobj, context_object;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Bondi_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	context = TJSThread_Context((TJSThread)in_thread);
	gobj = TJSContext_GObj(context);
	context_object = TJSContext_ContextObject(context);

	if (!BondiJSErrorConstructors_Register((TJSThread)in_thread, gobj, context_object)) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Bondi_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static void
JSCustom_Bondi_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Bondi_Delete", "Custom Object (%08X)", in_object);
}

slim_bool
JSCustom_Bondi_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo obj_info;

	slim_memset(&obj_info, 0, sizeof(TJSCustomObjectInfo));

	obj_info.fReferableFromGlobal = slim_true;
	obj_info.fNewProc = JSCustom_Bondi_New;
	obj_info.fDeleteProc = JSCustom_Bondi_Delete;
	obj_info.fMethods = 0;
	obj_info.fMethodList = slim_nil;
	obj_info.fAttributes = 0;
	obj_info.fAttributeList = slim_nil;
	obj_info.fUserData = slim_nil;
	obj_info.fFeature = slim_nil;

	obj_info.fName = SLIM_T("bondi");

	result = TJSCustomManager_AddCustomObject(in_manager, in_manager->fCustomObjRoot, SLIM_T("bondi"), 5,
								&obj_info, SLIM_WIDGET_JSOBJECT_TYPE_BONDI);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Bondi_Register", "Failed");
		return slim_false;
	}

	result = TJSCustomManager_AddExceptionItem(in_manager, SLIM_WIDGET_JSOBJECT_TYPE_BONDI, &BondiJSSecurityErrorObject_New);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Bondi_Register", "Failed");
		return slim_false;
	}

	return slim_true;
}

#else
typedef slim_int slim_widget_avoid_compile_error;
#endif /* SLIM_CONFIG_USE_BONDI */
