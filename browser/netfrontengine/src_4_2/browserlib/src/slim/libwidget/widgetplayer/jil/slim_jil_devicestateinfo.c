/*
	slim_jil_devicestateinfo.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_DEVICESTATEINFO
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_DEVICESTATEINFO_METHODS 1
#define SLIM_JIL_DEVICESTATEINFO_ATTRIBUTES 2

#define SLIM_JIL_DEVICESTATEINFO_PROPERTY_PATH SLIM_T("Widget.Device.DeviceStateInfo")
#define SLIM_JIL_DEVICESTATEINFO_NAME SLIM_T("JILDeviceStateInfo")

/* PositionInfo */
#define SLIM_JIL_POSITIONINFO_ATTRIBUTE_ACCURACY SLIM_T("accuracy")
#define SLIM_JIL_POSITIONINFO_ATTRIBUTE_ALTITUDE SLIM_T("altitude")
#define SLIM_JIL_POSITIONINFO_ATTRIBUTE_ALTITUDEACCURACY SLIM_T("altitudeAccuracy")
#define SLIM_JIL_POSITIONINFO_ATTRIBUTE_CELLID SLIM_T("cellID")
#define SLIM_JIL_POSITIONINFO_ATTRIBUTE_LATITUDE SLIM_T("latitude")
#define SLIM_JIL_POSITIONINFO_ATTRIBUTE_LONGITUDE SLIM_T("longitude")
#define SLIM_JIL_POSITIONINFO_ATTRIBUTE_TIMESTAMP SLIM_T("timeStamp")

#define SLIM_JSCUSTOM_USER_OBJECT_JIL_POSITIONINFO_MEMBERS	SLIM_ARRAYSIZE(cSlimUserObjectProperty_JilPositionInfo)

#define SLIM_JIL_FEATURE_DEVICESTATEINFO SLIM_T("http://jil.org/jil/api/1.1/devicestateinfo")
#define SLIM_JIL_FEATURE_DEVICESTATEINFO_REQUESTPOSITIONINFO SLIM_T("http://jil.org/jil/api/1.1/devicestateinfo.requestPositionInfo")
#define SLIM_JIL_FEATURE_DEVICESTATEINFO_AVAILABLEMEMORY SLIM_T("http://jil.org/jil/api/1.1/devicestateinfo.availableMemory")
#define SLIM_JIL_FEATURE_DEVICESTATEINFO_LANGUAGE SLIM_T("http://jil.org/jil/api/1.1/devicestateinfo.language")

SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_JilPositionInfo[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_DOUBLE, SLIM_JIL_POSITIONINFO_ATTRIBUTE_ACCURACY, 8, SLIM_OFFSETOF(TJilPositionInfo, fAccuracy), SLIM_JIL_POSITIONINFO_FLAG_ACCURACY, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_DOUBLE, SLIM_JIL_POSITIONINFO_ATTRIBUTE_ALTITUDE, 8, SLIM_OFFSETOF(TJilPositionInfo, fAltitude), SLIM_JIL_POSITIONINFO_FLAG_ALTITUDE, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_DOUBLE, SLIM_JIL_POSITIONINFO_ATTRIBUTE_ALTITUDEACCURACY, 16, SLIM_OFFSETOF(TJilPositionInfo, fAltitudeAccuracy), SLIM_JIL_POSITIONINFO_FLAG_ALTITUDEACCURACY, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_JIL_POSITIONINFO_ATTRIBUTE_CELLID, 6, SLIM_OFFSETOF(TJilPositionInfo, fCellID), SLIM_JIL_POSITIONINFO_FLAG_CELLID, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_DOUBLE, SLIM_JIL_POSITIONINFO_ATTRIBUTE_LATITUDE, 8, SLIM_OFFSETOF(TJilPositionInfo, fLatitude), SLIM_JIL_POSITIONINFO_FLAG_LATITUDE, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_DOUBLE, SLIM_JIL_POSITIONINFO_ATTRIBUTE_LONGITUDE, 9, SLIM_OFFSETOF(TJilPositionInfo, fLongitude), SLIM_JIL_POSITIONINFO_FLAG_LONGITUDE, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_TIME, SLIM_JIL_POSITIONINFO_ATTRIBUTE_TIMESTAMP, 9, SLIM_OFFSETOF(TJilPositionInfo, fTimeStamp), SLIM_JIL_POSITIONINFO_FLAG_TIMESTAMP, slim_true}
};

#define SLIM_JIL_DEVICESTATEINFO_ASYNC 2

struct iTJilDeviceStateInfoObject_ {
	slim_opaque fUserData;
	slim_opaque fInstanceID;
	slim_opaque fJSObject;
	slim_pix	fAsyncPix[SLIM_JIL_DEVICESTATEINFO_ASYNC];
};
typedef struct iTJilDeviceStateInfoObject_ iTJilDeviceStateInfoObject;
typedef struct iTJilDeviceStateInfoObject_ **TJilDeviceStateInfoObject;

#define TJilDeviceStateInfoObject_Lock(self) ((iTJilDeviceStateInfoObject *)slim_handle_lock((slim_handle)(self)))
#define TJilDeviceStateInfoObjectt_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TJilDeviceStateInfoObject_Locate(self) ((iTJilDeviceStateInfoObject *)slim_handle_locate((slim_handle)(self)))
#define TJilDeviceStateInfoObject_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

static slim_int
Jil_DeviceStateInfo_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	iTJilDeviceStateInfoObject *iobj;
	TJilDeviceStateInfoObject obj;
	slim_int i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_DeviceStateInfo_New", "InstanceID (*%08X), Object (%08X)", in_instance_id, in_js_object);

	obj = (TJilDeviceStateInfoObject)slim_handle_zeroalloc(sizeof(iTJilDeviceStateInfoObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	iobj = TJilDeviceStateInfoObject_Locate(obj);
	iobj->fUserData = in_user_data;
	iobj->fInstanceID = in_instance_id;
	iobj->fJSObject = in_js_object;
	for (i = 0; i < SLIM_JIL_DEVICESTATEINFO_ASYNC; i++) {
		iobj->fAsyncPix[i] = slim_pix_nil;
	}
	TJilDeviceStateInfoObject_Unlocate(obj);

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
}

static void
Jil_DeviceStateInfo_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_DeviceStateInfo_Delete", "Custom Object (%08X)", in_object);

	slim_handle_free((slim_handle)in_object);
}

slim_int
Jil_PositionInfoToJSObject(TJilPositionInfo *in_positioninfo, slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_thread, slim_opaque *out_js_obj)
{
	slim_int i, ret;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_POSITIONINFO_MEMBERS; i++) {
		ret = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase*)in_positioninfo, in_user_data, in_instance_id,
							in_thread, (TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_JilPositionInfo[i],
							out_js_obj);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_PositionInfoToJSObject", "Failed (%d)", ret);
			return ret;
		}
	}
	return SLIM_E_OK;
}

static slim_int
Jil_DeviceStateInfo_NotifyPositionInfo(slim_opaque in_custom_obj, TJSCustomAsyncInfo in_info,
				slim_int in_notify_type, slim_opaque in_app_data, JSCustomNotifyAsyncResultData_DeleteProc in_del_proc)
{
	TBrowserPane *pane;
	slim_opaque thread, obj, js_obj;
	slim_opaque user_data;
	slim_opaque instance_id;
	slim_opaque method;
	TJilPositionInfo *info;
	iTJilDeviceStateInfoObject *iobj;
	slim_int ret;
	TJSCustomValue arg_list[2];

	obj = slim_nil;
	thread = slim_nil;
	TJSCustomValue_Initialize(&arg_list[0]);
	TJSCustomValue_Initialize(&arg_list[1]);

	pane = TJSCustomAsyncInfo_Pane(in_info);
	method = TJSCustomAsyncInfo_UserData(in_info);
	info = (TJilPositionInfo*)in_app_data;

	iobj = TJilDeviceStateInfoObject_Lock(in_custom_obj);
	user_data = iobj->fUserData;
	instance_id = iobj->fInstanceID;
	js_obj = iobj->fJSObject;

	switch ((slim_int)method) {
	case SLIM_JIL_POSITIONINFO_METHOD_CELLID:
		TJSCustomValue_SetConstString(&arg_list[1], SLIM_T("cellid"));
		iobj->fAsyncPix[SLIM_JIL_POSITIONINFO_METHOD_CELLID] = slim_pix_nil;
		break;
	case SLIM_JIL_POSITIONINFO_METHOD_GPS:
		TJSCustomValue_SetConstString(&arg_list[1], SLIM_T("gps"));
		iobj->fAsyncPix[SLIM_JIL_POSITIONINFO_METHOD_GPS] = slim_pix_nil;
		break;
	case SLIM_JIL_POSITIONINFO_METHOD_AGPS:
		TJSCustomValue_SetConstString(&arg_list[1], SLIM_T("agps"));
		iobj->fAsyncPix[SLIM_JIL_POSITIONINFO_METHOD_GPS] = slim_pix_nil;
		break;
	default :
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_NotifyPositionInfo", "Failed");
		ret = SLIM_E_GENERIC;
		TJilDeviceStateInfoObjectt_Unlock(in_custom_obj);
		goto bailout_exit;
	}
	TJilDeviceStateInfoObjectt_Unlock(in_custom_obj);

	thread = JSCustom_NewJSThread(pane);
	if (thread == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_NotifyPositionInfo", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto bailout_exit;
	}

	switch (in_notify_type) {
	case SLIM_JSCUSTOM_NOTIFY_TYPE_SUCCESS:
		obj = JSCustom_NewJSObject(thread);
		if (obj == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_NotifyPositionInfo", "Insufficient memory");
			ret = SLIM_E_NOMEM;
			goto bailout_exit;
		}

		if (info != slim_nil) {
			ret = Jil_PositionInfoToJSObject(info, user_data, instance_id, thread, &obj);
			if (ret != SLIM_E_OK) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_NotifyPositionInfo", "Failed");
				goto bailout_exit;
			}
			TJSCustomValue_SetObject(&arg_list[0], obj);
			break;
		} else {
			SLIM_ASSERT(slim_false);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_NotifyPositionInfo", "Failed");
			ret = SLIM_E_GENERIC;
			goto bailout_exit;
		}
	default :
		TJSCustomValue_SetUndefined(&arg_list[0]);
	}

	ret = JSCustom_InvokeCallbackByMethodName(thread, js_obj, SLIM_T("onPositionRetrieved"), arg_list, 2);
	if (ret != SLIM_E_OK) {
		goto bailout_exit;
	}
	JSCustom_JSObjectGCUnlock(thread, obj);
	TJSCustomValue_Finalize(&arg_list[0]);
	TJSCustomValue_Finalize(&arg_list[1]);

	return SLIM_E_OK;

bailout_exit:
	TJSCustomValue_Finalize(&arg_list[0]);
	TJSCustomValue_Finalize(&arg_list[1]);

	if (obj != slim_nil) {
		JSCustom_JSObjectGCUnlock(thread, obj);
	}
	if (thread != slim_nil) {
		JSCustom_DeleteJSThread(thread);
	}
	
	return ret;
}

static slim_int
Jil_DeviceStateInfo_requestPositionInfo(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_value)
{
	TJSCustomAsyncParam param;
	iTJilDeviceStateInfoObject *iobj;
	slim_char *contact;
	slim_int type, ret, index, method;
	slim_pix pix;
	slim_bool create_flg;

	TJSCustomValue_SetUndefined(out_value);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_DeviceStateInfo_requestPositionInfo",
						"in_argv[0] must be STRING");
		return SLIM_E_OK;
	}

	contact = TJSCustomValue_String(&in_argv[0]);
	if (slim_strcmp(contact, SLIM_T("cellid")) == 0) {
		method = SLIM_JIL_POSITIONINFO_METHOD_CELLID;
	} else if (slim_strcmp(contact, SLIM_T("gps")) == 0) {
		method = SLIM_JIL_POSITIONINFO_METHOD_GPS;
	} else if (slim_strcmp(contact, SLIM_T("agps")) == 0) {
		method = SLIM_JIL_POSITIONINFO_METHOD_AGPS;
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_DeviceStateInfo_requestPositionInfo", "Failed");
		return SLIM_E_OK;
	}

	create_flg = slim_false;
	iobj = TJilDeviceStateInfoObject_Lock(in_object);
	if ((method == SLIM_JIL_POSITIONINFO_METHOD_CELLID) && (iobj->fAsyncPix[SLIM_JIL_POSITIONINFO_METHOD_CELLID] == slim_pix_nil)) {
		create_flg = slim_true;
	} else if (((method == SLIM_JIL_POSITIONINFO_METHOD_GPS) || (method == SLIM_JIL_POSITIONINFO_METHOD_AGPS)) && (iobj->fAsyncPix[SLIM_JIL_POSITIONINFO_METHOD_GPS] == slim_pix_nil)) {
		create_flg = slim_true;
	}
	if (create_flg) {
		slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
		param.fUserData = (slim_opaque)method;
		param.fAppHandle = slim_nil;
		param.fAsyncMethodType = 0;
		param.fCustomObject = in_object;
		param.fNotifyProc = Jil_DeviceStateInfo_NotifyPositionInfo;
		param.fUserDataDeleteProc = slim_nil;
		pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
		if (pix == slim_pix_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_requestPositionInfo", "Insufficient memory");
			TJilDeviceStateInfoObjectt_Unlock(in_object);
			return SLIM_E_NOMEM;
		}
		if (method == SLIM_JIL_POSITIONINFO_METHOD_CELLID) {
			iobj->fAsyncPix[SLIM_JIL_POSITIONINFO_METHOD_CELLID] = pix;
		} else {
			iobj->fAsyncPix[SLIM_JIL_POSITIONINFO_METHOD_GPS] = pix;
		}
	} else {
		if (method == SLIM_JIL_POSITIONINFO_METHOD_CELLID) {
			pix = iobj->fAsyncPix[SLIM_JIL_POSITIONINFO_METHOD_CELLID];
		} else {
			pix = iobj->fAsyncPix[SLIM_JIL_POSITIONINFO_METHOD_GPS];
		}
		index = JSCustom_GetAsyncInfoIndex(in_thread, pix);
	}
	TJilDeviceStateInfoObjectt_Unlock(in_object);
	ret = slimJilDeviceStateInfoObjectRequestPositionInfoPeer(in_user_data, in_instance_id, method, (slim_opaque)index);
	if (ret != SLIM_E_OK) {
		SLIM_ASSERT(ret == SLIM_E_GENERIC);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceStateInfoObjectRequestPositionInfoPeer", "Failed");
		if (create_flg) {
			JSCustom_DeleteAsyncInfo(in_thread, pix);
		}
		return SLIM_E_GENERIC;
	}
	return SLIM_E_OK;
}

static slim_int
Jil_DeviceStateInfo_GetAvailableMemory(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_int result;
	slim_double mem_size;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_DeviceStateInfo_GetAvailableMemory", "InstanceID (%08X), Custom Object (%08X)", 
		in_instance_id, in_object);

	result = slimJilDeviceStateInfoObjectGetAvailableMemoryPeer(in_user_data, in_instance_id, &mem_size);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_GENERIC);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceStateInfoObjectGetAvailableMemoryPeer", "Failed");
		return SLIM_E_GENERIC;
	}

	TJSCustomValue_SetDouble(out_value, mem_size);

	return SLIM_E_OK;
}

static slim_int
Jil_DeviceStateInfo_GetLanguage(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_int result;
	TJSCustomString language;
	slim_char *str, *conv_str;
	slim_int conv_len;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_DeviceStateInfo_GetLanguage", "InstanceID (%08X), Custom Object (%08X)", 
		in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_value);

	TJSCustomString_Initialize(&language);
	result = slimJilDeviceStateInfoObjectGetLanguagePeer(in_user_data, in_instance_id, &language);
	if (result != SLIM_E_OK) {
		TJSCustomString_Finalize(&language);
		SLIM_ASSERT(result == SLIM_E_GENERIC);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceStateInfoObjectGetLanguagePeer", "Failed");
		return result;
	}

	str = TJSCustomString_String(&language);
	if (str == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("slimJilDeviceStateInfoObjectGetLanguagePeer", "nil");
		TJSCustomString_Finalize(&language);
		return SLIM_E_OK;
	}
	conv_str = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread, str, slim_strlen(str), &conv_len);
	TJSCustomString_Finalize(&language);
	if (conv_str == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_GetLanguage", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	TJSCustomValue_SetAllocString(out_value, conv_str);
	if (TJSCustomValue_Type(out_value) == SLIM_JSCUSTOMVALUE_TYPE_ERROR) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_GetLanguage", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_bool
Jil_DeviceStateInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JIL_DEVICESTATEINFO_METHODS];
	TJSCustomAttributeInfo attr_list[SLIM_JIL_DEVICESTATEINFO_ATTRIBUTES];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JIL_DEVICESTATEINFO_METHODS);
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JIL_DEVICESTATEINFO_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("requestPositionInfo");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[0].fInvokeProc = Jil_DeviceStateInfo_requestPositionInfo;
	method_list[0].fFeature = SLIM_JIL_FEATURE_DEVICESTATEINFO_REQUESTPOSITIONINFO;

	attr_list[0].fName = SLIM_T("availableMemory");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_DOUBLE;
	attr_list[0].fGetterProc = Jil_DeviceStateInfo_GetAvailableMemory;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_JIL_FEATURE_DEVICESTATEINFO_AVAILABLEMEMORY;

	attr_list[1].fName = SLIM_T("language");
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	attr_list[1].fGetterProc = Jil_DeviceStateInfo_GetLanguage;
	attr_list[1].fSetterProc = slim_nil;
	attr_list[1].fFeature = SLIM_JIL_FEATURE_DEVICESTATEINFO_LANGUAGE;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_DEVICESTATEINFO_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_DeviceStateInfo_New;
	object_info.fDeleteProc = Jil_DeviceStateInfo_Delete;
	object_info.fMethods = SLIM_JIL_DEVICESTATEINFO_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JIL_DEVICESTATEINFO_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_DEVICESTATEINFO;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_DEVICESTATEINFO_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_DeviceStateInfo_Register", "Widget.Device.DeviceStateInfo is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_DEVICESTATEINFO */

