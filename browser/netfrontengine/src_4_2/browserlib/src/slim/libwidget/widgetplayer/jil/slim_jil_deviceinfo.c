/*
	slim_jil_deviceinfo.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_DEVICEINFO
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_DEVICEINFO_METHODS 0
#define SLIM_JIL_DEVICEINFO_ATTRIBUTES 2

#define SLIM_JIL_DEVICEINFO_PROPERTY_PATH SLIM_T("Widget.Device.DeviceInfo")
#define SLIM_JIL_DEVICEINFO_NAME SLIM_T("JILDeviceInfo")

/* DeviceInfo */
#define SLIM_JIL_DEVICEINFO_ATTRIBUTE_MANUFACTURER			SLIM_T("phoneManufacturer")
#define SLIM_JIL_DEVICEINFO_ATTRIBUTE_MODEL					SLIM_T("phoneModel")
#define SLIM_JIL_DEVICEINFO_ATTRIBUTE_OS					SLIM_T("phoneOS")
#define SLIM_JIL_DEVICEINFO_ATTRIBUTE_SOFTWARE				SLIM_T("phoneSoftware")
#define SLIM_JIL_DEVICEINFO_ATTRIBUTE_SCREENHEIGHTDEFAULT	SLIM_T("phoneScreenHeightDefault")
#define SLIM_JIL_DEVICEINFO_ATTRIBUTE_SCREENWIDTHDEFAULT	SLIM_T("phoneScreenWidthDefault")

#define SLIM_JIL_FEATURE_DEVICEINFO SLIM_T("http://jil.org/jil/api/1.1/deviceinfo")
#define SLIM_JIL_FEATURE_DEVICEINFO_SCREENHEIGHTDEFAULT SLIM_T("http://jil.org/jil/api/1.1/deviceinfo.phoneScreenHeightDefault")
#define SLIM_JIL_FEATURE_DEVICEINFO_SCREENWIDTHDEFAULT SLIM_T("http://jil.org/jil/api/1.1/deviceinfo.phoneScreenWidthDefault")

#define SLIM_JSCUSTOM_USER_OBJECT_JIL_DEVICEINFO_MEMBERS	SLIM_ARRAYSIZE(cSlimUserObjectProperty_JilDeviceInfo)
SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_JilDeviceInfo[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_DEVICEINFO_ATTRIBUTE_MANUFACTURER, 17, SLIM_OFFSETOF(TJilDeviceInfo, fPhoneManufacturer), SLIM_JIL_DEVICEINFO_FLAG_MANUFACTURER, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_DEVICEINFO_ATTRIBUTE_MODEL, 10, SLIM_OFFSETOF(TJilDeviceInfo, fPhoneModel), SLIM_JIL_DEVICEINFO_FLAG_MODEL, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_DEVICEINFO_ATTRIBUTE_OS, 7, SLIM_OFFSETOF(TJilDeviceInfo, fPhoneOS), SLIM_JIL_DEVICEINFO_FLAG_OS, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_DEVICEINFO_ATTRIBUTE_SOFTWARE, 13, SLIM_OFFSETOF(TJilDeviceInfo, fPhoneSoftware), SLIM_JIL_DEVICEINFO_FLAG_SOFTWARE, slim_true}
};

struct iTJilDeviceInfoObject_ {
	TBrowserWindow *fWindow;
};
typedef struct iTJilDeviceInfoObject_ iTJilDeviceInfoObject;
typedef struct iTJilDeviceInfoObject_ **TJilDeviceInfoObject;

#define TJilDeviceInfoObject_Lock(self)		((iTJilDeviceInfoObject *)slim_handle_lock((slim_handle)(self)))
#define TJilDeviceInfoObject_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TJilDeviceInfoObject_Locate(self)	((iTJilDeviceInfoObject *)slim_handle_locate((slim_handle)(self)))
#define TJilDeviceInfoObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

void 
TJilDeviceInfo_Initialize(TJilDeviceInfo *self)
{
	self->fFlag = SLIM_FLAG_NONE;
	TJSCustomString_Initialize(&self->fPhoneManufacturer);
	TJSCustomString_Initialize(&self->fPhoneModel);
	TJSCustomString_Initialize(&self->fPhoneOS);
	TJSCustomString_Initialize(&self->fPhoneSoftware);
}

void 
TJilDeviceInfo_Finalize(TJilDeviceInfo *self)
{
	TJSCustomString_Finalize(&self->fPhoneManufacturer);
	TJSCustomString_Finalize(&self->fPhoneModel);
	TJSCustomString_Finalize(&self->fPhoneOS);
	TJSCustomString_Finalize(&self->fPhoneSoftware);
}

static slim_int
Jil_DeviceInfo_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_handle obj;
	iTJilDeviceInfoObject *iobj;
	TJilDeviceInfo device_info;
	slim_int result, i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_DeviceInfo_New", "InstanceID (%08X), Object (%08X)", in_instance_id, in_js_object);

	TJilDeviceInfo_Initialize(&device_info);

	result = slimJilDeviceInfoObjectGetDeviceInfoPeer(in_user_data, in_instance_id, &device_info);
	switch (result) {
	case SLIM_E_OK:
		break;
	case SLIM_E_NOMEM:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceInfoObjectGetDeviceInfoPeer", "Insufficient memory");
		goto error;
	case SLIM_E_GENERIC:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceInfoObjectGetDeviceInfoPeer", "Failed");
		goto error;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceInfoObjectGetDeviceInfoPeer", "Failed");
		goto error;
	}

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_DEVICEINFO_MEMBERS; i++) {
		result = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase*)&device_info, in_user_data, in_instance_id, in_thread, (TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_JilDeviceInfo[i], &in_js_object);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceInfo_New", "Failed");
			goto error;
		}
	}

	TJilDeviceInfo_Finalize(&device_info);

	obj = slim_handle_alloc(sizeof(iTJilDeviceInfoObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceInfo_New", "Insufficient memory");
		*out_object = slim_nil;
		return SLIM_E_NOMEM;
	}

	iobj = TJilDeviceInfoObject_Locate(obj);
	iobj->fWindow = JSCustom_GetBrowserWindow(in_thread);
	TJilDeviceInfoObject_Unlocate(obj);
	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
error:
	TJilDeviceInfo_Finalize(&device_info);
	return result;
}

static void
Jil_DeviceInfo_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_DeviceInfo_Delete", "Custom Object (%08X)", in_object);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Jil_DeviceInfo_phoneScreenHeightDefault_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	iTJilDeviceInfoObject *iobj;
	TBrowser *browser;
	TAWSInterface *aws_if;
	TAWSDeviceCaps *device_caps;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_DeviceInfo_phoneScreenHeightDefault_Getter", 
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	iobj = TJilDeviceInfoObject_Locate(in_object);

	browser = TBrowserWindow_Browser(iobj->fWindow);
	aws_if = TBrowser_AWSInterface(browser);
	device_caps = &aws_if->fDeviceCaps;
	TJSCustomValue_SetInteger(out_value, device_caps->fScreenAvailRect.fHeight);

	TJilDeviceInfoObject_Unlocate(in_object);

	return SLIM_E_OK;
}

static slim_int
Jil_DeviceInfo_phoneScreenWidthDefault_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	iTJilDeviceInfoObject *iobj;
	TBrowser *browser;
	TAWSInterface *aws_if;
	TAWSDeviceCaps *device_caps;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_DeviceInfo_phoneScreenWidthDefault_Getter", 
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	iobj = TJilDeviceInfoObject_Locate(in_object);

	browser = TBrowserWindow_Browser(iobj->fWindow);
	aws_if = TBrowser_AWSInterface(browser);
	device_caps = &aws_if->fDeviceCaps;
	TJSCustomValue_SetInteger(out_value, device_caps->fScreenAvailRect.fWidth);

	TJilDeviceInfoObject_Unlocate(in_object);

	return SLIM_E_OK;
}

slim_bool 
Jil_DeviceInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomAttributeInfo attr_list[SLIM_JIL_DEVICEINFO_ATTRIBUTES];

	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JIL_DEVICEINFO_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	attr_list[0].fName = SLIM_JIL_DEVICEINFO_ATTRIBUTE_SCREENHEIGHTDEFAULT;
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[0].fGetterProc = Jil_DeviceInfo_phoneScreenHeightDefault_Getter;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_JIL_FEATURE_DEVICEINFO_SCREENHEIGHTDEFAULT;

	attr_list[1].fName = SLIM_JIL_DEVICEINFO_ATTRIBUTE_SCREENWIDTHDEFAULT;
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[1].fGetterProc = Jil_DeviceInfo_phoneScreenWidthDefault_Getter;
	attr_list[1].fSetterProc = slim_nil;
	attr_list[1].fFeature = SLIM_JIL_FEATURE_DEVICEINFO_SCREENWIDTHDEFAULT;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_DEVICEINFO_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_DeviceInfo_New;
	object_info.fDeleteProc = Jil_DeviceInfo_Delete;
	object_info.fMethods = SLIM_JIL_DEVICEINFO_METHODS;
	object_info.fMethodList = slim_nil;
	object_info.fAttributes = SLIM_JIL_DEVICEINFO_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_DEVICEINFO;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_DEVICEINFO_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceInfo_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_DeviceInfo_Register", "Widget.Device.DeviceInfo is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_DEVICEINFO */

