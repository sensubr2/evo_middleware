/*
	slim_bondi_calendar.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_CALENDAR
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

#define SLIM_BONDI_CALENDAR_MANAGER SLIM_T("bondi.pim.calendar")
#define SLIM_BONDI_CALENDAR_CALENDAR SLIM_T("bondi.pim.calendar.calendar")
#define SLIM_BONDI_CALENDAR_EVENT SLIM_T("bondi.pim.calendar.event")

#define SLIM_BONDI_CALENDAR_MANAGER_METHODS 1
#define SLIM_BONDI_CALENDAR_MANAGER_ATTRIBUTES 0

#define SLIM_BONDI_CALENDAR_METHODS 6
#define SLIM_BONDI_CALENDAR_ATTRIBUTES 0

#define SLIM_BONDI_EVENT_METHODS 3
#define SLIM_BONDI_EVENT_ATTRIBUTES 0

#define SLIM_BONDI_FEATURE_CALENDAR SLIM_T("http://bondi.omtp.org/api/pim.calendar")
#define SLIM_BONDI_FEATURE_CALENDAR_READ SLIM_T("http://bondi.omtp.org/api/pim.calendar.read")
#define SLIM_BONDI_FEATURE_CALENDAR_WRITE SLIM_T("http://bondi.omtp.org/api/pim.calendar.write")

#define SLIM_BONDI_DEVICECAP_CALENDAR_READ SLIM_T("pim.calendar.read")
#define SLIM_BONDI_DEVICECAP_CALENDAR_WRITE SLIM_T("pim.calendar.write")

struct TBondiCalendarProperty_ {
	slim_bool fIsStandard;
	TJSCustomString fProperty;
};
typedef struct TBondiCalendarProperty_ TBondiCalendarProperty;

#define SLIM_BONDI_EVENT_ATTRIBUTE_ID SLIM_T("id")
#define SLIM_BONDI_EVENT_ATTRIBUTE_DESCRIPTION SLIM_T("description")
#define SLIM_BONDI_EVENT_ATTRIBUTE_SUMMARY SLIM_T("summary")
#define SLIM_BONDI_EVENT_ATTRIBUTE_STARTTIME SLIM_T("startTime")
#define SLIM_BONDI_EVENT_ATTRIBUTE_ENDTIME SLIM_T("endTime")
#define SLIM_BONDI_EVENT_ATTRIBUTE_LOCATION SLIM_T("location")
#define SLIM_BONDI_EVENT_ATTRIBUTE_RECURRENCE SLIM_T("recurrence")

#define SLIM_BONDI_EVENT_ATTRIBUTE_MEMBERS 7
SLIM_PRIVATE SLIM_ROM slim_char *cSlimBondiEventAttributeName[] = {
	SLIM_BONDI_EVENT_ATTRIBUTE_ID,
	SLIM_BONDI_EVENT_ATTRIBUTE_DESCRIPTION,
	SLIM_BONDI_EVENT_ATTRIBUTE_SUMMARY,
	SLIM_BONDI_EVENT_ATTRIBUTE_STARTTIME,
	SLIM_BONDI_EVENT_ATTRIBUTE_ENDTIME,
	SLIM_BONDI_EVENT_ATTRIBUTE_LOCATION,
	SLIM_BONDI_EVENT_ATTRIBUTE_RECURRENCE
};

#define SLIM_JSCUSTOM_USER_OBJECT_BONDI_EVENT_MEMBERS 7
SLIM_PRIVATE SLIM_ROM TJSCustom_UserObjectProperty cSlimUserObjectProperty_BondiEvent[] = {
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_BONDI_EVENT_ATTRIBUTE_ID, 2, SLIM_OFFSETOF(TBondiEventInfo, fId), SLIM_BONDI_EVENT_MEMBER_FLAG_ID, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_EVENT_ATTRIBUTE_DESCRIPTION, 11, SLIM_OFFSETOF(TBondiEventInfo, fDescription), SLIM_BONDI_EVENT_MEMBER_FLAG_DESCRIPTION, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_EVENT_ATTRIBUTE_SUMMARY, 7, SLIM_OFFSETOF(TBondiEventInfo, fSummary), SLIM_BONDI_EVENT_MEMBER_FLAG_SUMMARY, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_TIME, SLIM_BONDI_EVENT_ATTRIBUTE_STARTTIME, 9, SLIM_OFFSETOF(TBondiEventInfo, fStartTime), SLIM_BONDI_EVENT_MEMBER_FLAG_STARTTIME, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_TIME, SLIM_BONDI_EVENT_ATTRIBUTE_ENDTIME, 7, SLIM_OFFSETOF(TBondiEventInfo, fEndTime), SLIM_BONDI_EVENT_MEMBER_FLAG_ENDTIME, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_STRING, SLIM_BONDI_EVENT_ATTRIBUTE_LOCATION, 8, SLIM_OFFSETOF(TBondiEventInfo, fLocation), SLIM_BONDI_EVENT_MEMBER_FLAG_LOCATION, slim_false},
	{SLIM_JSCUSTOMVALUE_TYPE_INTEGER, SLIM_BONDI_EVENT_ATTRIBUTE_RECURRENCE, 10, SLIM_OFFSETOF(TBondiEventInfo, fRecurrence), SLIM_BONDI_EVENT_MEMBER_FLAG_RECURRENCE, slim_false}
};

void
TBondiEventInfo_Initialize(TBondiEventInfo *self)
{
	self->fFlag = 0;
	self->fProperties = 0;
	self->fPropertyList = slim_nil;
	self->fId = -1;
	self->fRecurrence = -1;
	TJSCustomString_Initialize(&self->fDescription);
	TJSCustomString_Initialize(&self->fSummary);
	TJSCustomString_Initialize(&self->fLocation);
	self->fStartTime.day = -1;
	self->fStartTime.msec = -1;
	self->fEndTime.day = -1;
	self->fEndTime.msec = -1;
}

void
TBondiEventInfo_Finalize(TBondiEventInfo *self)
{
	slim_int i;

	self->fFlag = 0;
	TJSCustomString_Finalize(&self->fDescription);
	TJSCustomString_Finalize(&self->fSummary);
	TJSCustomString_Finalize(&self->fLocation);

	if (self->fProperties > 0 && self->fPropertyList != slim_nil) {
		for (i = 0; i < self->fProperties; i++) {
			TJSCustomMapItemInfo_Finalize(&self->fPropertyList[i]);
		}
		slim_memory_free(self->fPropertyList);
	}
}

struct iTBondiCalendar_ {
	slim_opaque fJSObject;
	slim_opaque fAppHandle;
	slim_opaque fUserData;
	slim_opaque fIdentifier;
	TBrowserPane *fPane;
	slim_int fNotStandardPropertyKeys;
	slim_int fSupportedPropertyKeys;
	TBondiCalendarProperty *fSupportedPropertyKeyList;
	slim_pix fSupportedPropertyKeysPix;
	TJSCustomManager *fCustomManager;
};
typedef struct iTBondiCalendar_ iTBondiCalendar;
typedef struct iTBondiCalendar_ **TBondiCalendar;

#define TBondiCalendar_Lock(self)		((iTBondiCalendar *)slim_handle_lock((slim_handle)(self)))
#define TBondiCalendar_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiCalendar_Locate(self)	((iTBondiCalendar *)slim_handle_locate((slim_handle)(self)))
#define TBondiCalendar_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiCalendar_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fJSObject)))
#define TBondiCalendar_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fAppHandle)))
#define TBondiCalendar_UserData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fUserData)))
#define TBondiCalendar_Identifier(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fIdentifier)))
#define TBondiCalendar_Pane(self) ((TBrowserPane *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fPane)))
#define TBondiCalendar_NotStandardPropertyKeys(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fNotStandardPropertyKeys)))
#define TBondiCalendar_SupportedPropertyKeys(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fSupportedPropertyKeys)))
#define TBondiCalendar_SupportedPropertyKeyList(self) ((TBondiCalendarProperty *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fSupportedPropertyKeyList)))
#define TBondiCalendar_SupportedPropertyKeysPix(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fSupportedPropertyKeysPix)))
#define TBondiCalendar_JSCustomManager(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendar, fCustomManager)))

struct iTBondiEventObject_ {
	TBondiCalendar fCalendar;
	slim_opaque fJSObject;
	slim_opaque fAppHandle;
	TBrowserPane *fPane;
	slim_bool fDeleteAppHandle; /* need call delete peer */
};
typedef struct iTBondiEventObject_ iTBondiEventObject;
typedef struct iTBondiEventObject_ **TBondiEventObject;

#define TBondiEventObject_Lock(self)		((iTBondiEventObject *)slim_handle_lock((slim_handle)(self)))
#define TBondiEventObject_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiEventObject_Locate(self)	((iTBondiEventObject *)slim_handle_locate((slim_handle)(self)))
#define TBondiEventObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiEventObject_Calendar(self) ((TBondiCalendar)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiEventObject, fCalendar)))
#define TBondiEventObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiEventObject, fJSObject)))
#define TBondiEventObject_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiEventObject, fAppHandle)))
#define TBondiEventObject_DeleteAppHandle(self) ((slim_bool)slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiEventObject, fDeleteAppHandle)))

struct TBondiEventData_ {
	TBondiCalendar fCalendar;
	slim_opaque fAppHandle;
	slim_bool fDeleteAppHandle;
};
typedef struct TBondiEventData_ TBondiEventData;

static slim_int
Bondi_Event_IsStandardAttribute(slim_char *in_name)
{
	slim_int i;

	for (i = 0; i < SLIM_BONDI_EVENT_ATTRIBUTE_MEMBERS; i++) {
		if (slim_ss_streq_cs(in_name, slim_strlen(in_name), (slim_char *)cSlimBondiEventAttributeName[i])) {
			return slim_true;
		}
	}
	return slim_false;
}

static slim_int
Bondi_Event_JSObjectToBondiEventInfo(slim_opaque in_js_obj, slim_opaque in_user_data,
				slim_opaque in_instance_id, slim_opaque in_thread, TBondiEventInfo *inout_info)
{
	slim_int i, ret;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_BONDI_EVENT_MEMBERS; i++) {
		ret = JSCustom_GetJSObjectProperty(in_js_obj, in_user_data, in_instance_id, in_thread,
							(TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_BondiEvent[i],
							slim_true, (TJSCustom_UserObjectBase*)inout_info);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}
	return SLIM_E_OK;

}

static slim_int
Bondi_Event_BondiEventInfoToJSObject(TBondiEventInfo *in_info, slim_opaque in_user_data,
				slim_opaque in_instance_id,	slim_opaque in_thread, slim_opaque *out_js_obj)
{
	slim_int i, ret;

	for (i = 0; i < SLIM_JSCUSTOM_USER_OBJECT_BONDI_EVENT_MEMBERS; i++) {
		ret = JSCustom_SetJSObjectProperty((TJSCustom_UserObjectBase*)in_info, in_user_data, in_instance_id,
							in_thread, (TJSCustom_UserObjectProperty*)&cSlimUserObjectProperty_BondiEvent[i],
							out_js_obj);
		if (ret != SLIM_E_OK) {
			return ret;
		}
	}
	return SLIM_E_OK;

}

static slim_int
TBondiEventInfo_SetAttribute(TBondiEventInfo *self, TBondiCalendar in_calendar, slim_opaque in_obj,
						slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_thread)
{
	TBondiCalendarProperty *property_list;
	slim_int ret, properties, num, i, j;
	slim_char *str;

	self->fCalendarIdentifier = TBondiCalendar_Identifier(in_calendar);
	ret = Bondi_Event_JSObjectToBondiEventInfo(in_obj, in_user_data, in_instance_id, in_thread, self);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiEventInfo_SetAttribute", "Failed");
		return ret;
	}

	properties = TBondiCalendar_SupportedPropertyKeys(in_calendar);
	num = TBondiCalendar_NotStandardPropertyKeys(in_calendar);
	if (num <= 0) {
		JSCUSTOM_ASSERT(num == 0);
		return SLIM_E_OK;
	}
	self->fPropertyList = slim_memory_alloc(sizeof(TJSCustomMapItemInfo) * num);
	if (self->fPropertyList == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiEventInfo_SetAttribute", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	
	property_list = TBondiCalendar_SupportedPropertyKeyList(in_calendar);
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
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiEventInfo_SetAttribute", "Failed");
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
TBondiEventInfo_ToJSObject(TBondiEventInfo *self, TBondiCalendar in_calendar, slim_opaque in_user_data,
							 slim_opaque in_instance_id, slim_opaque in_thread, slim_opaque *out_obj)
{
	slim_int ret, i, conv_len;
	slim_char *name, *property, *conv_name, *conv_property;

	ret = Bondi_Event_BondiEventInfoToJSObject(self, in_user_data, in_instance_id, in_thread, out_obj);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiEventInfo_ToJSObject", "Failed");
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
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiEventInfo_ToJSObject", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		conv_property = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread,
							property, slim_strlen(property), &conv_len);
		if (conv_property == slim_nil) {
			slim_memory_free(conv_name);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiEventInfo_ToJSObject", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		ret = JSCustom_JSObject_PutCS_CS(*out_obj, in_thread, conv_name, conv_property, slim_false);
		slim_memory_free(conv_property);
		slim_memory_free(conv_name);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBondiEventInfo_ToJSObject", "Insufficient memory");
			return ret;
		}
	}

	return SLIM_E_OK;
}

static slim_bool
TBondiCalendar_CheckSupportedPropertyKey(TBondiCalendar self, slim_char *in_key)
{
	TBondiCalendarProperty *property_list;
	slim_int num, i;
	slim_char *key;

	property_list = TBondiCalendar_SupportedPropertyKeyList(self);
	num = TBondiCalendar_SupportedPropertyKeys(self);

	for (i = 0; i < num; i++) {
		key = TJSCustomString_String(&property_list[i].fProperty);
		if (slim_ss_streq_cs(in_key, slim_strlen(in_key), key)) {
			return slim_true;
		}
	}

	return slim_false;
}

static void
TBondiEventObject_SetDeleteAppHandle(TBondiEventObject self, slim_bool in_delete)
{
	iTBondiEventObject *iself;

	iself = TBondiEventObject_Locate(self);
	iself->fDeleteAppHandle = in_delete;
	TBondiEventObject_Unlocate(self);
}

static void
TBondiEventObject_SetAppHandle(TBondiEventObject self, slim_opaque in_app_handle)
{
	iTBondiEventObject *iself;

	iself = TBondiEventObject_Locate(self);
	iself->fAppHandle = in_app_handle;
	TBondiEventObject_Unlocate(self);
}

static slim_int
Bondi_Event_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiEventObject obj;
	iTBondiEventObject *iobj;
	TBondiEventData *custom_data;
	TBrowserPane *pane;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Event_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	custom_data = (TBondiEventData *)in_custom_data;

	pane = JSCustom_GetBrowserPane(in_thread);

	obj = (TBondiEventObject)slim_handle_alloc(sizeof(iTBondiEventObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Event_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	iobj = TBondiEventObject_Locate(obj);
	iobj->fCalendar = custom_data->fCalendar;
	iobj->fJSObject = in_js_object;
	iobj->fAppHandle = custom_data->fAppHandle;
	iobj->fPane = pane;
	iobj->fDeleteAppHandle = custom_data->fDeleteAppHandle;
	TBondiEventObject_Unlocate(obj);

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
}

static void
Bondi_Event_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiEventObject event;
	slim_bool need_delete;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Event_Delete", "Custom Object (%08X)", in_object);

	event = (TBondiEventObject)in_object;

	need_delete = TBondiEventObject_DeleteAppHandle(event);
	if (need_delete) {
		app_handle = TBondiEventObject_AppHandle(event);
		slimBondiEventDeletePeer(in_user_data, app_handle);
	}

	slim_handle_free((slim_handle)event);
}

static slim_int
Bondi_Event_getProperty(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiEventObject event;
	TBondiCalendar calendar;
	slim_int type, ret;
	slim_char *key;
	slim_opaque error_obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Event_getProperty",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	event = (TBondiEventObject)in_object;
	calendar = TBondiEventObject_Calendar(event);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		goto arg_error;
	}

	key = TJSCustomValue_String(&in_argv[0]);

	if (!TBondiCalendar_CheckSupportedPropertyKey(calendar, key)) {
		goto arg_error;
	}

	ret = JSCustom_JSObject_Get(TBondiEventObject_JSObject(event), in_thread, key, out_result);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Event_getProperty", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */

	return ret;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Event_getProperty", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Event_getProperty", "Argument error");

	return SLIM_E_OK;
}

static slim_int
Bondi_Event_getSupportedPropertyKeys(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiEventObject event;
	TBondiCalendar calendar;
	slim_opaque array_obj;
	slim_pix pix;
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Event_getSupportedPropertyKeys",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	event = (TBondiEventObject)in_object;
	calendar = TBondiEventObject_Calendar(event);

	pix = TBondiCalendar_SupportedPropertyKeysPix(calendar);
	JSCUSTOM_ASSERT(pix != slim_pix_nil);
	array_obj = JSCustom_GetMarkObject(in_thread, pix);

	TJSCustomValue_SetObject(out_result, array_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Event_setProperty(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiEventObject event;
	TBondiCalendar calendar;
	slim_int type, ret;
	slim_char *key, *value;
	slim_opaque error_obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Event_setProperty",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 2);

	event = (TBondiEventObject)in_object;
	calendar = TBondiEventObject_Calendar(event);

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

	if (!TBondiCalendar_CheckSupportedPropertyKey(calendar, key)) {
		goto arg_error;
	}

	ret = JSCustom_JSObject_PutCS_CS(TBondiEventObject_JSObject(event), in_thread, key, value, slim_false);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Event_setProperty", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */

	TJSCustomValue_SetUndefined(out_result);

	return ret;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Event_setProperty", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Event_getProperty", "Argument error");

	return SLIM_E_OK;

	return SLIM_E_OK;
}

static slim_bool
Bondi_Event_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_EVENT_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_EVENT_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getProperty");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[0].fInvokeProc = Bondi_Event_getProperty;

	method_list[1].fName = SLIM_T("getSupportedPropertyKeys");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 0;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fInvokeProc = Bondi_Event_getSupportedPropertyKeys;

	method_list[2].fName = SLIM_T("setProperty");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 2;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[2].fInvokeProc = Bondi_Event_setProperty;

	object_info.fName = SLIM_T("Event");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Bondi_Event_New;
	object_info.fDeleteProc = Bondi_Event_Delete;
	object_info.fMethods = SLIM_BONDI_EVENT_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_EVENT_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_CALENDAR_EVENT, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Event_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_Event_Register", "bondi.pim.calendar.calendar is registered");
	return slim_true;
}

/* Calendar */

enum {
	SLIM_BONDI_CALENDAR_ASYNC_TYPE_ADDEVENT = 0,
	SLIM_BONDI_CALENDAR_ASYNC_TYPE_UPDATEEVENT,
	SLIM_BONDI_CALENDAR_ASYNC_TYPE_DELETEEVENT,
	SLIM_BONDI_CALENDAR_ASYNC_TYPE_CLEAREVENTS,
	SLIM_BONDI_CALENDAR_ASYNC_TYPE_FINDEVENTS,
	SLIM_BONDI_CALENDAR_ASYNC_TYPES
};

#define	SLIM_BONDI_CALENDAR_METHOD_ADDEVENT SLIM_BONDI_CALENDAR_ASYNC_TYPE_ADDEVENT
#define	SLIM_BONDI_CALENDAR_METHOD_UPDATEEVENT SLIM_BONDI_CALENDAR_ASYNC_TYPE_UPDATEEVENT
#define	SLIM_BONDI_CALENDAR_METHOD_DELETEEVENT SLIM_BONDI_CALENDAR_ASYNC_TYPE_DELETEEVENT
#define	SLIM_BONDI_CALENDAR_METHOD_CLEAREVENTS SLIM_BONDI_CALENDAR_ASYNC_TYPE_CLEAREVENTS
#define	SLIM_BONDI_CALENDAR_METHOD_FINDEVENTS SLIM_BONDI_CALENDAR_ASYNC_TYPE_FINDEVENTS

static slim_int
TBondiCalendar_FoundEvent(TBondiCalendar self, slim_opaque in_fobj, slim_opaque in_result_data)
{
	TBrowserPane *pane;
	slim_opaque user_data, instance_id, iter;
	slim_opaque thread, array_obj, app_handle, obj;
	TBondiEventData custom_data;
	TBondiEventInfo info;
	TJSCustomValue value;
	slim_int ret, num, i;
	slim_word index;

	user_data = TBondiCalendar_UserData(self);
	pane = TBondiCalendar_Pane(self);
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

	ret = slimBondiCalendarStartEnumerateEventPeer(user_data, instance_id, in_result_data, &iter);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(thread, array_obj);
		JSCustom_DeleteJSThread(thread);
		return ret;
	}

	for (;;) {
		TBondiEventInfo_Initialize(&info);
		num = TBondiCalendar_NotStandardPropertyKeys(self);
		if (num > 0) {
			info.fPropertyList = slim_memory_alloc(sizeof(TJSCustomMapItemInfo) * num);
			if (info.fPropertyList == slim_nil) {
				TBondiEventInfo_Finalize(&info);
				slimBondiCalendarEndEnumerateEventPeer(user_data, instance_id, in_result_data, iter);
				JSCustom_JSObjectGCUnlock(thread, array_obj);
				JSCustom_DeleteJSThread(thread);
				return SLIM_E_NOMEM;
			}
			for (i = 0; i < num; i++) {
				TJSCustomMapItemInfo_Initialize(&info.fPropertyList[i]);
			}
		}
		info.fProperties = num;
		ret = slimBondiCalendarNextEventPeer(user_data, instance_id, in_result_data, &iter, &info, &app_handle);
		if (ret == SLIM_E_NOTFOUND) {
			TBondiEventInfo_Finalize(&info);
			break;
		}
		if (ret != SLIM_E_OK) {
			TBondiEventInfo_Finalize(&info);
			slimBondiCalendarEndEnumerateEventPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return ret;
		}

		custom_data.fAppHandle = app_handle;
		custom_data.fCalendar = self;
		custom_data.fDeleteAppHandle = slim_false;

		obj = JSCustomObject_New(thread, SLIM_BONDI_CALENDAR_EVENT, (slim_opaque)&custom_data);
		if (obj == slim_nil) {
			TBondiEventInfo_Finalize(&info);
			slimBondiCalendarEndEnumerateEventPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return SLIM_E_NOMEM;
		}

		ret = TBondiEventInfo_ToJSObject(&info, self, user_data, instance_id, thread, &obj);
		TBondiEventInfo_Finalize(&info);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(thread, obj);
			slimBondiCalendarEndEnumerateEventPeer(user_data, instance_id, in_result_data, iter);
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
			slimBondiCalendarEndEnumerateEventPeer(user_data, instance_id, in_result_data, iter);
			JSCustom_JSObjectGCUnlock(thread, array_obj);
			JSCustom_DeleteJSThread(thread);
			return ret;
		}
	}
	slimBondiCalendarEndEnumerateEventPeer(user_data, instance_id, in_result_data, iter);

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
TBondiCalendar_NotifySuccess(TBondiCalendar self, slim_opaque in_fobj, slim_int in_type, slim_opaque in_result_data)
{
	TBrowserPane *pane;
	slim_int result;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	pane = TBondiCalendar_Pane(self);;
	JSCUSTOM_ASSERT(pane != slim_nil);

	switch (in_type) {
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_FINDEVENTS:
		return TBondiCalendar_FoundEvent(self, in_fobj, in_result_data);
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_CLEAREVENTS:
		JSCUSTOM_ASSERT(in_result_data == slim_nil);
		result = SLIM_E_OK;
		break;
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_ADDEVENT:
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_UPDATEEVENT:
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_DELETEEVENT:
	default:
		JSCUSTOM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	result = TBrowserPane_InvokeCallback(pane, in_fobj, slim_nil, 0);

	return result;
}

static slim_int
TBondiCalendar_NotifyError(TBondiCalendar self, slim_opaque in_fobj, slim_int in_type)
{
	TBrowserPane *pane;
	slim_char *message;
	slim_int result;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	pane = TBondiCalendar_Pane(self);
	JSCUSTOM_ASSERT(pane != slim_nil);

	switch (in_type) {
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_CLEAREVENTS:
		message = SLIM_T("Cannot clear events");
		break;
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_FINDEVENTS:
		message = SLIM_T("Cannot find events");
		break;
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_ADDEVENT:
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_UPDATEEVENT:
	case SLIM_BONDI_CALENDAR_ASYNC_TYPE_DELETEEVENT:
	default:
		JSCUSTOM_ASSERT(slim_false);
		return SLIM_E_OK;
	}

	result = TBrowserPane_InvokeErrorCallback(pane, in_fobj,
				SLIM_T("Error"), message, -1/* no code property */);

	return result;
}

static slim_int
Bondi_Calendar_NotifyCallback(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_int in_notify_type,
					slim_opaque in_result_data, JSCustomNotifyAsyncResultData_DeleteProc in_proc)
{
	TBondiCalendar calendar;
	slim_handle func_list;
	slim_opaque *func_obj;
	slim_int type, ret;

	calendar = (TBondiCalendar)in_obj;
	func_list = TJSCustomAsyncInfo_FuncObjList(in_info);
	JSCUSTOM_ASSERT(func_list != slim_nil);
	type = TJSCustomAsyncInfo_AsyncMethodType(in_info);

	func_obj = (slim_opaque *)slim_handle_lock(func_list);

	if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_SUCCESS) {
		ret = TBondiCalendar_NotifySuccess(calendar, func_obj[0], type, in_result_data);
	} else if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_ERROR) {
		ret = TBondiCalendar_NotifyError(calendar, func_obj[1], type);
	} else {
		JSCUSTOM_ASSERT(slim_false);
		ret = SLIM_E_OK;
	}

	slim_handle_unlock(func_list);

	return ret;
}

static slim_int
Bondi_Calendar_Cancel(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_opaque in_thread,
					 TJSCustomValue *out_result)
{
	/* Not do anything. */
	TJSCustomValue_SetBoolean(out_result, slim_true);

	return SLIM_E_OK;
}

static TBondiCalendarProperty *
Bondi_Calendar_GetSupportedPropertyKeys(slim_opaque in_user_data, slim_opaque in_instance_id,
						slim_opaque in_thread, slim_opaque in_app_handle,
						slim_int *out_num, slim_int *out_notstandard_num)
{
	TBondiCalendarProperty *conv_propertys;
	TJSCustomString *propertys;
	slim_char *str, *conv_str;
	slim_int num, ret, i, j, len, conv_len;
	slim_bool standard;

	ret = slimBondiCalendarSupportedPropertyPeer(in_user_data, in_instance_id, in_app_handle, slim_nil, &num);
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

	ret = slimBondiCalendarSupportedPropertyPeer(in_user_data, in_instance_id, in_app_handle, propertys, &num);
	if (ret != SLIM_E_OK || num <= 0) {
		goto error_0;
	}

	conv_propertys = slim_memory_alloc(sizeof(TBondiCalendarProperty) * num);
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
		standard = Bondi_Event_IsStandardAttribute(str);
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
Bondi_Calendar_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiCalendar calendar;
	iTBondiCalendar *icalendar;
	TBrowserPane *pane;
	slim_opaque identifier, app_handle, array_obj;
	slim_int ret, num, notstandard_num, i;
	slim_word index;
	TBondiCalendarProperty *properties;
	slim_pix pix;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Calendar_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	calendar = (TBondiCalendar)slim_handle_alloc(sizeof(iTBondiCalendar));
	if (calendar == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	pane = JSCustom_GetBrowserPane(in_thread);
	identifier = in_custom_data;

	ret = slimBondiCalendarNewPeer(in_user_data, in_instance_id, TBrowserPane_BrowserWindow(pane),
						in_custom_data, &app_handle);
	if (ret != SLIM_E_OK) {
		slim_handle_free((slim_handle)calendar);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_New", "Failed");
		return ret;
	}

	properties = Bondi_Calendar_GetSupportedPropertyKeys(in_user_data, in_instance_id, in_thread,
									app_handle, &num, &notstandard_num);
	if (properties == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error_0;
	}

	array_obj = JSCustom_ArrayObject_New(in_thread);
	if (array_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error_1;
	}

	for (i = 0; i < num; i++) {
		ret = JSCustom_ArrayObject_Append(array_obj, in_thread, (TJSCustomValue *)&properties[i].fProperty, &index);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_New", "Failed");
			goto error_2;
		}
	}

	pix = JSCustom_AddMarkObject(in_thread, array_obj);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error_2;
	}
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);

	icalendar = TBondiCalendar_Locate(calendar);
	icalendar->fJSObject = in_js_object;
	icalendar->fAppHandle = app_handle;
	icalendar->fUserData = in_user_data;
	icalendar->fPane = pane;
	icalendar->fIdentifier = identifier;
	icalendar->fNotStandardPropertyKeys = notstandard_num;
	icalendar->fSupportedPropertyKeys = num;
	icalendar->fSupportedPropertyKeyList = properties;
	icalendar->fSupportedPropertyKeysPix = pix;
	icalendar->fCustomManager = JSCustom_GetCustomManager(in_thread);
	TBondiCalendar_Unlocate(calendar);

	*out_object = (slim_opaque)calendar;

	return SLIM_E_OK;
error_2:
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);
error_1:
	for (i = 0; i < num; i++) {
		TJSCustomString_Finalize(&properties[i].fProperty);
	}
	slim_memory_free(properties);
error_0:
	slimBondiCalendarDeletePeer(in_user_data, app_handle);
	slim_handle_free((slim_handle)calendar);

	return ret;
}

static void
Bondi_Calendar_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiCalendar calendar;
	iTBondiCalendar *icalendar;
	slim_int i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Calendar_Delete", "Custom Object (%08X)", in_object);

	calendar = (TBondiCalendar)in_object;

	icalendar = TBondiCalendar_Locate(calendar);

	if (icalendar->fSupportedPropertyKeys != 0 && icalendar->fSupportedPropertyKeyList != slim_nil) {
		for (i = 0; i < icalendar->fSupportedPropertyKeys; i++) {
			TJSCustomString_Finalize(&icalendar->fSupportedPropertyKeyList[i].fProperty);
		}
		slim_memory_free(icalendar->fSupportedPropertyKeyList);
	}
	if (icalendar->fSupportedPropertyKeysPix != slim_pix_nil) {
		TJSCustomManager_RemoveMarkItem(icalendar->fCustomManager, icalendar->fSupportedPropertyKeysPix);
	}

	slimBondiCalendarDeletePeer(in_user_data, icalendar->fAppHandle);

	TBondiCalendar_Unlocate(calendar);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Bondi_Calendar_createEvent(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiCalendar calendar;
	TBondiEventData custom_data;
	TBondiCalendarProperty *property_list;
	slim_opaque options, event_obj, error_obj;
	slim_char *property;
	slim_int type, ret, keys, i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Calendar_createEvent",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	calendar = (TBondiCalendar)in_object;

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

	custom_data.fCalendar = calendar;
	custom_data.fAppHandle = slim_nil;
	custom_data.fDeleteAppHandle = slim_false;
	event_obj = JSCustomObject_New(in_thread, SLIM_BONDI_CALENDAR_EVENT, (slim_opaque)&custom_data);
	if (event_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_createEvent", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	keys = TBondiCalendar_SupportedPropertyKeys(calendar);
	property_list = TBondiCalendar_SupportedPropertyKeyList(calendar);
	for (i = 0; i < keys; i++) {
		property = TJSCustomString_String(&property_list[i].fProperty);
		JSCUSTOM_ASSERT(property != slim_nil);
		ret = JSCustom_JSObject_PutCS_JSObject(event_obj, in_thread, property, options, slim_false);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(in_thread, event_obj);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_createEvent", "Failed");
			return ret;
		}
	}

	TJSCustomValue_SetObject(out_result, event_obj);
	JSCustom_JSObjectGCUnlock(in_thread, event_obj);

	return SLIM_E_OK;
arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_createEvent", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Calendar_addEvent(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiCalendar calendar;
	TBondiEventInfo event_info;
	slim_opaque event_obj, error_obj;
	TJSCustomValue value;
	TBondiEventObject event;
	slim_opaque calendar_app_handle, event_app_handle;
	slim_int type, ret;
	TBrowserWindow *window;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Calendar_addEvent",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	calendar = (TBondiCalendar)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		event_obj = TJSCustomValue_Object(&in_argv[0]);
	} else {
		goto arg_error;
	}

	JSCUSTOM_ASSERT(event_obj != slim_nil);
	event = (TBondiEventObject)TJSCustomObject_CustomObject(in_thread, event_obj);
	if (event == slim_nil || calendar != TBondiEventObject_Calendar(event)) {
		goto arg_error;
	}

	TBondiEventInfo_Initialize(&event_info);

	ret = TBondiEventInfo_SetAttribute(&event_info, calendar, event_obj, in_user_data,
										in_instance_id, in_thread);
	if (ret != SLIM_E_OK) {
		TBondiEventInfo_Finalize(&event_info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_addEvent", "Failed");
		return ret;
	}

	window = JSCustom_GetBrowserWindow(in_thread);
	ret = slimBondiEventNewPeer(in_user_data, in_instance_id, window,
					&event_info, &event_app_handle);
	TBondiEventInfo_Finalize(&event_info);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiEventNewPeer", "Failed");
		return ret;
	}
	TBondiEventObject_SetDeleteAppHandle(event, slim_true);
	TBondiEventObject_SetAppHandle(event, event_app_handle);

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetInteger(&value, event_info.fId);
	ret = JSCustom_JSObject_PutCS_CustomValue(event_obj, in_thread, SLIM_BONDI_EVENT_ATTRIBUTE_ID,
												&value, slim_true);
	TJSCustomValue_Finalize(&value);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_addEvent", "Failed");
		return ret;
	}

	calendar_app_handle = TBondiCalendar_AppHandle(calendar);
	ret = slimBondiCalendarAddEventPeer(in_user_data, in_instance_id, calendar_app_handle,
							event_app_handle);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiCalendarAddEventPeer", "Failed");
		return ret;
	}

	/* Don't call slimBondiEventDeletePeer */
	TBondiEventObject_SetDeleteAppHandle(event, slim_false);

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_addEvent", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Calendar_updateEvent(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiCalendar calendar;
	TBondiEventInfo event_info;
	slim_opaque event_obj, error_obj;
	TBondiEventObject event;
	slim_opaque calendar_app_handle, event_app_handle;
	slim_int type, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Calendar_updateEvent",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	calendar = (TBondiCalendar)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		event_obj = TJSCustomValue_Object(&in_argv[0]);
	} else {
		goto arg_error;
	}

	JSCUSTOM_ASSERT(event_obj != slim_nil);
	event = (TBondiEventObject)TJSCustomObject_CustomObject(in_thread, event_obj);
	if (event == slim_nil || calendar != TBondiEventObject_Calendar(event)) {
		goto arg_error;
	}

	event_app_handle = TBondiEventObject_AppHandle(event);
	if (event_app_handle == slim_nil) {
		goto arg_error;
	}

	TBondiEventInfo_Initialize(&event_info);

	ret = TBondiEventInfo_SetAttribute(&event_info, calendar, event_obj, in_user_data,
										in_instance_id, in_thread);
	if (ret != SLIM_E_OK) {
		TBondiEventInfo_Finalize(&event_info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_updateEvent", "Failed");
		return ret;
	}

	calendar_app_handle = TBondiCalendar_AppHandle(calendar);
	ret = slimBondiCalendarUpdateEventPeer(in_user_data, in_instance_id, calendar_app_handle,
						event_app_handle, &event_info);
	TBondiEventInfo_Finalize(&event_info);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiCalendarUpdateEventPeer", "Failed");
		return ret;
	}

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_updateEvent", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Calendar_deleteEvent(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiCalendar calendar;
	slim_opaque event_obj, error_obj;
	TBondiEventObject event;
	slim_opaque calendar_app_handle, event_app_handle;
	slim_int type, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Calendar_deleteEvent",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	calendar = (TBondiCalendar)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		event_obj = TJSCustomValue_Object(&in_argv[0]);
	} else {
		goto arg_error;
	}

	JSCUSTOM_ASSERT(event_obj != slim_nil);
	event = (TBondiEventObject)TJSCustomObject_CustomObject(in_thread, event_obj);
	if (event == slim_nil || calendar != TBondiEventObject_Calendar(event)) {
		goto arg_error;
	}

	event_app_handle = TBondiEventObject_AppHandle(event);
	if (event_app_handle == slim_nil) {
		goto arg_error;
	}

	calendar_app_handle = TBondiCalendar_AppHandle(calendar);
	event_app_handle = TBondiEventObject_AppHandle(event);
	ret = slimBondiCalendarDeleteEventPeer(in_user_data, in_instance_id, calendar_app_handle,
						event_app_handle);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiCalendarUpdateEventPeer", "Failed");
		return ret;
	}

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);

	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_deleteEvent", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Calendar_Method(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
						 slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv,
						 TJSCustomValue *out_result, slim_int in_method)
{
	TBondiCalendar calendar;
	TBondiEventInfo event_info;
	slim_opaque obj_list[2], event_obj, cancel_obj;
	TJSCustomAsyncParam param;
	slim_opaque error_obj, calendar_app_handle;
	slim_int type, ret, index;
	slim_pix pix;

	event_obj = slim_nil;

	JSCUSTOM_ASSERT(in_method == SLIM_BONDI_CALENDAR_METHOD_CLEAREVENTS ||
					in_method == SLIM_BONDI_CALENDAR_METHOD_FINDEVENTS);

	calendar = (TBondiCalendar)in_object;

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

	if (in_method == SLIM_BONDI_CALENDAR_METHOD_FINDEVENTS) {
		type = TJSCustomValue_Type(&in_argv[2]);
		if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
			event_obj = TJSCustomValue_Object(&in_argv[2]);
		} else if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL ||
				   type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED ||
				   type == SLIM_JSCUSTOMVALUE_TYPE_DEFAULT) {
			event_obj = slim_nil;
		} else {
			goto arg_error;
		}

		if (event_obj != slim_nil) {
			TBondiEventInfo_Initialize(&event_info);
			ret = TBondiEventInfo_SetAttribute(&event_info, calendar, event_obj, in_user_data,
												in_instance_id, in_thread);
			if (ret != SLIM_E_OK) {
				TBondiEventInfo_Finalize(&event_info);
				goto error_0;
			}
		}
	}

	calendar_app_handle = TBondiCalendar_AppHandle(calendar);

	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = in_method;
	param.fCustomObject = in_object;
	param.fCustomJSObject = TBondiCalendar_JSObject(calendar);
	param.fAppHandle = calendar_app_handle;
	param.fFuncObjs = 2;
	param.fFuncObj = obj_list;
	param.fNotifyProc = Bondi_Calendar_NotifyCallback;
	param.fPendingProc = Bondi_Calendar_Cancel;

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
	case SLIM_BONDI_CALENDAR_METHOD_CLEAREVENTS:
		ret = slimBondiCalendarClearEventsPeer(in_user_data, in_instance_id, calendar_app_handle,
							(slim_opaque)index);
		break;
	case SLIM_BONDI_CALENDAR_METHOD_FINDEVENTS:
		if (event_obj != slim_nil) {
			ret = slimBondiCalendarFindEventsPeer(in_user_data, in_instance_id, calendar_app_handle,
								&event_info, (slim_opaque)index);
			TBondiEventInfo_Finalize(&event_info);
		} else {
			ret = slimBondiCalendarFindEventsPeer(in_user_data, in_instance_id, calendar_app_handle,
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
		case SLIM_BONDI_CALENDAR_METHOD_CLEAREVENTS:
			if (ret == SLIM_E_NOMEM) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_clearEvents", "Insufficient memory");
			} else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_clearEvents", "Failed");
			}
			break;
		case SLIM_BONDI_CALENDAR_METHOD_FINDEVENTS:
			if (ret == SLIM_E_NOMEM) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_findEvents", "Insufficient memory");
			} else {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_findEvents", "Failed");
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
Bondi_Calendar_clearEvents(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Calendar_clearEvents",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 2);

	return Bondi_Calendar_Method(in_user_data, in_instance_id, in_object, in_thread, in_argc, 
							in_argv, out_result, SLIM_BONDI_CALENDAR_METHOD_CLEAREVENTS);
}

static slim_int
Bondi_Calendar_findEvents(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Calendar_findEvents",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 3);

	return Bondi_Calendar_Method(in_user_data, in_instance_id, in_object, in_thread, in_argc, 
							in_argv, out_result, SLIM_BONDI_CALENDAR_METHOD_FINDEVENTS);
}

static slim_bool
Bondi_Calendar_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_CALENDAR_METHODS];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_CALENDAR_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("createEvent");
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Bondi_Calendar_createEvent;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_CALENDAR_WRITE;

	method_list[1].fName = SLIM_T("addEvent");
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[1].fInvokeProc = Bondi_Calendar_addEvent;
	method_list[1].fFeature = SLIM_BONDI_FEATURE_CALENDAR_WRITE;

	method_list[2].fName = SLIM_T("updateEvent");
	method_list[2].fArgs = 1;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[2].fInvokeProc = Bondi_Calendar_updateEvent;
	method_list[2].fFeature = SLIM_BONDI_FEATURE_CALENDAR_WRITE;

	method_list[3].fName = SLIM_T("deleteEvent");
	method_list[3].fArgs = 1;
	method_list[3].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[3].fInvokeProc = Bondi_Calendar_deleteEvent;
	method_list[3].fFeature = SLIM_BONDI_FEATURE_CALENDAR_WRITE;

	method_list[4].fName = SLIM_T("clearEvents");
	method_list[4].fArgs = 2;
	method_list[4].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fInvokeProc = Bondi_Calendar_clearEvents;
	method_list[4].fFeature = SLIM_BONDI_FEATURE_CALENDAR_WRITE;

	method_list[5].fName = SLIM_T("findEvents");
	method_list[5].fArgs = 3;
	method_list[5].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fInvokeProc = Bondi_Calendar_findEvents;
	method_list[5].fFeature = SLIM_BONDI_FEATURE_CALENDAR_READ;
	
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = 1;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CALENDAR_WRITE;

	method_list[1].fDeviceCaps = 1;
	method_list[1].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CALENDAR_WRITE;

	method_list[2].fDeviceCaps = 1;
	method_list[2].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CALENDAR_WRITE;

	method_list[3].fDeviceCaps = 1;
	method_list[3].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CALENDAR_WRITE;

	method_list[4].fDeviceCaps = 1;
	method_list[4].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CALENDAR_WRITE;

	method_list[5].fDeviceCaps = 1;
	method_list[5].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CALENDAR_READ;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* no attribute */

	object_info.fName = SLIM_T("Calendar");
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Bondi_Calendar_New;
	object_info.fDeleteProc = Bondi_Calendar_Delete;
	object_info.fMethods = SLIM_BONDI_CALENDAR_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_CALENDAR_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_CALENDAR;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_CALENDAR_CALENDAR, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Calendar_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_Calendar_Register", "bondi.pim.calendar.addressBook is registered");
	return slim_true;
}

/* Calendar Manager */

#define SLIM_BONDI_CALENDAR_CONSATTRIBUTES 5
SLIM_PRIVATE SLIM_ROM TJSCustomConstAttributeInfo cSlimConstAttributeInfo_BondiCalendar[] = {
	{SLIM_T("NO_RECURRENCE"), 13, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_CALENDAR_NO_RECURRENCE},
	{SLIM_T("DAILY_RECURRENCE"), 16, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_CALENDAR_DAILY_RECURRENCE},
	{SLIM_T("WEEKLY_RECURRENCE"), 17, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_CALENDAR_WEEKLY_RECURRENCE},
	{SLIM_T("MONTHLY_RECURRENCE"), 18, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_CALENDAR_MONTHLY_RECURRENCE},
	{SLIM_T("YEARLY_RECURRENCE"), 17, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_CALENDAR_YEARLY_RECURRENCE}
};

struct iTBondiCalendarManager_ {
	slim_opaque fAppHandle;
	TJSCustomManager *fCustomManager;
	slim_pix fCalendarsPix;
};
typedef struct iTBondiCalendarManager_ iTBondiCalendarManager;
typedef struct iTBondiCalendarManager_ **TBondiCalendarManager;

#define TBondiCalendarManager_Lock(self)		((iTBondiCalendarManager *)slim_handle_lock((slim_handle)(self)))
#define TBondiCalendarManager_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiCalendarManager_Locate(self)	((iTBondiCalendarManager *)slim_handle_locate((slim_handle)(self)))
#define TBondiCalendarManager_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiCalendarManager_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendarManager, fAppHandle)))
#define TBondiCalendarManager_JSCustomManager(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendarManager, fCustomManager)))
#define TBondiCalendarManager_CalendarsPix(self) ((slim_pix)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiCalendarManager, fCalendarsPix)))

static slim_int
Bondi_CalendarManager_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiCalendarManager manager;
	iTBondiCalendarManager *imanager;
	TBrowserWindow *window;
	slim_opaque app_handle;
	slim_int ret, i;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_CalendarManager_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	for (i = 0; i < SLIM_BONDI_CALENDAR_CONSATTRIBUTES; i++) {
		ret = JSCustom_SetConstAttribute(in_js_object, in_thread, (TJSCustomConstAttributeInfo *)&cSlimConstAttributeInfo_BondiCalendar[i]);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_New", "Failed");
			return ret;
		}
	}

	manager = (TBondiCalendarManager)slim_handle_alloc(sizeof(iTBondiCalendarManager));
	if (manager == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	window = JSCustom_GetBrowserWindow(in_thread);

	ret = slimBondiCalendarManagerNewPeer(in_user_data, in_instance_id, window, &app_handle);
	if (ret != SLIM_E_OK) {
		slim_handle_free((slim_handle)manager);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_New", "Failed");
		return ret;
	}

	imanager = TBondiCalendarManager_Locate(manager);
	imanager->fAppHandle = app_handle;
	imanager->fCustomManager = JSCustom_GetCustomManager(in_thread);
	imanager->fCalendarsPix = slim_pix_nil;
	TBondiCalendarManager_Unlocate(manager);

	*out_object = (slim_opaque)manager;

	return SLIM_E_OK;
}

static void
Bondi_CalendarManager_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiCalendarManager manager;
	iTBondiCalendarManager *imanager;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_CalendarManager_Delete", "Custom Object (%08X)", in_object);

	manager = (TBondiCalendarManager)in_object;
	imanager = TBondiCalendarManager_Locate(manager);
	slimBondiCalendarManagerDeletePeer(in_user_data, imanager->fAppHandle);
	if (imanager->fCalendarsPix != slim_pix_nil) {
		TJSCustomManager_RemoveMarkItem(imanager->fCustomManager, imanager->fCalendarsPix);
	}
	TBondiCalendarManager_Unlocate(manager);

	slim_handle_free((slim_handle)manager);
}

static slim_int
Bondi_CalendarManager_getCalendars(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiCalendarManager manager;
	iTBondiCalendarManager *imanager;
	slim_opaque *identifiers, calendars, calendar;
	TJSCustomValue value;
	slim_pix pix;
	slim_int num, i, ret;
	slim_word index;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_CalendarManager_getCalendars",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	identifiers = slim_nil;
	manager = (TBondiCalendarManager)in_object;
	pix = TBondiCalendarManager_CalendarsPix(manager);
	if (pix != slim_pix_nil) {
		calendars = JSCustom_GetMarkObject(in_thread, pix);
		TJSCustomValue_SetObject(out_result, calendars);
		return SLIM_E_OK;
	}

	calendars = JSCustom_ArrayObject_New(in_thread);
	if (calendars == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_getCalendars", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	ret = slimBondiCalendarManagerGetCalendarsPeer(in_user_data, in_instance_id,
							TBondiCalendarManager_AppHandle(manager), slim_nil, &num);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, calendars);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_getCalendars", "Failed");
		return ret;
	}
	if (num <= 0) {
		goto exit;
	}

	identifiers = slim_memory_alloc(sizeof(slim_opaque) * num);
	if (identifiers == slim_nil) {
		JSCustom_JSObjectGCUnlock(in_thread, calendars);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_getCalendars", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	ret = slimBondiCalendarManagerGetCalendarsPeer(in_user_data, in_instance_id,
							TBondiCalendarManager_AppHandle(manager), identifiers, &num);
	if (ret != SLIM_E_OK) {
		slim_memory_free(identifiers);
		JSCustom_JSObjectGCUnlock(in_thread, calendars);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_getCalendars", "Insufficient memory");
		return ret;
	}
	JSCUSTOM_ASSERT(num > 0);
	if (num <= 0) {
		goto exit;
	}

	for (i = 0; i < num; i++) {
		calendar = JSCustomObject_New(in_thread, SLIM_BONDI_CALENDAR_CALENDAR, identifiers[i]);
		if (calendar == slim_nil) {
			slim_memory_free(identifiers);
			JSCustom_JSObjectGCUnlock(in_thread, calendars);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_getCalendars", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, calendar);
		ret = JSCustom_ArrayObject_Append(calendars, in_thread, &value, &index);
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(in_thread, calendar);
		if (ret != SLIM_E_OK) {
			slim_memory_free(identifiers);
			JSCustom_JSObjectGCUnlock(in_thread, calendars);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_getCalendars", "Failed");
			return ret;
		}
	}

exit:
	if (identifiers != slim_nil) {
		slim_memory_free(identifiers);
	}

	pix = JSCustom_AddMarkObject(in_thread, calendars);
	if (pix == slim_pix_nil) {
		JSCustom_JSObjectGCUnlock(in_thread, calendars);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_getCalendars", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	imanager = TBondiCalendarManager_Locate(manager);
	imanager->fCalendarsPix = pix;
	TBondiCalendarManager_Unlocate(manager);

	TJSCustomValue_SetObject(out_result, calendars);
	JSCustom_JSObjectGCUnlock(in_thread, calendars);

	return SLIM_E_OK;
}

slim_bool
Bondi_CalendarManager_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_CALENDAR_MANAGER_METHODS];
	slim_int result;
	slim_bool ok;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_CALENDAR_MANAGER_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getCalendars");
	method_list[0].fArgs = 0;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Bondi_CalendarManager_getCalendars;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_CALENDAR_READ;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = 1;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_CALENDAR_READ;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* no attribute */

	object_info.fName = SLIM_T("CalendarManager");
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Bondi_CalendarManager_New;
	object_info.fDeleteProc = Bondi_CalendarManager_Delete;
	object_info.fMethods = SLIM_BONDI_CALENDAR_MANAGER_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_CALENDAR_MANAGER_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_CALENDAR;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_CALENDAR_MANAGER, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_Register", "Failed");
		return slim_false;
	}

	ok = Bondi_Calendar_Register(in_manager, in_user_data);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_Register", "Failed");
		return slim_false;
	}

	ok = Bondi_Event_Register(in_manager, in_user_data);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_CalendarManager_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_CalendarManager_Register", "bondi.pim.calendar is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_BONDI_CALENDAR */
