/*
	slim_bondi_register_jscustom.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>
#include <slim/libwww.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/widget/widget.h>

#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

slim_bool
Bondi_RegisterBuiltinJSCustomProperties(TWidgetClass *in_class, slim_opaque in_user_data)
{
	if (!JSCustom_Bondi_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}

#ifdef SLIM_CONFIG_USE_BONDI_GALLERY
	if (!Bondi_GalleryManager_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */

#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION
	if (!Bondi_Geolocation_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */
#ifdef SLIM_CONFIG_USE_BONDI_UI
	if (!Bondi_Ui_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_BONDI_UI */

#ifdef SLIM_CONFIG_USE_BONDI_PIM
	if (!Bondi_Pim_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_BONDI_PIM */
#ifdef SLIM_CONFIG_USE_BONDI_APPLAUNCHER
	if (!Bondi_AppLauncher_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_BONDI_APPLAUNCHER */
#ifdef SLIM_CONFIG_USE_BONDI_CONTACT
	if (!Bondi_ContactManager_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_BONDI_CONTACT */

#ifdef SLIM_CONFIG_USE_BONDI_CALENDAR
	if (!Bondi_CalendarManager_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_BONDI_CALENDAR */

#ifdef SLIM_CONFIG_USE_BONDI_TASK
	if (!Bondi_TaskManager_Register(&in_class->fJSCustomClass.fJSCustomManager, in_user_data)) {
		return slim_false;
	}
#endif /* SLIM_CONFIG_USE_BONDI_TASK */

	return slim_true;
}

#endif /* SLIM_CONFIG_USE_BONDI */
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
