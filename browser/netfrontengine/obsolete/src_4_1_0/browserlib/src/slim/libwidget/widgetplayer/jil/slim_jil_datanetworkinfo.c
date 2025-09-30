/*
	slim_jil_datanetworkinfo.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_DATANETWORKINFO
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_DATANETWORKINFO_METHODS 0
#define SLIM_JIL_DATANETWORKINFO_ATTRIBUTES 2

#define SLIM_JIL_DATANETWORKINFO_OBJECT_PROPERTY_PATH SLIM_T("Widget.Device.DataNetworkInfo")
#define SLIM_JIL_DATANETWORKINFO_OBJECT_NAME SLIM_T("JILDataNetworkInfo")

#define SLIM_JIL_DATANETWORKINFO_ATTRIBUTE_ISCONNECTED SLIM_T("isDataNetworkConnected")
#define SLIM_JIL_DATANETWORKINFO_ATTRIBUTE_NETWORKCONNECTIONTYPE SLIM_T("networkConnectionType")

#define SLIM_JIL_FEATURE_DATANETWORKINFO SLIM_T("http://jil.org/jil/api/1.1/datanetworkinfo")
#define SLIM_JIL_FEATURE_DATANETWORKINFO_ISCONNECTED SLIM_T("http://jil.org/jil/api/1.1/datanetworkinfo.isDataNetworkConnected")
#define SLIM_JIL_FEATURE_DATANETWORKINFO_NETWORKCONNECTIONTYPE SLIM_T("http://jil.org/jil/api/1.1/datanetworkinfo.networkConnectionType")

#define SLIM_JIL_CONNECTION_TYPE_BLUETOOTH		SLIM_T("bluetooth")
#define SLIM_JIL_CONNECTION_TYPE_EDGE			SLIM_T("edge")
#define SLIM_JIL_CONNECTION_TYPE_EVDO			SLIM_T("evdo")
#define SLIM_JIL_CONNECTION_TYPE_GPRS			SLIM_T("gprs")
#define SLIM_JIL_CONNECTION_TYPE_IRDA			SLIM_T("irda")
#define SLIM_JIL_CONNECTION_TYPE_LTE			SLIM_T("LTE")
#define SLIM_JIL_CONNECTION_TYPE_ONEXRTT		SLIM_T("1xrtt")
#define SLIM_JIL_CONNECTION_TYPE_WIFI			SLIM_T("wifi")

/* DataNetworkConnectionTypes */
#define SLIM_JIL_CONNECTIONTYPES_CONSTATTRIBUTES SLIM_ARRAYSIZE(cSlimConstAttributeInfo_JilConnectionTypes)
SLIM_PRIVATE SLIM_ROM TJSCustomConstAttributeInfo cSlimConstAttributeInfo_JilConnectionTypes[] = {
	{SLIM_T("BLUETOOTH"), 9, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_CONNECTION_TYPE_BLUETOOTH},
	{SLIM_T("EDGE"), 4, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_CONNECTION_TYPE_EDGE},
	{SLIM_T("EVDO"), 4, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_CONNECTION_TYPE_EVDO},
	{SLIM_T("GPRS"), 4, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_CONNECTION_TYPE_GPRS},
	{SLIM_T("IRDA"), 4, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_CONNECTION_TYPE_IRDA},
	{SLIM_T("LTE"), 3, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_CONNECTION_TYPE_LTE},
	{SLIM_T("ONEXRTT"), 7, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_CONNECTION_TYPE_ONEXRTT},
	{SLIM_T("WIFI"), 4, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_CONNECTION_TYPE_WIFI}
};

/* networkConnectionType */
#define SLIM_JIL_CONNECTIONTYPE_FLAGS SLIM_ARRAYSIZE(cSlimFlagNameInfo_JilConnectionType)
SLIM_PRIVATE SLIM_ROM TJSCustomFlagNameInfo cSlimFlagNameInfo_JilConnectionType[] = {
	{SLIM_JIL_CONNECTION_TYPE_FLAG_BLUETOOTH, SLIM_JIL_CONNECTION_TYPE_BLUETOOTH},
	{SLIM_JIL_CONNECTION_TYPE_FLAG_EDGE, SLIM_JIL_CONNECTION_TYPE_EDGE},
	{SLIM_JIL_CONNECTION_TYPE_FLAG_EVDO, SLIM_JIL_CONNECTION_TYPE_EVDO},
	{SLIM_JIL_CONNECTION_TYPE_FLAG_GPRS, SLIM_JIL_CONNECTION_TYPE_GPRS},
	{SLIM_JIL_CONNECTION_TYPE_FLAG_IRDA, SLIM_JIL_CONNECTION_TYPE_IRDA},
	{SLIM_JIL_CONNECTION_TYPE_FLAG_LTE, SLIM_JIL_CONNECTION_TYPE_LTE},
	{SLIM_JIL_CONNECTION_TYPE_FLAG_ONEXRTT, SLIM_JIL_CONNECTION_TYPE_ONEXRTT},
	{SLIM_JIL_CONNECTION_TYPE_FLAG_WIFI, SLIM_JIL_CONNECTION_TYPE_WIFI}
};

static slim_int
Jil_DataNetworkInfo_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object, 
						slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_int i, result;
	slim_opaque type_obj;
	TJSCustomValue value;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_DataNetworkInfoInfo_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	type_obj = JSCustom_NewJSObject(in_thread);
	if (type_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DataNetworkInfo_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	} 

	for (i = 0; i < SLIM_JIL_CONNECTIONTYPES_CONSTATTRIBUTES; i++) {
		result = JSCustom_SetConstAttribute(type_obj, in_thread, (TJSCustomConstAttributeInfo *)&cSlimConstAttributeInfo_JilConnectionTypes[i]);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DataNetworkInfo_New", "Failed");
			goto error;
		}
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, type_obj);

	result = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_T("DataNetworkConnectionTypes"), &value, slim_true);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DataNetworkInfo_New", "Failed");
		TJSCustomValue_Finalize(&value);
		goto error;
	}

	TJSCustomValue_Finalize(&value);
	JSCustom_JSObjectGCUnlock(in_thread, type_obj);
	*out_object = slim_nil;
	return SLIM_E_OK;

error:
	JSCustom_JSObjectGCUnlock(in_thread, type_obj);
	return result;
}

static void
Jil_DataNetworkInfo_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_DataNetworkInfo_Delete", "Custom Object (%08X)", in_object);
}

static slim_int
Jil_DataNetworkInfo_IsConnected_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_bool is_connected;
	slim_int result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_DataNetworkInfo_IsConnected_Getter", 
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	result = slimJilDataNetworkInfoObjectIsNetworkConnectedPeer(in_user_data, in_instance_id, &is_connected);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_GENERIC);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDataNetworkInfoObjectIsNetworkConnectedPeer", "Failed");
		return SLIM_E_GENERIC;
	}
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_DataNetworkInfo_IsConnected_Getter", 
		"IsConnected (%d)", is_connected);
	TJSCustomValue_SetBoolean(out_value, is_connected);
	return SLIM_E_OK;
}

static slim_int
Jil_DataNetworkInfo_NetworkConnectionType_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_opaque type_array_obj;
	slim_int result, type_flag;

	type_flag = 0;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_DataNetworkInfo_NetworkConnectionType_Getter", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	result = slimJilDataNetworkInfoObjectGetConnectionTypesPeer(in_user_data, in_instance_id, &type_flag);
	if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDataNetworkInfoObjectGetConnectitonTypsePeer", "Failed");
			return result;
	}

	type_array_obj = JSCustom_ArrayObject_New(in_thread);
	if (type_array_obj == slim_nil) {
		return SLIM_E_NOMEM;
	}

	result = JSCusstomFlagNameInfo_AppendArrayObject(in_thread, type_flag, SLIM_JIL_CONNECTIONTYPE_FLAGS, (TJSCustomFlagNameInfo *)&cSlimFlagNameInfo_JilConnectionType, type_array_obj);
	if (result != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, type_array_obj);
		return result;
	}

	TJSCustomValue_SetObject(out_value, type_array_obj);
	JSCustom_JSObjectGCUnlock(in_thread, type_array_obj);

	return SLIM_E_OK;
}

slim_bool
Jil_DataNetworkInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomAttributeInfo attr_list[SLIM_JIL_DATANETWORKINFO_ATTRIBUTES];
	
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JIL_DATANETWORKINFO_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	attr_list[0].fName = SLIM_JIL_DATANETWORKINFO_ATTRIBUTE_NETWORKCONNECTIONTYPE;
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	attr_list[0].fGetterProc = Jil_DataNetworkInfo_NetworkConnectionType_Getter;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_JIL_FEATURE_DATANETWORKINFO_ISCONNECTED;

	attr_list[1].fName = SLIM_JIL_DATANETWORKINFO_ATTRIBUTE_ISCONNECTED;
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[1].fGetterProc = Jil_DataNetworkInfo_IsConnected_Getter;
	attr_list[1].fSetterProc = slim_nil;
	attr_list[1].fFeature = SLIM_JIL_FEATURE_DATANETWORKINFO_NETWORKCONNECTIONTYPE;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_DATANETWORKINFO_OBJECT_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_DataNetworkInfo_New;
	object_info.fDeleteProc = Jil_DataNetworkInfo_Delete;
	object_info.fMethods = SLIM_JIL_DATANETWORKINFO_METHODS;
	object_info.fMethodList = slim_nil;
	object_info.fAttributes = SLIM_JIL_DATANETWORKINFO_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_DATANETWORKINFO;
	
	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_DATANETWORKINFO_OBJECT_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DataNetworkInfo_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_DataNetworkInfo_Register", "Widget.Device.DataNetworkInfo is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_DATANETWORKINFO */
