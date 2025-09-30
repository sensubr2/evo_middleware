/*
	slim_bondi_task.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#ifdef SLIM_CONFIG_USE_BONDI
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

#ifdef SLIM_CONFIG_USE_BONDI_TASK

#define SLIM_BONDI_TASK_MANAGER SLIM_T("bondi.pim.task")
#define SLIM_BONDI_TASK_TASKLIST SLIM_T("bondi.pim.task.taskList")
#define SLIM_BONDI_TASK_TASK SLIM_T("bondi.pim.task.task")

#define SLIM_BONDI_TASK_MANAGER_METHODS 1
#define SLIM_BONDI_TASK_MANAGER_ATTRIBUTES 0

#define SLIM_BONDI_TASKLIST_METHODS 6
#define SLIM_BONDI_TASKLIST_ATTRIBUTES 0

#define SLIM_BONDI_TASK_METHODS 3
#define SLIM_BONDI_TASK_ATTRIBUTES 0

#define SLIM_BONDI_FEATURE_TASK SLIM_T("http://bondi.omtp.org/api/pim.task")
#define SLIM_BONDI_FEATURE_TASK_READ SLIM_T("http://bondi.omtp.org/api/pim.task.read")
#define SLIM_BONDI_FEATURE_TASK_WRITE SLIM_T("http://bondi.omtp.org/api/pim.task.write")

#define SLIM_BONDI_DEVICECAP_TASK_READ SLIM_T("pim.task.read")
#define SLIM_BONDI_DEVICECAP_TASK_WRITE SLIM_T("pim.task.write")

struct TBondiTaskListProperty_ {
	slim_bool fIsStandard;
	TJSCustomString fProperty;
};
typedef struct TBondiTaskListProperty_ TBondiTaskListProperty;

#define SLIM_BONDI_TASK_ATTRIBUTE_ID SLIM_T("id")
#define SLIM_BONDI_TASK_ATTRIBUTE_PRIORITY SLIM_T("priority")
#define SLIM_BONDI_TASK_ATTRIBUTE_NOTE SLIM_T("note")
#define SLIM_BONDI_TASK_ATTRIBUTE_SUMMARY SLIM_T("summary")
#define SLIM_BONDI_TASK_ATTRIBUTE_DUE SLIM_T("due")
#define SLIM_BONDI_TASK_ATTRIBUTE_STATUS SLIM_T("status")

#define SLIM_BONDI_TASK_ATTRIBUTE_MEMBERS 6
SLIM_PRIVATE SLIM_ROM slim_char *cSlimBondiTaskAttributeName[] = {
	SLIM_BONDI_TASK_ATTRIBUTE_ID,
	SLIM_BONDI_TASK_ATTRIBUTE_PRIORITY,
	SLIM_BONDI_TASK_ATTRIBUTE_NOTE,
	SLIM_BONDI_TASK_ATTRIBUTE_SUMMARY,
	SLIM_BONDI_TASK_ATTRIBUTE_DUE,
	SLIM_BONDI_TASK_ATTRIBUTE_STATUS
};

#define SLIM_JSCUSTOM_USER_OBJECT_BONDI_TASK_MEMBERS 6
SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_BondiTask[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_BONDI_TASK_ATTRIBUTE_ID, 2, SLIM_OFFSETOF(TBondiTaskInfo, fId), SLIM_BONDI_TASK_MEMBER_FLAG_ID, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_BONDI_TASK_ATTRIBUTE_PRIORITY, 8, SLIM_OFFSETOF(TBondiTaskInfo, fPriority), SLIM_BONDI_TASK_MEMBER_FLAG_PRIORITY, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_TASK_ATTRIBUTE_NOTE, 4, SLIM_OFFSETOF(TBondiTaskInfo, fNote), SLIM_BONDI_TASK_MEMBER_FLAG_NOTE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_TASK_ATTRIBUTE_SUMMARY, 7, SLIM_OFFSETOF(TBondiTaskInfo, fSummary), SLIM_BONDI_TASK_MEMBER_FLAG_SUMMARY, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_TIME, SLIM_BONDI_TASK_ATTRIBUTE_DUE, 3, SLIM_OFFSETOF(TBondiTaskInfo, fDue), SLIM_BONDI_TASK_MEMBER_FLAG_DUE, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_BONDI_TASK_ATTRIBUTE_STATUS, 6, SLIM_OFFSETOF(TBondiTaskInfo, fStatus), SLIM_BONDI_TASK_MEMBER_FLAG_STATUS, slim_false}
};

void
TBondiTaskInfo_Initialize(TBondiTaskInfo *self)
{
	self->fFlag = 0;
	self->fProperties = 0;
	self->fPropertyList = slim_nil;
	self->fId = -1;
	self->fStatus = -1;
	self->fPriority = -1;
	TJSCustomString_Initialize(&self->fNote);
	TJSCustomString_Initialize(&self->fSummary);
	self->fDue.day = -1;
	self->fDue.msec = -1;
}

void
TBondiTaskInfo_Finalize(TBondiTaskInfo *self)
{
	slim_int i;

	self->fFlag = 0;
	TJSCustomString_Finalize(&self->fNote);
	TJSCustomString_Finalize(&self->fSummary);

	if (self->fProperties > 0 && self->fPropertyList != slim_nil) {
		for (i = 0; i < self->fProperties; i++) {
			TJSCustomMapItemInfo_Finalize(&self->fPropertyList[i]);
		}
		slim_memory_free(self->fPropertyList);
	}
}

struct iTBondiTaskList_ {
	slim_opaque fJSObject;
	slim_opaque fAppHandle;
	slim_opaque fUserData;
	slim_opaque fIdentifier;
	TBrowserPane *fPane;
	slim_int fNotStandardPropertyKeys;
	slim_int fSupportedPropertyKeys;
	TBondiTaskListProperty *fSupportedPropertyKeyList;
	slim_pix fSupportedPropertyKeysPix;
	TJSCustomManager *fCustomManager;
};
typedef struct iTBondiTaskList_ iTBondiTaskList;
typedef struct iTBondiTaskList_ **TBondiTaskList;

#define TBondiTaskList_Lock(self)		((iTBondiTaskList *)slim_handle_lock((slim_handle)(self)))
#define TBondiTaskList_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiTaskList_Locate(self)	((iTBondiTaskList *)slim_handle_locate((slim_handle)(self)))
#define TBondiTaskList_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiTaskList_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fJSObject)))
#define TBondiTaskList_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fAppHandle)))
#define TBondiTaskList_UserData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fUserData)))
#define TBondiTaskList_Identifier(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fIdentifier)))
#define TBondiTaskList_Pane(self) ((TBrowserPane *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fPane)))
#define TBondiTaskList_NotStandardPropertyKeys(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fNotStandardPropertyKeys)))
#define TBondiTaskList_SupportedPropertyKeys(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fSupportedPropertyKeys)))
#define TBondiTaskList_SupportedPropertyKeyList(self) ((TBondiTaskListProperty *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fSupportedPropertyKeyList)))
#define TBondiTaskList_SupportedPropertyKeysPix(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fSupportedPropertyKeysPix)))
#define TBondiTaskList_JSCustomManager(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskList, fCustomManager)))

struct iTBondiTaskObject_ {
	TBondiTaskList fTaskList;
	slim_opaque fJSObject;
	slim_opaque fAppHandle;
	slim_bool fDeleteAppHandle; /* need call delete peer */
};
typedef struct iTBondiTaskObject_ iTBondiTaskObject;
typedef struct iTBondiTaskObject_ **TBondiTaskObject;

#define TBondiTaskObject_Lock(self)		((iTBondiTaskObject *)slim_handle_lock((slim_handle)(self)))
#define TBondiTaskObject_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiTaskObject_Locate(self)	((iTBondiTaskObject *)slim_handle_locate((slim_handle)(self)))
#define TBondiTaskObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiTaskObject_TaskList(self) ((TBondiTaskList)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskObject, fTaskList)))
#define TBondiTaskObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskObject, fJSObject)))
#define TBondiTaskObject_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskObject, fAppHandle)))
#define TBondiTaskObject_DeleteAppHandle(self) ((slim_bool)slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskObject, fDeleteAppHandle)))

struct TBondiTaskData_ {
	TBondiTaskList fTaskList;
	slim_opaque fAppHandle;
	slim_bool fDeleteAppHandle;
};
typedef struct TBondiTaskData_ TBondiTaskData;

static slim_int
Bondi_Task_IsStandardAttribute(slim_char *in_name)
{
	slim_int i;

	for (i = 0; i < SLIM_BONDI_TASK_ATTRIBUTE_MEMBERS; i++) {
		if (slim_ss_streq_cs(in_name, slim_strlen(in_name), (slim_char *)cSlimBondiTaskAttributeName[i])) {
			return slim_true;
		}
	}
	return slim_false;
}

static slim_int
Bondi_Task_JSObjectToBondiTaskInfo(slim_opaque in_js_obj, slim_opaque in_user_data,
				slim_opaque in_instance_id, slim_opaque in_thread, TBondiTaskInfo *inout_info)
{
	slim_int i, ret;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_BONDI_TASK_MEMBERS; i++) {
		ret = JSCustom_GetJSObjectProperty(in_js_obj, in_user_data, in_instance_id, in_thread,
							(TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_BondiTask[i],
							slim_true, (TJSCustom_UserObjectBase*)inout_info);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}
	return SLIM_E_OK;

}

static slim_int
Bondi_Task_BondiTaskInfoToJSObject(TBondiTaskInfo *in_info, slim_opaque in_user_data,
				slim_opaque in_instance_id,	slim_opaque in_thread, slim_opaque *out_js_obj)
{
	slim_int i, ret;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_BONDI_TASK_MEMBERS; i++) {
		ret = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase*)in_info, in_user_data, in_instance_id,
							in_thread, (TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_BondiTask[i],
							out_js_obj);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}
	return SLIM_E_OK;

}

static slim_int
TBondiTaskInfo_SetAttribute(TBondiTaskInfo *self, TBondiTaskList in_task_list, slim_opaque in_obj,
						slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_thread)
{
	TBondiTaskListProperty *property_list;
	slim_int ret, properties, num, i, j;
	slim_char *str;

	self->fTaskListIdentifier = TBondiTaskList_Identifier(in_task_list);
	ret = Bondi_Task_JSObjectToBondiTaskInfo(in_obj, in_user_data, in_instance_id, in_thread, self);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiTaskInfo_SetAttribute", "Failed");
		return ret;
	}

	properties = TBondiTaskList_SupportedPropertyKeys(in_task_list);
	num = TBondiTaskList_NotStandardPropertyKeys(in_task_list);
	if (num <= 0) {
		JSCUSTOM_ASSERT(num == 0);
		return SLIM_E_OK;
	}
	self->fPropertyList = slim_memory_alloc(sizeof(TJSCustomMapItemInfo) * num);
	if (self->fPropertyList == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiTaskInfo_SetAttribute", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	
	property_list = TBondiTaskList_SupportedPropertyKeyList(in_task_list);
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
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiTaskInfo_SetAttribute", "Failed");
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
TBondiTaskInfo_ToJSObject(TBondiTaskInfo *self, TBondiTaskList in_task_list, slim_opaque in_user_data,
							 slim_opaque in_instance_id, slim_opaque in_thread, slim_opaque *out_obj)
{
	slim_int ret, i, conv_len;
	slim_char *name, *property, *conv_name, *conv_property;

	ret = Bondi_Task_BondiTaskInfoToJSObject(self, in_user_data, in_instance_id, in_thread, out_obj);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiTaskInfo_ToJSObject", "Failed");
		return ret;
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
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiTaskInfo_ToJSObject", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		conv_property = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread,
							property, slim_strlen(property), &conv_len);
		if (conv_property == slim_nil) {
			slim_memory_free(conv_name);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiTaskInfo_ToJSObject", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		ret = JSCustom_JSObject_PutCS_CS(*out_obj, in_thread, conv_name, conv_property, slim_false);
		slim_memory_free(conv_property);
		slim_memory_free(conv_name);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiTaskInfo_ToJSObject", "Insufficient memory");
			return ret;
		}
	}

	return SLIM_E_OK;
}

static slim_bool
TBondiTaskList_CheckSupportedPropertyKey(TBondiTaskList self, slim_char *in_key)
{
	TBondiTaskListProperty *property_list;
	slim_int num, i;
	slim_char *key;

	property_list = TBondiTaskList_SupportedPropertyKeyList(self);
	num = TBondiTaskList_SupportedPropertyKeys(self);

	for (i = 0; i < num; i++) {
		key = TJSCustomString_String(&property_list[i].fProperty);
		if (slim_ss_streq_cs(in_key, slim_strlen(in_key), key)) {
			return slim_true;
		}
	}

	return slim_false;
}

static void
TBondiTaskObject_SetDeleteAppHandle(TBondiTaskObject self, slim_bool in_delete)
{
	iTBondiTaskObject *iself;

	iself = TBondiTaskObject_Locate(self);
	iself->fDeleteAppHandle = in_delete;
	TBondiTaskObject_Unlocate(self);
}

static void
TBondiTaskObject_SetAppHandle(TBondiTaskObject self, slim_opaque in_app_handle)
{
	iTBondiTaskObject *iself;

	iself = TBondiTaskObject_Locate(self);
	iself->fAppHandle = in_app_handle;
	TBondiTaskObject_Unlocate(self);
}

static slim_int
Bondi_Task_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiTaskObject obj;
	iTBondiTaskObject *iobj;
	TBondiTaskData *custom_data;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Task_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	custom_data = (TBondiTaskData *)in_custom_data;

	obj = (TBondiTaskObject)slim_handle_alloc(sizeof(iTBondiTaskObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Task_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	iobj = TBondiTaskObject_Locate(obj);
	iobj->fTaskList = custom_data->fTaskList;
	iobj->fJSObject = in_js_object;
	iobj->fAppHandle = custom_data->fAppHandle;
	iobj->fDeleteAppHandle = custom_data->fDeleteAppHandle;
	TBondiTaskObject_Unlocate(obj);

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
}

static void
Bondi_Task_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiTaskObject task;
	slim_bool need_delete;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Task_Delete", "Custom Object (%08X)", in_object);

	task = (TBondiTaskObject)in_object;

	need_delete = TBondiTaskObject_DeleteAppHandle(task);
	if (need_delete) {
		app_handle = TBondiTaskObject_AppHandle(task);
		slimBondiTaskDeletePeer(in_user_data, app_handle);
	}

	slim_handle_free((slim_handle)task);
}

static slim_int
Bondi_Task_getProperty(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiTaskObject task;
	TBondiTaskList task_list;
	slim_int type, ret;
	slim_char *key;
	slim_opaque error_obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Task_getProperty",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	task = (TBondiTaskObject)in_object;
	task_list = TBondiTaskObject_TaskList(task);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		goto arg_error;
	}

	key = TJSCustomValue_String(&in_argv[0]);

	if (!TBondiTaskList_CheckSupportedPropertyKey(task_list, key)) {
		goto arg_error;
	}

	ret = JSCustom_JSObject_Get(TBondiTaskObject_JSObject(task), in_thread, key, out_result);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Task_getProperty", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */

	return ret;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Task_getProperty", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Task_getProperty", "Argument error");

	return SLIM_E_OK;
}

static slim_int
Bondi_Task_getSupportedPropertyKeys(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiTaskObject task;
	TBondiTaskList task_list;
	slim_opaque array_obj;
	slim_pix pix;
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Task_getSupportedPropertyKeys",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	task = (TBondiTaskObject)in_object;
	task_list = TBondiTaskObject_TaskList(task);

	pix = TBondiTaskList_SupportedPropertyKeysPix(task_list);
	JSCUSTOM_ASSERT(pix != slim_pix_nil);
	array_obj = JSCustom_GetMarkObject(in_thread, pix);

	TJSCustomValue_SetObject(out_result, array_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Task_setProperty(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiTaskObject task;
	TBondiTaskList task_list;
	slim_int type, ret;
	slim_char *key, *value;
	slim_opaque error_obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Task_setProperty",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 2);

	task = (TBondiTaskObject)in_object;
	task_list = TBondiTaskObject_TaskList(task);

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

	if (!TBondiTaskList_CheckSupportedPropertyKey(task_list, key)) {
		goto arg_error;
	}

	ret = JSCustom_JSObject_PutCS_CS(TBondiTaskObject_JSObject(task), in_thread, key, value, slim_false);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Task_setProperty", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */

	TJSCustomValue_SetUndefined(out_result);

	return ret;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Task_setProperty", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Task_getProperty", "Argument error");

	return SLIM_E_OK;

	return SLIM_E_OK;
}

static slim_bool
Bondi_Task_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_TASK_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_TASK_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getProperty");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fInvokeProc = Bondi_Task_getProperty;

	method_list[1].fName = SLIM_T("getSupportedPropertyKeys");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 0;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fInvokeProc = Bondi_Task_getSupportedPropertyKeys;

	method_list[2].fName = SLIM_T("setProperty");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 2;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[2].fInvokeProc = Bondi_Task_setProperty;

	object_info.fName = SLIM_T("Task");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Bondi_Task_New;
	object_info.fDeleteProc = Bondi_Task_Delete;
	object_info.fMethods = SLIM_BONDI_TASK_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_TASK_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_TASK_TASK, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Task_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_Task_Register", "bondi.pim.task.task is registered");
	return slim_true;
}

/* TaskList */

enum {
	SLIM_BONDI_TASKLIST_ASYNC_TYPE_ADDTASK = 0,
	SLIM_BONDI_TASKLIST_ASYNC_TYPE_UPDATETASK,
	SLIM_BONDI_TASKLIST_ASYNC_TYPE_DELETETASK,
	SLIM_BONDI_TASKLIST_ASYNC_TYPE_CLEARTASKS,
	SLIM_BONDI_TASKLIST_ASYNC_TYPE_FINDTASKS,
	SLIM_BONDI_TASKLIST_ASYNC_TYPES
};

#define	SLIM_BONDI_TASKLIST_METHOD_ADDTASK SLIM_BONDI_TASKLIST_ASYNC_TYPE_ADDTASK
#define	SLIM_BONDI_TASKLIST_METHOD_UPDATETASK SLIM_BONDI_TASKLIST_ASYNC_TYPE_UPDATETASK
#define	SLIM_BONDI_TASKLIST_METHOD_DELETETASK SLIM_BONDI_TASKLIST_ASYNC_TYPE_DELETETASK
#define	SLIM_BONDI_TASKLIST_METHOD_CLEARTASKS SLIM_BONDI_TASKLIST_ASYNC_TYPE_CLEARTASKS
#define	SLIM_BONDI_TASKLIST_METHOD_FINDTASKS SLIM_BONDI_TASKLIST_ASYNC_TYPE_FINDTASKS

static slim_int
TBondiTaskList_FoundTask(TBondiTaskList self, slim_opaque in_fobj, slim_opaque in_result_data)
{
	TBrowserPane *pane;
	slim_opaque user_data, instance_id, iter;
	slim_opaque thread, array_obj, app_handle, obj;
	TBondiTaskData custom_data;
	TBondiTaskInfo info;
	TJSCustomValue value;
	slim_int ret, num, i;
	slim_word index;

	user_data = TBondiTaskList_UserData(self);
	pane = TBondiTaskList_Pane(self);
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

	ret = slimBondiTaskListStartEnumerateTaskPeer(user_data, instance_id, in_result_data, &iter);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(thread, array_obj);
		JSCustom_DeleteJSThread(thread);
		return ret;
	}

	for (;;) {
		TBondiTaskInfo_Initialize(&info);
		num = TBondiTaskList_NotStandardPropertyKeys(self);
		if (num > 0) {
			info.fPropertyList = slim_memory_alloc(sizeof(TJSCustomMapItemInfo) * num);
			if (info.fPropertyList == slim_nil) {
				TBondiTaskInfo_Finalize(&info);
				slimBondiTaskListEndEnumerateTaskPeer(user_data, instance_id, in_result_data, iter);
				JSCustom_JSObjectGCUnlock(thread, array_obj);
				JSCustom_DeleteJSThread(thread);
				return SLIM_E_NOMEM;
			}
			for (i = 0; i < num; i++) {
				TJSCustomMapItemInfo_Initialize(&info.fPropertyList[i]);
			}
		}
		info.fProperties = num;
		ret = slimBondiTaskListNextTaskPeer(user_data, instance_id, in_result_data, &iter, &info, &app_handle);
		if (ret == SLIM_E_NOTFOUND) {
			TBondiTaskInfo_Finalize(&info);
			break;
		}
		if (ret != SLIM_E_OK) {
			TBondiTaskInfo_Finalize(&info);
			slimBondiTaskListEndEnumerateTaskPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return ret;
		}

		custom_data.fAppHandle = app_handle;
		custom_data.fTaskList = self;
		custom_data.fDeleteAppHandle = slim_false;

		obj = JSCustomObject_New(thread, SLIM_BONDI_TASK_TASK, (slim_opaque)&custom_data);
		if (obj == slim_nil) {
			TBondiTaskInfo_Finalize(&info);
			slimBondiTaskListEndEnumerateTaskPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return SLIM_E_NOMEM;
		}

		ret = TBondiTaskInfo_ToJSObject(&info, self, user_data, instance_id, thread, &obj);
		TBondiTaskInfo_Finalize(&info);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(thread, obj);
			slimBondiTaskListEndEnumerateTaskPeer(user_data, instance_id, in_result_data, iter);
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
			slimBondiTaskListEndEnumerateTaskPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return ret;
		}
	}
	slimBondiTaskListEndEnumerateTaskPeer(user_data, instance_id, in_result_data, iter);

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, array_obj);
	ret = JSCustom_InvokeCallback(thread, in_fobj, &value, 1);
	TJSCustomValue_Finalize(&value);

	if (ret != SLIM_E_OK) {
		JSCustom_DeleteJSThread(thread);
	}

	JSCustom_JSObjectGCUnlock(thread, array_obj);

	return ret;
}

static slim_int
TBondiTaskList_NotifySuccess(TBondiTaskList self, slim_opaque in_fobj, slim_int in_type, slim_opaque in_result_data)
{
	TBrowserPane *pane;
	slim_int result;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	pane = TBondiTaskList_Pane(self);;
	JSCUSTOM_ASSERT(pane != slim_nil);

	switch (in_type) {
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_FINDTASKS:
		return TBondiTaskList_FoundTask(self, in_fobj, in_result_data);
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_CLEARTASKS:
		JSCUSTOM_ASSERT(in_result_data == slim_nil);
		result = SLIM_E_OK;
		break;
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_ADDTASK:
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_UPDATETASK:
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_DELETETASK:
	default:
		JSCUSTOM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	result = TBrowserPane_InvokeCallback(pane, in_fobj, slim_nil, 0);

	return result;
}

static slim_int
TBondiTaskList_NotifyError(TBondiTaskList self, slim_opaque in_fobj, slim_int in_type)
{
	TBrowserPane *pane;
	slim_char *message;
	slim_int result;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	pane = TBondiTaskList_Pane(self);
	JSCUSTOM_ASSERT(pane != slim_nil);

	switch (in_type) {
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_CLEARTASKS:
		message = SLIM_T("Cannot clear tasks");
		break;
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_FINDTASKS:
		message = SLIM_T("Cannot find tasks");
		break;
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_ADDTASK:
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_UPDATETASK:
	case SLIM_BONDI_TASKLIST_ASYNC_TYPE_DELETETASK:
	default:
		JSCUSTOM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	result = TBrowserPane_InvokeErrorCallback(pane, in_fobj,
				SLIM_T("Error"), message, -1/* no code property */);

	return result;
}

static slim_int
Bondi_TaskList_NotifyCallback(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_int in_notify_type,
					slim_opaque in_result_data, JSCustomNotifyAsyncResultData_DeleteProc in_proc)
{
	TBondiTaskList task_list;
	slim_handle func_list;
	slim_opaque *func_obj;
	slim_int type, ret;

	task_list = (TBondiTaskList)in_obj;
	func_list = TJSCustomAsyncInfo_FuncObjList(in_info);
	JSCUSTOM_ASSERT(func_list != slim_nil);
	type = TJSCustomAsyncInfo_AsyncMethodType(in_info);

	func_obj = (slim_opaque *)slim_handle_lock(func_list);

	if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_SUCCESS) {
		ret = TBondiTaskList_NotifySuccess(task_list, func_obj[0], type, in_result_data);
	} else if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_ERROR) {
		ret = TBondiTaskList_NotifyError(task_list, func_obj[1], type);
	} else {
		JSCUSTOM_ASSERT(slim_false);
		ret = SLIM_E_OK;
	}

	slim_handle_unlock(func_list);

	return ret;
}

static slim_int
Bondi_TaskList_Cancel(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_opaque in_thread,
					 TJSCustomValue *out_result)
{
	/* Not do anything. */
	TJSCustomValue_SetBoolean(out_result, slim_true);

	return SLIM_E_OK;
}

static TBondiTaskListProperty *
Bondi_TaskList_GetSupportedPropertyKeys(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_thread, slim_opaque in_app_handle,
						slim_int *out_num, slim_int *out_notstandard_num)
{
	TBondiTaskListProperty *conv_propertys;
	TJSCustomString *propertys;
	slim_char *str, *conv_str;
	slim_int num, ret, i, j, len, conv_len;
	slim_bool standard;

	ret = slimBondiTaskListSupportedPropertyPeer(in_user_data, in_instance_id, in_app_handle, slim_nil, &num);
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

	ret = slimBondiTaskListSupportedPropertyPeer(in_user_data, in_instance_id, in_app_handle, propertys, &num);
	if (ret != SLIM_E_OK || num <= 0) {
		goto error_0;
	}

	conv_propertys = slim_memory_alloc(sizeof(TBondiTaskListProperty) * num);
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
		standard = Bondi_Task_IsStandardAttribute(str);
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
Bondi_TaskList_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiTaskList task_list;
	iTBondiTaskList *itask_list;
	TBrowserPane *pane;
	slim_opaque identifier, app_handle, array_obj;
	slim_int ret, num, notstandard_num, i;
	slim_word index;
	TBondiTaskListProperty *properties;
	slim_pix pix;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_TaskList_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	task_list = (TBondiTaskList)slim_handle_alloc(sizeof(iTBondiTaskList));
	if (task_list == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	pane = JSCustom_GetBrowserPane(in_thread);
	identifier = in_custom_data;

	ret = slimBondiTaskListNewPeer(in_user_data, in_instance_id, TBrowserPane_BrowserWindow(pane),
						in_custom_data, &app_handle);
	if (ret != SLIM_E_OK) {
		slim_handle_free((slim_handle)task_list);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_New", "Failed");
		return ret;
	}

	properties = Bondi_TaskList_GetSupportedPropertyKeys(in_user_data, in_instance_id, in_thread,
									app_handle, &num, &notstandard_num);
	if (properties == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error_0;
	}

	array_obj = JSCustom_ArrayObject_New(in_thread);
	if (array_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error_1;
	}

	for (i = 0; i < num; i++) {
		ret = JSCustom_ArrayObject_Append(array_obj, in_thread, (TJSCustomValue *)&properties[i].fProperty, &index);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_New", "Failed");
			goto error_2;
		}
	}

	pix = JSCustom_AddMarkObject(in_thread, array_obj);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error_2;
	}
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);

	itask_list = TBondiTaskList_Locate(task_list);
	itask_list->fJSObject = in_js_object;
	itask_list->fAppHandle = app_handle;
	itask_list->fUserData = in_user_data;
	itask_list->fPane = pane;
	itask_list->fIdentifier = identifier;
	itask_list->fNotStandardPropertyKeys = notstandard_num;
	itask_list->fSupportedPropertyKeys = num;
	itask_list->fSupportedPropertyKeyList = properties;
	itask_list->fSupportedPropertyKeysPix = pix;
	itask_list->fCustomManager = JSCustom_GetCustomManager(in_thread);
	TBondiTaskList_Unlocate(task_list);

	*out_object = (slim_opaque)task_list;

	return SLIM_E_OK;
error_2:
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);
error_1:
	for (i = 0; i < num; i++) {
		TJSCustomString_Finalize(&properties[i].fProperty);
	}
	slim_memory_free(properties);
error_0:
	slimBondiTaskListDeletePeer(in_user_data, app_handle);
	slim_handle_free((slim_handle)task_list);

	return ret;
}

static void
Bondi_TaskList_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiTaskList task_list;
	iTBondiTaskList *itask_list;
	slim_int i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_TaskList_Delete", "Custom Object (%08X)", in_object);

	task_list = (TBondiTaskList)in_object;

	itask_list = TBondiTaskList_Locate(task_list);

	if (itask_list->fSupportedPropertyKeys != 0 && itask_list->fSupportedPropertyKeyList != slim_nil) {
		for (i = 0; i < itask_list->fSupportedPropertyKeys; i++) {
			TJSCustomString_Finalize(&itask_list->fSupportedPropertyKeyList[i].fProperty);
		}
		slim_memory_free(itask_list->fSupportedPropertyKeyList);
	}
	if (itask_list->fSupportedPropertyKeysPix != slim_pix_nil) {
		TJSCustomManager_RemoveMarkItem(itask_list->fCustomManager, itask_list->fSupportedPropertyKeysPix);
	}

	slimBondiTaskListDeletePeer(in_user_data, itask_list->fAppHandle);

	TBondiTaskList_Unlocate(task_list);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Bondi_TaskList_createTask(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiTaskList task_list;
	TBondiTaskData custom_data;
	TBondiTaskListProperty *property_list;
	slim_opaque options, task_obj, error_obj;
	slim_char *property;
	slim_int type, ret, keys, i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_TaskList_createTask",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	task_list = (TBondiTaskList)in_object;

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

	custom_data.fTaskList = task_list;
	custom_data.fAppHandle = slim_nil;
	custom_data.fDeleteAppHandle = slim_false;
	task_obj = JSCustomObject_New(in_thread, SLIM_BONDI_TASK_TASK, (slim_opaque)&custom_data);
	if (task_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_createTask", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	keys = TBondiTaskList_SupportedPropertyKeys(task_list);
	property_list = TBondiTaskList_SupportedPropertyKeyList(task_list);
	for (i = 0; i < keys; i++) {
		property = TJSCustomString_String(&property_list[i].fProperty);
		JSCUSTOM_ASSERT(property != slim_nil);
		ret = JSCustom_JSObject_PutCS_JSObject(task_obj, in_thread, property, options, slim_false);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(in_thread, task_obj);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_createTask", "Failed");
			return ret;
		}
	}

	TJSCustomValue_SetObject(out_result, task_obj);
	JSCustom_JSObjectGCUnlock(in_thread, task_obj);

	return SLIM_E_OK;
arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_createTask", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_TaskList_addTask(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiTaskList task_list;
	TBondiTaskInfo task_info;
	slim_opaque task_obj, error_obj;
	TJSCustomValue value;
	TBondiTaskObject task;
	slim_opaque task_list_app_handle, task_app_handle;
	slim_int type, ret;
	TBrowserWindow *window;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_TaskList_addTask",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	task_list = (TBondiTaskList)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		task_obj = TJSCustomValue_Object(&in_argv[0]);
	} else {
		goto arg_error;
	}

	JSCUSTOM_ASSERT(task_obj != slim_nil);
	task = (TBondiTaskObject)TJSCustomObject_CustomObject(in_thread, task_obj);
	if (task == slim_nil || task_list != TBondiTaskObject_TaskList(task)) {
		goto arg_error;
	}

	TBondiTaskInfo_Initialize(&task_info);

	ret = TBondiTaskInfo_SetAttribute(&task_info, task_list, task_obj, in_user_data,
										in_instance_id, in_thread);
	if (ret != SLIM_E_OK) {
		TBondiTaskInfo_Finalize(&task_info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_addTask", "Failed");
		return ret;
	}

	window = TBrowserPane_BrowserWindow(TBondiTaskList_Pane(task_list));
	ret = slimBondiTaskNewPeer(in_user_data, in_instance_id, window,
					&task_info, &task_app_handle);
	TBondiTaskInfo_Finalize(&task_info);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiTaskNewPeer", "Failed");
		return ret;
	}
	TBondiTaskObject_SetDeleteAppHandle(task, slim_true);
	TBondiTaskObject_SetAppHandle(task, task_app_handle);

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetInteger(&value, task_info.fId);
	ret = JSCustom_JSObject_PutCS_CustomValue(task_obj, in_thread, SLIM_BONDI_TASK_ATTRIBUTE_ID,
												&value, slim_true);
	TJSCustomValue_Finalize(&value);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_addTask", "Failed");
		return ret;
	}

	task_list_app_handle = TBondiTaskList_AppHandle(task_list);
	ret = slimBondiTaskListAddTaskPeer(in_user_data, in_instance_id, task_list_app_handle,
							task_app_handle);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiTaskListAddTaskPeer", "Failed");
		return ret;
	}

	/* Don't call slimBondiTaskDeletePeer */
	TBondiTaskObject_SetDeleteAppHandle(task, slim_false);

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_addTask", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_TaskList_updateTask(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiTaskList task_list;
	TBondiTaskInfo task_info;
	slim_opaque task_obj, error_obj;
	TBondiTaskObject task;
	slim_opaque task_list_app_handle, task_app_handle;
	slim_int type, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_TaskList_updateTask",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	task_list = (TBondiTaskList)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		task_obj = TJSCustomValue_Object(&in_argv[0]);
	} else {
		goto arg_error;
	}

	JSCUSTOM_ASSERT(task_obj != slim_nil);
	task = (TBondiTaskObject)TJSCustomObject_CustomObject(in_thread, task_obj);
	if (task == slim_nil || task_list != TBondiTaskObject_TaskList(task)) {
		goto arg_error;
	}

	task_app_handle = TBondiTaskObject_AppHandle(task);
	if (task_app_handle == slim_nil) {
		goto arg_error;
	}

	TBondiTaskInfo_Initialize(&task_info);

	ret = TBondiTaskInfo_SetAttribute(&task_info, task_list, task_obj, in_user_data,
										in_instance_id, in_thread);
	if (ret != SLIM_E_OK) {
		TBondiTaskInfo_Finalize(&task_info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_updateTask", "Failed");
		return ret;
	}

	task_list_app_handle = TBondiTaskList_AppHandle(task_list);
	ret = slimBondiTaskListUpdateTaskPeer(in_user_data, in_instance_id, task_list_app_handle,
						task_app_handle, &task_info);
	TBondiTaskInfo_Finalize(&task_info);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiTaskListUpdateTaskPeer", "Failed");
		return ret;
	}

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_updateTask", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_TaskList_deleteTask(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiTaskList task_list;
	slim_opaque task_obj, error_obj;
	TBondiTaskObject task;
	slim_opaque task_list_app_handle, task_app_handle;
	slim_int type, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_TaskList_deleteTask",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	task_list = (TBondiTaskList)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		task_obj = TJSCustomValue_Object(&in_argv[0]);
	} else {
		goto arg_error;
	}

	JSCUSTOM_ASSERT(task_obj != slim_nil);
	task = (TBondiTaskObject)TJSCustomObject_CustomObject(in_thread, task_obj);
	if (task == slim_nil || task_list != TBondiTaskObject_TaskList(task)) {
		goto arg_error;
	}

	task_app_handle = TBondiTaskObject_AppHandle(task);
	if (task_app_handle == slim_nil) {
		goto arg_error;
	}

	task_list_app_handle = TBondiTaskList_AppHandle(task_list);
	ret = slimBondiTaskListDeleteTaskPeer(in_user_data, in_instance_id, task_list_app_handle,
						task_app_handle);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiTaskListUpdateTaskPeer", "Failed");
		return ret;
	}

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_deleteTask", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_TaskList_Method(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
						 slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv,
						 TJSCustomValue *out_result, slim_int in_method)
{
	TBondiTaskList task_list;
	TBondiTaskInfo task_info;
	slim_opaque obj_list[2], task_obj, cancel_obj;
	TJSCustomAsyncParam param;
	slim_opaque error_obj, task_list_app_handle;
	slim_int type, ret, index;
	slim_pix pix;

	JSCUSTOM_ASSERT(in_method == SLIM_BONDI_TASKLIST_METHOD_CLEARTASKS ||
					in_method == SLIM_BONDI_TASKLIST_METHOD_FINDTASKS);

	task_obj = slim_nil;
	task_list = (TBondiTaskList)in_object;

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

	if (in_method == SLIM_BONDI_TASKLIST_METHOD_FINDTASKS) {
		type = TJSCustomValue_Type(&in_argv[2]);
		if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
			task_obj = TJSCustomValue_Object(&in_argv[2]);
		} else if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL ||
				   type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED ||
				   type == SLIM_JSCUSTOMVALUE_TYPE_DEFAULT) {
			task_obj = slim_nil;
		} else {
			goto arg_error;
		}

		if (task_obj != slim_nil) {
			TBondiTaskInfo_Initialize(&task_info);
			ret = TBondiTaskInfo_SetAttribute(&task_info, task_list, task_obj, in_user_data,
												in_instance_id, in_thread);
			if (ret != SLIM_E_OK) {
				TBondiTaskInfo_Finalize(&task_info);
				goto error_0;
			}
		}
	}

	task_list_app_handle = TBondiTaskList_AppHandle(task_list);

	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = in_method;
	param.fCustomObject = in_object;
	param.fCustomJSObject = TBondiTaskList_JSObject(task_list);
	param.fAppHandle = task_list_app_handle;
	param.fFuncObjs = 2;
	param.fFuncObj = obj_list;
	param.fNotifyProc = Bondi_TaskList_NotifyCallback;
	param.fPendingProc = Bondi_TaskList_Cancel;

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
	case SLIM_BONDI_TASKLIST_METHOD_CLEARTASKS:
		ret = slimBondiTaskListClearTasksPeer(in_user_data, in_instance_id, task_list_app_handle,
							(slim_opaque)index);
		break;
	case SLIM_BONDI_TASKLIST_METHOD_FINDTASKS:
		if (task_obj != slim_nil) {
			ret = slimBondiTaskListFindTasksPeer(in_user_data, in_instance_id, task_list_app_handle,
								&task_info, (slim_opaque)index);
			TBondiTaskInfo_Finalize(&task_info);
		} else {
			ret = slimBondiTaskListFindTasksPeer(in_user_data, in_instance_id, task_list_app_handle,
								slim_nil, (slim_opaque)index);
		}
		break;
	default:
		JSCUSTOM_ASSERT(slim_false);
		ret = SLIM_E_GENERIC;
		break;
	}
	if (ret != SLIM_E_OK) {
		goto error_2;
	}

	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
	TJSCustomValue_SetObject(out_result, cancel_obj);

	return SLIM_E_OK;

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

error_2:
	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
error_1:
	JSCustom_DeleteAsyncInfo(in_thread, pix);
error_0:
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	{
		switch (in_method) {
		case SLIM_BONDI_TASKLIST_METHOD_CLEARTASKS:
			if (ret == SLIM_E_NOMEM) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_clearTasks", "Insufficient memory");
			} else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_clearTasks", "Failed");
			}
			break;
		case SLIM_BONDI_TASKLIST_METHOD_FINDTASKS:
			if (ret == SLIM_E_NOMEM) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_findTasks", "Insufficient memory");
			} else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_findTasks", "Failed");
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
Bondi_TaskList_clearTasks(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_TaskList_clearTasks",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 2);

	return Bondi_TaskList_Method(in_user_data, in_instance_id, in_object, in_thread, in_argc, 
							in_argv, out_result, SLIM_BONDI_TASKLIST_METHOD_CLEARTASKS);
}

static slim_int
Bondi_TaskList_findTasks(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_TaskList_findTasks",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 3);

	return Bondi_TaskList_Method(in_user_data, in_instance_id, in_object, in_thread, in_argc, 
							in_argv, out_result, SLIM_BONDI_TASKLIST_METHOD_FINDTASKS);
}

static slim_bool
Bondi_TaskList_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_TASKLIST_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_TASKLIST_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("createTask");
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Bondi_TaskList_createTask;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_TASK_WRITE;

	method_list[1].fName = SLIM_T("addTask");
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[1].fInvokeProc = Bondi_TaskList_addTask;
	method_list[1].fFeature = SLIM_BONDI_FEATURE_TASK_WRITE;

	method_list[2].fName = SLIM_T("updateTask");
	method_list[2].fArgs = 1;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[2].fInvokeProc = Bondi_TaskList_updateTask;
	method_list[2].fFeature = SLIM_BONDI_FEATURE_TASK_WRITE;

	method_list[3].fName = SLIM_T("deleteTask");
	method_list[3].fArgs = 1;
	method_list[3].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[3].fInvokeProc = Bondi_TaskList_deleteTask;
	method_list[3].fFeature = SLIM_BONDI_FEATURE_TASK_WRITE;

	method_list[4].fName = SLIM_T("clearTasks");
	method_list[4].fArgs = 2;
	method_list[4].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fInvokeProc = Bondi_TaskList_clearTasks;
	method_list[4].fFeature = SLIM_BONDI_FEATURE_TASK_WRITE;

	method_list[5].fName = SLIM_T("findTasks");
	method_list[5].fArgs = 3;
	method_list[5].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fInvokeProc = Bondi_TaskList_findTasks;
	method_list[5].fFeature = SLIM_BONDI_FEATURE_TASK_READ;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = 1;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_TASK_WRITE;

	method_list[1].fDeviceCaps = 1;
	method_list[1].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_TASK_WRITE;

	method_list[2].fDeviceCaps = 1;
	method_list[2].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_TASK_WRITE;

	method_list[3].fDeviceCaps = 1;
	method_list[3].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_TASK_WRITE;

	method_list[4].fDeviceCaps = 1;
	method_list[4].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_TASK_WRITE;

	method_list[5].fDeviceCaps = 1;
	method_list[5].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_TASK_READ;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* no attribute */

	object_info.fName = SLIM_T("TaskList");
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Bondi_TaskList_New;
	object_info.fDeleteProc = Bondi_TaskList_Delete;
	object_info.fMethods = SLIM_BONDI_TASKLIST_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_TASKLIST_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_TASK;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_TASK_TASKLIST, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskList_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_TaskList_Register", "bondi.pim.task.taskList is registered");
	return slim_true;
}

/* Task Manager */

#define SLIM_BONDI_TASKLIST_CONSATTRIBUTES 6
SLIM_PRIVATE SLIM_ROM TJSCustomConstAttributeInfo cSlimConstAttributeInfo_BondiTaskList[] = {
	{SLIM_T("HIGH_PRIORITY"), 13, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_TASK_HIGH_PRIORITY},
	{SLIM_T("MEDIUM_PRIORITY"), 15, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_TASK_MEDIUM_PRIORITY},
	{SLIM_T("LOW_PRIORITY"), 12, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_TASK_LOW_PRIORITY},
	{SLIM_T("STATUS_DONE"), 11, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_TASK_STATUS_DONE},
	{SLIM_T("STATUS_PENDING"), 14, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_TASK_STATUS_PENDING},
	{SLIM_T("STATUS_ONGOING"), 14, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_TASK_STATUS_ONGOING}
};

struct iTBondiTaskManager_ {
	slim_opaque fAppHandle;
	TJSCustomManager *fCustomManager;
	slim_pix fTaskListsPix;
};
typedef struct iTBondiTaskManager_ iTBondiTaskManager;
typedef struct iTBondiTaskManager_ **TBondiTaskManager;

#define TBondiTaskManager_Lock(self)		((iTBondiTaskManager *)slim_handle_lock((slim_handle)(self)))
#define TBondiTaskManager_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiTaskManager_Locate(self)	((iTBondiTaskManager *)slim_handle_locate((slim_handle)(self)))
#define TBondiTaskManager_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiTaskManager_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskManager, fAppHandle)))
#define TBondiTaskManager_JSCustomManager(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskManager, fCustomManager)))
#define TBondiTaskManager_TaskListsPix(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiTaskManager, fTaskListsPix)))

static slim_int
Bondi_TaskManager_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiTaskManager manager;
	iTBondiTaskManager *imanager;
	TBrowserWindow *window;
	slim_opaque app_handle;
	slim_int ret, i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_TaskManager_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	for (i = 0; i < SLIM_BONDI_TASKLIST_CONSATTRIBUTES; i++) {
		ret = JSCustom_SetConstAttribute(in_js_object, in_thread, (TJSCustomConstAttributeInfo *)&cSlimConstAttributeInfo_BondiTaskList[i]);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_New", "Failed");
			return ret;
		}
	}

	manager = (TBondiTaskManager)slim_handle_alloc(sizeof(iTBondiTaskManager));
	if (manager == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	window = JSCustom_GetBrowserWindow(in_thread);

	ret = slimBondiTaskManagerNewPeer(in_user_data, in_instance_id, window, &app_handle);
	if (ret != SLIM_E_OK) {
		slim_handle_free((slim_handle)manager);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_New", "Failed");
		return ret;
	}

	imanager = TBondiTaskManager_Locate(manager);
	imanager->fAppHandle = app_handle;
	imanager->fCustomManager = JSCustom_GetCustomManager(in_thread);
	imanager->fTaskListsPix = slim_pix_nil;
	TBondiTaskManager_Unlocate(manager);

	*out_object = (slim_opaque)manager;

	return SLIM_E_OK;
}

static void
Bondi_TaskManager_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiTaskManager manager;
	iTBondiTaskManager *imanager;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_TaskManager_Delete", "Custom Object (%08X)", in_object);

	manager = (TBondiTaskManager)in_object;
	imanager = TBondiTaskManager_Locate(manager);
	slimBondiTaskManagerDeletePeer(in_user_data, imanager->fAppHandle);
	if (imanager->fTaskListsPix != slim_pix_nil) {
		TJSCustomManager_RemoveMarkItem(imanager->fCustomManager, imanager->fTaskListsPix);
	}
	TBondiTaskManager_Unlocate(manager);

	slim_handle_free((slim_handle)manager);
}

static slim_int
Bondi_TaskManager_getTaskLists(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiTaskManager manager;
	iTBondiTaskManager *imanager;
	slim_opaque *identifiers, task_lists, task_list;
	TJSCustomValue value;
	slim_pix pix;
	slim_int num, i, ret;
	slim_word index;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_TaskManager_getTaskLists",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	identifiers = slim_nil;
	manager = (TBondiTaskManager)in_object;
	pix = TBondiTaskManager_TaskListsPix(manager);
	if (pix != slim_pix_nil) {
		task_lists = JSCustom_GetMarkObject(in_thread, pix);
		TJSCustomValue_SetObject(out_result, task_lists);
		return SLIM_E_OK;
	}

	task_lists = JSCustom_ArrayObject_New(in_thread);
	if (task_lists == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_getTaskLists", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	ret = slimBondiTaskManagerGetTaskListsPeer(in_user_data, in_instance_id,
							TBondiTaskManager_AppHandle(manager), slim_nil, &num);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, task_lists);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_getTaskLists", "Failed");
		return ret;
	}
	if (num <= 0) {
		goto exit;
	}

	identifiers = slim_memory_alloc(sizeof(slim_opaque) * num);
	if (identifiers == slim_nil) {
		JSCustom_JSObjectGCUnlock(in_thread, task_lists);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_getTaskLists", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ret = slimBondiTaskManagerGetTaskListsPeer(in_user_data, in_instance_id,
							TBondiTaskManager_AppHandle(manager), identifiers, &num);
	if (ret != SLIM_E_OK) {
		slim_memory_free(identifiers);
		JSCustom_JSObjectGCUnlock(in_thread, task_lists);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_getTaskLists", "Insufficient memory");
		return ret;
	}
	JSCUSTOM_ASSERT(num > 0);
	if (num <= 0) {
		goto exit;
	}

	for (i = 0; i < num; i++) {
		task_list = JSCustomObject_New(in_thread, SLIM_BONDI_TASK_TASKLIST, identifiers[i]);
		if (task_list == slim_nil) {
			slim_memory_free(identifiers);
			JSCustom_JSObjectGCUnlock(in_thread, task_lists);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_getTaskLists", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, task_list);
		ret = JSCustom_ArrayObject_Append(task_lists, in_thread, &value, &index);
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(in_thread, task_list);
		if (ret != SLIM_E_OK) {
			slim_memory_free(identifiers);
			JSCustom_JSObjectGCUnlock(in_thread, task_lists);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_getTaskLists", "Failed");
			return ret;
		}
	}

exit:
	if (identifiers != slim_nil) {
		slim_memory_free(identifiers);
	}

	pix = JSCustom_AddMarkObject(in_thread, task_lists);
	if (pix == slim_pix_nil) {
		JSCustom_JSObjectGCUnlock(in_thread, task_lists);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_getTaskLists", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	imanager = TBondiTaskManager_Locate(manager);
	imanager->fTaskListsPix = pix;
	TBondiTaskManager_Unlocate(manager);

	TJSCustomValue_SetObject(out_result, task_lists);
	JSCustom_JSObjectGCUnlock(in_thread, task_lists);

	return SLIM_E_OK;
}

slim_bool
Bondi_TaskManager_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_TASK_MANAGER_METHODS];
	slim_int result;
	slim_bool ok;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_TASK_MANAGER_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getTaskLists");
	method_list[0].fArgs = 0;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Bondi_TaskManager_getTaskLists;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_TASK_READ;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = 1;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_TASK_READ;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* no attribute */

	object_info.fName = SLIM_T("TaskManager");
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Bondi_TaskManager_New;
	object_info.fDeleteProc = Bondi_TaskManager_Delete;
	object_info.fMethods = SLIM_BONDI_TASK_MANAGER_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_TASK_MANAGER_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_TASK;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_TASK_MANAGER, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_Register", "Failed");
		return slim_false;
	}

	ok = Bondi_TaskList_Register(in_manager, in_user_data);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_Register", "Failed");
		return slim_false;
	}

	ok = Bondi_Task_Register(in_manager, in_user_data);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_TaskManager_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_TaskManager_Register", "bondi.pim.task is registered");
	return slim_true;
}

#endif /* SLIM_CONFIG_USE_BONDI_TASK */
#endif /* SLIM_CONFIG_USE_BONDI */
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
