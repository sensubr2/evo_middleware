/*
	slim_jil_accountinfo.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_ACCOUNTINFO
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_ACCOUNTINFO_METHODS 0
#define SLIM_JIL_ACCOUNTINFO_ATTRIBUTES 0

#define SLIM_JIL_ACCOUNTINFO_OBJECT_PROPERTY_PATH SLIM_T("Widget.Device.AccountInfo")
#define SLIM_JIL_ACCOUNTINFO_OBJECT_NAME SLIM_T("JILAccountInfo")

/* Account Info */
#define SLIM_JIL_ACCOUNTINFO_OBJECT_ATTRIBUTE_PHONEOPERATORNAME SLIM_T("phoneOperatorName")
#define SLIM_JIL_ACCOUNTINFO_OBJECT_ATTRIBUTE_PHONEUSERUNIQUEID SLIM_T("phoneUserUniqueId")

#define SLIM_JIL_FEATURE_ACCOUNTINFO SLIM_T("http://jil.org/jil/api/1.1/accountinfo")

#define SLIM_JSCUSTOM_USER_OBJECT_JIL_ACCOUNTINFO_MEMBERS 2
SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_JilAccountInfo[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ACCOUNTINFO_OBJECT_ATTRIBUTE_PHONEOPERATORNAME, 17, 
		SLIM_OFFSETOF(TJilAccountInfo, fPhoneOperatorName), SLIM_JIL_ACCOUNTINFO_FLAG_PHONEOPERATORNAME, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ACCOUNTINFO_OBJECT_ATTRIBUTE_PHONEUSERUNIQUEID, 17, 
		SLIM_OFFSETOF(TJilAccountInfo, fPhoneUserUniqueId), SLIM_JIL_ACCOUNTINFO_FLAG_PHONEUSERUNIQUEID, slim_true}
};

void
TJilAccountInfo_Initialize(TJilAccountInfo *self)
{
	self->fFlag = 0;
	TJSCustomString_Initialize(&self->fPhoneOperatorName);
	TJSCustomString_Initialize(&self->fPhoneUserUniqueId);
}

void
TJilAccountInfo_Finalize(TJilAccountInfo *self)
{
	TJSCustomString_Finalize(&self->fPhoneOperatorName);
	TJSCustomString_Finalize(&self->fPhoneUserUniqueId);
}

static slim_int
Jil_AccountInfo_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TJilAccountInfo account_info;
	slim_int result, i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AccountInfo_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	TJilAccountInfo_Initialize(&account_info);

	result = slimJilAccountInfoObjectGetAccountInfoPeer(in_user_data, in_instance_id, &account_info);
	switch (result) {
	case SLIM_E_OK:
		break;
	case SLIM_E_NOMEM:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilAccountInfoObjectGetAccountInfoPeer", "Insufficient Memory");
		goto error;
	case SLIM_E_GENERIC:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilAccountInfoObjectGetAccountInfoPeer", "Failed");
		goto error;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilAccountInfoObjectGetAccountInfoPeer", "Failed");
		goto error;
	}

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_ACCOUNTINFO_MEMBERS; i++) {
		result = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase*)&account_info, in_user_data, in_instance_id, 
			in_thread, (TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_JilAccountInfo[i], &in_js_object);
		if (result != SLIM_E_OK) {
			goto error;
		}
	}

	TJilAccountInfo_Finalize(&account_info);
	*out_object = slim_nil;
	return SLIM_E_OK;

error:
	TJilAccountInfo_Finalize(&account_info);
	return result;
}

static void
Jil_AccountInfo_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_AccountInfo_Delete", "Custom Object (%08X)", in_object);
}

slim_bool
Jil_AccountInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_ACCOUNTINFO_OBJECT_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_AccountInfo_New;
	object_info.fDeleteProc = Jil_AccountInfo_Delete;
	object_info.fMethods = SLIM_JIL_ACCOUNTINFO_METHODS;
	object_info.fMethodList = slim_nil;
	object_info.fAttributes = SLIM_JIL_ACCOUNTINFO_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_ACCOUNTINFO;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_ACCOUNTINFO_OBJECT_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AccountInfo_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_AccountInfo_Register", "Widget.Device.Accountinfo is registered");
	return slim_true;
}

#endif /* SLIM_CONFIG_USE_JIL_ACCOUNTINFO */

