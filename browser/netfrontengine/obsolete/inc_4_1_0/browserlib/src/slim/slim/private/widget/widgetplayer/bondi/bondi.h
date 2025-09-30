/*
	bondi.h
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   bondi.h
 * @brief  Private APIs for bondi
 */

#include <slim/slim.h>
#include <slim/widget/widgetplayer/widget/widget.h>

#ifndef SLIM_BONDI_H_PRIVATE
#define SLIM_BONDI_H_PRIVATE

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_BONDI

enum {
	JS_BONDI_DEVICEAPIERROR_UNKNOWN_ERROR = 10000,
	JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR,
	JS_BONDI_DEVICEAPIERROR_NOT_FOUND_ERROR,
	JS_BONDI_DEVICEAPIERROR_PENDING_OPERATION_ERROR,
	JS_BONDI_DEVICEAPIERROR_UNKNOWN_IO_ERROR,
	JS_BONDI_DEVICEAPIERROR_NOT_SUPPORTED_ERROR,
	JS_BONDI_DEVICEAPIERRORS
};

enum {
	JS_BONDI_SECURITYERROR_PERMISSION_DENIED_ERROR = 20000,
	JS_BONDI_SECURITYERRORS
};

enum {
	JS_BONDI_ERR_GENERICERROR = 0,
	JS_BONDI_ERR_DEVICEAPIERROR,
	JS_BONDI_ERR_SECURITYERROR,
#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#ifdef SLIM_CONFIG_USE_BONDI_GALLERY
	JS_BONDI_ERR_GALLERYERROR,
#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */
#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION
	JS_BONDI_ERR_POSITIONERROR,
#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
	JS_BONDI_ERRS
};

void WidgetJSBondi_Initialize(TWidgetJSBondiClass *in_class);
void WidgetJSBondi_Finalize(TWidgetJSBondiClass *in_class);
void WidgetJSBondi_InitializeClassTables(TWidgetJSBondiClass *in_class);
void WidgetJSBondi_FinalizeClassTables(TWidgetJSBondiClass *in_class);

slim_char *TJSBondiObject_Name(TJSClass *in_class, TJSObject self);
slim_bool TJSBondiObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_name, slim_int in_flag, TJSValue *out_value);
slim_bool TJSBondiObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);

TJSObject JSBondiObject_New(TJSThread in_thread, TJSObject in_context_object, slim_int in_state);

slim_bool BondiJSErrorConstructors_Register(TJSThread in_thread, TJSObject in_obj, TJSObject in_context_object);

void TJSGlobalObject_GenericError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool BondiJSGenericErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj,
						TJSObject in_context_object, TJSCCodeInfo *in_ccode_info);

void TJSGlobalObject_DeviceAPIError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool BondiJSDeviceErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj,
						TJSObject in_context_object, TJSCCodeInfo *in_ccode_info);

void TJSGlobalObject_SecurityError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool BondiJSSecurityErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj,
						TJSObject in_context_object, TJSCCodeInfo *in_ccode_info);

slim_opaque BondiJSErrorObject_New(slim_opaque in_thrd, slim_int in_type, slim_int in_code);
void BondiJSErrorObject_ThrowException(TJSThread in_thrd, slim_int in_type, slim_int in_code);

#ifdef SLIM_CONFIG_USE_JS_CUSTOM

slim_bool Bondi_RegisterBuiltinJSCustomProperties(TWidgetClass *in_class, slim_opaque in_user_data);

#ifdef SLIM_CONFIG_USE_BONDI_GALLERY

enum {
	JS_BONDI_GALLERYERROR_OPEN_ERROR = 1,
	JS_BONDI_GALLERYERROR_NOT_OPEN_ERROR,
	JS_BONDI_GALLERYERRORS
};

void TJSGlobalObject_GalleryError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool BondiJSGalleryErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj,
						TJSObject in_context_object, TJSCCodeInfo *in_ccode_info);

slim_bool Bondi_GalleryManager_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */

#ifdef SLIM_CONFIG_USE_BONDI_GEOLOCATION

enum {
	JS_BONDI_GEOLOCATIONERROR_UNKNOWN_ERROR = 0,
	JS_BONDI_GEOLOCATIONERROR_POSITION_UNAVAILABLE_ERROR = 2,
	JS_BONDI_GEOLOCATIONERROR_TIMEOUT_ERROR = 3,
	JS_BONDI_GEOLOCATIONERRORS
};

void TJSGlobalObject_PositionError(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);
slim_bool BondiJSPositionErrorConstructor_Register(TJSThread in_thrd, TJSObject in_obj,
													TJSObject in_context_object, TJSCCodeInfo *in_ccode_info);

slim_bool Bondi_Geolocation_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */

#ifdef SLIM_CONFIG_USE_BONDI_APPLAUNCHER

slim_bool Bondi_AppLauncher_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#endif /* SLIM_CONFIG_USE_BONDI_GEOLOCATION */

#ifdef SLIM_CONFIG_USE_BONDI_UI

slim_bool Bondi_Ui_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#endif /* SLIM_CONFIG_USE_BONDI_UI */

#ifdef SLIM_CONFIG_USE_BONDI_PIM

slim_bool Bondi_Pim_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#ifdef SLIM_CONFIG_USE_BONDI_CONTACT

slim_bool Bondi_ContactManager_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#endif /* SLIM_CONFIG_USE_BONDI_CONTACT */

#ifdef SLIM_CONFIG_USE_BONDI_CALENDAR

slim_bool Bondi_CalendarManager_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#endif /* SLIM_CONFIG_USE_BONDI_CALENDAR */

#ifdef SLIM_CONFIG_USE_BONDI_TASK

slim_bool Bondi_TaskManager_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#endif /* SLIM_CONFIG_USE_BONDI_TASK */

#endif /* SLIM_CONFIG_USE_BONDI_PIM */

#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

#endif /* SLIM_CONFIG_USE_BONDI */

SLIM_END_C_LINKAGE

#endif /* SLIM_BONDI_H_PRIVAE */
