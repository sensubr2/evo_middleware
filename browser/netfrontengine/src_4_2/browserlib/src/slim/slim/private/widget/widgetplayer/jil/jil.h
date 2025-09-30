/*
	jil.h
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file   jil.h
 * @brief  Private APIs for JIL
 */

#ifndef SLIM_JIL_H_PRIVATE
#define SLIM_JIL_H_PRIVATE

#include <slim/widget/widgetplayer/jil/jil.h>

SLIM_BEGIN_C_LINKAGE

#ifdef SLIM_CONFIG_USE_JIL_SILVER

#define SLIM_JIL_EXCEPTION_OBJECT_NAME (SLIM_T("Exception"))
#define SLIM_JIL_EXCEPTION_OBJECT_NAME_LEN 9

#define SLIM_JIL_EXCEPTIONTYPES_INVALID_PARAMETER (SLIM_T("INVALID_PARAMETER"))
#define SLIM_JIL_EXCEPTIONTYPES_INVALID_PARAMETER_LEN (17)
#define SLIM_JIL_EXCEPTIONTYPES_INVALID_PARAMETER_MESSAGE (SLIM_T("parameter is invalid."))
#define SLIM_JIL_EXCEPTIONTYPES_SECURITY (SLIM_T("SECURITY"))
#define SLIM_JIL_EXCEPTIONTYPES_SECURITY_LEN (8)
#define SLIM_JIL_EXCEPTIONTYPES_UNKNOWN (SLIM_T("UNKNOWN"))
#define SLIM_JIL_EXCEPTIONTYPES_UNKNOWN_LEN (7)
#define SLIM_JIL_EXCEPTIONTYPES_UNSUPPORTED (SLIM_T("UNSUPPORTED"))
#define SLIM_JIL_EXCEPTIONTYPES_UNSUPPORTED_LEN (11)

slim_bool TJSJilWidgetObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_name,
								 slim_int in_flag, TJSGlueValue *out_value);

TJSObject JSJilWidgetObject_New(TJSThread in_thread, TJSObject in_context_object, slim_int in_state);

slim_char *TJSJilWidgetObject_Name(TJSClass *in_class, TJSObject self);

slim_bool TJSJilWidgetObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);

void WidgetJSJil_Initialize(TWidgetJSJilClass *in_class);

void WidgetJSJil_Finalize(TWidgetJSJilClass *in_class);

void WidgetJSJil_InitializeClassTables(TWidgetJSJilClass *in_class);
void WidgetJSJil_FinalizeClassTables(TWidgetJSJilClass *in_class);

void TJSJilObject_Exception(TJSThread in_thrd, TJSObject in_this, TJSObject in_function, TJSRegArray *in_arg);
slim_bool JSJilExceptionConstructor_Register(TJSThread in_thrd, TJSObject in_context_object, TJSObject in_obj);

slim_opaque JilJSErrorObject_New(slim_opaque in_thrd, slim_char *in_type, slim_char *in_message);

slim_bool Jil_RegisterBuiltinJSCustomProperties(TWidgetClass *in_class, slim_opaque in_user_data);

#ifdef SLIM_CONFIG_USE_JIL_DEVICE
slim_bool Jil_Device_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#ifdef SLIM_CONFIG_USE_JIL_FILE
slim_bool Jil_File_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
void TJilFileInfo_Initialize(TJilFileInfo *self);
void TJilFileInfo_Finalize(TJilFileInfo *self);
slim_int Jil_File_JilFileInfoToJSObject(TJilFileInfo *in_fileinfo, slim_opaque in_user_data,
					slim_opaque in_instance_id, slim_opaque in_thread, slim_opaque *out_js_obj);
#endif /* SLIM_CONFIG_USE_JIL_FILE */
#endif /* SLIM_CONFIG_USE_JIL_DEVICE */

#ifdef SLIM_CONFIG_USE_JIL_DEVICEINFO
slim_bool Jil_DeviceInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
void TJilDeviceInfo_Initialize(TJilDeviceInfo *self);
void TJilDeviceInfo_Finalize(TJilDeviceInfo *self);
#endif /* SLIM_CONFIG_USE_JIL_DEVICEINFO */

#ifdef SLIM_CONFIG_USE_JIL_ACCOUNTINFO
slim_bool Jil_AccountInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_ACCOUNTINFO */

#ifdef SLIM_CONFIG_USE_JIL_DATANETWORKINFO
slim_bool Jil_DataNetworkInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_DATANETWORKINFO */

#ifdef SLIM_CONFIG_USE_JIL_RADIOINFO
slim_bool Jil_RadioInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_RADIOINFO */

#ifdef SLIM_CONFIG_USE_JIL_DEVICESTATEINFO
slim_bool Jil_DeviceStateInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_DEVICESTATEINFO */

#ifdef SLIM_CONFIG_USE_JIL_ACCELEROMETERINFO
slim_bool Jil_AccelerometerInfo_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_ACCELEROMETERINFO */

#ifdef SLIM_CONFIG_USE_JIL_MULTIMEDIA
slim_bool Jil_Multimedia_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_MULTIMEDIA */

#ifdef SLIM_CONFIG_USE_JIL_AUDIOPLAYER
slim_bool Jil_AudioPlayer_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_AUDIOPLAYER */

#ifdef SLIM_CONFIG_USE_JIL_MESSAGING
/* Message object attribute */
#define SLIM_JIL_MESSAGE_ATTRIBUTE_MESSAGETYPE				SLIM_T("messageType")
/* Message object attribute value (messageType) */
#define SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_EMAILMESSAGE		SLIM_T("email")
#define SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_MMSMESSAGE			SLIM_T("mms")
#define SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_SMSMESSAGE			SLIM_T("sms")

slim_bool Jil_Messaging_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#define SLIM_JIL_MESSAGE_PROPERTY_PATH SLIM_T("Widget.Messaging.Message")

struct iTJilMessageObject_ {
	slim_pix fMessagePix;		/* Marker pix */
	TJSCustomManager *fManager;
	slim_opaque fJSObject;
};

typedef struct iTJilMessageObject_ iTJilMessageObject;
typedef struct iTJilMessageObject_ **TJilMessageObject;

#define TJilMessageObject_Lock(self)		((iTJilMessageObject *)slim_handle_lock((slim_handle)(self)))
#define TJilMessageObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TJilMessageObject_Locate(self)		((iTJilMessageObject *)slim_handle_locate((slim_handle)(self)))
#define TJilMessageObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))
#define TJilMessageObject_JSObject(self)	(slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJilMessageObject, fJSObject)))

slim_bool Jil_Message_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

void TJilMessageInfo_Initialize(TJilMessageInfo *self);
void TJilMessageInfo_Finalize(TJilMessageInfo *self);

slim_pix Jil_Message_AddMarkObject(slim_opaque in_thread, slim_opaque in_obj);
void Jil_Message_RemoveMarkObject(slim_opaque in_thread, slim_opaque in_obj);
slim_int Jil_Message_JSObjectToJilMessageInfo(slim_opaque in_js_obj, slim_opaque in_user_data,
			slim_opaque in_instance_id, slim_opaque in_thread, TJilMessageInfo *out_messageinfo);
slim_int Jil_Message_JilPeerMessageInfoToJSObject(TJilMessageInfo *in_messageinfo, slim_opaque in_user_data, slim_opaque in_instance_id,
			slim_opaque in_thread, slim_opaque *out_js_obj);
#endif /* SLIM_CONFIG_USE_JIL_MESSAGING */

#ifdef SLIM_CONFIG_USE_JIL_PIM

struct TJilPIMObjectAttribute_ {
	slim_bool fIsStandard;
	TJSCustomString fAttributeName;
};
typedef struct TJilPIMObjectAttribute_ TJilPIMObjectAttribute;

void TJilPIMObjectAttribute_Initialize(TJilPIMObjectAttribute *self);
void TJilPIMObjectAttribute_Finalize(TJilPIMObjectAttribute *self);
slim_int TJilPIMObjectAttribute_SetAttributeName(TJilPIMObjectAttribute *self, slim_char *in_name);
void TJilPIMObjectAttribute_SetStandard(TJilPIMObjectAttribute *self);
slim_char *TJilPIMObjectAttribute_GetAttributeName(TJilPIMObjectAttribute *self);
slim_bool TJilPIMObjectAttribute_IsStandard(TJilPIMObjectAttribute *self);

struct iTJilPIMObject_ {
	slim_opaque fJSObject;
	slim_opaque fUserData;
	slim_opaque fInstanceId;
	TJSCustomManager *fCustomManager;
#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
	slim_opaque fAddressBookAvailableAttrObject;
	slim_pix fAddressBookAvailableAttrPix;
	slim_int fAddressBookAvailableAttrNum;
	slim_int fAddressBookAvailableAttrExtraNum;
	TJilPIMObjectAttribute *fAddressBookAvailableAttrList;
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */
};
typedef struct iTJilPIMObject_ iTJilPIMObject;
typedef struct iTJilPIMObject_ **TJilPIMObject;

#define TJilPIMObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJilPIMObject, fJSObject)))
#define TJilPIMObject_InstanceId(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJilPIMObject, fInstanceId)))
#define TJilPIMObject_UserData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJilPIMObject, fUserData)))
#define TJilPIMObject_CustomManager(self) ((TBrowser *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTJilPIMObject, fCustomManager)))
#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
#define TJilPIMObject_AddressBookAvailableAttrObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJilPIMObject, fAddressBookAvailableAttrObject)))
#define TJilPIMObject_AddressBookAvailableAttrNum(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJilPIMObject, fAddressBookAvailableAttrNum)))
#define TJilPIMObject_AddressBookAvailableAttrExtraNum(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJilPIMObject, fAddressBookAvailableAttrExtraNum)))
#define TJilPIMObject_AddressBookAvailableAttrList(self) ((TJilPIMObjectAttribute *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTJilPIMObject, fAddressBookAvailableAttrList)))
#define TJilPIMObject_AddressBookAvailableAttrPix(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTJilPIMObject, fAddressBookAvailableAttrPix)))
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */

slim_bool Jil_PIM_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM

#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_ADDRESS SLIM_T("address")
#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_ID SLIM_T("addressBookItemId")
#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_COMPANY SLIM_T("company")
#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_EMAIL SLIM_T("eMail")
#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_FULLNAME SLIM_T("fullName")
#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_HOMEPHONE SLIM_T("homePhone")
#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_MOBILEPHONE SLIM_T("mobilePhone")
#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_TITLE SLIM_T("title")
#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_WORKPHONE SLIM_T("workPhone")

SLIM_PRIVATE SLIM_ROM slim_char *cSlimJILAddressBookItemAttributes[] = {
	SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_ADDRESS,
	SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_ID,
	SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_COMPANY,
	SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_EMAIL,
	SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_FULLNAME,
	SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_HOMEPHONE,
	SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_MOBILEPHONE,
	SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_TITLE,
	SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_WORKPHONE
};

#define SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_MEMBERS (SLIM_ARRAYSIZE(cSlimJILAddressBookItemAttributes))

slim_bool Jil_AddressbookItem_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
slim_int Jil_AddressBookItem_JSObjectToJilAddressBookItemInfo(slim_opaque in_js_obj,
				slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_thread, TJilPIMObject in_pim,
				TJilAddressBookItemInfo *inout_info);
slim_int Jil_AddressBookItem_JilAddressBookItemInfoToJSObject(TJilAddressBookItemInfo *in_info,
				slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_thread,  TJilPIMObject in_pim,
				slim_opaque *out_js_obj);
slim_int Jil_AddressBookItem_ExtraAttrAlloc(TJilPIMObject in_pim, TJilAddressBookItemInfo *out_info);
slim_bool Jil_AddressBookItem_IsAddressBookItemObject(slim_opaque in_thread, slim_opaque in_js_object);

#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */
#endif /* SLIM_CONFIG_USE_JIL_PIM */

#ifdef SLIM_CONFIG_USE_JIL_CAMERA
slim_bool Jil_Camera_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_CAMERA */

#endif /* SLIM_CONFIG_USE_JIL_SILVER */

SLIM_END_C_LINKAGE

#endif /* SLIM_JIL_H_PRIVATE */
