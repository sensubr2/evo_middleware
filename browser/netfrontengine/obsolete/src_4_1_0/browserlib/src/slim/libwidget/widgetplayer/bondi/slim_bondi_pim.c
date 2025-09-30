/*
	slim_bondi_pimt.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

#ifdef SLIM_CONFIG_USE_BONDI_PIM

#define SLIM_BONDI_PIM SLIM_T("bondi.pim")

#define SLIM_BONDI_PIM_METHODS 0
#define SLIM_BONDI_PIM_ATTRIBUTES 0

#define SLIM_BONDI_FEATURE_PIM SLIM_T("http://bondi.omtp.org/api/pim")

static slim_int
Bondi_Pim_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Pim_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	return SLIM_E_OK;
}

static void
Bondi_Pim_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Pim_Delete", "Custom Object (%08X)", in_object);
}

slim_bool
Bondi_Pim_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	slim_int result;

	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	object_info.fName = SLIM_T("Pim");
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Bondi_Pim_New;
	object_info.fDeleteProc = Bondi_Pim_Delete;
	object_info.fMethods = SLIM_BONDI_PIM_METHODS;
	object_info.fMethodList = slim_nil;
	object_info.fAttributes = SLIM_BONDI_PIM_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_PIM;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_PIM, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Pim_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_Pim_Register", "bondi.pim is registered");
	return slim_true;
}

#endif /* SLIM_CONFIG_USE_BONDI_PIM */
#endif /* SLIM_CONFIG_USE_BONDI */
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
