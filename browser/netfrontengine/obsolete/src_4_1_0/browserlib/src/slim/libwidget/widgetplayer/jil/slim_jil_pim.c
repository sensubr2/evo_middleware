/*
	slim_jil_pim.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_PIM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#define SLIM_JIL_PIM_PROPERTY_PATH SLIM_T("Widget.PIM")
#define SLIM_JIL_PIM_OBJECT_NAME SLIM_T("JILPIM")

#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
#define SLIM_JIL_PIM_ADDRESSBOOK_METHODS 4
#else
#define SLIM_JIL_PIM_ADDRESSBOOK_METHODS 0
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */

#ifdef SLIM_CONFIG_USE_JIL_CALENDARITEM
#define SLIM_JIL_PIM_CALENDAR_METHODS 0 /* todo */
#else
#define SLIM_JIL_PIM_CALENDAR_METHODS 0
#endif /* SLIM_CONFIG_USE_JIL_CALENDARITEM */

#define SLIM_JIL_PIM_METHODS (SLIM_JIL_PIM_ADDRESSBOOK_METHODS + SLIM_JIL_PIM_CALENDAR_METHODS)
#define SLIM_JIL_PIM_ATTRIBUTES 0

#define SLIM_JIL_FEATURE_PIM SLIM_T("http://jil.org/jil/api/1.1.1/pim")
#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
#define SLIM_JIL_FEATURE_PIM_CREATEADDRESSBOOKITEM SLIM_T("http://jil.org/jil/api/1.1.1/pim.createAddressBookItem")
#define SLIM_JIL_FEATURE_PIM_FINDADDRESSBOOKITEMS SLIM_T("http://jil.org/jil/api/1.1.1/pim.findAddressBookItems")
#define SLIM_JIL_FEATURE_PIM_GETADDRESSBOOKITEM SLIM_T("http://jil.org/jil/api/1.1.1/pim.getAddressBookItem")
#define SLIM_JIL_FEATURE_PIM_GETADDRESSBOOKITEMSCOUNT SLIM_T("http://jil.org/jil/api/1.1.1/pim.getAddressBookItemsCount")
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */

enum {
	SLIM_JIL_PIM_PROGRESSENTRY_STATE_START = 0,
	SLIM_JIL_PIM_PROGRESSENTRY_STATE_NEXT,
	SLIM_JIL_PIM_PROGRESSENTRY_STATE_END,
	SLIM_JIL_PIM_PROGRESSENTRY_STATES
};

struct TJilPIMProgressEntry_ {
	slim_int fState;
	slim_opaque fIter;
	slim_opaque fThread;
	slim_opaque fArrayObj;
	slim_opaque fResultData;
	slim_pix fArrayObjPix;
	TJilPIMObject fPIM;
	JSCustomNotifyAsyncResultData_DeleteProc fDeleteProc;
};
typedef struct TJilPIMProgressEntry_ TJilPIMProgressEntry;

void
TJilPIMObjectAttribute_Initialize(TJilPIMObjectAttribute *self)
{
	self->fIsStandard = slim_false;
	TJSCustomString_Initialize(&self->fAttributeName);
}

void
TJilPIMObjectAttribute_Finalize(TJilPIMObjectAttribute *self)
{
	TJSCustomString_Finalize(&self->fAttributeName);
}

slim_int
TJilPIMObjectAttribute_SetAttributeName(TJilPIMObjectAttribute *self, slim_char *in_name)
{
	return TJSCustomString_SetString(&self->fAttributeName, in_name);
}

void
TJilPIMObjectAttribute_SetStandard(TJilPIMObjectAttribute *self)
{
	self->fIsStandard = slim_true;
}

slim_char *
TJilPIMObjectAttribute_GetAttributeName(TJilPIMObjectAttribute *self)
{
	return TJSCustomString_String(&self->fAttributeName);
}

slim_bool
TJilPIMObjectAttribute_IsStandard(TJilPIMObjectAttribute *self)
{
	return self->fIsStandard;
}

static slim_int
Jil_PIM_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TJilPIMObject pim;
	iTJilPIMObject *ipim;
	slim_int ret;
#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
	TJSCustomValue value;
	TJSCustomString *attrs;
	slim_opaque attr_array_obj;
	slim_bool is_extra;
	slim_int attr_num, extra_num, i, j, con_len;
	slim_pix attr_pix;
	slim_char *val, *con_val;
	TJilPIMObjectAttribute *attr_list;
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_PIM_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	pim = (TJilPIMObject)slim_handle_zeroalloc(sizeof(iTJilPIMObject));
	if (pim == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	ipim = slim_handle_locate((slim_handle)pim);
	ipim->fInstanceId = in_instance_id;
	ipim->fJSObject = in_js_object;
	ipim->fUserData = in_user_data;
	ipim->fCustomManager = JSCustom_GetCustomManager(in_thread);
	slim_handle_unlocate((slim_handle)pim);

	ret = SLIM_E_OK;
#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
	attr_num = 0;
	ret = slimJilAddressBookItemObjectGetAvailableAttributesPeer(in_user_data, in_instance_id, &attr_num, slim_nil);
	if (ret != SLIM_E_OK || attr_num < 0) {
		slim_handle_free((slim_handle)pim);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilAddressBookItemObjectGetAvailableAttributesPeer", "Failed");
		return SLIM_E_GENERIC;
	}

	attr_array_obj = JSCustom_ArrayObject_New(in_thread);
	if (attr_array_obj == slim_nil) {
		slim_handle_free((slim_handle)pim);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	attr_list = slim_nil;
	attrs = slim_nil;
	extra_num = 0;
	i = 0;

	if (attr_num > 0) {
		attrs = (TJSCustomString *)slim_memory_zeroalloc(sizeof(TJSCustomString) * attr_num);
		if (attrs == slim_nil) {
			slim_handle_free((slim_handle)pim);
			JSCustom_JSObjectGCUnlock(in_thread, attr_array_obj);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_New", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		for (j = 0; j < attr_num; j++) {
			TJSCustomString_Initialize(&attrs[j]);
		}

		ret = slimJilAddressBookItemObjectGetAvailableAttributesPeer(in_user_data, in_instance_id, &attr_num, attrs);
		if (ret != SLIM_E_OK) {
			slim_handle_free((slim_handle)pim);
			for (j = 0; j < attr_num; j++) {
				TJSCustomString_Finalize(&attrs[j]);
			}
			slim_memory_free(attrs);
			JSCustom_JSObjectGCUnlock(in_thread, attr_array_obj);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilAddressBookItemObjectGetAvailableAttributesPeer", "Failed");
			return ret;
		}

		attr_list = (TJilPIMObjectAttribute *)slim_memory_alloc(sizeof(TJilPIMObjectAttribute) * attr_num);
		if (attr_list == slim_nil) {
			slim_handle_free((slim_handle)pim);
			for (j = 0; j < attr_num; j++) {
				TJSCustomString_Finalize(&attrs[j]);
			}
			slim_memory_free(attrs);
			JSCustom_JSObjectGCUnlock(in_thread, attr_array_obj);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_New", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		for (i = 0; i < attr_num; i++) {
			TJilPIMObjectAttribute_Initialize(&attr_list[i]);

			val = slim_nil;
			con_val = slim_nil;
			val = TJSCustomString_String(&attrs[i]);
			con_val = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread, val, slim_strlen(val), &con_len);
			if (con_val == slim_nil) {
				slim_handle_free((slim_handle)pim);
				for (j = 0; j < attr_num; j++) {
					TJSCustomString_Finalize(&attrs[j]);
				}
				slim_memory_free(attrs);
				for (; i >= 0; i--) {
					TJilPIMObjectAttribute_Finalize(&attr_list[i]);
				}
				slim_memory_free(attr_list);
				JSCustom_JSObjectGCUnlock(in_thread, attr_array_obj);
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_New", "Insufficient memory");
				return SLIM_E_NOMEM;
			}

			ret = TJilPIMObjectAttribute_SetAttributeName(&attr_list[i], con_val);
			if (ret != SLIM_E_OK) {
				slim_handle_free((slim_handle)pim);
				for (j = 0; j < attr_num; j++) {
					TJSCustomString_Finalize(&attrs[j]);
				}
				slim_memory_free(attrs);
				for (; i >= 0; i--) {
					TJilPIMObjectAttribute_Finalize(&attr_list[i]);
				}
				slim_memory_free(attr_list);
				JSCustom_JSObjectGCUnlock(in_thread, attr_array_obj);
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_New", "Insufficient memory");
				return SLIM_E_NOMEM;
			}

			TJSCustomValue_Initialize(&value);
			TJSCustomValue_SetAllocString(&value, con_val);
			ret = JSCustom_ArrayObject_Append(attr_array_obj, in_thread, &value, slim_nil);
			if (ret != SLIM_E_OK) {
				slim_handle_free((slim_handle)pim);
				for (j = 0; j < attr_num; j++) {
					TJSCustomString_Finalize(&attrs[j]);
				}
				slim_memory_free(attrs);
				for (; i >= 0; i--) {
					TJilPIMObjectAttribute_Finalize(&attr_list[i]);
				}
				slim_memory_free(attr_list);
				TJSCustomValue_Finalize(&value);
				JSCustom_JSObjectGCUnlock(in_thread, attr_array_obj);
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_New", "Failed");
				return ret;
			}

			is_extra = slim_true;
			for (j = 0; j < SLIM_JIL_ADDRESSBOOKITEM_ATTRIBUTE_MEMBERS; j++) {
				if (slim_strcmp((slim_char *)cSlimJILAddressBookItemAttributes[j], con_val) == 0) {
					is_extra = slim_false;
					break;
				}
			}

			if (is_extra) {
				extra_num++;
			} else {
				TJilPIMObjectAttribute_SetStandard(&attr_list[i]);
			}

			TJSCustomValue_Finalize(&value);
		}

		for (j = 0; j < attr_num; j++) {
			TJSCustomString_Finalize(&attrs[j]);
		}
		slim_memory_free(attrs);
	}

	SLIM_ASSERT(i == attr_num);

	/* mark array obj */
	attr_pix = JSCustom_AddMarkObject(in_thread, attr_array_obj);
	if (attr_pix == slim_pix_nil) {
		slim_handle_free((slim_handle)pim);
		for (i = 0; i < attr_num; i++) {
			TJilPIMObjectAttribute_Finalize(&attr_list[i]);
		}
		slim_memory_free(attr_list);
		JSCustom_JSObjectGCUnlock(in_thread, attr_array_obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_New", "Failed");
		return SLIM_E_GENERIC;
	}

	ipim = slim_handle_locate((slim_handle)pim);
	ipim->fAddressBookAvailableAttrList = attr_list;
	ipim->fAddressBookAvailableAttrNum = attr_num;
	ipim->fAddressBookAvailableAttrExtraNum = extra_num;
	ipim->fAddressBookAvailableAttrObject = attr_array_obj;
	ipim->fAddressBookAvailableAttrPix = attr_pix;
	slim_handle_unlocate((slim_handle)pim);

	JSCustom_JSObjectGCUnlock(in_thread, attr_array_obj);
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */
	*out_object = (slim_opaque)pim;

	return ret;
}

static void
Jil_PIM_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TJilPIMObject pim;
	iTJilPIMObject *ipim;
	TJSCustomManager *custom_manager;
#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
	TJilPIMObjectAttribute *attr_list;
	slim_int i, attr_num;
	slim_pix attr_pix;
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_PIM_Delete", "Custom Object (%08X)", in_object);

	pim = (TJilPIMObject)in_object;
	ipim = slim_handle_lock((slim_handle)pim);
	custom_manager = ipim->fCustomManager;

#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM

	attr_list = ipim->fAddressBookAvailableAttrList;
	attr_num = ipim->fAddressBookAvailableAttrNum;
	attr_pix = ipim->fAddressBookAvailableAttrPix;

	if (attr_list != slim_nil && attr_num > 0) {
		for (i = 0; i < attr_num; i++) {
			TJilPIMObjectAttribute_Finalize(&attr_list[i]);
		}
		slim_memory_free(attr_list);
	}

	if (attr_pix != slim_pix_nil) {
		TJSCustomManager_RemoveMarkItem(custom_manager, attr_pix);
	}
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */

	slim_handle_unlock((slim_handle)pim);
	slim_handle_free((slim_handle)in_object);
}

#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
static slim_int
Jil_PIM_foundAddressBookItemsProgress_OnStart(TJilPIMProgressEntry *in_entry)
{
	slim_opaque user_data, instance_id;
	slim_int ret;

	user_data = TJilPIMObject_UserData(in_entry->fPIM);
	instance_id = TJilPIMObject_InstanceId(in_entry->fPIM);

	ret = slimJilPimObjectStartEnumerateAddressBookItemPeer(user_data, instance_id,
						in_entry->fResultData, &in_entry->fIter);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilPimObjectStartEnumerateAddressBookItemPeer", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */
	return ret;
}

static slim_int
Jil_PIM_foundAddressBookItemsProgress_OnNext(TJilPIMProgressEntry *in_entry, slim_int in_limit_time, slim_int *out_sleep)
{
	slim_opaque user_data, instance_id;
	slim_int start_tick, ret;
	TJilAddressBookItemInfo info;
	slim_opaque obj;
	TJSCustomValue value;

	user_data = TJilPIMObject_UserData(in_entry->fPIM);
	instance_id = TJilPIMObject_InstanceId(in_entry->fPIM);

	start_tick = slimGetTickCount();

	while (!slimIsYielding() && ((slimGetTickCount() - start_tick) < in_limit_time)) {
		TJilAddressBookItemInfo_Initialize(&info);

		ret = Jil_AddressBookItem_ExtraAttrAlloc(in_entry->fPIM, &info);
		if (ret != SLIM_E_OK) {
			TJilAddressBookItemInfo_Finalize(&info);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_foundAddressBookItemsProgress_OnNext", "Failed");
			return ret;
		}

		ret = slimJilPimObjectNextAddressBookItemPeer(user_data, instance_id, in_entry->fResultData, &in_entry->fIter, &info);
		if (ret != SLIM_E_OK) {
			TJilAddressBookItemInfo_Finalize(&info);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilPimObjectNextAddressBookItemPeer", "Failed");
			return ret;
		}
		obj = JSCustomObject_New(in_entry->fThread, SLIM_T("Widget.PIM.AddressBookItem"), (slim_opaque)in_entry->fPIM);
		if (obj == slim_nil) {
			TJilAddressBookItemInfo_Finalize(&info);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_foundAddressBookItemsProgress_OnNext", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		ret = Jil_AddressBookItem_JilAddressBookItemInfoToJSObject(&info, user_data, instance_id,
							in_entry->fThread, in_entry->fPIM, &obj);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(in_entry->fThread, obj);
			TJilAddressBookItemInfo_Finalize(&info);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_foundAddressBookItemsProgress_OnNext", "Failed");
			return ret;
		}
		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, obj);
		ret = JSCustom_ArrayObject_Append(in_entry->fArrayObj, in_entry->fThread, &value, slim_nil);
		TJSCustomValue_Finalize(&value);
		TJilAddressBookItemInfo_Finalize(&info);
		JSCustom_JSObjectGCUnlock(in_entry->fThread, obj);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_foundAddressBookItemsProgress_OnNext", "Failed");
			return ret;
		}
	}
	*out_sleep = 0;

	return SLIM_E_WOULDBLOCK;
}

static slim_int
TJilPIMProgressEntry_InvokeAddressBookItemsFound(TJilPIMProgressEntry *self)
{
	TJSCustomValue value;
	slim_int ret;

	SLIM_ASSERT(self->fArrayObj != slim_nil);
	SLIM_ASSERT(self->fArrayObjPix != slim_pix_nil);

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, self->fArrayObj);
	ret = JSCustom_InvokeCallbackByMethodName(self->fThread, TJilPIMObject_JSObject(self->fPIM),
				SLIM_T("onAddressBookItemsFound"), &value, 1);
	TJSCustomValue_Finalize(&value);
	JSCustom_RemoveMarkObject(self->fThread, self->fArrayObjPix);
	if (ret != SLIM_E_OK) {
		JSCustom_DeleteJSThread(self->fThread);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TJilPIMProgressEntry_InvokeAddressBookItemsFound", "Failed");
	}

	return ret;
}

static slim_int
Jil_PIM_foundAddressBookItemsProgress_OnEnd(TJilPIMProgressEntry *in_entry, slim_int in_err)
{
	slim_opaque user_data, instance_id;
	slim_int ret;

	user_data = TJilPIMObject_UserData(in_entry->fPIM);
	instance_id = TJilPIMObject_InstanceId(in_entry->fPIM);

	slimJilPimObjectEndEnumerateAddressBookItemPeer(user_data, instance_id,
				in_entry->fResultData, in_entry->fIter);

	switch (in_err) {
	case SLIM_E_NOMEM:
	case SLIM_E_GENERIC:
		JSCustom_RemoveMarkObject(in_entry->fThread, in_entry->fArrayObjPix);
		JSCustom_DeleteJSThread(in_entry->fThread);
		return in_err;
	case SLIM_E_NOTFOUND:
		ret = TJilPIMProgressEntry_InvokeAddressBookItemsFound(in_entry);
		break;
	case SLIM_PEER_E_DENY:
		JSCustom_RemoveMarkObject(in_entry->fThread, in_entry->fArrayObjPix);
		JSCustom_DeleteJSThread(in_entry->fThread);
		ret = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		JSCustom_RemoveMarkObject(in_entry->fThread, in_entry->fArrayObjPix);
		JSCustom_DeleteJSThread(in_entry->fThread);
		ret = SLIM_E_GENERIC;
		break;
	}

	return ret;

}

static slim_int
Jil_PIM_foundAddressBookItemsProgress(slim_opaque in_entry, slim_int in_limit_time, slim_int *out_sleep)
{
	TJilPIMProgressEntry *entry;
	slim_int ret;

	entry = (TJilPIMProgressEntry *)in_entry;
	ret = SLIM_E_OK;

	switch (entry->fState) {
	case SLIM_JIL_PIM_PROGRESSENTRY_STATE_START:
		ret = Jil_PIM_foundAddressBookItemsProgress_OnStart(entry);
		SLIM_ASSERT(ret != SLIM_E_WOULDBLOCK && ret != SLIM_E_IOSLEEP);
		if (ret != SLIM_E_OK) {
			break;
		}
		entry->fState = SLIM_JIL_PIM_PROGRESSENTRY_STATE_NEXT;
		/* fall through */
	case SLIM_JIL_PIM_PROGRESSENTRY_STATE_NEXT:
		ret = Jil_PIM_foundAddressBookItemsProgress_OnNext(entry, in_limit_time, out_sleep);
		if (ret == SLIM_E_WOULDBLOCK) {
			break;
		}
		entry->fState = SLIM_JIL_PIM_PROGRESSENTRY_STATE_END;
		/* fall through */
	case SLIM_JIL_PIM_PROGRESSENTRY_STATE_END:
		ret = Jil_PIM_foundAddressBookItemsProgress_OnEnd(entry, ret);
		SLIM_ASSERT(ret == SLIM_E_OK || ret == SLIM_E_NOMEM || ret == SLIM_E_GENERIC);
		break;
	default:
		SLIM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
	}

	return ret;
}

static void
Jil_PIM_foundAddressBookItemsFinalize(slim_opaque in_entry, slim_int in_err)
{
	TJilPIMProgressEntry *entry;
	slim_int ret;
	JSCustomNotifyAsyncResultData_DeleteProc proc;

	entry = (TJilPIMProgressEntry *)in_entry;

	/* for close or abort window */
	if (entry->fState == SLIM_JIL_PIM_PROGRESSENTRY_STATE_NEXT) {
		SLIM_ASSERT(in_err == SLIM_E_GENERIC);
		ret = Jil_PIM_foundAddressBookItemsProgress_OnEnd(entry, SLIM_E_GENERIC);
		SLIM_ASSERT(ret == SLIM_E_GENERIC);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_foundAddressBookItemsFinalize", "Failed");
	}

	proc = entry->fDeleteProc;
	if (proc != slim_nil) {
		(*proc)(entry->fResultData);
	}

	slim_memory_free(entry);
}

static slim_int
Jil_PIM_NotifyFindAddressBookItems(slim_opaque in_custom_obj, TJSCustomAsyncInfo in_info,
				slim_int in_notify_type, slim_opaque in_result_data, JSCustomNotifyAsyncResultData_DeleteProc in_del_proc)
{
	TJilPIMObject pim;
	TBrowserPane *pane;
	slim_opaque thread, array_obj;
	TJSCustomValue value;
	TJilPIMProgressEntry *entry;
	TJSCustomProgressEntryParam param;
	slim_int ret;
	slim_pix pix;

	pim = (TJilPIMObject)in_custom_obj;
	pane = TJSCustomAsyncInfo_Pane(in_info);

	thread = JSCustom_NewJSThread(pane);
	if (thread == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_NotifyFindAddressBookItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	array_obj = JSCustom_ArrayObject_New(thread);
	if (array_obj == slim_nil) {
		JSCustom_DeleteJSThread(thread);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_NotifyFindAddressBookItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_ERROR) {
		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, array_obj);
		ret = JSCustom_InvokeCallbackByMethodName(thread, TJilPIMObject_JSObject(pim),
					SLIM_T("onAddressBookItemsFound"), &value, 1);
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(thread, array_obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_NotifyFindAddressBookItems", "Failed");
		return ret;
	}

	pix = JSCustom_AddMarkObject(thread, array_obj);
	JSCustom_JSObjectGCUnlock(thread, array_obj);
	if (pix == slim_pix_nil) {
		JSCustom_DeleteJSThread(thread);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_NotifyFindAddressBookItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	entry = slim_memory_alloc(sizeof(TJilPIMProgressEntry));
	if (entry == slim_nil) {
		JSCustom_RemoveMarkObject(thread, pix);
		JSCustom_DeleteJSThread(thread);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_NotifyFindAddressBookItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	entry->fState = SLIM_JIL_PIM_PROGRESSENTRY_STATE_START;
	entry->fIter = slim_nil;
	entry->fThread = thread;
	entry->fArrayObj = array_obj;
	entry->fArrayObjPix = pix;
	entry->fResultData = in_result_data;
	entry->fDeleteProc = in_del_proc;
	entry->fPIM = pim;

	param.fUserData = (slim_opaque)entry;
	param.fProgressProc = Jil_PIM_foundAddressBookItemsProgress;
	param.fFinalizeProc = Jil_PIM_foundAddressBookItemsFinalize;
	ret = JSCustom_AddProgressEntry(pane, &param);
	if (ret != SLIM_E_OK) {
		slim_memory_free(entry);
		JSCustom_RemoveMarkObject(thread, pix);
		JSCustom_DeleteJSThread(thread);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_NotifyFindAddressBookItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
Jil_PIM_createAddressBookItem(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TJilPIMObject pim;
	slim_opaque obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_PIM_createAddressBookItem",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 0);

	pim = (TJilPIMObject)in_object;
	obj = JSCustomObject_New(in_thread, SLIM_T("Widget.PIM.AddressBookItem"), (slim_opaque)pim);
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_createAddressBookItem", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	TJSCustomValue_SetObject(out_result, obj);
	JSCustom_JSObjectGCUnlock(in_thread, obj);

	return SLIM_E_OK;
}

static slim_int
Jil_PIM_findAddressBookItems(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TJilPIMObject pim;
	slim_opaque contact;
	TJilAddressBookItemInfo find_info;
	TJSCustomAsyncParam param;
	slim_pix pix;
	slim_int type, start, end, ret, index;
	slim_bool is_addobj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_PIM_findAddressBookItems",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 3);

	TJSCustomValue_SetUndefined(out_result);

	pim = (TJilPIMObject)in_object;

	is_addobj = slim_false;
	contact = slim_nil;
	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		contact = TJSCustomValue_Object(&in_argv[0]);
		if (Jil_AddressBookItem_IsAddressBookItemObject(in_thread, contact)) {
			is_addobj = slim_true;
		} else {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_PIM_findAddressBookItems",
							"in_argv[0] must be AddressBookItem Object");
		}
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_PIM_findAddressBookItems",
						"in_argv[0] must be OBJECT");
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		start = TJSCustomValue_Integer(&in_argv[1]);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_PIM_findAddressBookItems",
						"in_argv[1] must be INTEGER");
		start = -1;
	}

	type = TJSCustomValue_Type(&in_argv[2]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		end = TJSCustomValue_Integer(&in_argv[2]);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_PIM_findAddressBookItems",
						"in_argv[2] must be INTEGER");
		end = -1;
	}

	TJilAddressBookItemInfo_Initialize(&find_info);

	if (is_addobj) {
		ret = Jil_AddressBookItem_JSObjectToJilAddressBookItemInfo(contact, in_user_data, in_instance_id,
			in_thread, pim, &find_info);
		if (ret != SLIM_E_OK) {
			TJilAddressBookItemInfo_Finalize(&find_info);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_findAddressBookItems", "Failed");
			return ret;
		}
	}

	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = 0;
	param.fCustomObject = (slim_opaque)pim;
	param.fNotifyProc = Jil_PIM_NotifyFindAddressBookItems;
	param.fUserData = slim_nil;
	param.fUserDataDeleteProc = slim_nil;
	param.fAsyncMethodType = 0;

	pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
	if (pix == slim_pix_nil) {
		TJilAddressBookItemInfo_Finalize(&find_info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_findAddressBookItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	ret = slimJilPimObjectFindAddressBookItemsPeer(in_user_data, in_instance_id, &find_info,
							start, end, (slim_opaque)index);
	TJilAddressBookItemInfo_Finalize(&find_info);
	if (ret == SLIM_PEER_E_DENY) {
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("slimJilPimObjectFindAddressBookItemsPeer", "Denied");
		return SLIM_E_OK;
	}
	if (ret != SLIM_E_OK) {
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilPimObjectFindAddressBookItemsPeer", "Failed");
		return ret;
	}

	return SLIM_E_OK;
}

static slim_int
Jil_PIM_getAddressBookItem(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TJilAddressBookItemInfo info;
	TJilPIMObject pim;
	slim_char *id, *conv_id;
	slim_int type, ret, conv_len;
	slim_opaque obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_PIM_getAddressBookItem",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 1);

	TJSCustomValue_SetUndefined(out_result);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_PIM_getAddressBookItem",
						"in_argv[0] must be STRING");
		return SLIM_E_OK;
	}

	id = TJSCustomValue_String(&in_argv[0]);
	conv_id = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread, id, slim_strlen(id), &conv_len);
	if (conv_id == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_getAddressBookItem", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	pim = (TJilPIMObject)in_object;
	TJilAddressBookItemInfo_Initialize(&info);

	ret = Jil_AddressBookItem_ExtraAttrAlloc(pim, &info);
	if (ret != SLIM_E_OK) {
		slim_memory_free(conv_id);
		TJilAddressBookItemInfo_Finalize(&info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_getAddressBookItem", "Failed");
		return ret;
	}

	ret = slimJilPimObjectGetAddressBookItemPeer(in_user_data, in_instance_id, conv_id, &info);
	slim_memory_free(conv_id);
	switch (ret) {
	case SLIM_E_OK:
		obj = JSCustomObject_New(in_thread, SLIM_T("Widget.PIM.AddressBookItem"), (slim_opaque)pim);
		if (obj == slim_nil) {
			TJilAddressBookItemInfo_Finalize(&info);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_getAddressBookItem", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		ret = Jil_AddressBookItem_JilAddressBookItemInfoToJSObject(&info, in_user_data, in_instance_id, in_thread, (TJilPIMObject)in_object, &obj);
		TJilAddressBookItemInfo_Finalize(&info);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(in_thread, obj);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_getAddressBookItem", "Failed");
			return ret;
		}

		TJSCustomValue_SetObject(out_result, obj);
		JSCustom_JSObjectGCUnlock(in_thread, obj);
		break;
	case SLIM_PEER_E_DENY:
		TJilAddressBookItemInfo_Finalize(&info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("slimJilPimObjectGetAddressBookItemPeer", "Denied");
		return SLIM_E_OK;
	case SLIM_E_NOTFOUND:
		TJilAddressBookItemInfo_Finalize(&info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("slimJilPimObjectGetAddressBookItemPeer", "not found");
		return SLIM_E_OK;
	default:
		TJilAddressBookItemInfo_Finalize(&info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilPimObjectGetAddressBookItemPeer", "Failed");
		return ret;
	}

	return SLIM_E_OK;
}

static slim_int
Jil_PIM_getAddressBookItemsCount(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int num, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_PIM_getAddressBookItemsCount",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 0);

	ret = slimJilPimObjectGetAddressBookItemsCountPeer(in_user_data, in_instance_id, &num);
	if (ret == SLIM_PEER_E_DENY) {
		TJSCustomValue_SetUndefined(out_result);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("slimJilPimObjectGetAddressBookItemsCountPeer", "Denied");
		return SLIM_E_OK;
	}
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilPimObjectGetAddressBookItemsCountPeer", "Failed");
		return ret;
	}

	TJSCustomValue_SetInteger(out_result, num);

	return SLIM_E_OK;
}
#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */

slim_bool
Jil_PIM_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	slim_int i;
#if SLIM_JIL_PIM_METHODS > 0
	TJSCustomMethodInfo method_list[SLIM_JIL_PIM_METHODS];
	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JIL_PIM_METHODS);
#else
	TJSCustomMethodInfo *method_list;
	method_list = slim_nil;
#endif

	i = 0;
#ifdef SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM
	method_list[i].fName = SLIM_T("createAddressBookItem");
	method_list[i].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[i].fArgs = 0;
	method_list[i].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[i].fInvokeProc = Jil_PIM_createAddressBookItem;
	method_list[i].fFeature = SLIM_JIL_FEATURE_PIM_CREATEADDRESSBOOKITEM;
	i++;

	method_list[i].fName = SLIM_T("findAddressBookItems");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[i].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[i].fArgs = 3;
	method_list[i].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[i].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[i].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[i].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[i].fInvokeProc = Jil_PIM_findAddressBookItems;
	method_list[i].fFeature = SLIM_JIL_FEATURE_PIM_FINDADDRESSBOOKITEMS;
	i++;

	method_list[i].fName = SLIM_T("getAddressBookItem");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[i].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[i].fArgs = 1;
	method_list[i].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[i].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[i].fInvokeProc = Jil_PIM_getAddressBookItem;
	method_list[i].fFeature = SLIM_JIL_FEATURE_PIM_GETADDRESSBOOKITEM;
	i++;

	method_list[i].fName = SLIM_T("getAddressBookItemsCount");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[i].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[i].fArgs = 0;
	method_list[i].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[i].fInvokeProc = Jil_PIM_getAddressBookItemsCount;
	method_list[i].fFeature = SLIM_JIL_FEATURE_PIM_GETADDRESSBOOKITEMSCOUNT;
	i++;

#endif /* SLIM_CONFIG_USE_JIL_ADDRESSBOOKITEM */

	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_PIM_OBJECT_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_PIM_New;
	object_info.fDeleteProc = Jil_PIM_Delete;
	object_info.fMethods = SLIM_JIL_PIM_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JIL_PIM_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_PIM;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_PIM_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_PIM_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_PIM_Register", "widget.pim is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_PIM */

