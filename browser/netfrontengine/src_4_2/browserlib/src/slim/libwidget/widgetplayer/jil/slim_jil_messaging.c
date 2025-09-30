/*
	slim_jil_messaging.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_MESSAGING
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_MESSAGING_METHODS 2
#define SLIM_JIL_MESSAGING_ATTRIBUTES 0

#define SLIM_JIL_MESSAGING_PROPERTY_PATH SLIM_T("Widget.Messaging")
#define SLIM_JIL_MESSAGING_NAME SLIM_T("JILMessaging")

#define SLIM_JIL_FEATURE_MESSAGING SLIM_T("http://jil.org/jil/api/1.1/messaging")
#define SLIM_JIL_FEATURE_MESSAGING_CREATEMESSAGE SLIM_T("http://jil.org/jil/api/1.1/messaging.createMessage")
#define SLIM_JIL_FEATURE_MESSAGING_SENDMESSAGE SLIM_T("http://jil.org/jil/api/1.1/messaging.sendMessage")

#define SLIM_JIL_MESSAGETYPES_ATTRIBUTES SLIM_ARRAYSIZE(cSlimConstAttributeInfo_JilMessageTypesInfo)
SLIM_PRIVATE SLIM_ROM TJSCustomConstAttributeInfo cSlimConstAttributeInfo_JilMessageTypesInfo[] = {
	{SLIM_T("EmailMessage"), 12, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_EMAILMESSAGE},
	{SLIM_T("MMSMessage"), 10, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_MMSMESSAGE},
	{SLIM_T("SMSMessage"), 10, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_SMSMESSAGE}
};

struct iTJilMessagingObject_ {
	slim_opaque fJSObject;
};
typedef struct iTJilMessagingObject_ iTJilMessagingObject;
typedef struct iTJilMessagingObject_ **TJilMessagingObject;

#define TJilMessagingObject_Lock(self) ((iTJilMessagingObject *)slim_handle_lock((slim_handle)(self)))
#define TJilMessagingObjectt_Unlock(self) (slim_handle_unlock((slim_handle)(self)))
#define TJilMessagingObject_Locate(self) ((iTJilMessagingObject *)slim_handle_locate((slim_handle)(self)))
#define TJilMessagingObject_Unlocate(self) (slim_handle_unlocate((slim_handle)(self)))

#define TJilMessagingObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJilMessagingObject, fJSObject)))

static slim_int
Jil_Messaging_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	iTJilMessagingObject *iobj;
	TJilMessagingObject obj;
	slim_opaque msgtypes_obj;
	TJSCustomValue value;
	slim_int i, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Messaging_New", "InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	msgtypes_obj = JSCustom_NewJSObject(in_thread);
	if (slim_nil == msgtypes_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	for (i = 0; i < SLIM_JIL_MESSAGETYPES_ATTRIBUTES; i++) {
		ret = JSCustom_SetConstAttribute(msgtypes_obj, in_thread, (TJSCustomConstAttributeInfo *)&cSlimConstAttributeInfo_JilMessageTypesInfo[i]);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR2("Jil_Messaging_New", "Failed (%d) [%s]", ret, cSlimConstAttributeInfo_JilMessageTypesInfo[i].fName);
			JSCustom_JSObjectGCUnlock(in_thread, msgtypes_obj);
			return ret;
		}
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, msgtypes_obj);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_T("MessageTypes"), &value, slim_true);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_New", "Failed");
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(in_thread, msgtypes_obj);
		return ret;
	}

	TJSCustomValue_Finalize(&value);

	obj = (TJilMessagingObject)slim_handle_zeroalloc(sizeof(iTJilMessagingObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_New", "Insufficient memory");
		JSCustom_JSObjectGCUnlock(in_thread, msgtypes_obj);
		return SLIM_E_NOMEM;
	}

	iobj = TJilMessagingObject_Locate(obj);
	iobj->fJSObject = in_js_object;
	TJilMessagingObject_Unlocate(obj);

	JSCustom_JSObjectGCUnlock(in_thread, msgtypes_obj);

	*out_object = (slim_opaque)obj;
	return SLIM_E_OK;
}

static void
Jil_Messaging_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_Messaging_Delete", "Custom Object (%08X)", in_object);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Jil_Messaging_createMessage(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, ret;
	slim_opaque msg_obj;
	slim_char *str_msgtype;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Messaging_createMessage", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);
	TJSCustomValue_SetUndefined(out_result);
	SLIM_ASSERT(in_argc == 1);

	/* messageType */
	type = TJSCustomValue_Type(&in_argv[0]);
	if (SLIM_JSCUSTOMVALUE_TYPE_STRING != type) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Messaging_createMessage","in_argv[0] must be STRING");
		return SLIM_E_OK;
	}

	str_msgtype = TJSCustomValue_String(&in_argv[0]);
	if ((0 != slim_strcmp(str_msgtype, SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_EMAILMESSAGE)) &&
		(0 != slim_strcmp(str_msgtype, SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_MMSMESSAGE)) &&
		(0 != slim_strcmp(str_msgtype, SLIM_JIL_MESSAGETYPES_ATTRIBUTEVALUE_SMSMESSAGE))) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Messaging_createMessage", "unknown messageType");
		return SLIM_E_OK;
	}

	/* Create MessageObject */
	msg_obj = JSCustomObject_New(in_thread, SLIM_JIL_MESSAGE_PROPERTY_PATH, slim_nil);
	if(slim_nil == msg_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_createMessage", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

    /* set MessageType to Message Object */
	ret = JSCustom_JSObject_PutCS_CS((slim_opaque)msg_obj, in_thread, SLIM_JIL_MESSAGE_ATTRIBUTE_MESSAGETYPE, str_msgtype, slim_false);
	if(SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_createMessage", "failed : set messageType");
		JSCustom_JSObjectGCUnlock(in_thread, msg_obj);
		return SLIM_E_NOMEM;
	}

	/* set MessageObect */
	TJSCustomValue_SetObject(out_result, msg_obj);
	JSCustom_JSObjectGCUnlock(in_thread, msg_obj);

	return SLIM_E_OK;
}

static slim_int
Jil_Messaging_NotifySendMessage(slim_opaque in_custom_obj, TJSCustomAsyncInfo in_info, slim_int in_notify_type, slim_opaque in_app_data,
		 JSCustomNotifyAsyncResultData_DeleteProc in_del_proc)
{
	TBrowserPane *pane;
	slim_opaque thread, msg_obj, js_obj;
	slim_int ret;
	TJSCustomValue arg_list[2];

	msg_obj = TJSCustomAsyncInfo_UserData(in_info);
	pane = TJSCustomAsyncInfo_Pane(in_info);
	thread = JSCustom_NewJSThread(pane);
	if (slim_nil == thread) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_NotifySendMessage", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	if (SLIM_JSCUSTOM_NOTIFY_TYPE_ERROR != in_notify_type) {
		Jil_Message_RemoveMarkObject(thread, msg_obj);
		JSCustom_DeleteJSThread(thread);
		return SLIM_E_OK;
	}

	js_obj = TJilMessageObject_JSObject(msg_obj);
	/* onMessageSendingFailure */
	TJSCustomValue_Initialize(&arg_list[0]);
	TJSCustomValue_SetObject(&arg_list[0], js_obj);
	TJSCustomValue_Initialize(&arg_list[1]);
	switch ((slim_int)in_app_data) {
	case SLIM_JIL_MESSAGE_ERROR_NONETWORKING:
		TJSCustomValue_SetConstString(&arg_list[1], SLIM_T("1"));
		break;
	case SLIM_JIL_MESSAGE_ERROR_DISCONNECTION:
		TJSCustomValue_SetConstString(&arg_list[1], SLIM_T("2"));
		break;
	case SLIM_JIL_MESSAGE_ERROR_INCOMPATIBLE:
		TJSCustomValue_SetConstString(&arg_list[1], SLIM_T("3"));
		break;
	case SLIM_JIL_MESSAGE_ERROR_UNKOWN:
		TJSCustomValue_SetConstString(&arg_list[1], SLIM_T("4"));
		break;
	default :
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Messaging_NotifySendMessage", "Failed unknown error code");
		ret = SLIM_E_OK;
		goto error_1;
	}

	ret = JSCustom_InvokeCallbackByMethodName(thread, TJilMessagingObject_JSObject(in_custom_obj),
						SLIM_T("onMessageSendingFailure"), (TJSCustomValue *)&arg_list, 2);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_DeviceStateInfo_NotifyPositionInfo", "Failed");
		goto error_1;
	}

	TJSCustomValue_Finalize(&arg_list[0]);
	TJSCustomValue_Finalize(&arg_list[1]);
	Jil_Message_RemoveMarkObject(thread, msg_obj);

	return SLIM_E_OK;

error_1:
	TJSCustomValue_Finalize(&arg_list[0]);
	TJSCustomValue_Finalize(&arg_list[1]);
	Jil_Message_RemoveMarkObject(thread, msg_obj);
	JSCustom_DeleteJSThread(thread);

	return ret;
}

static slim_int
Jil_Messaging_sendMessage(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int ret, index, type;
	slim_pix pix;
	slim_opaque msg_obj, js_msg_obj;
	TJSCustomAsyncParam param;
	TJilMessageInfo messageinfo;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Messaging_sendMessage", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);
	TJSCustomValue_SetUndefined(out_result);
	SLIM_ASSERT(in_argc == 1);

	/* messageType */
	type = TJSCustomValue_Type(&in_argv[0]);
	if (SLIM_JSCUSTOMVALUE_TYPE_OBJECT != type) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Messaging_sendMessage","in_argv[0] must be OBJECT");
		return SLIM_E_OK;
	}

	js_msg_obj = TJSCustomValue_Object(&in_argv[0]);
	msg_obj = TJSCustomObject_CustomObject(in_thread, js_msg_obj);
	if (slim_nil == msg_obj) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Messaging_sendMessage", "failed : invalid  Message object");
		return SLIM_E_OK;
	}

	/* Add Mark */
	pix = Jil_Message_AddMarkObject(in_thread, msg_obj);
	if (slim_pix_nil == pix) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_sendMessage", "failed : Add mark");
		return SLIM_E_NOMEM;
	}

	/* get AsyncInfo */
	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = 0;
	param.fAppHandle = slim_nil;
	param.fCustomJSObject = slim_nil;
	param.fCustomObject = in_object;
	param.fNotifyProc = Jil_Messaging_NotifySendMessage;
	param.fUserData = msg_obj;

	pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
	if (slim_pix_nil == pix) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_sendMessage", "Insufficient memory (AsyncInfo)");
		Jil_Message_RemoveMarkObject(in_thread, msg_obj);
		return SLIM_E_NOMEM;
	}

	/* set MessageInfo from MessageObject */
	TJilMessageInfo_Initialize(&messageinfo);
	ret = Jil_Message_JSObjectToJilMessageInfo(js_msg_obj, in_user_data, in_instance_id, in_thread, &messageinfo);
	if(SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_sendMessage", "failed : set MessageInfo");
		ret = SLIM_E_NOMEM;
		goto error;
	}

	/* Call peer */
	ret = slimJilMessagingObjectSendMessagePeer(in_user_data, in_instance_id, &messageinfo, (slim_opaque)index);
	if (SLIM_E_OK != ret) {
		if (SLIM_PEER_E_DENY == ret) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Messaging_sendMessage", "failed : slimJilMessagingObjectSendMessagePeer (SLIM_PEER_E_DENY)");
			ret = SLIM_E_OK;
		} else {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR1("Jil_Messaging_sendMessage", "failed : slimJilMessagingObjectSendMessagePeer (%d)", ret);
		}
		goto error;
	}

	/* set MessageInfo to MessageObject */
	/* (Set term : fMessageId, fSourceAddress, fTime) */
	ret = Jil_Message_JilPeerMessageInfoToJSObject(&messageinfo, in_user_data, in_instance_id, in_thread, &js_msg_obj);
	if (SLIM_E_OK != ret) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_sendMessage", "failed : set MessageInfo");
		ret = SLIM_E_NOMEM;
		goto error;
	}
	TJilMessageInfo_Finalize(&messageinfo);

	return SLIM_E_OK;

error:
	JSCustom_DeleteAsyncInfo(in_thread, pix);
	TJilMessageInfo_Finalize(&messageinfo);
	Jil_Message_RemoveMarkObject(in_thread, msg_obj);
	return ret;
}

slim_bool
Jil_Messaging_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JIL_MESSAGING_METHODS];
	slim_int result;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JIL_MESSAGING_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("createMessage");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Jil_Messaging_createMessage;
	method_list[0].fFeature = SLIM_JIL_FEATURE_MESSAGING_CREATEMESSAGE;

	method_list[1].fName = SLIM_T("sendMessage");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[1].fInvokeProc = Jil_Messaging_sendMessage;
	method_list[1].fFeature = SLIM_JIL_FEATURE_MESSAGING_SENDMESSAGE;

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_MESSAGING_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_Messaging_New;
	object_info.fDeleteProc = Jil_Messaging_Delete;
	object_info.fMethods = SLIM_JIL_MESSAGING_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JIL_MESSAGING_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_MESSAGING;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_MESSAGING_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Messaging_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_Messaging_Register", "Widget.Messaging.Messaging is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_MESSAGING */

