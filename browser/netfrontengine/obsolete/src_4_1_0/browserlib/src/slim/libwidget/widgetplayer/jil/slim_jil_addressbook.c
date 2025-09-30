/*
	slim_jil_addressbook.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_ADDRESSBOOKITEM_PROPERTY_PATH SLIM_T("Widget.PIM.AddressBookItem")
#define SLIM_JIL_ADDRESSBOOKITEM_OBJECT_NAME SLIM_T("JILAddressBookItem")

#define SLIM_JIL_ADDRESSBOOKITEM_METHODS 4
#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTES 0

#define SLIM_JSCUSTOM_USER_OBJECT_JIL_ADDRESSBOOKITEM_MEMBERS SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_MEMBERS

#define SLIM_JIL_FEATURE_ADDRESSBOOKITEM SLIM_T("http://jil.org/jil/api/1.1/addressbookitem")
#define SLIM_JIL_FEATURE_ADDRESSBOOKITEM_GETATTRIBUTEVALUE SLIM_T("http://jil.org/jil/api/1.1/addressbookitem.getAttributeValue")
#define SLIM_JIL_FEATURE_ADDRESSBOOKITEM_SETATTRIBUTEVALUE SLIM_T("http://jil.org/jil/api/1.1/addressbookitem.setAttributeValue")
#define SLIM_JIL_FEATURE_ADDRESSBOOKITEM_GETAVAILABLEATTRIBUTES SLIM_T("http://jil.org/jil/api/1.1/addressbookitem.getAvailableAttributes")
#define SLIM_JIL_FEATURE_ADDRESSBOOKITEM_UPDATE SLIM_T("http://jil.org/jil/api/1.1/addressbookitem.update")

SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_JilAddressBookItem[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_ID, 17, SLIM_OFFSETOF(TJilAddressBookItemInfo, fId), SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_ID, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_ADDRESS, 7, SLIM_OFFSETOF(TJilAddressBookItemInfo, fAddress), SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_ADDRESS, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_COMPANY, 7, SLIM_OFFSETOF(TJilAddressBookItemInfo, fCompany), SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_COMPANY, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_EMAIL, 5, SLIM_OFFSETOF(TJilAddressBookItemInfo, fEmail), SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_EMAIL, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_FULLNAME, 8, SLIM_OFFSETOF(TJilAddressBookItemInfo, fFullName), SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_FULLNAME, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_HOMEPHONE, 9, SLIM_OFFSETOF(TJilAddressBookItemInfo, fHomePhone), SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_HOMEPHONE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_MOBILEPHONE, 11, SLIM_OFFSETOF(TJilAddressBookItemInfo, fMobilePhone), SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_MOBILEPHONE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_TITLE, 5, SLIM_OFFSETOF(TJilAddressBookItemInfo, fTitle), SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_TITLE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_WORKPHONE, 9, SLIM_OFFSETOF(TJilAddressBookItemInfo, fWorkPhone), SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_WORKPHONE, slim_false}
};

void
TJilAddressBookItemInfo_Initialize(TJilAddressBookItemInfo *self)
{
	self->fFlag = 0;
	TJSCustomString_Initialize(&self->fId);
	TJSCustomString_Initialize(&self->fAddress);
	TJSCustomString_Initialize(&self->fCompany);
	TJSCustomString_Initialize(&self->fEmail);
	TJSCustomString_Initialize(&self->fFullName);
	TJSCustomString_Initialize(&self->fHomePhone);
	TJSCustomString_Initialize(&self->fMobilePhone);
	TJSCustomString_Initialize(&self->fTitle);
	TJSCustomString_Initialize(&self->fWorkPhone);

	self->fAttributes = 0;
	self->fAttributeList = slim_nil;
}

void
TJilAddressBookItemInfo_Finalize(TJilAddressBookItemInfo *self)
{
	int i;

	TJSCustomString_Finalize(&self->fId);
	TJSCustomString_Finalize(&self->fAddress);
	TJSCustomString_Finalize(&self->fCompany);
	TJSCustomString_Finalize(&self->fEmail);
	TJSCustomString_Finalize(&self->fFullName);
	TJSCustomString_Finalize(&self->fHomePhone);
	TJSCustomString_Finalize(&self->fMobilePhone);
	TJSCustomString_Finalize(&self->fTitle);
	TJSCustomString_Finalize(&self->fWorkPhone);

	for (i = 0; i < self->fAttributes; i++) {
		TJSCustomMapItemInfo_Finalize(&self->fAttributeList[i]);
	}
	slim_memory_free(self->fAttributeList);
}

slim_int
Jil_AddressBookItem_ExtraAttrAlloc(TJilPIMObject in_pim, TJilAddressBookItemInfo *out_info)
{
	slim_int extra_num, i;

	extra_num = TJilPIMObject_AddressBookAvailableAttrExtraNum(in_pim);
	out_info->fAttributeList = 
		(TJSCustomMapItemInfo *)slim_memory_zeroalloc(sizeof(TJSCustomMapItemInfo) * extra_num);
	if (out_info->fAttributeList == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_ExtraAttrAlloc", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	out_info->fAttributes = extra_num;
	for (i = 0; i < extra_num; i++) {
		TJSCustomMapItemInfo_Initialize(&out_info->fAttributeList[i]);
	}

	return SLIM_E_OK;
}

slim_bool
Jil_AddressBookItem_IsAddressBookItemObject(slim_opaque in_thread, slim_opaque in_js_object)
{
	TJSClass *js_class;
	slim_opaque obj;
	slim_pix pix, pix1;
	slim_bool ok;
	TJSCustomManager *manager;

	js_class = TJSThread_JSClass((TJSThread)in_thread);
	ok = TJSProxyObject_UserData(js_class, (TJSObject)in_js_object, &obj, &pix);
	if (!ok) {
		return slim_false;
	}

	manager = WidgetJS_CustomManager((TJSThread)in_thread);
	SLIM_ASSERT(manager != slim_nil);

	pix1 = TJSCustomManager_FindPropertyCS(manager, slim_pix_nil, SLIM_JIL_ADDRESSBOOKITEM_PROPERTY_PATH);
	if (pix != pix1) {
		return slim_false;
	}

	return slim_true;
}

slim_int
Jil_AddressBookItem_JSObjectToJilAddressBookItemInfo(slim_opaque in_js_obj, slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_opaque in_thread,  TJilPIMObject in_pim, TJilAddressBookItemInfo *inout_info)
{
	slim_int i, j, ret, attr_num, extra_num, conv_len;
	slim_char *name, *conv_name, *val, *conv_val;
	TJilPIMObjectAttribute *attr_list;
	TJSCustomValue value;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_ADDRESSBOOKITEM_MEMBERS; i++) {
		ret = JSCustom_GetJSObjectProperty(in_js_obj, in_user_data, in_instance_id, in_thread,
							(TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_JilAddressBookItem[i],
							slim_true, (TJSCustom_UserObjectBase*)inout_info);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_JSObjectToJilAddressBookItemInfo", "Failed");
			return ret;
		}
	}

	attr_list = TJilPIMObject_AddressBookAvailableAttrList(in_pim);
	attr_num = TJilPIMObject_AddressBookAvailableAttrNum(in_pim);
	extra_num = TJilPIMObject_AddressBookAvailableAttrExtraNum(in_pim);

	ret = Jil_AddressBookItem_ExtraAttrAlloc(in_pim, inout_info);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_JSObjectToJilAddressBookItemInfo", "Failed");
		return ret;
	}

	for (i = 0, j = 0; i < attr_num; i++) {
		if (!attr_list[i].fIsStandard) {
			name = TJilPIMObjectAttribute_GetAttributeName(&attr_list[i]);
			SLIM_ASSERT(name != slim_nil);
			conv_name = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread, name, slim_strlen(name), &conv_len);
			if (conv_name == slim_nil) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_JSObjectToJilAddressBookItemInfo", "Insufficient memory");
				return SLIM_E_NOMEM;
			}

			TJSCustomMapItemInfo_SetAllocName(&inout_info->fAttributeList[j], conv_name);

			TJSCustomValue_Initialize(&value);
			ret = JSCustom_JSObject_Get(in_js_obj, in_thread, name, &value);
			if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
				TJSCustomValue_Finalize(&value);
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_JSObjectToJilAddressBookItemInfo", "Failed");
				return ret;
			} else if (ret == SLIM_E_OK) {
				if (TJSCustomValue_Type(&value) == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
					val = TJSCustomValue_String(&value);
					conv_val = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread, val, slim_strlen(val), &conv_len);
					TJSCustomValue_Finalize(&value);
					if (conv_val == slim_nil) {
						SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_JSObjectToJilAddressBookItemInfo", "Insufficient memory");
						return SLIM_E_NOMEM;
					}
					TJSCustomValue_Initialize(&value);
					TJSCustomValue_SetAllocString(&value, conv_val);
					TJSCustomMapItemInfo_SetValue(&inout_info->fAttributeList[j], &value);
				}
			}

			TJSCustomValue_Finalize(&value);
			j++;
		}
	}

	SLIM_ASSERT(j == extra_num);

	return SLIM_E_OK;
}

slim_int
Jil_AddressBookItem_JilAddressBookItemInfoToJSObject(TJilAddressBookItemInfo *in_info, slim_opaque in_user_data,
	slim_opaque in_instance_id,	slim_opaque in_thread, TJilPIMObject in_pim, slim_opaque *out_js_obj)
{
	slim_int i, j, ret, extra_num, attr_num, conv_len;
	slim_char *name, *attribute, *conv_name, *conv_attribute;
	TJilPIMObjectAttribute *attr_list;
	TJSCustom_UserObjectProperty *property;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_ADDRESSBOOKITEM_MEMBERS; i++) {
		property = (TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_JilAddressBookItem[i];
		if (in_info->fFlag & property->fEnableFlag) {
			ret = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase*)in_info, in_user_data, in_instance_id, in_thread, property, out_js_obj);
			if (ret != SLIM_E_OK) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_JilAddressBookItemInfoToJSObject", "Failed");
				return ret;
			}
		}
	}

	attr_list = TJilPIMObject_AddressBookAvailableAttrList(in_pim);
	attr_num = TJilPIMObject_AddressBookAvailableAttrNum(in_pim);
	extra_num = TJilPIMObject_AddressBookAvailableAttrExtraNum(in_pim);

	for (i = 0; i < in_info->fAttributes; i++) {
		name = TJSCustomMapItemInfo_Name(&in_info->fAttributeList[i]);
		SLIM_ASSERT(name != slim_nil);
		conv_name = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread, name, slim_strlen(name), &conv_len);
		if (conv_name == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_JilAddressBookItemInfoToJSObject", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		for (j = 0; j < attr_num; j++) {
			if (!TJilPIMObjectAttribute_IsStandard(&attr_list[j])) {
				if (slim_strcmp(conv_name, TJilPIMObjectAttribute_GetAttributeName(&attr_list[j])) == 0) {
					extra_num--;
					break;
				}
			}
		}

		if (j == attr_num) {
			slim_memory_free(conv_name);
			continue; /* this attr is standard one or not available one, check next attr */
		}

		if (!in_info->fAttributeList[i].fIsSet) {
			slim_memory_free(conv_name);
			continue; /* this attr is not set, check next attr */
		}

		attribute = TJSCustomMapItemInfo_ValueString(&in_info->fAttributeList[i]);
		if (attribute != slim_nil) {
			conv_attribute = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread, attribute, slim_strlen(attribute), &conv_len);
			if (conv_attribute == slim_nil) {
				slim_memory_free(conv_name);
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_JilAddressBookItemInfoToJSObject", "Insufficient memory");
				return SLIM_E_NOMEM;
			}

			ret = JSCustom_JSObject_PutCS_CS(*out_js_obj, in_thread, conv_name, conv_attribute, slim_false);
			slim_memory_free(conv_attribute);
			slim_memory_free(conv_name);
			if (ret != SLIM_E_OK) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressBookItem_JilAddressBookItemInfoToJSObject", "Insufficient memory");
				return ret;
			}
		} else {
			slim_memory_free(conv_name);
		}
	}

	SLIM_ASSERT(extra_num == 0);

	return SLIM_E_OK;
}

struct iTJilAddressBookItemObject_ {
	TJilPIMObject fPim;
	slim_opaque fJSObject;
};
typedef struct iTJilAddressBookItemObject_ iTJilAddressBookItemObject;
typedef struct iTJilAddressBookItemObject_ **TJilAddressBookItemObject;

#define TJilAddressBookItemObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJilAddressBookItemObject, fJSObject)))
#define TJilAddressBookItemObject_Pim(self) ((TJilPIMObject)slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJilAddressBookItemObject, fPim)))

static slim_int
Jil_AddressbookItem_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TJilAddressBookItemObject obj;
	iTJilAddressBookItemObject *iobj;
	TJilPIMObject pim;
	TJSCustomValue value;
	slim_int ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AddressbookItem_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	obj = (TJilAddressBookItemObject)slim_handle_alloc(sizeof(iTJilAddressBookItemObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressbookItem_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	pim = (TJilPIMObject)in_custom_data;

	iobj = slim_handle_locate((slim_handle)obj);
	iobj->fJSObject = in_js_object;
	iobj->fPim = pim;
	slim_handle_unlocate((slim_handle)obj);

	*out_object = (slim_opaque)obj;

	/* ID is ReadOnly */
	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetUndefined(&value);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_ID, &value, slim_true);
	TJSCustomValue_Finalize(&value);
	if (ret != SLIM_E_OK) {
		slim_handle_free((slim_handle)obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressbookItem_New", "Failed");
		return ret;
	}

	return SLIM_E_OK;
}

static void
Jil_AddressbookItem_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_AddressbookItem_Delete", "Custom Object (%08X)", in_object);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Jil_AddressbookItem_getAttributeValue(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TJilAddressBookItemObject item;
	TJilPIMObject pim;
	TJilPIMObjectAttribute *attr_list;
	slim_int i, type, ret, attr_num;
	slim_char *attr;
	slim_opaque js_obj;
	slim_bool ok;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AddressbookItem_getAttributeValue",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 1);

	TJSCustomValue_SetNull(out_result);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_AddressbookItem_getAttributeValue",
						"in_argv[0] must be STRING");
		return SLIM_E_OK;
	}

	attr = TJSCustomValue_String(&in_argv[0]);

	item = (TJilAddressBookItemObject)in_object;
	pim = TJilAddressBookItemObject_Pim(item);
	attr_list = TJilPIMObject_AddressBookAvailableAttrList(pim);
	attr_num = TJilPIMObject_AddressBookAvailableAttrNum(pim);

	ok = slim_false;
	for (i = 0; i < attr_num; i++) {
		if (slim_strcmp(TJilPIMObjectAttribute_GetAttributeName(&attr_list[i]), attr) == 0) {
			ok = slim_true;
			break;
		}
	}

	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_AddressbookItem_getAttributeValue",
						"in_argv[0] must be the name of available attribute");
		return SLIM_E_OK;
	}

	js_obj = TJilAddressBookItemObject_JSObject(in_object);
	ret = JSCustom_JSObject_Get(js_obj, in_thread, attr, out_result);
	if (ret == SLIM_E_NOTFOUND) {
		/* return null if not found attibute */
		return SLIM_E_OK;
	}
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressbookItem_getAttributeValue", "Failed");
		return ret;
	}

	return SLIM_E_OK;
}

static slim_int
Jil_AddressbookItem_setAttributeValue(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TJilAddressBookItemObject item;
	TJilPIMObjectAttribute *attr_list;
	TJilPIMObject pim;
	slim_int i, type, ret, attr_num;
	slim_char *attr;
	slim_opaque js_obj;
	slim_bool ok;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AddressbookItem_setAttributeValue",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 2);

	TJSCustomValue_SetUndefined(out_result);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_AddressbookItem_setAttributeValue",
						"in_argv[0] must be STRING");
		return SLIM_E_OK;
	}

	attr = TJSCustomValue_String(&in_argv[0]);

	item = (TJilAddressBookItemObject)in_object;
	pim = TJilAddressBookItemObject_Pim(item);
	attr_list = TJilPIMObject_AddressBookAvailableAttrList(pim);
	attr_num = TJilPIMObject_AddressBookAvailableAttrNum(pim);

	ok = slim_false;
	for (i = 0; i < attr_num; i++) {
		if (slim_strcmp(TJilPIMObjectAttribute_GetAttributeName(&attr_list[i]), attr) == 0) {
			ok = slim_true;
			break;
		}
	}

	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_AddressbookItem_setAttributeValue",
						"in_argv[0] must be the name of available attribute");
		return SLIM_E_OK;
	}

	/* addressBookItemId is RO */
	if (slim_strcmp(attr, SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_ID) == 0) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_AddressbookItem_setAttributeValue",
						"addressBookItemId is read-only attribute");
		return SLIM_E_OK;
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING &&
		type != SLIM_JSCUSTOMVALUE_TYPE_NULL &&
		type != SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_AddressbookItem_setAttributeValue",
						"in_argv[1] must be STRING");
		return SLIM_E_OK;
	}

	js_obj = TJilAddressBookItemObject_JSObject(in_object);
	ret = JSCustom_JSObject_PutCS_CustomValue(js_obj, in_thread, attr, &in_argv[1], slim_false);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressbookItem_setAttributeValue", "Failed");
		return ret;
	}

	return SLIM_E_OK;
}

static slim_int
Jil_AddressbookItem_getAvailableAttributes(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TJilPIMObject pim; 
	slim_opaque attr_obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AddressbookItem_getAvailableAttributes",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 0);

	pim = TJilAddressBookItemObject_Pim((TJilAddressBookItemObject)in_object);
	attr_obj = TJilPIMObject_AddressBookAvailableAttrObject(pim);

	TJSCustomValue_SetObject(out_result, attr_obj);

	return SLIM_E_OK;
}

static slim_int
Jil_AddressbookItem_update(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TJilPIMObject pim; 
	TJilAddressBookItemObject item;
	TJilAddressBookItemInfo info;
	slim_int ret;
	slim_opaque js_obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_AddressbookItem_update",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 0);

	TJSCustomValue_SetUndefined(out_result);

	item = (TJilAddressBookItemObject)in_object;
	js_obj = TJilAddressBookItemObject_JSObject(item);
	pim = TJilAddressBookItemObject_Pim(item);

	TJilAddressBookItemInfo_Initialize(&info);

	ret = Jil_AddressBookItem_JSObjectToJilAddressBookItemInfo(js_obj, in_user_data,
							in_instance_id, in_thread, pim, &info);
	if (ret != SLIM_E_OK) {
		TJilAddressBookItemInfo_Finalize(&info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressbookItem_update", "Failed");
		return ret;
	}

	if (!(info.fFlag & SLIM_JIL_ADDRESSBOOKITEM_MEMBER_FLAG_ID)) {
		TJilAddressBookItemInfo_Finalize(&info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_AddressbookItem_update", "Id has to be set for update");
		return SLIM_E_OK;
	}

	ret = slimJilAddressBookItemObjectUpdatePeer(in_user_data, in_instance_id, &info);
	if (ret == SLIM_PEER_E_DENY) {
		TJilAddressBookItemInfo_Finalize(&info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_AddressbookItem_update", "Denied");
		return SLIM_E_OK;
	}
	if (ret != SLIM_E_OK) {
		TJilAddressBookItemInfo_Finalize(&info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressbookItem_update", "Failed");
		return ret;
	}

	TJilAddressBookItemInfo_Finalize(&info);
	return SLIM_E_OK;
}

slim_bool
Jil_AddressbookItem_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JIL_ADDRESSBOOKITEM_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JIL_ADDRESSBOOKITEM_METHODS);

	method_list[0].fName = SLIM_T("getAttributeValue");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fInvokeProc = Jil_AddressbookItem_getAttributeValue;
	method_list[0].fFeature = SLIM_JIL_FEATURE_ADDRESSBOOKITEM_GETATTRIBUTEVALUE;

	method_list[1].fName = SLIM_T("setAttributeValue");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 2;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[1].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[1].fInvokeProc = Jil_AddressbookItem_setAttributeValue;
	method_list[1].fFeature = SLIM_JIL_FEATURE_ADDRESSBOOKITEM_SETATTRIBUTEVALUE;

	method_list[2].fName = SLIM_T("getAvailableAttributes");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 0;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fInvokeProc = Jil_AddressbookItem_getAvailableAttributes;
	method_list[2].fFeature = SLIM_JIL_FEATURE_ADDRESSBOOKITEM_GETAVAILABLEATTRIBUTES;

	method_list[3].fName = SLIM_T("update");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[3].fArgs = 0;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[3].fInvokeProc = Jil_AddressbookItem_update;
	method_list[3].fFeature = SLIM_JIL_FEATURE_ADDRESSBOOKITEM_UPDATE;

	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_ADDRESSBOOKITEM_OBJECT_NAME;
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_CONSTRUCTOR;
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_CONSTRUCTOR;
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Jil_AddressbookItem_New;
	object_info.fDeleteProc = Jil_AddressbookItem_Delete;
	object_info.fMethods = SLIM_JIL_ADDRESSBOOKITEM_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_ADDRESSBOOKITEM;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_ADDRESSBOOKITEM_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_AddressbookItem_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_AddressbookItem_Register", "widget.pim is registered");
	return slim_true;
}

#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */
