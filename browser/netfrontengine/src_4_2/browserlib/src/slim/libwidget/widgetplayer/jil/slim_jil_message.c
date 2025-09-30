/*
	slim_jil_message.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_MESSAGING
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_MESSAGE_METHODS 4
#define SLIM_JIL_MESSAGE_ATTRIBUTES 0

#define SLIM_JIL_MESSAGE_NAME SLIM_T("JILMessage")

#define SLIM_JIL_MESSAGE_ADDRESS_TYPE_DESTINATION SLIM_T("destination")
#define SLIM_JIL_MESSAGE_ADDRESS_TYPE_BCC SLIM_T("bcc")
#define SLIM_JIL_MESSAGE_ADDRESS_TYPE_CC SLIM_T("cc")

#define SLIM_JIL_ATTACHMENT_PROPERTY_PATH SLIM_T("Widget.Messaging.Attachment")
#define SLIM_JIL_ATTACHMENT_NAME SLIM_T("JILAttachment")

/* Message Info */
/* name */
#define SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS SLIM_T("attachments")
#define SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS SLIM_T("bccAddress")
#define SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS SLIM_T("ccAddress")
#define SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS SLIM_T("destinationAddress")

#define SLIM_JIL_MESSAGE_ATTRIBUTE_MESSAGEID SLIM_T("messageId")
#define SLIM_JIL_MESSAGE_ATTRIBUTE_SOURCEADDRESS SLIM_T("sourceAddress")
#define SLIM_JIL_MESSAGE_ATTRIBUTE_TIME SLIM_T("time")

#define SLIM_JIL_FEATURE_MESSAGE SLIM_T("http://jil.org/jil/api/1.1/message")
#define SLIM_JIL_FEATURE_MESSAGE_ADDADDRESS SLIM_T("http://jil.org/jil/api/1.1/message.addAddress")
#define SLIM_JIL_FEATURE_MESSAGE_ADDATTACHMENT SLIM_T("http://jil.org/jil/api/1.1/message.addAttachment")
#define SLIM_JIL_FEATURE_MESSAGE_DELETEADDRESS SLIM_T("http://jil.org/jil/api/1.1/message.deleteAddress")
#define SLIM_JIL_FEATURE_MESSAGE_DELETEATTACHMENT SLIM_T("http://jil.org/jil/api/1.1/message.deleteAttachment")

/* Message (exclude messagetype and array object) */
#define SLIM_JSCUSTOM_USER_OBJECT_JIL_MESSAGEINFO_MEMBERS SLIM_ARRAYSIZE(cSlimUserObjectProperty_JilMessageInfo)
SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_JilMessageInfo[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_MESSAGE_ATTRIBUTE_MESSAGEID, 9,
		SLIM_OFFSETOF(TJilMessageInfo, fMessageId), SLIM_JIL_MESSAGEINFO_FLAG_MESSAGEID, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_JIL_MESSAGE_ATTRIBUTE_SOURCEADDRESS, 13,
		SLIM_OFFSETOF(TJilMessageInfo, fSourceAddress), SLIM_JIL_MESSAGEINFO_FLAG_SOURCEADDRESS, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_TIME, SLIM_JIL_MESSAGE_ATTRIBUTE_TIME, 4,
		SLIM_OFFSETOF(TJilMessageInfo, fTime), SLIM_JIL_MESSAGEINFO_FLAG_TIME, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("body"), 4,
		SLIM_OFFSETOF(TJilMessageInfo, fBody), SLIM_JIL_MESSAGEINFO_FLAG_BODY, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("callbackNumber"), 14,
		SLIM_OFFSETOF(TJilMessageInfo, fCallbackNumber), SLIM_JIL_MESSAGEINFO_FLAG_CALLBACKNUMBER, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("subject"), 7,
		SLIM_OFFSETOF(TJilMessageInfo, fSubject), SLIM_JIL_MESSAGEINFO_FLAG_SUBJECT, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN, SLIM_T("isRead"), 6,
		SLIM_OFFSETOF(TJilMessageInfo, fIsRead), SLIM_JIL_MESSAGEINFO_FLAG_ISREAD, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN, SLIM_T("messagePriority"), 15,
		SLIM_OFFSETOF(TJilMessageInfo, fMessagePriority), SLIM_JIL_MESSAGEINFO_FLAG_MESSAGEPRIORITY, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_T("validityPeriodHours"), 19,
		SLIM_OFFSETOF(TJilMessageInfo, fValidityPeriodHours), SLIM_JIL_MESSAGEINFO_FLAG_VALIDITYPERIODHOURS, slim_false}
};

/* Attachment */
#define SLIM_JSCUSTOM_USER_OBJECT_JIL_ATTACHMENTINFO_MEMBERS SLIM_ARRAYSIZE(cSlimUserObjectProperty_JilAttachmentInfo)
SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_JilAttachmentInfo[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("fileName"), 8,
		SLIM_OFFSETOF(TJilAttachmentInfo, fFileName), SLIM_JIL_ATTACHMENTINFO_FLAG_FILENAME, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_T("MIMEType"), 8,
		SLIM_OFFSETOF(TJilAttachmentInfo, fMIMEType), SLIM_JIL_ATTACHMENTINFO_FLAG_MIMETYPE, slim_true},
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_T("size"), 4,
		SLIM_OFFSETOF(TJilAttachmentInfo, fSize), SLIM_JIL_ATTACHMENTINFO_FLAG_SIZE, slim_true}
};


slim_pix
Jil_Message_AddMarkObject(slim_opaque in_thread, slim_opaque in_obj)
{
	slim_pix pix;
	TJilMessageObject message;
	iTJilMessageObject *imessage;

	message = (TJilMessageObject)in_obj;
	SLIM_ASSERT(slim_nil != message);

	/* Add Mark */
	pix = JSCustom_AddMarkObject(in_thread, TJilMessageObject_JSObject(message));
	imessage = TJilMessageObject_Lock(message);
	imessage->fMessagePix = pix;
	TJilMessageObject_Unlock(message);

	return pix;
}

void
Jil_Message_RemoveMarkObject(slim_opaque in_thread, slim_opaque in_obj)
{
	slim_pix pix;
	TJilMessageObject message;
	iTJilMessageObject *imessage;

	message = (TJilMessageObject)in_obj;
	SLIM_ASSERT(slim_nil != message);

	imessage = TJilMessageObject_Lock(message);
	pix = imessage->fMessagePix;
	imessage->fMessagePix = slim_pix_nil;
	TJilMessageObject_Unlock(message);

	/* Remove Mark */
	JSCustom_RemoveMarkObject(in_thread, pix);

	return;
}

void
TJilMessageInfo_Initialize(TJilMessageInfo *self)
{
	self->fFlag = 0;
	TJSCustomString_Initialize(&self->fMessageId);
	TJSCustomString_Initialize(&self->fSourceAddress);
	slim_memset(&self->fTime, 0x00, sizeof(slim_time));
	self->fMessageType = -1;
	self->fAttachmentNum = 0;
	self->fAttachments = slim_nil;
	self->fBccAddressNum = 0;
	self->fBccAddress = slim_nil;
	self->fCcAddressNum = 0;
	self->fCcAddress = slim_nil;
	self->fDestinationAddressNum = 0;
	self->fDestinationAddress = slim_nil;
	TJSCustomString_Initialize(&self->fBody);
	TJSCustomString_Initialize(&self->fCallbackNumber);
	TJSCustomString_Initialize(&self->fSubject);
	self->fIsRead = slim_false;
	self->fMessagePriority = slim_false;
	self->fValidityPeriodHours = -1;
}

void
TJilMessageInfo_Finalize(TJilMessageInfo *self)
{
	slim_int i;

	self->fFlag = 0;
	TJSCustomString_Finalize(&self->fMessageId);
	TJSCustomString_Finalize(&self->fSourceAddress);
	slim_memset(&self->fTime, 0x00, sizeof(slim_time));
	self->fMessageType = -1;
	if(slim_nil != self->fAttachments) {
		for (i = 0; i < self->fAttachmentNum; i++) {
			self->fAttachments[i].fFlag = 0;
			TJSCustomString_Finalize(&self->fAttachments[i].fFileName);
			TJSCustomString_Finalize(&self->fAttachments[i].fMIMEType);
			self->fAttachments[i].fSize = 0;
		}
		slim_memory_free(self->fAttachments);
		self->fAttachments = slim_nil;
	}
	self->fAttachmentNum = 0;
	if(slim_nil != self->fBccAddress) {
		for (i = 0; i < self->fBccAddressNum; i++) {
		TJSCustomString_Finalize(&self->fBccAddress[i]);
	}
		slim_memory_free(self->fBccAddress);
		self->fBccAddress = slim_nil;
	}
	self->fBccAddressNum = 0;
	if(slim_nil != self->fCcAddress) {
		for (i = 0; i < self->fCcAddressNum; i++) {
			TJSCustomString_Finalize(&self->fCcAddress[i]);
		}
		slim_memory_free(self->fCcAddress);
		self->fCcAddress = slim_nil;
	}
	self->fCcAddressNum = 0;
	if(slim_nil != self->fDestinationAddress) {
		for (i = 0; i < self->fDestinationAddressNum; i++) {
			TJSCustomString_Finalize(&self->fDestinationAddress[i]);
		}
		slim_memory_free(self->fDestinationAddress);
		self->fDestinationAddress = slim_nil;
	}
	self->fDestinationAddressNum = 0;
	TJSCustomString_Finalize(&self->fBody);
	TJSCustomString_Finalize(&self->fCallbackNumber);
	TJSCustomString_Finalize(&self->fSubject);
	self->fIsRead = slim_false;
	self->fMessagePriority = slim_false;
	self->fValidityPeriodHours = -1;
}

static void
TJilAttachmentInfo_Initialize(TJilAttachmentInfo *self)
{
	self->fFlag = 0;
	TJSCustomString_Initialize(&self->fFileName);
	TJSCustomString_Initialize(&self->fMIMEType);
	self->fSize = -1;
}

static void
TJilAttachmentInfo_Finalize(TJilAttachmentInfo *self)
{
	self->fFlag = 0;
	TJSCustomString_Finalize(&self->fFileName);
	TJSCustomString_Finalize(&self->fMIMEType);
	self->fSize = -1;
}

static slim_int
Jil_Message_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_int ret;
	slim_handle obj;
	slim_opaque array_obj;
	iTJilMessageObject *iobj;
	TJSCustomValue custom_value;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Message_New", "InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	/* messageId */
	TJSCustomValue_Initialize(&custom_value);
	TJSCustomValue_SetUndefined(&custom_value);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_MESSAGEID, &custom_value, slim_true);
	if(SLIM_E_OK != ret) {
		TJSCustomValue_Finalize(&custom_value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_New", "failed (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_MESSAGEID);
		return ret;
	}
	TJSCustomValue_Finalize(&custom_value);

	/* sourceAddress */
	TJSCustomValue_Initialize(&custom_value);
	TJSCustomValue_SetUndefined(&custom_value);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_SOURCEADDRESS, &custom_value, slim_true);
	if(SLIM_E_OK != ret) {
		TJSCustomValue_Finalize(&custom_value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_New", "failed (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_SOURCEADDRESS);
		return ret;
	}
	TJSCustomValue_Finalize(&custom_value);

	/* time */
	TJSCustomValue_Initialize(&custom_value);
	TJSCustomValue_SetUndefined(&custom_value);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_TIME, &custom_value, slim_true);
	if(SLIM_E_OK != ret) {
		TJSCustomValue_Finalize(&custom_value);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_New", "failed (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_TIME);
		return ret;
	}
	TJSCustomValue_Finalize(&custom_value);

	/* Attachments ArrayObject */
	array_obj = JSCustom_ArrayObject_New(in_thread);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_New", "Insufficient memory [%s] 1", SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS);
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_Initialize(&custom_value);
	TJSCustomValue_SetObject(&custom_value, array_obj);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS, &custom_value, slim_false);
	TJSCustomValue_Finalize(&custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_New", "Insufficient memory [%s] 2", SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS);
		JSCustom_JSObjectGCUnlock(in_thread, array_obj);
		return SLIM_E_NOMEM;
	}
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);

	/* bccAddress ArrayObject */
	array_obj = JSCustom_ArrayObject_New(in_thread);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_New", "Insufficient memory [%s] 1", SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS);
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_Initialize(&custom_value);
	TJSCustomValue_SetObject(&custom_value, array_obj);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS, &custom_value, slim_false);
	TJSCustomValue_Finalize(&custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_New", "Insufficient memory [%s] 2", SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS);
		JSCustom_JSObjectGCUnlock(in_thread, array_obj);
		return SLIM_E_NOMEM;
	}
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);

	/* ccAddress ArrayObject */
	array_obj = JSCustom_ArrayObject_New(in_thread);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_New", "Insufficient memory [%s] 1", SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS);
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_Initialize(&custom_value);
	TJSCustomValue_SetObject(&custom_value, array_obj);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS, &custom_value, slim_false);
	TJSCustomValue_Finalize(&custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_New", "Insufficient memory [%s] 2", SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS);
		JSCustom_JSObjectGCUnlock(in_thread, array_obj);
		return SLIM_E_NOMEM;
	}
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);

	/* destinationAddress ArrayObject */
	array_obj = JSCustom_ArrayObject_New(in_thread);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_New", "Insufficient memory [%s] 1", SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS);
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_Initialize(&custom_value);
	TJSCustomValue_SetObject(&custom_value, array_obj);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS, &custom_value, slim_false);
	TJSCustomValue_Finalize(&custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_New", "Insufficient memory [%s] 2", SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS);
		JSCustom_JSObjectGCUnlock(in_thread, array_obj);
		return SLIM_E_NOMEM;
	}
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);

	obj = slim_handle_alloc(sizeof(iTJilMessageObject));
	if (slim_nil == obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Message_New", "Insufficient memory (iTJilMessageObject)");
		*out_object = slim_nil;
		return SLIM_E_NOMEM;
	}

	iobj = TJilMessageObject_Locate(obj);
	iobj->fManager = WidgetJS_CustomManager((TJSThread)in_thread);
	iobj->fMessagePix = slim_pix_nil;
	iobj->fJSObject = in_js_object;
	TJilMessageObject_Unlocate(obj);

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
}

static void
Jil_Message_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	iTJilMessageObject *iobj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_Message_Delete", "Custom Object (%08X)", in_object);

	iobj = TJilMessageObject_Lock(in_object);
	if (slim_pix_nil != iobj->fMessagePix) {
		TJSCustomManager_RemoveMarkItem(iobj->fManager, iobj->fMessagePix);
	}
	TJilMessageObject_Unlock(in_object);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Jil_Message_addAddress(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int ret, type;
	slim_word array_index;
	slim_opaque js_object, array_obj;
	slim_char *address_type, *address;
	TJSCustomValue custom_value;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Message_addAddress", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);
	TJSCustomValue_SetUndefined(out_result);
	SLIM_ASSERT(2 ==in_argc);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (SLIM_JSCUSTOMVALUE_TYPE_STRING != type) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_addAddress","in_argv[0] must be STRING");
		return SLIM_E_OK;
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (SLIM_JSCUSTOMVALUE_TYPE_STRING != type) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_addAddress","in_argv[1] must be STRING");
		return SLIM_E_OK;
	}

	address_type = TJSCustomValue_String(&in_argv[0]);
	address = TJSCustomValue_String(&in_argv[1]);
	if (0 == slim_strcmp(address_type, SLIM_JIL_MESSAGE_ADDRESS_TYPE_DESTINATION)) {
		address_type = SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS;
	} else if (0 == slim_strcmp(address_type, SLIM_JIL_MESSAGE_ADDRESS_TYPE_BCC)) {
		address_type = SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS;
	} else if (0 == slim_strcmp(address_type, SLIM_JIL_MESSAGE_ADDRESS_TYPE_CC)) {
		address_type = SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS;
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_addAddress","in_argv[0] must be \"destination\"or\"cc\"or\"bcc\" ");
		return SLIM_E_OK;
	}

	/* Get xxxAddress Array Object */
	js_object = TJilMessageObject_JSObject(in_object);
	TJSCustomValue_Initialize(&custom_value);
	ret = JSCustom_JSObject_Get(js_object, in_thread, address_type, &custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_addAddress", "failed : get xxxAddress property (%d)", ret);
		TJSCustomValue_Finalize(&custom_value);
		return ret;
	}
	/* Check instance of object */
	array_obj = JSCustom_GetArrayObject(in_thread, &custom_value);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_addAddress", "failed : xxxAddress property is not array object");
		TJSCustomValue_Finalize(&custom_value);
		return SLIM_E_OK;
	}
	TJSCustomValue_Finalize(&custom_value);
	/* Append xxxAddress */
	TJSCustomValue_Initialize(&custom_value);
	TJSCustomValue_SetConstString(&custom_value, address);
	/* Append */
	ret = JSCustom_ArrayObject_Append(array_obj, in_thread, &custom_value, &array_index);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_addAddress","NG : append xxxAddress(%d)", ret);
		TJSCustomValue_Finalize(&custom_value);
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_Finalize(&custom_value);

	return SLIM_E_OK;
}


static slim_int
Jil_Message_AttachmentInfoToJSObject(TJilAttachmentInfo *in_info, slim_opaque in_user_data, slim_opaque in_instance_id,
					slim_opaque in_thread, slim_opaque *out_obj)
{
	slim_int ret, i;

	/* Set AttachmentObject from TJilAttachmentInfo */
	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_ATTACHMENTINFO_MEMBERS; i++) {
		ret = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase *)in_info, in_user_data, in_instance_id, in_thread,
								(TJSCustom_UserObjectProperty *)&cSlimUserObjectProperty_JilAttachmentInfo[i], out_obj);
		if (SLIM_E_OK != ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_AttachmentInfoToJSObject","NG : set attachment info to AttachmentObject(%d)", ret);
			return ret;
		}
	}

	return SLIM_E_OK;
}

static slim_int
Jil_Message_addAttachment(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int ret, type, len;
	slim_word array_index;
	slim_char *str;
	slim_char *file_full_name;
	slim_opaque js_object, array_obj, attachmet_obj;
	TJSCustomValue custom_value;
	TJilAttachmentInfo attachment_info;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Message_addAttachment", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);
	TJSCustomValue_SetUndefined(out_result);
	SLIM_ASSERT(1 ==in_argc);

	/* get file full name */
	file_full_name = slim_nil;
	type = TJSCustomValue_Type(&in_argv[0]);
	if (SLIM_JSCUSTOMVALUE_TYPE_STRING == type) {
		str = TJSCustomValue_String(&in_argv[0]);
		file_full_name = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread, str, slim_strlen(str), &len);
		if (slim_nil == file_full_name) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Message_addAttachment", "Insufficient memory 1");
			return SLIM_E_NOMEM;
		}
	} else if ((SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED == type) || (SLIM_JSCUSTOMVALUE_TYPE_NULL == type)) {
		file_full_name = slim_nil;
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_addAttachment","in_argv[0] must be STRING");
		return SLIM_E_OK;
	}

	attachmet_obj = slim_nil;
	/* initialize AttachmentInfo */
	TJilAttachmentInfo_Initialize(&attachment_info);
	/* Get Attachment Array Object */
	js_object = TJilMessageObject_JSObject(in_object);
	TJSCustomValue_Initialize(&custom_value);
	ret = JSCustom_JSObject_Get(js_object, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS, &custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_addAttachment", "failed : get attachments property (%d)", ret);
		TJSCustomValue_Finalize(&custom_value);
		goto error;
	}
	/* Check instance of object */
	array_obj = JSCustom_GetArrayObject(in_thread, &custom_value);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_addAttachment", "failed : Attachments property is not array object");
		TJSCustomValue_Finalize(&custom_value);
		ret = SLIM_E_OK;
		goto error;
	}
	TJSCustomValue_Finalize(&custom_value);

	/* Call peer */
	ret = slimJilMessageObjectGetAttachmentInfoPeer(in_user_data, in_instance_id, file_full_name, &attachment_info);
	switch (ret) {
	case SLIM_E_OK:
		break;
	case SLIM_PEER_E_DENY:
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN1("Jil_Message_addAttachment","NG:get attachment (%d)", ret);
		ret = SLIM_E_OK;
		/* Not error */
		goto error;
	case SLIM_E_INVAL:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_addAttachment","NG:get attachment (%d)", ret);
		ret = SLIM_E_OK;
		/* Not error */
		goto error;
	default:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_addAttachment","NG:get attachment (%d)", ret);
		goto error;
	}

	if (slim_nil != file_full_name) {
		slim_memory_free(file_full_name);
		file_full_name = slim_nil;
	}

	/* Create AttachmentObject */
	attachmet_obj = JSCustom_NewJSObject(in_thread);
	if (slim_nil == attachmet_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Message_addAttachment", "Insufficient memory (AttachmetObj)");
		ret = SLIM_E_NOMEM;
		goto error;
	}
	/* Get Attachment Object */
	ret = Jil_Message_AttachmentInfoToJSObject(&attachment_info, in_user_data, in_instance_id, in_thread, &attachmet_obj);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_addAttachment","NG : AttachmentInfo to JSObject(%d)", ret);
		goto error;
	}
	TJSCustomValue_Initialize(&custom_value);
	TJSCustomValue_SetObject(&custom_value, attachmet_obj);
	/* Append attachment obj */
	ret = JSCustom_ArrayObject_Append(array_obj, in_thread, &custom_value, &array_index);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_addAttachment","NG : append attachment(%d)", ret);
		TJSCustomValue_Finalize(&custom_value);
		goto error;
	}
	TJSCustomValue_Finalize(&custom_value);
	JSCustom_JSObjectGCUnlock(in_thread, attachmet_obj);
	TJilAttachmentInfo_Finalize(&attachment_info);

	return SLIM_E_OK;

error:
	if (slim_nil != file_full_name) {
		slim_memory_free(file_full_name);
	}
	if (slim_nil != attachmet_obj) {
		JSCustom_JSObjectGCUnlock(in_thread, attachmet_obj);
	}
	TJilAttachmentInfo_Finalize(&attachment_info);
	return ret;
}

static slim_int
Jil_Message_deleteAddress(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int ret, type;
	slim_word array_len, i;
	slim_bool match;
	slim_opaque js_object, array_obj;
	slim_char *address_type, *address, *str_t;
	TJSCustomValue custom_value;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Message_deleteAddress", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);
	TJSCustomValue_SetUndefined(out_result);
	SLIM_ASSERT(2 ==in_argc);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (SLIM_JSCUSTOMVALUE_TYPE_STRING != type) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_deleteAddress","in_argv[0] must be STRING");
		return SLIM_E_OK;
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (SLIM_JSCUSTOMVALUE_TYPE_STRING != type) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_deleteAddress","in_argv[1] must be STRING");
		return SLIM_E_OK;
	}

	address_type = TJSCustomValue_String(&in_argv[0]);
	address = TJSCustomValue_String(&in_argv[1]);
	if (0 == slim_strcmp(address_type, SLIM_JIL_MESSAGE_ADDRESS_TYPE_DESTINATION)) {
		address_type = SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS;
	} else if (0 == slim_strcmp(address_type, SLIM_JIL_MESSAGE_ADDRESS_TYPE_BCC)) {
		address_type = SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS;
	} else if (0 == slim_strcmp(address_type, SLIM_JIL_MESSAGE_ADDRESS_TYPE_CC)) {
		address_type = SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS;
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_deleteAddress","in_argv[0] must be \"destination\"or\"cc\"or\"bcc\" ");
		return SLIM_E_OK;
	}

	js_object = TJilMessageObject_JSObject(in_object);
	TJSCustomValue_Initialize(&custom_value);
	ret = JSCustom_JSObject_Get(js_object, in_thread, address_type, &custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_deleteAddress", "failed : get xxxAddress property [xxx=%d] (%d)", type, ret);
		TJSCustomValue_Finalize(&custom_value);
		return ret;
	}
	/* Check instance of object */
	array_obj = JSCustom_GetArrayObject(in_thread, &custom_value);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_deleteAddress", "failed : xxxAddress property is not array object");
		TJSCustomValue_Finalize(&custom_value);
		return SLIM_E_OK;
	}
	TJSCustomValue_Finalize(&custom_value);
	/* Remove xxxAddress */
	array_len = JSCustom_ArrayObject_GetLength(array_obj, in_thread);
	for (i = 0; i < array_len; i++) { /* loop 1 */
		TJSCustomValue_Initialize(&custom_value);
		ret = JSCustom_ArrayObject_GetCustomValue(array_obj, in_thread, i, SLIM_JSCUSTOMVALUE_TYPE_STRING, &custom_value);
		if (SLIM_E_OK != ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_deleteAddress","NG : get xxxAddress (%d)", ret);
			TJSCustomValue_Finalize(&custom_value);
			return ret;
		}
		if (SLIM_JSCUSTOMVALUE_TYPE_STRING != TJSCustomValue_Type(&custom_value)) {
			/* case : undefined, null */
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_deleteAddress", "failed : xxxAddress property is not string");
			TJSCustomValue_Finalize(&custom_value);
			continue;
		}

		str_t= TJSCustomValue_String(&custom_value);
		match = slim_false;
		if ((slim_nil == address) || (slim_nil == str_t)) {
			if (address == str_t) {
				match = slim_true;
			}
		} else if (0 == slim_strcmp(address, str_t)) {
			match = slim_true;
		}
		TJSCustomValue_Finalize(&custom_value);
		if (match) {
			/* match! ---> remove */
			ret = JSCustom_ArrayObject_RemoveIndex(array_obj, in_thread, i);
			if (SLIM_E_OK != ret) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_deleteAddress","NG : remove xxxAddress (%d)", ret);
				return ret;
			}
			break; /* loop 1 */
		}
	}

	return SLIM_E_OK;
}

static slim_bool
Jil_Message_JilCompareAttachmentInfo(TJilAttachmentInfo *in_info_s, TJilAttachmentInfo *in_info_t)
{
	slim_int comp_flag;
	slim_char *str_s, *str_t;

	comp_flag = 0;
	/* not match */
	if (in_info_s->fFlag != in_info_t->fFlag) {
		return slim_false;
	}
	/* compare fileName */
	if ((in_info_s->fFlag & SLIM_JIL_ATTACHMENTINFO_FLAG_FILENAME) && (in_info_t->fFlag & SLIM_JIL_ATTACHMENTINFO_FLAG_FILENAME)) {
		str_s = TJSCustomString_String(&in_info_s->fFileName);
		str_t = TJSCustomString_String(&in_info_t->fFileName);
		if ((slim_nil == str_s) || (slim_nil == str_t)) {
			if (str_s == str_t) {
				comp_flag |= SLIM_JIL_ATTACHMENTINFO_FLAG_FILENAME;
			}
		} else if (0 == slim_strcmp(str_s, str_t)) {
			comp_flag |= SLIM_JIL_ATTACHMENTINFO_FLAG_FILENAME;
		}
	}
	/* compare MIMEType */
	if ((in_info_s->fFlag & SLIM_JIL_ATTACHMENTINFO_FLAG_MIMETYPE) && (in_info_t->fFlag & SLIM_JIL_ATTACHMENTINFO_FLAG_MIMETYPE)) {
		str_s = TJSCustomString_String(&in_info_s->fMIMEType);
		str_t = TJSCustomString_String(&in_info_t->fMIMEType);
		if ((slim_nil == str_s) || (slim_nil == str_t)) {
			if (str_s == str_t) {
				comp_flag |= SLIM_JIL_ATTACHMENTINFO_FLAG_MIMETYPE;
			}
		} else if (0 == slim_strcmp(str_s, str_t)) {
			comp_flag |= SLIM_JIL_ATTACHMENTINFO_FLAG_MIMETYPE;
		}
	}
	/* compare size */
	if ((in_info_s->fFlag & SLIM_JIL_ATTACHMENTINFO_FLAG_SIZE) && (in_info_t->fFlag & SLIM_JIL_ATTACHMENTINFO_FLAG_SIZE)) {
		if (in_info_s->fSize == in_info_t->fSize) {
			comp_flag |= SLIM_JIL_ATTACHMENTINFO_FLAG_SIZE;
		}
	}

	if (comp_flag != in_info_s->fFlag) {
		return slim_false;
	}

	/* match! */
	return slim_true;
}

static slim_int
Jil_Message_JSObjectToAttachmentInfo(slim_opaque in_js_obj, slim_opaque in_user_data, slim_opaque in_instance_id,
					slim_opaque in_thread, slim_opaque in_obj, TJilAttachmentInfo *out_info)
{
	slim_int ret, i;

	/* Set TJilAttachmentInfo from AttachmentObject */
	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_ATTACHMENTINFO_MEMBERS; i++) {
		ret = JSCustom_GetJSObjectProperty(in_obj, in_user_data, in_instance_id, in_thread,
						 (TJSCustom_UserObjectProperty *)&cSlimUserObjectProperty_JilAttachmentInfo[i], slim_false, (TJSCustom_UserObjectBase *)out_info);
		if (SLIM_E_OK != ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_JSObjectToAttachmentInfo","NG : setAttachmentObject to attachment info (%d)", ret);
			return ret;
		}
	}

	return SLIM_E_OK;
}

static slim_int
Jil_Message_deleteAttachment(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int ret, type;
	slim_word len, i;
	slim_bool match;
	slim_opaque js_object, attachmet_obj, array_obj;
	TJSCustomValue custom_value;
	TJilAttachmentInfo attachment_info1, attachment_info2;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Message_deleteAttachment", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);
	TJSCustomValue_SetUndefined(out_result);
	SLIM_ASSERT(1 ==in_argc);

	/* attachment object */
	type = TJSCustomValue_Type(&in_argv[0]);
	if (SLIM_JSCUSTOMVALUE_TYPE_OBJECT != type) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_deleteAttachment","in_argv[0] must be OBJECT");
		return SLIM_E_OK;
	}

	attachmet_obj = TJSCustomValue_Object(&in_argv[0]);
	js_object = TJilMessageObject_JSObject(in_object);
	/* initialize AttachmentInfo */
	TJilAttachmentInfo_Initialize(&attachment_info1);
	/* Set TJilAttachmentInfo from attachment object */
	ret = Jil_Message_JSObjectToAttachmentInfo(js_object, in_user_data, in_instance_id, in_thread, attachmet_obj, &attachment_info1);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_deleteAttachment","NG : setAttachmentObject to attachment info (%d)", ret);
		goto error_1;
	}

	/* Get AttachmentArrayObject from in_object */
	TJSCustomValue_Initialize(&custom_value);
	ret = JSCustom_JSObject_Get(js_object, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS, &custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_deleteAttachment", "failed : get attachments property (%d)", ret);
		TJSCustomValue_Finalize(&custom_value);
		goto error_1;
	}
	/* Check instance of object */
	array_obj = JSCustom_GetArrayObject(in_thread, &custom_value);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_deleteAttachment", "failed : attachments property is not array object");
		ret = SLIM_E_OK;
		TJSCustomValue_Finalize(&custom_value);
		goto error_1;
	}
	TJSCustomValue_Finalize(&custom_value);
	len = JSCustom_ArrayObject_GetLength(array_obj, in_thread);
	for (i = 0; i < len; i++) { /* loop 1 */
		/* initialize AttachmentInfo */
		TJilAttachmentInfo_Initialize(&attachment_info2);
		TJSCustomValue_Initialize(&custom_value);
		ret = JSCustom_ArrayObject_GetCustomValue((slim_opaque)array_obj, in_thread, i, SLIM_JSCUSTOMVALUE_TYPE_OBJECT, &custom_value);
		if (SLIM_E_OK != ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_deleteAttachment","NG : get AttachmentObject 1 (%d)", ret);
			TJSCustomValue_Finalize(&custom_value);
			goto error_2;
		}
		if (SLIM_JSCUSTOMVALUE_TYPE_OBJECT != TJSCustomValue_Type(&custom_value)) {
			/* case : undefined, null */
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_deleteAttachment", "failed : attachments property is not object");
			TJSCustomValue_Finalize(&custom_value);
			TJilAttachmentInfo_Finalize(&attachment_info2);
			continue;
		}
		attachmet_obj = TJSCustomValue_Object(&custom_value);
		TJSCustomValue_Finalize(&custom_value);
		if (attachmet_obj == js_obj_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_deleteAttachment", "NG : get AttachmentObject 1");
			TJilAttachmentInfo_Finalize(&attachment_info2);
			continue;
		}

		/* Set TJilAttachmentInfo from attachment object */
		ret = Jil_Message_JSObjectToAttachmentInfo(js_object, in_user_data, in_instance_id, in_thread, attachmet_obj, &attachment_info2);
		if (SLIM_E_OK != ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_deleteAttachment","NG : setAttachmentObject to attachment info (%d)", ret);
			goto error_2;
		}

		match = Jil_Message_JilCompareAttachmentInfo(&attachment_info1, &attachment_info2);
		TJilAttachmentInfo_Finalize(&attachment_info2);
		if (match) {
			/* match! ---> remove */
			ret = JSCustom_ArrayObject_RemoveIndex(array_obj, in_thread, i);
			if (SLIM_E_OK != ret) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_deleteAttachment","NG : remove AttachmentObject (%d)", ret);
				goto error_1;
			}
			break;
		}
	}
	TJilAttachmentInfo_Finalize(&attachment_info1);

	return SLIM_E_OK ;

error_2:
	TJilAttachmentInfo_Finalize(&attachment_info2);
error_1:
	TJilAttachmentInfo_Finalize(&attachment_info1);
	return ret;
}

slim_bool
Jil_Message_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JIL_MESSAGE_METHODS];
	slim_int result;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JIL_MESSAGE_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("addAddress");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 2;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[0].fInvokeProc = Jil_Message_addAddress;
	method_list[0].fFeature = SLIM_JIL_FEATURE_MESSAGE_ADDADDRESS;

	method_list[1].fName = SLIM_T("addAttachment");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[1].fInvokeProc = Jil_Message_addAttachment;
	method_list[1].fFeature = SLIM_JIL_FEATURE_MESSAGE_ADDATTACHMENT;

	method_list[2].fName = SLIM_T("deleteAddress");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[2].fArgs = 2;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[2].fInvokeProc = Jil_Message_deleteAddress;
	method_list[2].fFeature = SLIM_JIL_FEATURE_MESSAGE_DELETEADDRESS;

	method_list[3].fName = SLIM_T("deleteAttachment");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[3].fArgs = 1;
	method_list[3].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[3].fInvokeProc = Jil_Message_deleteAttachment;
	method_list[3].fFeature = SLIM_JIL_FEATURE_MESSAGE_DELETEATTACHMENT;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_MESSAGE_NAME;
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Jil_Message_New;
	object_info.fDeleteProc = Jil_Message_Delete;
	object_info.fMethods = SLIM_JIL_MESSAGE_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JIL_MESSAGE_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_MESSAGE;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_MESSAGE_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Message_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_Message_Register", "Widget.Messaging.Message is registered");
	return slim_true;
}

slim_int
Jil_Message_JilPeerMessageInfoToJSObject(TJilMessageInfo *in_messageinfo, slim_opaque in_user_data, slim_opaque in_instance_id,
	 slim_opaque in_thread, slim_opaque *out_js_obj)
{
	slim_int ret, i, save_flag;

	/* Set messaeId, sourceAddress, time only*/
	save_flag = in_messageinfo->fFlag;
	in_messageinfo->fFlag = in_messageinfo->fFlag & (SLIM_JIL_MESSAGEINFO_FLAG_MESSAGEID |
									SLIM_JIL_MESSAGEINFO_FLAG_SOURCEADDRESS | SLIM_JIL_MESSAGEINFO_FLAG_TIME);

	/* Set MessageInfo to MessageObject */
	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_MESSAGEINFO_MEMBERS; i++) {
		ret = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase *)in_messageinfo, in_user_data, in_instance_id, 
			in_thread, (TJSCustom_UserObjectProperty *)&cSlimUserObjectProperty_JilMessageInfo[i], out_js_obj);
		if (SLIM_E_OK != ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JilMessageInfoToJSObject", "failed : set property (%d) [%s]", ret, cSlimUserObjectProperty_JilMessageInfo[i].fName);
			in_messageinfo->fFlag = save_flag;
			return ret;
		}
	}
	in_messageinfo->fFlag = save_flag;

	return SLIM_E_OK;
}

static slim_int
Jil_Message_JSObjectToStringArray(slim_opaque in_js_obj, slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_thread, slim_char *in_property, slim_int *out_num, TJSCustomString **out_strList)
{
	slim_int ret, i, conv_len, array_num;
	slim_char *str_s;
	slim_char *conv_s;
	slim_opaque array_obj;
	TJSCustomValue custom_value;

	*out_num = 0;
	*out_strList = slim_nil;
	TJSCustomValue_Initialize(&custom_value);
	ret = JSCustom_JSObject_Get(in_js_obj, in_thread, in_property, &custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToStringArray","NG : get array object (%d)", ret, in_property);
		TJSCustomValue_Finalize(&custom_value);
		return ret;
	}
	/* Check instance of object */
	array_obj = JSCustom_GetArrayObject(in_thread, &custom_value);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_JSObjectToStringArray", "failed : property is not array object");
		TJSCustomValue_Finalize(&custom_value);
		return SLIM_E_INVAL;
	}
	TJSCustomValue_Finalize(&custom_value);
	*out_num = JSCustom_ArrayObject_GetLength(array_obj, in_thread);
	if (0 >= *out_num) {
		return SLIM_E_OK;
	}

	*out_strList = (TJSCustomString *)slim_memory_alloc((*out_num) * sizeof(TJSCustomString));
	if (slim_nil == *out_strList) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_JSObjectToStringArray", "Insufficient memory 1 (%s)", in_property);
		*out_num = 0;
		return SLIM_E_NOMEM;
	}

	for (i = 0; i < *out_num; i++) {
		TJSCustomString_Initialize(&((*out_strList)[i]));
	}

	array_num = 0;
	for (i = 0; i < *out_num; i++) { /* loop 1 */
		TJSCustomValue_Initialize(&custom_value);
		ret = JSCustom_ArrayObject_GetCustomValue(array_obj, in_thread, i, SLIM_JSCUSTOMVALUE_TYPE_STRING, &custom_value);
		if (SLIM_E_OK != ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToStringArray", "NG : get %s (%d)", in_property, ret);
			goto error;
		}
		if (SLIM_JSCUSTOMVALUE_TYPE_STRING != TJSCustomValue_Type(&custom_value)) {
			/* case : undefined, null */
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_JSObjectToStringArray", "failed : property is not string");
			TJSCustomValue_Finalize(&custom_value);
			continue;
		}

		str_s = TJSCustomValue_String(&custom_value);
		if (slim_nil == str_s) {
			/* case : null */
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_JSObjectToStringArray", "failed : value is null");
			TJSCustomValue_Finalize(&custom_value);
			continue;
		}
		conv_s = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread, str_s, slim_strlen(str_s), &conv_len);
		if (slim_nil == conv_s) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_JSObjectToStringArray", "Insufficient memory 2 (%s)", in_property);
			ret = SLIM_E_NOMEM;
			goto error;
		}
		TJSCustomValue_Finalize(&custom_value);
		TJSCustomValue_SetAllocString(&((*out_strList)[array_num]), conv_s);
		array_num++;
	} /* end loop 1 */

	for (i = array_num; i < *out_num; i++) {
		TJSCustomString_Finalize(&((*out_strList)[i]));
	}

	*out_num = array_num;

	return SLIM_E_OK;

error:
	TJSCustomValue_Finalize(&custom_value);
	if (slim_nil != *out_strList) {
		for (i = 0; i < *out_num; i++) {
			TJSCustomString_Finalize(&((*out_strList)[i]));
		}
		slim_memory_free(*out_strList);
	}
	*out_num = 0;
	*out_strList = slim_nil;

	return ret;
}

static slim_int
Jil_Message_JSObjectToAttachmentArray(slim_opaque in_js_obj, slim_opaque in_user_data, slim_opaque in_instance_id,
					slim_opaque in_thread, slim_int *out_num, TJilAttachmentInfo **out_list)
{
	slim_int ret, i, attach_num;
	slim_opaque array_obj, attachmet_obj;
	TJSCustomValue custom_value;

	*out_num = 0;
	*out_list = slim_nil;
	/* Get AttachmentArrayObject from in_object */
	TJSCustomValue_Initialize(&custom_value);
	ret = JSCustom_JSObject_Get(in_js_obj, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS, &custom_value);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToAttachmentArray", "failed : get property (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS);
		TJSCustomValue_Finalize(&custom_value);
		return ret;
	}
	/* Check instance of object */
	array_obj = JSCustom_GetArrayObject(in_thread, &custom_value);
	if (slim_nil == array_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_JSObjectToAttachmentArray", "failed : property is not array object");
		TJSCustomValue_Finalize(&custom_value);
		return SLIM_E_INVAL;
	}
	TJSCustomValue_Finalize(&custom_value);
	/* Get attachment attribute value from in_object */
	*out_num = JSCustom_ArrayObject_GetLength(array_obj, in_thread);
	if (0 >= *out_num) {
		return SLIM_E_OK;
	}

	*out_list = (TJilAttachmentInfo *)slim_memory_alloc((*out_num) * sizeof(TJilAttachmentInfo));
	if (slim_nil == *out_list) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Message_JSObjectToAttachmentArray", "Insufficient memory");
		*out_num = 0;
		return SLIM_E_NOMEM;
	}

	for (i = 0; i < *out_num; i++) {
		/* initialize AttachmentInfo */
		TJilAttachmentInfo_Initialize(&((*out_list)[i]));
	}

	attach_num = 0;
	for (i = 0; i < *out_num; i++) { /* loop 1 */
		TJSCustomValue_Initialize(&custom_value);
		ret = JSCustom_ArrayObject_GetCustomValue(array_obj, in_thread, i, SLIM_JSCUSTOMVALUE_TYPE_OBJECT, &custom_value);
		if (SLIM_E_OK != ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_JSObjectToAttachmentArray","NG : get AttachmentObject 1 (%d)", ret);
			goto error;
		}
		if (SLIM_JSCUSTOMVALUE_TYPE_OBJECT != TJSCustomValue_Type(&custom_value)) {
			/* case : undefined, null */
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_JSObjectToAttachmentArray", "failed : property is not object");
			TJSCustomValue_Finalize(&custom_value);
			continue;
		}

		attachmet_obj = TJSCustomValue_Object(&custom_value);
		if (js_obj_nil == attachmet_obj) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_JSObjectToAttachmentArray", "NG : AttachmentObject is null");
			TJSCustomValue_Finalize(&custom_value);
			continue;
		}

		/* Set TJilAttachmentInfo from attachment object */
		ret = Jil_Message_JSObjectToAttachmentInfo(in_js_obj, in_user_data, in_instance_id, in_thread, attachmet_obj, &((*out_list)[attach_num]));
		if (SLIM_E_OK != ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Message_JSObjectToAttachmentArray","NG : set AttachmentObject to attachment info (%d)", ret);
			goto error;
		}
		attach_num++;
		TJSCustomValue_Finalize(&custom_value);
	} /* end loop 1 */

	for (i = attach_num; i < *out_num; i++) {
		TJilAttachmentInfo_Finalize(&((*out_list)[i]));
	}

	*out_num = attach_num;

	return SLIM_E_OK;

error:
	TJSCustomValue_Finalize(&custom_value);
	if (slim_nil != *out_list) {
		for (i = 0; i < *out_num; i++) {
			TJilAttachmentInfo_Finalize(&((*out_list)[i]));
		}
		slim_memory_free(*out_list);
	}
	*out_num = 0;
	*out_list = slim_nil;

	return ret;
}

slim_int
Jil_Message_JSObjectToJilMessageInfo(slim_opaque in_js_obj, slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_thread, TJilMessageInfo *out_messageinfo)
{
	slim_int ret, i;
	slim_char *str_s;
	TJSCustomValue custom_value;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_JIL_MESSAGEINFO_MEMBERS; i++) {
		ret = JSCustom_GetJSObjectProperty(in_js_obj, in_user_data, in_instance_id, in_thread,
					 		(TJSCustom_UserObjectProperty *)&cSlimUserObjectProperty_JilMessageInfo[i],
					 			slim_true, (TJSCustom_UserObjectBase *)out_messageinfo);
		if (SLIM_E_OK != ret) {
			/* error through (e.g undefined) */
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2("Jil_Message_JSObjectToJilMessageInfo", "failed : get property (%d) [%s]", ret, cSlimUserObjectProperty_JilMessageInfo[i].fName);
		}
	}

	/* messageType */
	/* Get messageType attribute value from in_object */
	TJSCustomValue_Initialize(&custom_value);
	ret = JSCustom_JSObject_Get(in_js_obj, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_MESSAGETYPE, &custom_value);
	if (SLIM_E_OK == ret) {
		if (SLIM_JSCUSTOMVALUE_TYPE_STRING == TJSCustomValue_Type(&custom_value)) {
			out_messageinfo->fFlag |= SLIM_JIL_MESSAGEINFO_FLAG_MESSAGETYPE;
			str_s = TJSCustomValue_String(&custom_value);
			if (0 == slim_strcmp(str_s, SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_EMAILMESSAGE)) {
				out_messageinfo->fMessageType = SLIM_JIL_MESSAGE_MESSAGETYPE_EMAIL;
			} else if (0 == slim_strcmp(str_s, SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_MMSMESSAGE)) {
				out_messageinfo->fMessageType = SLIM_JIL_MESSAGE_MESSAGETYPE_MMS;
			} else if (0 == slim_strcmp(str_s, SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_SMSMESSAGE)) {
				out_messageinfo->fMessageType = SLIM_JIL_MESSAGE_MESSAGETYPE_SMS;
			}
			else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_JSObjectToJilMessageInfo", "failed : invalid messageType");
				out_messageinfo->fFlag &= ~(SLIM_JIL_MESSAGEINFO_FLAG_MESSAGETYPE);
			}
		} else {
			/* case : undefined, null */
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Message_JSObjectToJilMessageInfo", "failed : property is not string");
		}
	} else {
		/* error through (e.g undefined) */
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2("Jil_Message_JSObjectToJilMessageInfo", "failed : get property (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_MESSAGETYPE);
	}
	TJSCustomValue_Finalize(&custom_value);

	/* attachments */
	out_messageinfo->fAttachmentNum = 0;
	out_messageinfo->fAttachments = slim_nil;
	ret = Jil_Message_JSObjectToAttachmentArray(in_js_obj, in_user_data, in_instance_id, in_thread,
				 &out_messageinfo->fAttachmentNum, &out_messageinfo->fAttachments);
	switch (ret) {
	case SLIM_E_OK:
		if (0 < out_messageinfo->fAttachmentNum) {
			out_messageinfo->fFlag |= SLIM_JIL_MESSAGEINFO_FLAG_ATTACHMENTS;
		}
		break;
	case SLIM_E_NOTFOUND:
	case SLIM_E_INVAL:
		/* Not error */
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2("Jil_Message_JSObjectToJilMessageInfo", "failed : get property (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS);
		break;
	case SLIM_E_GENERIC:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToJilMessageInfo", "failed : get property (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS);
		return SLIM_E_GENERIC;
	case SLIM_E_NOMEM:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToJilMessageInfo", "failed : get property (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_ATTACHMENTS);
		return ret;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	/* bccAddresses */
	out_messageinfo->fBccAddressNum = 0;
	out_messageinfo->fBccAddress = slim_nil;
	ret = Jil_Message_JSObjectToStringArray(in_js_obj, in_user_data, in_instance_id, in_thread,
				 SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS, &out_messageinfo->fBccAddressNum, &out_messageinfo->fBccAddress);
	switch (ret) {
	case SLIM_E_OK:
		if (0 < out_messageinfo->fBccAddressNum) {
			out_messageinfo->fFlag |= SLIM_JIL_MESSAGEINFO_FLAG_BCCADDERESS;
		}
		break;
	case SLIM_E_NOTFOUND:
	case SLIM_E_INVAL:
		/* Not error */
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2("Jil_Message_JSObjectToJilMessageInfo","NG : set xxxAddressObject to info (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS);
		break;
	case SLIM_E_GENERIC:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToJilMessageInfo","NG : set xxxAddressObject to info (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS);
		return SLIM_E_GENERIC;
	case SLIM_E_NOMEM:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToJilMessageInfo","NG : set xxxAddressObject to info (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_BCCADDRESS);
		return ret;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	/* ccAddress */
	out_messageinfo->fCcAddressNum = 0;
	out_messageinfo->fCcAddress = slim_nil;
	ret = Jil_Message_JSObjectToStringArray(in_js_obj, in_user_data, in_instance_id, in_thread,
				 SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS, &out_messageinfo->fCcAddressNum, &out_messageinfo->fCcAddress);
	switch (ret) {
	case SLIM_E_OK:
		if (0 < out_messageinfo->fCcAddressNum) {
			out_messageinfo->fFlag |= SLIM_JIL_MESSAGEINFO_FLAG_CCADDRESS;
		}
		break;
	case SLIM_E_NOTFOUND:
	case SLIM_E_INVAL:
		/* Not error */
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2("Jil_Message_JSObjectToJilMessageInfo","NG : set xxxAddressObject to info (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS);
		break;
	case SLIM_E_GENERIC:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToJilMessageInfo","NG : set xxxAddressObject to info (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS);
		return SLIM_E_GENERIC;
	case SLIM_E_NOMEM:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToJilMessageInfo","NG : set xxxAddressObject to info (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_CCADDRESS);
		return ret;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	/* destinationAddress */
	out_messageinfo->fDestinationAddressNum = 0;
	out_messageinfo->fDestinationAddress = slim_nil;
	ret = Jil_Message_JSObjectToStringArray(in_js_obj, in_user_data, in_instance_id, in_thread,
				 SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS, &out_messageinfo->fDestinationAddressNum, &out_messageinfo->fDestinationAddress);
	switch (ret) {
	case SLIM_E_OK:
		if (0 < out_messageinfo->fDestinationAddressNum) {
			out_messageinfo->fFlag |= SLIM_JIL_MESSAGEINFO_FLAG_DESTINATIONADDRESS;
		}
		break;
	case SLIM_E_NOTFOUND:
	case SLIM_E_INVAL:
		/* Not error */
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2("Jil_Message_JSObjectToJilMessageInfo","NG : set xxxAddressObject to info (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS);
		break;
	case SLIM_E_GENERIC:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToJilMessageInfo","NG : set xxxAddressObject to info (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS);
		return SLIM_E_GENERIC;
	case SLIM_E_NOMEM:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Message_JSObjectToJilMessageInfo","NG : set xxxAddressObject to info (%d) [%s]", ret, SLIM_JIL_MESSAGE_ATTRIBUTE_DESTINATIONADDRESS);
		return ret;
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}

	return SLIM_E_OK;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_MESSAGING */

