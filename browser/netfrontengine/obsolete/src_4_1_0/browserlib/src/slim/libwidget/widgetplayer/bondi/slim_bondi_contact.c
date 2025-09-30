/*
	slim_bondi_contact.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_CONTACT
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

#define SLIM_BONDI_CONTACT_MANAGER SLIM_T("bondi.pim.contact")
#define SLIM_BONDI_CONTACT_ADDRESSBOOK SLIM_T("bondi.pim.contact.addressBook")
#define SLIM_BONDI_CONTACT_CONTACT SLIM_T("bondi.pim.contact.contact")

#define SLIM_BONDI_CONTACT_MANAGER_METHODS 1
#define SLIM_BONDI_CONTACT_MANAGER_ATTRIBUTES 0

#define SLIM_BONDI_ADDRESSBOOK_METHODS 6
#define SLIM_BONDI_ADDRESSBOOK_ATTRIBUTES 0

#define SLIM_BONDI_CONTACT_METHODS 3
#define SLIM_BONDI_CONTACT_ATTRIBUTES 0

#define SLIM_BONDI_FEATURE_CONTACT SLIM_T("http://bondi.omtp.org/api/pim.contact")
#define SLIM_BONDI_FEATURE_CONTACT_READ SLIM_T("http://bondi.omtp.org/api/pim.contact.read")
#define SLIM_BONDI_FEATURE_CONTACT_WRITE SLIM_T("http://bondi.omtp.org/api/pim.contact.write")

#define SLIM_BONDI_DEVICECAP_CONTACT_READ SLIM_T("pim.contact.read")
#define SLIM_BONDI_DEVICECAP_CONTACT_WRITE SLIM_T("pim.contact.write")

#define SLIM_BONDI_CONTACT_MEMBER_FLAG_MASK_DEVICE (SLIM_BONDI_CONTACT_MEMBER_FLAG_NICKNAME | \
												   SLIM_BONDI_CONTACT_MEMBER_FLAG_PHOTO | \
												   SLIM_BONDI_CONTACT_MEMBER_FLAG_EMAIL | \
												   SLIM_BONDI_CONTACT_MEMBER_FLAG_ADDRESS)

struct TBondiContactProperty_ {
	slim_bool fIsStandard;
	TJSCustomString fProperty;
};
typedef struct TBondiContactProperty_ TBondiContactProperty;

#define SLIM_BONDI_CONTACT_ATTRIBUTE_ID SLIM_T("id")
#define SLIM_BONDI_CONTACT_ATTRIBUTE_NAME SLIM_T("name")
#define SLIM_BONDI_CONTACT_ATTRIBUTE_NICKNAME SLIM_T("nickname")
#define SLIM_BONDI_CONTACT_ATTRIBUTE_PHOTO SLIM_T("photo")
#define SLIM_BONDI_CONTACT_ATTRIBUTE_TELEPHONE SLIM_T("telephone")
#define SLIM_BONDI_CONTACT_ATTRIBUTE_EMAIL SLIM_T("email")
#define SLIM_BONDI_CONTACT_ATTRIBUTE_ADDRESS SLIM_T("address")

#define SLIM_BONDI_CONTACT_ATTRIBUTE_MEMBERS 7
SLIM_PRIVATE SLIM_ROM slim_char *cSlimBondiContactAttributeName[] = {
	SLIM_BONDI_CONTACT_ATTRIBUTE_ID,
	SLIM_BONDI_CONTACT_ATTRIBUTE_NAME,
	SLIM_BONDI_CONTACT_ATTRIBUTE_NICKNAME,
	SLIM_BONDI_CONTACT_ATTRIBUTE_PHOTO,
	SLIM_BONDI_CONTACT_ATTRIBUTE_TELEPHONE,
	SLIM_BONDI_CONTACT_ATTRIBUTE_EMAIL,
	SLIM_BONDI_CONTACT_ATTRIBUTE_ADDRESS
};

#define SLIM_JSCUSTOM_USER_OBJECT_BONDI_CONTACT_ADDRESS_MEMBERS 5
SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_BondiContactAddress[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("street"), 6, SLIM_OFFSETOF(TBondiContactAddressInfo, fStreet), SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_STREET, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("number"), 6, SLIM_OFFSETOF(TBondiContactAddressInfo, fNumber), SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_NUMBER, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("postalcode"), 10, SLIM_OFFSETOF(TBondiContactAddressInfo, fPostalCode), SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_POSTALCODE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("city"), 4, SLIM_OFFSETOF(TBondiContactAddressInfo, fCity), SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_CITY, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("country"), 7, SLIM_OFFSETOF(TBondiContactAddressInfo, fCountry), SLIM_BONDI_CONTACT_ADDRESS_MEMBER_FLAG_COUNTRY, slim_false}
};

#define SLIM_JSCUSTOM_USER_OBJECT_BONDI_CONTACT_MEMBERS 7
SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_BondiContact[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_BONDI_CONTACT_ATTRIBUTE_ID, 2, SLIM_OFFSETOF(TBondiContactInfo, fId), SLIM_BONDI_CONTACT_MEMBER_FLAG_ID, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_CONTACT_ATTRIBUTE_NAME, 4, SLIM_OFFSETOF(TBondiContactInfo, fName), SLIM_BONDI_CONTACT_MEMBER_FLAG_NAME, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_CONTACT_ATTRIBUTE_NICKNAME, 8, SLIM_OFFSETOF(TBondiContactInfo, fNickName), SLIM_BONDI_CONTACT_MEMBER_FLAG_NICKNAME, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_CONTACT_ATTRIBUTE_PHOTO, 5, SLIM_OFFSETOF(TBondiContactInfo, fPhoto), SLIM_BONDI_CONTACT_MEMBER_FLAG_PHOTO, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_CONTACT_ATTRIBUTE_TELEPHONE, 9, SLIM_OFFSETOF(TBondiContactInfo, fTelephone), SLIM_BONDI_CONTACT_MEMBER_FLAG_TELEPHONE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_CONTACT_ATTRIBUTE_EMAIL, 5, SLIM_OFFSETOF(TBondiContactInfo, fEmail), SLIM_BONDI_CONTACT_MEMBER_FLAG_EMAIL, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_OBJECT, SLIM_BONDI_CONTACT_ATTRIBUTE_ADDRESS, 7, SLIM_OFFSETOF(TBondiContactInfo, fAddressObj), SLIM_BONDI_CONTACT_MEMBER_FLAG_ADDRESS, slim_false}
};

static void
TBondiContactAddressInfo_Initialize(TBondiContactAddressInfo *self)
{
	self->fFlag = 0;
	TJSCustomString_Initialize(&self->fStreet);
	TJSCustomString_Initialize(&self->fNumber);
	TJSCustomString_Initialize(&self->fPostalCode);
	TJSCustomString_Initialize(&self->fCity);
	TJSCustomString_Initialize(&self->fCountry);
}

static void
TBondiContactAddressInfo_Finalize(TBondiContactAddressInfo *self)
{
	self->fFlag = 0;
	TJSCustomString_Finalize(&self->fStreet);
	TJSCustomString_Finalize(&self->fNumber);
	TJSCustomString_Finalize(&self->fPostalCode);
	TJSCustomString_Finalize(&self->fCity);
	TJSCustomString_Finalize(&self->fCountry);
}

void
TBondiContactInfo_Initialize(TBondiContactInfo *self)
{
	self->fFlag = 0;
	self->fProperties = 0;
	self->fPropertyList = slim_nil;
	self->fId = -1;
	TJSCustomString_Initialize(&self->fName);
	TJSCustomString_Initialize(&self->fNickName);
	TJSCustomString_Initialize(&self->fPhoto);
	TJSCustomString_Initialize(&self->fTelephone);
	TJSCustomString_Initialize(&self->fEmail);
	TBondiContactAddressInfo_Initialize(&self->fAddress);
	self->fAddressObj = slim_nil;
}

void
TBondiContactInfo_Finalize(TBondiContactInfo *self)
{
	slim_int i;

	self->fFlag = 0;
	TJSCustomString_Finalize(&self->fName);
	TJSCustomString_Finalize(&self->fNickName);
	TJSCustomString_Finalize(&self->fPhoto);
	TJSCustomString_Finalize(&self->fTelephone);
	TJSCustomString_Finalize(&self->fEmail);

	TBondiContactAddressInfo_Finalize(&self->fAddress);
	if (self->fProperties > 0 && self->fPropertyList != slim_nil) {
		for (i = 0; i < self->fProperties; i++) {
			TJSCustomMapItemInfo_Finalize(&self->fPropertyList[i]);
		}
		slim_memory_free(self->fPropertyList);
	}
}

enum {
	SLIM_BONDI_CONTACT_ADDRESSBOOK_TYPE_DEVICE = 0,
	SLIM_BONDI_CONTACT_ADDRESSBOOK_TYPE_SIM,
	SLIM_BONDI_CONTACT_ADDRESSBOOK_TYPE_UNKNOWN,
	SLIM_BONDI_CONTACT_ADDRESSBOOK_TYPES
};

struct iTBondiAddressBook_ {
	slim_opaque fJSObject;
	slim_opaque fAppHandle;
	slim_opaque fUserData;
	slim_opaque fIdentifier;
	TBrowserPane *fPane;
	slim_int fType;
	slim_int fNotStandardPropertyKeys;
	slim_int fSupportedPropertyKeys;
	TBondiContactProperty *fSupportedPropertyKeyList;
	slim_pix fSupportedPropertyKeysPix;
	TJSCustomManager *fCustomManager;
};
typedef struct iTBondiAddressBook_ iTBondiAddressBook;
typedef struct iTBondiAddressBook_ **TBondiAddressBook;

#define TBondiAddressBook_Lock(self)		((iTBondiAddressBook *)slim_handle_lock((slim_handle)(self)))
#define TBondiAddressBook_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiAddressBook_Locate(self)	((iTBondiAddressBook *)slim_handle_locate((slim_handle)(self)))
#define TBondiAddressBook_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiAddressBook_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fJSObject)))
#define TBondiAddressBook_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fAppHandle)))
#define TBondiAddressBook_UserData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fUserData)))
#define TBondiAddressBook_Identifier(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fIdentifier)))
#define TBondiAddressBook_Pane(self) ((TBrowserPane *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fPane)))
#define TBondiAddressBook_Type(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fType)))
#define TBondiAddressBook_NotStandardPropertyKeys(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fNotStandardPropertyKeys)))
#define TBondiAddressBook_SupportedPropertyKeys(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fSupportedPropertyKeys)))
#define TBondiAddressBook_SupportedPropertyKeyList(self) ((TBondiContactProperty *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fSupportedPropertyKeyList)))
#define TBondiAddressBook_SupportedPropertyKeysPix(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fSupportedPropertyKeysPix)))
#define TBondiAddressBook_JSCustomManager(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiAddressBook, fCustomManager)))

struct iTBondiContactObject_ {
	TBondiAddressBook fAddressBook;
	slim_opaque fJSObject;
	slim_opaque fAppHandle;
	TBrowserPane *fPane;
	slim_bool fDeleteAppHandle; /* need call delete peer */
	slim_int fType;
};
typedef struct iTBondiContactObject_ iTBondiContactObject;
typedef struct iTBondiContactObject_ **TBondiContactObject;

#define TBondiContactObject_Lock(self)		((iTBondiContactObject *)slim_handle_lock((slim_handle)(self)))
#define TBondiContactObject_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiContactObject_Locate(self)	((iTBondiContactObject *)slim_handle_locate((slim_handle)(self)))
#define TBondiContactObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiContactObject_AddressBook(self) ((TBondiAddressBook)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiContactObject, fAddressBook)))
#define TBondiContactObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiContactObject, fJSObject)))
#define TBondiContactObject_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiContactObject, fAppHandle)))
#define TBondiContactObject_DeleteAppHandle(self) ((slim_bool)slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiContactObject, fDeleteAppHandle)))
#define TBondiContactObject_Type(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiContactObject, fType)))

struct TBondiAddressBookData_ {
	slim_int fType;
	slim_opaque fIdentifier;
};
typedef struct TBondiAddressBookData_ TBondiAddressBookData;

struct TBondiContactData_ {
	TBondiAddressBook fAddressBook;
	slim_opaque fAppHandle;
	slim_int fType;
	slim_bool fDeleteAppHandle;
};
typedef struct TBondiContactData_ TBondiContactData;

static slim_int
Bondi_Contact_IsStandardAttribute(slim_char *in_name)
{
	slim_int i;

	/* Excluding id */
	for (i = 1; i < SLIM_BONDI_CONTACT_ATTRIBUTE_MEMBERS; i++) {
		if (slim_ss_streq_cs(in_name, slim_strlen(in_name), (slim_char *)cSlimBondiContactAttributeName[i])) {
			return slim_true;
		}
	}
	return slim_false;
}

static slim_int
Bondi_Contact_JSObjectToBondiContactAddressInfo(slim_opaque in_js_obj, slim_opaque in_user_data,
				slim_opaque in_instance_id,	slim_opaque in_thread, TBondiContactAddressInfo *inout_address)
{
	slim_int i, ret;
	
	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_BONDI_CONTACT_ADDRESS_MEMBERS; i++) {
		ret = JSCustom_GetJSObjectProperty(in_js_obj, in_user_data, in_instance_id, in_thread,
							(TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_BondiContactAddress[i],
							slim_true, (TJSCustom_UserObjectBase*)inout_address);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}
	return SLIM_E_OK;

}

static slim_int
Bondi_Contact_BondiContactAddressInfoToJSObject(TBondiContactAddressInfo *in_info, slim_opaque in_user_data,
				slim_opaque in_instance_id, slim_opaque in_thread, slim_opaque *out_js_obj)
{
	slim_int i, ret;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_BONDI_CONTACT_ADDRESS_MEMBERS; i++) {
		ret = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase*)in_info, in_user_data, in_instance_id,
							in_thread, (TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_BondiContactAddress[i],
							out_js_obj);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}
	return SLIM_E_OK;

}

static slim_int
Bondi_Contact_JSObjectToBondiContactInfo(slim_opaque in_js_obj, slim_opaque in_user_data,
				slim_opaque in_instance_id, slim_opaque in_thread, TBondiContactInfo *inout_info)
{
	slim_int i, ret;

	/* Excluding id */
	for (i = 1; i < SLIM_JSCUSTOM_USER_OBJECT_BONDI_CONTACT_MEMBERS; i++) {
		ret = JSCustom_GetJSObjectProperty(in_js_obj, in_user_data, in_instance_id, in_thread,
							(TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_BondiContact[i],
							slim_true, (TJSCustom_UserObjectBase*)inout_info);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}
	return SLIM_E_OK;

}

static slim_int
Bondi_Contact_BondiContactInfoToJSObject(TBondiContactInfo *in_info, slim_opaque in_user_data,
				slim_opaque in_instance_id,	slim_opaque in_thread, slim_opaque *out_js_obj)
{
	slim_int i, ret;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_BONDI_CONTACT_MEMBERS; i++) {
		ret = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase*)in_info, in_user_data, in_instance_id,
							in_thread, (TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_BondiContact[i],
							out_js_obj);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}
	return SLIM_E_OK;

}

static slim_int
TBondiContactInfo_SetAttribute(TBondiContactInfo *self, TBondiAddressBook in_book, slim_opaque in_obj,
						slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_thread)
{
	TBondiContactProperty *property_list;
	slim_int ret, properties, num, i, j;
	slim_char *str;

	self->fAddressBookIdentifier = TBondiAddressBook_Identifier(in_book);
	ret = Bondi_Contact_JSObjectToBondiContactInfo(in_obj, in_user_data, in_instance_id, in_thread, self);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_SetAttribute", "Failed");
		return ret;
	}

	if (self->fAddressObj != slim_nil) {
		ret = Bondi_Contact_JSObjectToBondiContactAddressInfo(self->fAddressObj, in_user_data,
								in_instance_id, in_thread, &self->fAddress);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_SetAttribute", "Failed");
			return ret;
		}
	}

	properties = TBondiAddressBook_SupportedPropertyKeys(in_book);
	num = TBondiAddressBook_NotStandardPropertyKeys(in_book);
	if (num <= 0) {
		JSCUSTOM_ASSERT(num == 0);
		return SLIM_E_OK;
	}
	self->fPropertyList = slim_memory_alloc(sizeof(TJSCustomMapItemInfo) * num);
	if (self->fPropertyList == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_SetAttribute", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	
	property_list = TBondiAddressBook_SupportedPropertyKeyList(in_book);
	j = 0;
	for (i = 0; i < properties; i++) {
		str = TJSCustomString_String(&property_list[i].fProperty);
		if (property_list[i].fIsStandard) {
			continue;
		}
		TJSCustomMapItemInfo_Initialize(&self->fPropertyList[j]);
		TJSCustomMapItemInfo_SetConstName(&self->fPropertyList[j], str);
		ret = JSCustom_JSObject_Get(in_obj, in_thread, str, &self->fPropertyList[j].fValue);
		if (ret != SLIM_E_OK && ret != SLIM_E_NOTFOUND) {
			for (; j >= 0; j--) {
				TJSCustomMapItemInfo_Finalize(&self->fPropertyList[j]);
			}
			slim_memory_free(self->fPropertyList);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_SetAttribute", "Failed");
			return ret;
		}
		if (ret == SLIM_E_OK) {
			self->fPropertyList[j].fIsSet = slim_true;
		}
		j++;
	}
	JSCUSTOM_ASSERT(j == num);

	self->fProperties = num;

	return SLIM_E_OK;
}

static slim_int
TBondiContactInfo_ToJSObject(TBondiContactInfo *self, TBondiAddressBook in_book, slim_opaque in_user_data,
							 slim_opaque in_instance_id, slim_opaque in_thread, slim_opaque *out_obj)
{
	slim_opaque address_obj;
	slim_int ret, i, conv_len;
	slim_char *name, *property, *conv_name, *conv_property;
	TJSCustomValue value;

	ret = Bondi_Contact_BondiContactInfoToJSObject(self, in_user_data, in_instance_id, in_thread, out_obj);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_ToJSObject", "Failed");
		return ret;
	}

	if (TBondiAddressBook_Type(in_book) == SLIM_BONDI_CONTACT_ADDRESSBOOK_TYPE_DEVICE) {
		address_obj = JSCustom_NewJSObject(in_thread);
		if (address_obj == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_ToJSObject", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		ret = Bondi_Contact_BondiContactAddressInfoToJSObject(&self->fAddress, in_user_data,
								in_instance_id, in_thread, &address_obj);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(in_thread, address_obj);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_ToJSObject", "Failed");
			return ret;
		}

		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, address_obj);
		ret = JSCustom_JSObject_PutCS_CustomValue(*out_obj, in_thread, SLIM_BONDI_CONTACT_ATTRIBUTE_ADDRESS, &value, slim_false);
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(in_thread, address_obj);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_ToJSObject", "Failed");
			return ret;
		}
	}

	for (i = 0; i < self->fProperties; i++) {
		if (!self->fPropertyList[i].fIsSet) {
			continue;
		}
		name = TJSCustomMapItemInfo_Name(&self->fPropertyList[i]);
		JSCUSTOM_ASSERT(name != slim_nil);
		property = TJSCustomMapItemInfo_ValueString(&self->fPropertyList[i]);
		JSCUSTOM_ASSERT(property != slim_nil);
		if (name == slim_nil || property == slim_nil) {
			continue;
		}
		conv_name = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread,
							name, slim_strlen(name), &conv_len);
		if (conv_name == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_ToJSObject", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		conv_property = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread,
							property, slim_strlen(property), &conv_len);
		if (conv_property == slim_nil) {
			slim_memory_free(conv_name);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_ToJSObject", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		ret = JSCustom_JSObject_PutCS_CS(*out_obj, in_thread, conv_name, conv_property, slim_false);
		slim_memory_free(conv_property);
		slim_memory_free(conv_name);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiContactInfo_ToJSObject", "Insufficient memory");
			return ret;
		}
	}

	return SLIM_E_OK;
}

static slim_bool
TBondiAddressBook_CheckSupportedPropertyKey(TBondiAddressBook self, slim_char *in_key)
{
	TBondiContactProperty *property_list;
	slim_int num, i;
	slim_char *key;

	property_list = TBondiAddressBook_SupportedPropertyKeyList(self);
	num = TBondiAddressBook_SupportedPropertyKeys(self);

	for (i = 0; i < num; i++) {
		key = TJSCustomString_String(&property_list[i].fProperty);
		if (slim_ss_streq_cs(in_key, slim_strlen(in_key), key)) {
			return slim_true;
		}
	}

	return slim_false;
}

static void
TBondiContactObject_SetDeleteAppHandle(TBondiContactObject self, slim_bool in_delete)
{
	iTBondiContactObject *iself;

	iself = TBondiContactObject_Locate(self);
	iself->fDeleteAppHandle = in_delete;
	TBondiContactObject_Unlocate(self);
}

static void
TBondiContactObject_SetAppHandle(TBondiContactObject self, slim_opaque in_app_handle)
{
	iTBondiContactObject *iself;

	iself = TBondiContactObject_Locate(self);
	iself->fAppHandle = in_app_handle;
	TBondiContactObject_Unlocate(self);
}

static slim_int
Bondi_Contact_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiContactObject obj;
	iTBondiContactObject *iobj;
	TBondiContactData *custom_data;
	TBrowserPane *pane;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Contact_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	custom_data = (TBondiContactData *)in_custom_data;

	pane = JSCustom_GetBrowserPane(in_thread);

	obj = (TBondiContactObject)slim_handle_alloc(sizeof(iTBondiContactObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Contact_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	iobj = TBondiContactObject_Locate(obj);
	iobj->fAddressBook = custom_data->fAddressBook;
	iobj->fJSObject = in_js_object;
	iobj->fAppHandle = custom_data->fAppHandle;
	iobj->fPane = pane;
	iobj->fDeleteAppHandle = custom_data->fDeleteAppHandle;
	iobj->fType = custom_data->fType;
	TBondiContactObject_Unlocate(obj);

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
}

static void
Bondi_Contact_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiContactObject contact;
	slim_bool need_delete;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Contact_Delete", "Custom Object (%08X)", in_object);

	contact = (TBondiContactObject)in_object;

	need_delete = TBondiContactObject_DeleteAppHandle(contact);
	if (need_delete) {
		app_handle = TBondiContactObject_AppHandle(contact);
		slimBondiContactDeletePeer(in_user_data, app_handle);
	}

	slim_handle_free((slim_handle)contact);
}

static slim_int
Bondi_Contact_getProperty(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiContactObject contact;
	TBondiAddressBook book;
	slim_int type, ret;
	slim_char *key;
	slim_opaque error_obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Contact_getProperty",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	contact = (TBondiContactObject)in_object;
	book = TBondiContactObject_AddressBook(contact);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		goto arg_error;
	}

	key = TJSCustomValue_String(&in_argv[0]);

	if (!TBondiAddressBook_CheckSupportedPropertyKey(book, key)) {
		goto arg_error;
	}

	ret = JSCustom_JSObject_Get(TBondiContactObject_JSObject(contact), in_thread, key, out_result);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Contact_getProperty", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */

	return ret;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Contact_getProperty", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Contact_getProperty", "Argument error");

	return SLIM_E_OK;
}

static slim_int
Bondi_Contact_getSupportedPropertyKeys(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiContactObject contact;
	TBondiAddressBook book;
	slim_opaque array_obj;
	slim_pix pix;
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Contact_getSupportedPropertyKeys",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	contact = (TBondiContactObject)in_object;
	book = TBondiContactObject_AddressBook(contact);

	pix = TBondiAddressBook_SupportedPropertyKeysPix(book);
	JSCUSTOM_ASSERT(pix != slim_pix_nil);
	array_obj = JSCustom_GetMarkObject(in_thread, pix);

	TJSCustomValue_SetObject(out_result, array_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Contact_setProperty(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiContactObject contact;
	TBondiAddressBook book;
	slim_int type, ret;
	slim_char *key, *value;
	slim_opaque error_obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Contact_setProperty",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 2);

	contact = (TBondiContactObject)in_object;
	book = TBondiContactObject_AddressBook(contact);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		goto arg_error;
	}

	key = TJSCustomValue_String(&in_argv[0]);

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		goto arg_error;
	}

	value = TJSCustomValue_String(&in_argv[1]);

	if (!TBondiAddressBook_CheckSupportedPropertyKey(book, key)) {
		goto arg_error;
	}

	ret = JSCustom_JSObject_PutCS_CS(TBondiContactObject_JSObject(contact), in_thread, key, value, slim_false);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Contact_setProperty", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */

	TJSCustomValue_SetUndefined(out_result);

	return ret;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Contact_setProperty", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Contact_getProperty", "Argument error");

	return SLIM_E_OK;

	return SLIM_E_OK;
}

static slim_bool
Bondi_Contact_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_CONTACT_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_CONTACT_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getProperty");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fInvokeProc = Bondi_Contact_getProperty;

	method_list[1].fName = SLIM_T("getSupportedPropertyKeys");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 0;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fInvokeProc = Bondi_Contact_getSupportedPropertyKeys;

	method_list[2].fName = SLIM_T("setProperty");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 2;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[2].fInvokeProc = Bondi_Contact_setProperty;

	object_info.fName = SLIM_T("Contact");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Bondi_Contact_New;
	object_info.fDeleteProc = Bondi_Contact_Delete;
	object_info.fMethods = SLIM_BONDI_CONTACT_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_CONTACT_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_CONTACT_CONTACT, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Contact_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_Contact_Register", "bondi.pim.contact.contact is registered");
	return slim_true;
}

/* AddressBook */

enum {
	SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_ADDCONTACT = 0,
	SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_UPDATECONTACT,
	SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_DELETECONTACT,
	SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_DELETEALLCONTACT,
	SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_FINDCONTACTS,
	SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPES
};

#define	SLIM_BONDI_ADDRESSBOOK_METHOD_ADDCONTACT SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_ADDCONTACT
#define	SLIM_BONDI_ADDRESSBOOK_METHOD_UPDATECONTACT SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_UPDATECONTACT
#define	SLIM_BONDI_ADDRESSBOOK_METHOD_DELETECONTACT SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_DELETECONTACT
#define	SLIM_BONDI_ADDRESSBOOK_METHOD_DELETEALLCONTACTS SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_DELETEALLCONTACT
#define	SLIM_BONDI_ADDRESSBOOK_METHOD_FINDCONTACTS SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_FINDCONTACTS

static slim_int
TBondiAddressBook_FoundContact(TBondiAddressBook self, slim_opaque in_fobj, slim_opaque in_result_data)
{
	TBrowserPane *pane;
	slim_opaque user_data, instance_id, iter;
	slim_opaque thread, array_obj, app_handle, obj;
	TBondiContactData custom_data;
	TBondiContactInfo info;
	TJSCustomValue value;
	slim_int ret, num, i;
	slim_word index;

	user_data = TBondiAddressBook_UserData(self);
	pane = TBondiAddressBook_Pane(self);
	ret = TBrowserWindow_WidgetInstanceID(TBrowserPane_BrowserWindow(pane), &instance_id);
	JSCUSTOM_ASSERT(ret == SLIM_E_OK);

	thread = JSCustom_NewJSThread(pane);
	if (thread == slim_nil) {
		return SLIM_E_NOMEM;
	}

	array_obj = JSCustom_ArrayObject_New(thread);
	if (array_obj == slim_nil) {
		JSCustom_DeleteJSThread(thread);
		return SLIM_E_NOMEM;
	}

	ret = slimBondiAddressBookStartEnumerateContactPeer(user_data, instance_id, in_result_data, &iter);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(thread, array_obj);
		JSCustom_DeleteJSThread(thread);
		return ret;
	}

	for (;;) {
		TBondiContactInfo_Initialize(&info);
		num = TBondiAddressBook_NotStandardPropertyKeys(self);
		if (num > 0) {
			info.fPropertyList = slim_memory_alloc(sizeof(TJSCustomMapItemInfo) * num);
			if (info.fPropertyList == slim_nil) {
				TBondiContactInfo_Finalize(&info);
				slimBondiAddressBookEndEnumerateContactPeer(user_data, instance_id, in_result_data, iter);
				JSCustom_JSObjectGCUnlock(thread, array_obj);
				JSCustom_DeleteJSThread(thread);
				return SLIM_E_NOMEM;
			}
			for (i = 0; i < num; i++) {
				TJSCustomMapItemInfo_Initialize(&info.fPropertyList[i]);
			}
		}
		info.fProperties = num;
		ret = slimBondiAddressBookNextContactPeer(user_data, instance_id, in_result_data, &iter, &info, &app_handle);
		if (ret == SLIM_E_NOTFOUND) {
			TBondiContactInfo_Finalize(&info);
			break;
		}
		if (ret != SLIM_E_OK) {
			TBondiContactInfo_Finalize(&info);
			slimBondiAddressBookEndEnumerateContactPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return ret;
		}

		custom_data.fAppHandle = app_handle;
		custom_data.fAddressBook = self;
		custom_data.fDeleteAppHandle = slim_false;
		custom_data.fType = TBondiAddressBook_Type(self);

		obj = JSCustomObject_New(thread, SLIM_BONDI_CONTACT_CONTACT, (slim_opaque)&custom_data);
		if (obj == slim_nil) {
			TBondiContactInfo_Finalize(&info);
			slimBondiAddressBookEndEnumerateContactPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return SLIM_E_NOMEM;
		}

		ret = TBondiContactInfo_ToJSObject(&info, self, user_data, instance_id, thread, &obj);
		TBondiContactInfo_Finalize(&info);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(thread, obj);
			slimBondiAddressBookEndEnumerateContactPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return ret;
		}

		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, obj);
		ret = JSCustom_ArrayObject_Append(array_obj, thread, &value, &index);
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(thread, obj);
		if (ret != SLIM_E_OK) {
			slimBondiAddressBookEndEnumerateContactPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return ret;
		}
	}
	slimBondiAddressBookEndEnumerateContactPeer(user_data, instance_id, in_result_data, iter);

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, array_obj);
	ret = JSCustom_InvokeCallback(thread, in_fobj, &value, 1);
	TJSCustomValue_Finalize(&value);

	JSCustom_JSObjectGCUnlock(thread, array_obj);

	if (ret != SLIM_E_OK) {
		JSCustom_DeleteJSThread(thread);
	}

	return ret;
}

static slim_int
TBondiAddressBook_NotifySuccess(TBondiAddressBook self, slim_opaque in_fobj, slim_int in_type, slim_opaque in_result_data)
{
	TBrowserPane *pane;
	slim_int result;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	pane = TBondiAddressBook_Pane(self);;
	JSCUSTOM_ASSERT(pane != slim_nil);

	switch (in_type) {
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_FINDCONTACTS:
		return TBondiAddressBook_FoundContact(self, in_fobj, in_result_data);
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_ADDCONTACT:
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_UPDATECONTACT:
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_DELETECONTACT:
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_DELETEALLCONTACT:
		JSCUSTOM_ASSERT(in_result_data == slim_nil);
		result = SLIM_E_OK;
		break;
	default:
		JSCUSTOM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	result = TBrowserPane_InvokeCallback(pane, in_fobj, slim_nil, 0);

	return result;
}

static slim_int
TBondiAddressBook_NotifyError(TBondiAddressBook self, slim_opaque in_fobj, slim_int in_type)
{
	TBrowserPane *pane;
	slim_char *message;
	slim_int result;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	pane = TBondiAddressBook_Pane(self);
	JSCUSTOM_ASSERT(pane != slim_nil);

	switch (in_type) {
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_ADDCONTACT:
		message = SLIM_T("Cannot add contact");
		break;
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_UPDATECONTACT:
		message = SLIM_T("Cannot update contact");
		break;
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_DELETECONTACT:
		message = SLIM_T("Cannot delete contact");
		break;
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_DELETEALLCONTACT:
		message = SLIM_T("Cannot delete contacts");
		break;
	case SLIM_BONDI_ADDRESSBOOK_ASYNC_TYPE_FINDCONTACTS:
		message = SLIM_T("Cannot find contact");
		break;
	default:
		JSCUSTOM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	result = TBrowserPane_InvokeErrorCallback(pane, in_fobj,
				SLIM_T("Error"), message, -1/* no code property */);

	return result;
}

static slim_int
Bondi_AddressBook_NotifyCallback(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_int in_notify_type,
					slim_opaque in_result_data, JSCustomNotifyAsyncResultData_DeleteProc in_proc)
{
	TBondiAddressBook book;
	slim_handle func_list;
	slim_opaque *func_obj;
	slim_int type, ret;

	book = (TBondiAddressBook)in_obj;
	func_list = TJSCustomAsyncInfo_FuncObjList(in_info);
	JSCUSTOM_ASSERT(func_list != slim_nil);
	type = TJSCustomAsyncInfo_AsyncMethodType(in_info);

	func_obj = (slim_opaque *)slim_handle_lock(func_list);

	if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_SUCCESS) {
		ret = TBondiAddressBook_NotifySuccess(book, func_obj[0], type, in_result_data);
	} else if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_ERROR) {
		ret = TBondiAddressBook_NotifyError(book, func_obj[1], type);
	} else {
		JSCUSTOM_ASSERT(slim_false);
		ret = SLIM_E_OK;
	}

	slim_handle_unlock(func_list);

	return ret;
}

static slim_int
Bondi_AddressBook_Cancel(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_opaque in_thread,
					 TJSCustomValue *out_result)
{
	/* Not do anything. */
	TJSCustomValue_SetBoolean(out_result, slim_true);

	return SLIM_E_OK;
}

static TBondiContactProperty *
Bondi_AddressBook_GetSupportedPropertyKeys(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_thread, slim_opaque in_app_handle,
						slim_int *out_num, slim_int *out_notstandard_num)
{
	TBondiContactProperty *conv_propertys;
	TJSCustomString *propertys;
	slim_char *str, *conv_str;
	slim_int num, ret, i, j, len, conv_len;
	slim_bool standard;

	ret = slimBondiAddressBookSupportedPropertyPeer(in_user_data, in_instance_id, in_app_handle, slim_nil, &num);
	if (ret != SLIM_E_OK || num <= 0) {
		return slim_nil;
	}

	propertys = slim_memory_alloc(sizeof(TJSCustomString) * num);
	if (propertys == slim_nil) {
		return slim_nil;
	}

	for (i = 0; i < num; i++) {
		TJSCustomString_Initialize(&propertys[i]);
	}

	ret = slimBondiAddressBookSupportedPropertyPeer(in_user_data, in_instance_id, in_app_handle, propertys, &num);
	if (ret != SLIM_E_OK || num <= 0) {
		goto error_0;
	}

	conv_propertys = slim_memory_alloc(sizeof(TBondiContactProperty) * num);
	if (conv_propertys == slim_nil) {
		goto error_0;
	}

	for (i = 0; i < num; i++) {
		conv_propertys[i].fIsStandard = slim_false;
		TJSCustomString_Initialize(&conv_propertys[i].fProperty);
	}

	j = 0;
	for (i = 0; i < num; i++) {
		str = TJSCustomString_String(&propertys[i]);
		len = slim_strlen(str);
		conv_str = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread,
							str, len, &conv_len);
		if (conv_str == slim_nil) {
			goto error_1;
		}
		TJSCustomString_SetAllocString(&conv_propertys[i].fProperty, conv_str);
		standard = Bondi_Contact_IsStandardAttribute(str);
		conv_propertys[i].fIsStandard = standard;
		if (standard) {
			j++;
		}
	}

	slim_memory_free(propertys);

	*out_num = num;
	*out_notstandard_num = num - j;

	return conv_propertys;

error_1:
	for (i = 0; i < num; i++) {
		TJSCustomString_Finalize(&conv_propertys[i].fProperty);
	}
	slim_memory_free(conv_propertys);
error_0:
	for (i = 0; i < num; i++) {
		TJSCustomString_Finalize(&propertys[i]);
	}
	slim_memory_free(propertys);
	return slim_nil;
}

static slim_int
Bondi_AddressBook_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiAddressBookData *custom_data;
	TBondiAddressBook book;
	iTBondiAddressBook *ibook;
	TBrowserPane *pane;
	slim_opaque app_handle, array_obj;
	slim_int ret, num, notstandard_num, i;
	slim_word index;
	TBondiContactProperty *properties;
	slim_pix pix;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_AddressBook_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	custom_data = (TBondiAddressBookData *)in_custom_data;

	book = (TBondiAddressBook)slim_handle_alloc(sizeof(iTBondiAddressBook));
	if (book == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	pane = JSCustom_GetBrowserPane(in_thread);

	ret = slimBondiAddressBookNewPeer(in_user_data, in_instance_id, TBrowserPane_BrowserWindow(pane),
						custom_data->fIdentifier, &app_handle);
	if (ret != SLIM_E_OK) {
		slim_handle_free((slim_handle)book);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_New", "Failed");
		return ret;
	}

	properties = Bondi_AddressBook_GetSupportedPropertyKeys(in_user_data, in_instance_id, in_thread,
									app_handle, &num, &notstandard_num);
	if (properties == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error_0;
	}

	array_obj = JSCustom_ArrayObject_New(in_thread);
	if (array_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error_1;
	}

	for (i = 0; i < num; i++) {
		ret = JSCustom_ArrayObject_Append(array_obj, in_thread, (TJSCustomValue *)&properties[i].fProperty, &index);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_New", "Failed");
			goto error_2;
		}
	}

	pix = JSCustom_AddMarkObject(in_thread, array_obj);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error_2;
	}
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);

	ibook = TBondiAddressBook_Locate(book);
	ibook->fJSObject = in_js_object;
	ibook->fAppHandle = app_handle;
	ibook->fUserData = in_user_data;
	ibook->fIdentifier = custom_data->fIdentifier;
	ibook->fPane = pane;
	ibook->fType = custom_data->fType;
	ibook->fNotStandardPropertyKeys = notstandard_num;
	ibook->fSupportedPropertyKeys = num;
	ibook->fSupportedPropertyKeyList = properties;
	ibook->fSupportedPropertyKeysPix = pix;
	ibook->fCustomManager = JSCustom_GetCustomManager(in_thread);
	TBondiAddressBook_Unlocate(book);

	*out_object = (slim_opaque)book;

	return SLIM_E_OK;
error_2:
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);
error_1:
	for (i = 0; i < num; i++) {
		TJSCustomString_Finalize(&properties[i].fProperty);
	}
	slim_memory_free(properties);
error_0:
	slimBondiAddressBookDeletePeer(in_user_data, app_handle);
	slim_handle_free((slim_handle)book);

	return ret;
}

static void
Bondi_AddressBook_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiAddressBook book;
	iTBondiAddressBook *ibook;
	slim_int i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_AddressBook_Delete", "Custom Object (%08X)", in_object);

	book = (TBondiAddressBook)in_object;

	ibook = TBondiAddressBook_Locate(book);

	if (ibook->fSupportedPropertyKeys != 0 && ibook->fSupportedPropertyKeyList != slim_nil) {
		for (i = 0; i < ibook->fSupportedPropertyKeys; i++) {
			TJSCustomString_Finalize(&ibook->fSupportedPropertyKeyList[i].fProperty);
		}
		slim_memory_free(ibook->fSupportedPropertyKeyList);
	}
	if (ibook->fSupportedPropertyKeysPix != slim_pix_nil) {
		TJSCustomManager_RemoveMarkItem(ibook->fCustomManager, ibook->fSupportedPropertyKeysPix);
	}

	slimBondiAddressBookDeletePeer(in_user_data, ibook->fAppHandle);

	TBondiAddressBook_Unlocate(book);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Bondi_AddressBook_createContact(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiAddressBook book;
	TBondiContactData custom_data;
	TBondiContactProperty *property_list;
	slim_opaque options, contact_obj, error_obj;
	slim_char *property;
	slim_int type, ret, keys, i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_AddressBook_createContact",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	book = (TBondiAddressBook)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		options = TJSCustomValue_Object(&in_argv[0]);
	} else if (type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED ||
			   type == SLIM_JSCUSTOMVALUE_TYPE_NULL ||
			   type == SLIM_JSCUSTOMVALUE_TYPE_DEFAULT) {
		options = slim_nil;
	} else {
		goto arg_error;
	}

	custom_data.fType = TBondiAddressBook_Type(book);
	custom_data.fAddressBook = book;
	custom_data.fAppHandle = slim_nil;
	custom_data.fDeleteAppHandle = slim_false;
	contact_obj = JSCustomObject_New(in_thread, SLIM_BONDI_CONTACT_CONTACT, (slim_opaque)&custom_data);
	if (contact_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_createContact", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	keys = TBondiAddressBook_SupportedPropertyKeys(book);
	property_list = TBondiAddressBook_SupportedPropertyKeyList(book);
	for (i = 0; i < keys; i++) {
		property = TJSCustomString_String(&property_list[i].fProperty);
		JSCUSTOM_ASSERT(property != slim_nil);
		ret = JSCustom_JSObject_PutCS_JSObject(contact_obj, in_thread, property, options, slim_false);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(in_thread, contact_obj);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_createContact", "Failed");
			return ret;
		}
	}

	TJSCustomValue_SetObject(out_result, contact_obj);
	JSCustom_JSObjectGCUnlock(in_thread, contact_obj);

	return SLIM_E_OK;
arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_createContact", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_AddressBook_Method(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
						 slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv,
						 TJSCustomValue *out_result, slim_int in_method)
{
	TBondiAddressBook book;
	TBondiContactInfo contact_info;
	slim_opaque obj_list[2], contact_obj, cancel_obj;
	TJSCustomValue value;
	TJSCustomAsyncParam param;
	TBondiContactObject contact;
	slim_opaque error_obj, book_app_handle, contact_app_handle;
	slim_int type, ret, index;
	slim_pix pix;

	book = (TBondiAddressBook)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj_list[0] = TJSCustomValue_Object(&in_argv[0]);
	} else if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL ||
			   type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED ||
			   type == SLIM_JSCUSTOMVALUE_TYPE_DEFAULT) {
		obj_list[0] = slim_nil;
	} else {
		goto arg_error;
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj_list[1] = TJSCustomValue_Object(&in_argv[1]);
	} else if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL ||
			   type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED ||
			   type == SLIM_JSCUSTOMVALUE_TYPE_DEFAULT) {
		obj_list[1] = slim_nil;
	} else {
		goto arg_error;
	}

	TBondiContactInfo_Initialize(&contact_info);

	contact = slim_nil;
	contact_obj = slim_nil;
	if (in_method != SLIM_BONDI_ADDRESSBOOK_METHOD_DELETEALLCONTACTS) {
		type = TJSCustomValue_Type(&in_argv[2]);
		if (in_method != SLIM_BONDI_ADDRESSBOOK_METHOD_FINDCONTACTS) {
			if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
				contact_obj = TJSCustomValue_Object(&in_argv[2]);
			} else {
				TBondiContactInfo_Finalize(&contact_info);
				goto arg_error;
			}
			JSCUSTOM_ASSERT(contact_obj != slim_nil);

			contact = (TBondiContactObject)TJSCustomObject_CustomObject(in_thread, contact_obj);
			if (contact == slim_nil ||
				TBondiAddressBook_Type(book) != TBondiContactObject_Type(contact)) {
				TBondiContactInfo_Finalize(&contact_info);
				goto arg_error;
			}
		} else {
			if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
				contact_obj = TJSCustomValue_Object(&in_argv[2]);
			} else if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL ||
					   type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED ||
					   type == SLIM_JSCUSTOMVALUE_TYPE_DEFAULT) {
				contact_obj = slim_nil;
			} else {
				TBondiContactInfo_Finalize(&contact_info);
				goto arg_error;
			}
		}

		if (contact_obj != slim_nil) {
			ret = TBondiContactInfo_SetAttribute(&contact_info, book, contact_obj, in_user_data, in_instance_id, in_thread);
			if (ret != SLIM_E_OK) {
				goto error_1;
			}
			if (TBondiAddressBook_Type(book) == SLIM_BONDI_CONTACT_ADDRESSBOOK_TYPE_SIM &&
				(contact_info.fFlag & SLIM_BONDI_CONTACT_MEMBER_FLAG_MASK_DEVICE) != 0) {
				TBondiContactInfo_Finalize(&contact_info);
				goto arg_error;
			}
		}
	}

	book_app_handle = TBondiAddressBook_AppHandle(book);

	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = in_method;
	param.fCustomObject = in_object;
	param.fCustomJSObject = TBondiAddressBook_JSObject(book);
	param.fAppHandle = book_app_handle;
	param.fFuncObjs = 2;
	param.fFuncObj = obj_list;
	param.fNotifyProc = Bondi_AddressBook_NotifyCallback;
	param.fPendingProc = Bondi_AddressBook_Cancel;

	pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
	if (pix == slim_pix_nil) {
		ret = SLIM_E_NOMEM;
		goto error_1;
	}

	cancel_obj = JSCustom_NewAsyncPendingObject(in_thread, (slim_opaque)index);
	if (cancel_obj == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error_2;
	}

	switch (in_method) {
	case SLIM_BONDI_ADDRESSBOOK_METHOD_ADDCONTACT:
		ret = slimBondiContactNewPeer(in_user_data, in_instance_id, JSCustom_GetBrowserWindow(in_thread),
						&contact_info, &contact_app_handle);
		if (ret != SLIM_E_OK) {
			goto error_3;
		}
		TBondiContactObject_SetDeleteAppHandle(contact, slim_true);
		TBondiContactObject_SetAppHandle(contact, contact_app_handle);

		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetInteger(&value, contact_info.fId);
		ret = JSCustom_JSObject_PutCS_CustomValue(contact_obj, in_thread, SLIM_BONDI_CONTACT_ATTRIBUTE_ID,
													&value, slim_true);
		TJSCustomValue_Finalize(&value);
		if (ret != SLIM_E_OK) {
			goto error_3;
		}

		ret = slimBondiAddressBookAddContactPeer(in_user_data, in_instance_id, book_app_handle,
								contact_app_handle, (slim_opaque)index);
		if (ret == SLIM_E_OK) {
			/* Don't call slimBondiContactDeletePeer */
			TBondiContactObject_SetDeleteAppHandle(contact, slim_false);
		}
		break;
	case SLIM_BONDI_ADDRESSBOOK_METHOD_UPDATECONTACT:
		contact_app_handle = TBondiContactObject_AppHandle(contact);
		if (contact_app_handle == slim_nil) {
			goto arg_error_1;
		}
		ret = slimBondiAddressBookUpdateContactPeer(in_user_data, in_instance_id, book_app_handle,
							contact_app_handle, &contact_info, (slim_opaque)index);
		break;
	case SLIM_BONDI_ADDRESSBOOK_METHOD_DELETECONTACT:
		contact_app_handle = TBondiContactObject_AppHandle(contact);
		if (contact_app_handle == slim_nil) {
			goto arg_error_1;
		}
		ret = slimBondiAddressBookDeleteContactPeer(in_user_data, in_instance_id, book_app_handle,
							contact_app_handle, (slim_opaque)index);
		break;
	case SLIM_BONDI_ADDRESSBOOK_METHOD_DELETEALLCONTACTS:
		ret = slimBondiAddressBookDeleteAllContactsPeer(in_user_data, in_instance_id, book_app_handle,
							(slim_opaque)index);
		break;
	case SLIM_BONDI_ADDRESSBOOK_METHOD_FINDCONTACTS:
		if (contact_obj != slim_nil) {
			ret = slimBondiAddressBookFindContactsPeer(in_user_data, in_instance_id, book_app_handle,
								&contact_info, (slim_opaque)index);
		} else {
			ret = slimBondiAddressBookFindContactsPeer(in_user_data, in_instance_id, book_app_handle,
								slim_nil, (slim_opaque)index);
		}
		break;
	default:
		JSCUSTOM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		break;
	}
	if (ret != SLIM_E_OK) {
		goto error_3;
	}

	TBondiContactInfo_Finalize(&contact_info);

	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
	TJSCustomValue_SetObject(out_result, cancel_obj);

	return SLIM_E_OK;

arg_error_1:
	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
	JSCustom_DeleteAsyncInfo(in_thread, pix);
	TBondiContactInfo_Finalize(&contact_info);
arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto error_0;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);
	return SLIM_E_OK;

error_3:
	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
error_2:
	JSCustom_DeleteAsyncInfo(in_thread, pix);
error_1:
	TBondiContactInfo_Finalize(&contact_info);
error_0:
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	{
		switch (in_method) {
		case SLIM_BONDI_ADDRESSBOOK_METHOD_ADDCONTACT:
			if (ret == SLIM_E_NOMEM) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_addContact", "Insufficient memory");
			} else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_addContact", "Failed");
			}
			break;
		case SLIM_BONDI_ADDRESSBOOK_METHOD_UPDATECONTACT:
			if (ret == SLIM_E_NOMEM) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_updateContact", "Insufficient memory");
			} else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_updateContact", "Failed");
			}
			break;
		case SLIM_BONDI_ADDRESSBOOK_METHOD_DELETECONTACT:
			if (ret == SLIM_E_NOMEM) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_deleteContact", "Insufficient memory");
			} else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_deleteContact", "Failed");
			}
			break;
		case SLIM_BONDI_ADDRESSBOOK_METHOD_DELETEALLCONTACTS:
			if (ret == SLIM_E_NOMEM) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_deleteAllContacts", "Insufficient memory");
			} else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_deleteAllContacts", "Failed");
			}
			break;
		case SLIM_BONDI_ADDRESSBOOK_METHOD_FINDCONTACTS:
			if (ret == SLIM_E_NOMEM) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_findContacts", "Insufficient memory");
			} else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_findContacts", "Failed");
			}
			break;
		default:
			JSCUSTOM_ASSERT(slim_false);
			break;
		}
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */
	return ret;
}

static slim_int
Bondi_AddressBook_addContact(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_AddressBook_addContact",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 3);

	return Bondi_AddressBook_Method(in_user_data, in_instance_id, in_object, in_thread, in_argc, 
							in_argv, out_result, SLIM_BONDI_ADDRESSBOOK_METHOD_ADDCONTACT);
}

static slim_int
Bondi_AddressBook_updateContact(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_AddressBook_updateContact",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 3);

	return Bondi_AddressBook_Method(in_user_data, in_instance_id, in_object, in_thread, in_argc, 
							in_argv, out_result, SLIM_BONDI_ADDRESSBOOK_METHOD_UPDATECONTACT);
}

static slim_int
Bondi_AddressBook_deleteContact(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_AddressBook_deleteContact",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 3);

	return Bondi_AddressBook_Method(in_user_data, in_instance_id, in_object, in_thread, in_argc, 
							in_argv, out_result, SLIM_BONDI_ADDRESSBOOK_METHOD_DELETECONTACT);
}

static slim_int
Bondi_AddressBook_deleteAllContacts(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_AddressBook_deleteAllContacts",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 2);

	return Bondi_AddressBook_Method(in_user_data, in_instance_id, in_object, in_thread, in_argc, 
							in_argv, out_result, SLIM_BONDI_ADDRESSBOOK_METHOD_DELETEALLCONTACTS);
}

static slim_int
Bondi_AddressBook_findContacts(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_AddressBook_findContacts",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 3);

	return Bondi_AddressBook_Method(in_user_data, in_instance_id, in_object, in_thread, in_argc, 
							in_argv, out_result, SLIM_BONDI_ADDRESSBOOK_METHOD_FINDCONTACTS);
}

static slim_bool
Bondi_AddressBook_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_ADDRESSBOOK_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_ADDRESSBOOK_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("createContact");
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Bondi_AddressBook_createContact;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_CONTACT_WRITE;

	method_list[1].fName = SLIM_T("addContact");
	method_list[1].fArgs = 3;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fInvokeProc = Bondi_AddressBook_addContact;
	method_list[1].fFeature = SLIM_BONDI_FEATURE_CONTACT_WRITE;

	method_list[2].fName = SLIM_T("updateContact");
	method_list[2].fArgs = 3;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fInvokeProc = Bondi_AddressBook_updateContact;
	method_list[2].fFeature = SLIM_BONDI_FEATURE_CONTACT_WRITE;

	method_list[3].fName = SLIM_T("deleteContact");
	method_list[3].fArgs = 3;
	method_list[3].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[3].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[3].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[3].fInvokeProc = Bondi_AddressBook_deleteContact;
	method_list[3].fFeature = SLIM_BONDI_FEATURE_CONTACT_WRITE;

	method_list[4].fName = SLIM_T("deleteAllContacts");
	method_list[4].fArgs = 2;
	method_list[4].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fInvokeProc = Bondi_AddressBook_deleteAllContacts;
	method_list[4].fFeature = SLIM_BONDI_FEATURE_CONTACT_WRITE;

	method_list[5].fName = SLIM_T("findContacts");
	method_list[5].fArgs = 3;
	method_list[5].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fInvokeProc = Bondi_AddressBook_findContacts;
	method_list[5].fFeature = SLIM_BONDI_FEATURE_CONTACT_READ;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = 1;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CONTACT_WRITE;

	method_list[1].fDeviceCaps = 1;
	method_list[1].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CONTACT_WRITE;

	method_list[2].fDeviceCaps = 1;
	method_list[2].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CONTACT_WRITE;

	method_list[3].fDeviceCaps = 1;
	method_list[3].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CONTACT_WRITE;

	method_list[4].fDeviceCaps = 1;
	method_list[4].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CONTACT_WRITE;

	method_list[5].fDeviceCaps = 1;
	method_list[5].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CONTACT_READ;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* no attribute */

	object_info.fName = SLIM_T("AddressBook");
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Bondi_AddressBook_New;
	object_info.fDeleteProc = Bondi_AddressBook_Delete;
	object_info.fMethods = SLIM_BONDI_ADDRESSBOOK_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_ADDRESSBOOK_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_CONTACT;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_CONTACT_ADDRESSBOOK, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_AddressBook_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_AddressBook_Register", "bondi.pim.contact.addressBook is registered");
	return slim_true;
}

struct iTBondiContactManager_ {
	slim_opaque fAppHandle;
	TJSCustomManager *fCustomManager;
	slim_pix fAddressBooksPix;
};
typedef struct iTBondiContactManager_ iTBondiContactManager;
typedef struct iTBondiContactManager_ **TBondiContactManager;

#define TBondiContactManager_Lock(self)		((iTBondiContactManager *)slim_handle_lock((slim_handle)(self)))
#define TBondiContactManager_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiContactManager_Locate(self)	((iTBondiContactManager *)slim_handle_locate((slim_handle)(self)))
#define TBondiContactManager_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiContactManager_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiContactManager, fAppHandle)))
#define TBondiContactManager_AddressBooksPix(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiContactManager, fAddressBooksPix)))

static slim_int
Bondi_ContactManager_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiContactManager manager;
	iTBondiContactManager *imanager;
	TBrowserWindow *window;
	slim_opaque app_handle;
	slim_int ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_ContactManager_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	manager = (TBondiContactManager)slim_handle_alloc(sizeof(iTBondiContactManager));
	if (manager == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	window = JSCustom_GetBrowserWindow(in_thread);

	ret = slimBondiContactManagerNewPeer(in_user_data, in_instance_id, window, &app_handle);
	if (ret != SLIM_E_OK) {
		slim_handle_free((slim_handle)manager);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_New", "Failed");
		return ret;
	}

	imanager = TBondiContactManager_Locate(manager);
	imanager->fAppHandle = app_handle;
	imanager->fCustomManager = JSCustom_GetCustomManager(in_thread);
	imanager->fAddressBooksPix = slim_pix_nil;
	TBondiContactManager_Unlocate(manager);

	*out_object = (slim_opaque)manager;

	return SLIM_E_OK;
}

static void
Bondi_ContactManager_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiContactManager manager;
	iTBondiContactManager *imanager;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_ContactManager_Delete", "Custom Object (%08X)", in_object);

	manager = (TBondiContactManager)in_object;
	imanager = TBondiContactManager_Locate(manager);
	slimBondiContactManagerDeletePeer(in_user_data, imanager->fAppHandle);
	if (imanager->fAddressBooksPix != slim_pix_nil) {
		TJSCustomManager_RemoveMarkItem(imanager->fCustomManager, imanager->fAddressBooksPix);
	}
	TBondiContactManager_Unlocate(manager);

	slim_handle_free((slim_handle)manager);
}

static slim_int
Bondi_ContactManager_getAddressBooks(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiContactManager manager;
	iTBondiContactManager *imanager;
	TBondiAddressBookData custom_data;
	slim_opaque address_books, *identifiers, obj;
	TJSCustomValue value;
	slim_pix pix;
	slim_int num, i, ret;
	slim_word index;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_ContactManager_getAddressBooks",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	identifiers = slim_nil;
	manager = (TBondiContactManager)in_object;
	pix = TBondiContactManager_AddressBooksPix(manager);
	if (pix != slim_pix_nil) {
		address_books = JSCustom_GetMarkObject(in_thread, pix);
		TJSCustomValue_SetObject(out_result, address_books);
		return SLIM_E_OK;
	}

	address_books = JSCustom_ArrayObject_New(in_thread);
	if (address_books == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_getAddressBooks", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	ret = slimBondiContactManagerGetAddressBooksPeer(in_user_data, in_instance_id,
						TBondiContactManager_AppHandle(manager), slim_nil, &num);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, address_books);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_getAddressBooks", "Failed");
		return ret;
	}
	if (num <= 0) {
		goto exit;
	}

	identifiers = slim_memory_alloc(sizeof(slim_opaque) * num);
	if (identifiers == slim_nil) {
		JSCustom_JSObjectGCUnlock(in_thread, address_books);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_getAddressBooks", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ret = slimBondiContactManagerGetAddressBooksPeer(in_user_data, in_instance_id,
							TBondiContactManager_AppHandle(manager), identifiers, &num);
	if (ret != SLIM_E_OK) {
		slim_memory_free(identifiers);
		JSCustom_JSObjectGCUnlock(in_thread, address_books);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_getAddressBooks", "Insufficient memory");
		return ret;
	}
	JSCUSTOM_ASSERT(num > 0);
	if (num <= 0) {
		goto exit;
	}

	for (i = 0; i < num; i++) {
		custom_data.fIdentifier = identifiers[i];
		if (i == 0) {
			custom_data.fType = SLIM_BONDI_CONTACT_ADDRESSBOOK_TYPE_DEVICE;
		} else if (i == 1) {
			custom_data.fType = SLIM_BONDI_CONTACT_ADDRESSBOOK_TYPE_SIM;
		} else {
			custom_data.fType = SLIM_BONDI_CONTACT_ADDRESSBOOK_TYPE_UNKNOWN;
		}
		obj = JSCustomObject_New(in_thread, SLIM_BONDI_CONTACT_ADDRESSBOOK, (slim_opaque)&custom_data);
		if (obj == slim_nil) {
			slim_memory_free(identifiers);
			JSCustom_JSObjectGCUnlock(in_thread, address_books);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_getAddressBooks", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, obj);
		ret = JSCustom_ArrayObject_Append(address_books, in_thread, &value, &index);
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(in_thread, obj);
		if (ret != SLIM_E_OK) {
			slim_memory_free(identifiers);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_getAddressBooks", "Failed");
			return ret;
		}
	}

exit:
	if (identifiers != slim_nil) {
		slim_memory_free(identifiers);
	}

	pix = JSCustom_AddMarkObject(in_thread, address_books);
	if (pix == slim_pix_nil) {
		JSCustom_JSObjectGCUnlock(in_thread, address_books);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_getAddressBooks", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	imanager = TBondiContactManager_Locate(manager);
	imanager->fAddressBooksPix = pix;
	TBondiContactManager_Unlocate(manager);

	TJSCustomValue_SetObject(out_result, address_books);
	JSCustom_JSObjectGCUnlock(in_thread, address_books);

	return SLIM_E_OK;
}

slim_bool
Bondi_ContactManager_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_ADDRESSBOOK_METHODS];
	slim_int result;
	slim_bool ok;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_ADDRESSBOOK_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getAddressBooks");
	method_list[0].fArgs = 0;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Bondi_ContactManager_getAddressBooks;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_CONTACT_READ;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = 1;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CONTACT_READ;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* no attribute */

	object_info.fName = SLIM_T("ContactManager");
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Bondi_ContactManager_New;
	object_info.fDeleteProc = Bondi_ContactManager_Delete;
	object_info.fMethods = SLIM_BONDI_CONTACT_MANAGER_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_CONTACT_MANAGER_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_CONTACT;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_CONTACT_MANAGER, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_Register", "Failed");
		return slim_false;
	}

	ok = Bondi_AddressBook_Register(in_manager, in_user_data);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_Register", "Failed");
		return slim_false;
	}

	ok = Bondi_Contact_Register(in_manager, in_user_data);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_ContactManager_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_ContactManager_Register", "bondi.pim.contact is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_BONDI_CONTACT */
