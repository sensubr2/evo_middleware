/*
	slim_jil_device.c
	Copyright(c) 2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JIL_DEVICE
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/jil/jil.h>
#include <slim/private/widget/widgetplayer/jil/jil.h>

#ifdef SLIM_CONFIG_USE_JIL_FILE
#define SLIM_JIL_DEVICE_FILE_METHODS 2
#else
#define SLIM_JIL_DEVICE_FILE_METHODS 0
#endif /* SLIM_CONFIG_USE_JIL_FILE */

#define SLIM_JIL_DEVICE_NOTFILE_METHODS 2

#define SLIM_JIL_DEVICE_METHODS (SLIM_JIL_DEVICE_FILE_METHODS + SLIM_JIL_DEVICE_NOTFILE_METHODS)

#define SLIM_JIL_DEVICE_ATTRIBUTES 0

#define SLIM_JIL_DEVICE_PROPERTY_PATH SLIM_T("Widget.Device")
#define SLIM_JIL_DEVICE_NAME SLIM_T("JILDevice")

#define SLIM_JIL_FEATURE_DEVICE SLIM_T("http://jil.org/jil/api/1.1/device")
#define SLIM_JIL_FEATURE_DEVICE_GETAVAILABLEAPPLICATIONS SLIM_T("http://jil.org/jil/api/1.1/device.getAvailableApplications")
#define SLIM_JIL_FEATURE_DEVICE_LAUNCHAPPLICATION SLIM_T("http://jil.org/jil/api/1.1/device.launchApplication")
#ifdef SLIM_CONFIG_USE_JIL_FILE
#define SLIM_JIL_FEATURE_DEVICE_GETDIRECTORYFILENAMES SLIM_T("http://jil.org/jil/api/1.1/device.getDirectoryFileNames")
#define SLIM_JIL_FEATURE_DEVICE_GETFILE SLIM_T("http://jil.org/jil/api/1.1/device.getFile")
#endif /* SLIM_CONFIG_USE_JIL_FILE */

#define SLIM_JIL_DEVICE_ATTRIBUTE_WIDGETENGINENAME			SLIM_T("widgetEngineName")
#define SLIM_JIL_DEVICE_ATTRIBUTE_WIDGETENGINEPROVIDER		SLIM_T("widgetEngineProvider")
#define SLIM_JIL_DEVICE_ATTRIBUTE_WIDGETENGINEVERSION		SLIM_T("widgetEngineVersion")

/* ApplicationTypes */
#define SLIM_JIL_APPLICATIONTYPES_CONSATTRIBUTES SLIM_ARRAYSIZE(cSlimConstAttributeInfo_JilApplicationTypes)
SLIM_PRIVATE SLIM_ROM TJSCustomConstAttributeInfo cSlimConstAttributeInfo_JilApplicationTypes[] = {
	{SLIM_T("ALARM"), 5, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_ALARM},
	{SLIM_T("BROWSER"), 7, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_BROWSER},
	{SLIM_T("CALCULATOR"), 10, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_CALCULATOR},
	{SLIM_T("CALENDAR"), 8, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_CALENDAR},
	{SLIM_T("CAMERA"), 6, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_CAMERA},
	{SLIM_T("CONTACTS"), 8, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_CONTACTS},
	{SLIM_T("FILES"), 5, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_FILES},
	{SLIM_T("GAMES"), 5, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_GAMES},
	{SLIM_T("MAIL"), 4, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_MAIL},
	{SLIM_T("MEDIAPLAYER"), 11, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_MEDIAPLAYER},
	{SLIM_T("MESSAGING"), 9, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_MESSAGING},
	{SLIM_T("PHONECALL"), 9, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_PHONECALL},
	{SLIM_T("PICTURES"), 8, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_PICTURES},
	{SLIM_T("PROG_MANAGER"), 12, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_PROG_MANAGER},
	{SLIM_T("SETTINGS"), 8, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_SETTINGS},
	{SLIM_T("TASKS"), 5, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_TASKS},
	{SLIM_T("WIDGET_MANAGER"), 14, SLIM_JSCUSTOMVALUE_TYPE_STRING, (slim_opaque)SLIM_JIL_APPLICATION_TYPE_WIDGET_MANAGER}
};

struct iTJilDeviceObject_ {
	slim_int fState;
	slim_opaque fIter;
	slim_opaque fInstanceId;
	slim_pix fFileArrayPix;
	TJSCustomManager *fManager;
};
typedef struct iTJilDeviceObject_ iTJilDeviceObject;
typedef struct iTJilDeviceObject_ **TJilDeviceObject;

enum {
	SLIM_JIL_DEVICE_STATE_IDLE = 0,
	SLIM_JIL_DEVICE_STATE_PROCESSING,
	SLIM_JIL_DEVICE_STATES
};

#define TJilDeviceObject_Lock(self)			((iTJilDeviceObject *)slim_handle_lock((slim_handle)(self)))
#define TJilDeviceObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TJilDeviceObject_Locate(self)		((iTJilDeviceObject *)slim_handle_locate((slim_handle)(self)))
#define TJilDeviceObject_Unlocate(self)		(slim_handle_unlocate((slim_handle)(self)))

static slim_int
Jil_Device_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_int i, result;
	slim_opaque apptype_obj;
	TJSCustomValue value;
	slim_handle obj;
	iTJilDeviceObject *iobj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Device_New", "InstanceID (%08X), Object (%08X)", in_instance_id, in_js_object);

	result = JSCustom_JSObject_PutCS_CS(in_js_object, in_thread, SLIM_JIL_DEVICE_ATTRIBUTE_WIDGETENGINENAME, SLIM_JIL_WIDGETENGINE_NAME, slim_true);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_New", "Failed");
		return result;
	}

	result = JSCustom_JSObject_PutCS_CS(in_js_object, in_thread, SLIM_JIL_DEVICE_ATTRIBUTE_WIDGETENGINEPROVIDER, SLIM_JIL_WIDGETENGINE_PROVIDER, slim_true);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_New", "Failed");
		return result;
	}

	result = JSCustom_JSObject_PutCS_CS(in_js_object, in_thread, SLIM_JIL_DEVICE_ATTRIBUTE_WIDGETENGINEVERSION, SLIM_JIL_WIDGETENGINE_VERSION, slim_true);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_New", "Failed");
		return result;
	}

	apptype_obj = JSCustom_NewJSObject(in_thread);
	if (apptype_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	} 

	for (i = 0; i < SLIM_JIL_APPLICATIONTYPES_CONSATTRIBUTES; i++) {
		result = JSCustom_SetConstAttribute(apptype_obj, in_thread, (TJSCustomConstAttributeInfo *)&cSlimConstAttributeInfo_JilApplicationTypes[i]);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_New", "Failed");
			JSCustom_JSObjectGCUnlock(in_thread, apptype_obj);
			return result;
		}
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, apptype_obj);

	result = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_T("ApplicationTypes"), &value, slim_true);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_New", "Failed");
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(in_thread, apptype_obj);
		return result;
	}

	TJSCustomValue_Finalize(&value);
	JSCustom_JSObjectGCUnlock(in_thread, apptype_obj);

	obj = slim_handle_alloc(sizeof(iTJilDeviceObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_New", "Insufficient memory");
		*out_object = slim_nil;
		return SLIM_E_NOMEM;
	}

	iobj = TJilDeviceObject_Locate(obj);
	iobj->fInstanceId = in_instance_id;
	iobj->fManager = WidgetJS_CustomManager((TJSThread)in_thread);
	iobj->fState = SLIM_JIL_DEVICE_STATE_IDLE;
	iobj->fIter = slim_nil;
	iobj->fFileArrayPix = slim_pix_nil;
	TJilDeviceObject_Unlocate(obj);

	*out_object = (slim_opaque)obj;
	return SLIM_E_OK;
}

static void
Jil_Device_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	iTJilDeviceObject *iobj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Jil_Device_Delete", "Custom Object (%08X)", in_object);

#ifdef SLIM_CONFIG_USE_JIL_FILE
	iobj = TJilDeviceObject_Locate(in_object);
	if (iobj->fState == SLIM_JIL_DEVICE_STATE_PROCESSING) {
		slimJilDeviceObjectEndEnumerateFilenamePeer(in_user_data, iobj->fInstanceId, iobj->fIter);
	}
	if (iobj->fFileArrayPix != slim_pix_nil) {
		TJSCustomManager_RemoveMarkItem(iobj->fManager, iobj->fFileArrayPix);
	}
	TJilDeviceObject_Unlocate(in_object);
#endif /* SLIM_CONFIG_USE_JIL_FILE */

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Jil_Device_getAvailableApplications(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_opaque app_array_obj;
	TJSCustomString *app_name;
	TJSCustomValue value;
	slim_char *str, *conv_str;
	slim_int app_number, result, i, conv_len;

	SLIM_ASSERT(in_argc == 0);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Device_getAvailableApplications", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	result = slimJilDeviceObjectGetAvailableApplicationsPeer(in_user_data, in_instance_id, &app_number, slim_nil);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectGetAvailableApplicationsPeer", "Failed");
		return result;
	}

	if (app_number < 0) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getAvailableApplications", "Failed");
		return SLIM_E_GENERIC;
	}

	app_name = slim_nil;

	if (app_number > 0) {
		app_name = slim_memory_alloc(app_number * sizeof(TJSCustomString));
		if (app_name == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getAvailableApplications", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		for (i = 0; i < app_number; i++) {
			TJSCustomString_Initialize(&app_name[i]);
		}

		result = slimJilDeviceObjectGetAvailableApplicationsPeer(in_user_data, in_instance_id, &app_number, app_name);
		switch (result) {
		case SLIM_E_OK:
			break;
		case SLIM_E_NOMEM:
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectGetAvailableApplicationsPeer", "Insufficient memory");
			goto error_0;
		case SLIM_E_GENERIC:
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectGetAvailableApplicationsPeer", "Failed");
			goto error_0;
		default:
			SLIM_ASSERT(slim_false);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectGetAvailableApplicationsPeer", "Failed");
			goto error_0;
		}
		SLIM_ASSERT(app_number > 0);
	}

	app_array_obj = JSCustom_ArrayObject_New(in_thread);
	if (app_array_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getAvailableApplications", "Insufficient memory");
		result = SLIM_E_NOMEM;
		goto error_0;
	}

	for (i = 0; i < app_number; i++) {
		str = TJSCustomString_String(&app_name[i]);
		conv_str = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread, str, slim_strlen(str), &conv_len);
		if (conv_str == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getAvailableApplications", "Insufficient memory");
			result = SLIM_E_NOMEM;
			goto error_1;
		}
		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetAllocString(&value, conv_str);
		result = JSCustom_ArrayObject_Append(app_array_obj, in_thread, &value, slim_nil);
		TJSCustomValue_Finalize(&value);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getAvailableApplications", "Failed");
			goto error_1;
		}
	}

	TJSCustomValue_SetObject(out_result, app_array_obj);
	JSCustom_JSObjectGCUnlock(in_thread, app_array_obj);

	for (i = 0; i < app_number; i++) {
		TJSCustomString_Finalize(&app_name[i]);
	}
	if (app_name != slim_nil) {
		slim_memory_free(app_name);
	}
	return SLIM_E_OK;

error_1:
	JSCustom_JSObjectGCUnlock(in_thread, app_array_obj);
error_0:
	for (i = 0; i < app_number; i++) {
		TJSCustomString_Finalize(&app_name[i]);
	}
	if (app_name != slim_nil) {
		slim_memory_free(app_name);
	}
	return result;
}

#ifdef SLIM_CONFIG_USE_JIL_FILE
static slim_int
iTJilDeviceObject_OnIdle(iTJilDeviceObject *self, slim_opaque in_user_data, slim_opaque in_instance_id, 
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_opaque file_array_obj;
	slim_int type, result, conv_len;
	slim_char *src_dir, *str;
	slim_pix pix;

	SLIM_ASSERT(in_argc == 1);

	type = TJSCustomValue_Type(&in_argv[0]);
	switch (type) {
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		str = TJSCustomString_String(&in_argv[0]);
		SLIM_ASSERT(str != slim_nil);
		src_dir = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread, str, slim_strlen(str), &conv_len);
		if (src_dir == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getDirectoryFileNames", "Insufficient memory");
			self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED:	/* fall through */
	case SLIM_JSCUSTOMVALUE_TYPE_NULL:
		src_dir = slim_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Device_getDirectoryFileNames", "in_argv[0] wrong type");
		TJSCustomValue_SetNull(out_result);
		self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
		return SLIM_E_OK;
	}

	result = slimJilDeviceObjectStartEnumerateFilenamePeer(in_user_data, in_instance_id, src_dir, &self->fIter);
	if (src_dir != slim_nil) {
		slim_memory_free(src_dir);
	}
	switch (result) {
	case SLIM_E_OK:
		break;
	case SLIM_E_INVAL:
		/* not a valid path */
		TJSCustomValue_SetNull(out_result);
		self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
		return SLIM_E_OK;
	case SLIM_E_GENERIC:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectStartEnumerateFilenamePeer", "Failed");
		self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
		return result;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectStartEnumerateFilenamePeer", "Failed");
		self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
		return result;
	}

	file_array_obj = JSCustom_ArrayObject_New(in_thread);
	if (file_array_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getDirectoryFileNames", "Insufficient memory");
		self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
		return SLIM_E_NOMEM;
	}

	pix = JSCustom_AddMarkObject(in_thread, file_array_obj);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getDirectoryFileNames", "Insufficient memory");
		JSCustom_JSObjectGCUnlock(in_thread, file_array_obj);
		self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
		return SLIM_E_NOMEM;
	}

	JSCustom_JSObjectGCUnlock(in_thread, file_array_obj);
	self->fFileArrayPix = pix;
	self->fState = SLIM_JIL_DEVICE_STATE_PROCESSING;
	return SLIM_E_WOULDBLOCK;
}

static slim_int
iTJilDeviceObject_OnProcessing(iTJilDeviceObject *self, slim_opaque in_user_data, slim_opaque in_instance_id, 
	slim_opaque in_thread, TJSCustomValue *out_result)
{
	slim_opaque file_array_obj;
	TJSCustomString file_name;
	TJSCustomValue value;
	slim_int result, conv_len, start_tick, max_stay_time;
	slim_char *str, *conv_str;

	result = SLIM_E_OK;
	max_stay_time = JSCustom_GetMaxStayTime(in_thread);
	start_tick = slimGetTickCount();

	while (!slimIsYielding() && ((slimGetTickCount() - start_tick) < max_stay_time)) {
		TJSCustomString_Initialize(&file_name);
		result = slimJilDeviceObjectNextFilenamePeer(in_user_data, in_instance_id, &self->fIter, &file_name);
		switch (result) {
		case SLIM_E_WOULDBLOCK:	/* not ready to get file name */
			TJSCustomString_Finalize(&file_name);
			self->fState = SLIM_JIL_DEVICE_STATE_PROCESSING;
			return result;
		case SLIM_E_OK: /* succeeded to get file name */
			str = TJSCustomString_String(&file_name);
			conv_str = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread, str, slim_strlen(str), &conv_len);
			TJSCustomString_Finalize(&file_name);
			if (conv_str == slim_nil) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getDirectoryFileNames", "Insufficient memory");
				self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
				result = SLIM_E_NOMEM;
				goto exit;
			}
			TJSCustomValue_Initialize(&value);
			TJSCustomValue_SetAllocString(&value, conv_str);

			SLIM_ASSERT(self->fFileArrayPix != slim_pix_nil);
			file_array_obj = JSCustom_GetMarkObject(in_thread, self->fFileArrayPix);

			result = JSCustom_ArrayObject_Append(file_array_obj, in_thread, &value, slim_nil);
			TJSCustomValue_Finalize(&value);
			if (result != SLIM_E_OK) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getDirectoryFileNames", "Failed");
				self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
				goto exit;
			}
			break;
		case SLIM_E_NOTFOUND: /* all files have been visited */
			TJSCustomString_Finalize(&file_name);
			break;
		case SLIM_E_NOMEM:
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectNextFilenamePeer", "Insufficient memory");
			TJSCustomString_Finalize(&file_name);
			self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
			goto exit;
		case SLIM_E_GENERIC:
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectNextFilenamePeer", "Failed");
			TJSCustomString_Finalize(&file_name);
			self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
			goto exit;
		default:
			SLIM_ASSERT(slim_false);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectNextFilenamePeer", "Failed");
			TJSCustomString_Finalize(&file_name);
			goto exit;
		}
		if (result != SLIM_E_OK) {
			SLIM_ASSERT(result == SLIM_E_NOTFOUND);
			break;
		}
	}
	if (result == SLIM_E_OK) {
		self->fState = SLIM_JIL_DEVICE_STATE_PROCESSING;
		return SLIM_E_WOULDBLOCK;
	}
	SLIM_ASSERT(result == SLIM_E_NOTFOUND);

	file_array_obj = JSCustom_GetMarkObject(in_thread, self->fFileArrayPix);
	TJSCustomValue_SetObject(out_result, file_array_obj);
	result = SLIM_E_OK;
exit:
	slimJilDeviceObjectEndEnumerateFilenamePeer(in_user_data, in_instance_id, self->fIter);
	JSCustom_RemoveMarkObject(in_thread, self->fFileArrayPix);
	self->fFileArrayPix = slim_pix_nil;
	self->fIter = slim_nil;
	self->fState = SLIM_JIL_DEVICE_STATE_IDLE;
	return result;
}

static slim_int
Jil_Device_getDirectoryFileNames(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int result;
	TJilDeviceObject device;
	iTJilDeviceObject *idevice;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Device_getDirectoryFileNames", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	device = (TJilDeviceObject)in_object;
	SLIM_ASSERT(device != slim_nil);

	idevice = TJilDeviceObject_Lock(device);

	switch (idevice->fState) {
	case SLIM_JIL_DEVICE_STATE_IDLE:
		result = iTJilDeviceObject_OnIdle(idevice, in_user_data, in_instance_id, in_thread, in_argc, in_argv, out_result);
		break;
	case SLIM_JIL_DEVICE_STATE_PROCESSING:
		result = iTJilDeviceObject_OnProcessing(idevice, in_user_data, in_instance_id, in_thread, out_result);
		break;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getDirectoryFileNames", "Failed");
		result = SLIM_E_GENERIC;
		break;
	}
	TJilDeviceObject_Unlock(device);
	return result;
}

static slim_int
Jil_Device_getFile(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TJilFileInfo file_info;
	slim_char *full_name, *str;
	slim_opaque file_obj;
	slim_int type, result, conv_len;

	SLIM_ASSERT(in_argc == 1);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Device_getFile", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	switch (type) {
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		str = TJSCustomString_String(&in_argv[0]);
		SLIM_ASSERT(str != slim_nil);
		full_name = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread, str, slim_strlen(str), &conv_len);
		if (full_name == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getFile", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED:	/* fall through */
	case SLIM_JSCUSTOMVALUE_TYPE_NULL:
		full_name = slim_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Device_getFile", "in_argv[0] wrong type");
		TJSCustomValue_SetNull(out_result);
		return SLIM_E_OK;
	}

	TJilFileInfo_Initialize(&file_info);

	result = slimJilDeviceObjectGetFilePeer(in_user_data, in_instance_id, full_name, &file_info);
	if (full_name != slim_nil) {
		slim_memory_free(full_name);
	}
	switch (result) {
	case SLIM_E_OK:
		break;
	case SLIM_E_INVAL:
		TJilFileInfo_Finalize(&file_info);
		TJSCustomValue_SetNull(out_result);
		return SLIM_E_OK;
	case SLIM_E_NOMEM:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectGetFilePeer", "Insufficient memory");
		goto error;
	case SLIM_E_GENERIC:
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectGetFilePeer", "Failed");
		goto error;
	default :
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimJilDeviceObjectGetFilePeer", "Failed");
		goto error;
	}

	file_obj = JSCustomObject_New(in_thread, SLIM_T("Widget.Device.File"), slim_nil);
	if (file_obj == slim_nil) {
		result = SLIM_E_NOMEM;
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getFile", "Insufficient memory");
		goto error;
	} 

	result = Jil_File_JilFileInfoToJSObject(&file_info, in_user_data, in_instance_id, in_thread, &file_obj);
	if (result != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, file_obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_getFile", "Failed");
		goto error;
	}

	TJSCustomValue_SetObject(out_result, file_obj);

	TJilFileInfo_Finalize(&file_info);
	JSCustom_JSObjectGCUnlock(in_thread, file_obj);

	return SLIM_E_OK;

error:
	TJilFileInfo_Finalize(&file_info);
	return result;
}

#endif /* SLIM_CONFIG_USE_JIL_FILE */

static slim_int
Jil_Device_launchApplication(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object, slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, conv_len;
	slim_char *str, *app_name, *app_para;

	SLIM_ASSERT(in_argc == 2);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Jil_Device_launchApplication", "InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	type = TJSCustomValue_Type(&in_argv[0]);
	switch (type) {
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		str = TJSCustomString_String(&in_argv[0]);
		SLIM_ASSERT(str != slim_nil);
		app_name = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread, str, slim_strlen(str), &conv_len);
		if (app_name == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_launchApplication", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED:	/* fall through */
	case SLIM_JSCUSTOMVALUE_TYPE_NULL:
		app_name = slim_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Device_launchApplication", "in_argv[0] wrong type");
		return SLIM_E_OK;
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	switch (type) {
	case SLIM_JSCUSTOMVALUE_TYPE_STRING:
		str = TJSCustomString_String(&in_argv[1]);
		SLIM_ASSERT(str != slim_nil);
		app_para = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread, str, slim_strlen(str), &conv_len);
		if (app_para == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_launchApplication", "Insufficient memory");
			if (app_name != slim_nil) {
				slim_memory_free(app_name);
			}
			return SLIM_E_NOMEM;
		}
		break;
	case SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED:	/* fall through */
	case SLIM_JSCUSTOMVALUE_TYPE_NULL:
		app_para = slim_nil;
		break;
	default:
		SLIM_ASSERT(slim_false);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Jil_Device_launchApplication", "in_argv[1] wrong type");
		if (app_name != slim_nil) {
			slim_memory_free(app_name);
		}
		return SLIM_E_OK;
	}

	slimJilDeviceObjectLaunchApplicationPeer(in_user_data, in_instance_id, app_name, app_para);
	if (app_name != slim_nil) {
		slim_memory_free(app_name);
	}
	if (app_para != slim_nil) {
		slim_memory_free(app_para);
	}

	return SLIM_E_OK;
}

slim_bool
Jil_Device_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JIL_DEVICE_METHODS];
	slim_int result, i;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JIL_DEVICE_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	i = 0;
	method_list[i].fName = SLIM_T("getAvailableApplications");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[i].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[i].fArgs = 0;
	method_list[i].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[i].fInvokeProc = Jil_Device_getAvailableApplications;
	method_list[i].fFeature = SLIM_JIL_FEATURE_DEVICE_GETAVAILABLEAPPLICATIONS;
	i++;

	method_list[i].fName = SLIM_T("launchApplication");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[i].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[i].fArgs = 2;
	method_list[i].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[i].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[i].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[i].fInvokeProc = Jil_Device_launchApplication;
	method_list[i].fFeature = SLIM_JIL_FEATURE_DEVICE_LAUNCHAPPLICATION;
	i++;

#ifdef SLIM_CONFIG_USE_JIL_FILE
	method_list[i].fName = SLIM_T("getDirectoryFileNames");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[i].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[i].fArgs = 1;
	method_list[i].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[i].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[i].fInvokeProc = Jil_Device_getDirectoryFileNames;
	method_list[i].fFeature = SLIM_JIL_FEATURE_DEVICE_GETDIRECTORYFILENAMES;
	i++;

	method_list[i].fName = SLIM_T("getFile");
#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	method_list[i].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	method_list[i].fArgs = 1;
	method_list[i].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[i].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[i].fInvokeProc = Jil_Device_getFile;
	method_list[i].fFeature = SLIM_JIL_FEATURE_DEVICE_GETFILE;
	i++;
#endif /* SLIM_CONFIG_USE_JIL_FILE */

#ifdef SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
#endif /* SLIM_CONFIG_WIDGET_JIL_NO_CHECK_FEATURE */
	object_info.fName = SLIM_JIL_DEVICE_NAME;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Jil_Device_New;
	object_info.fDeleteProc = Jil_Device_Delete;
	object_info.fMethods = SLIM_JIL_DEVICE_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JIL_DEVICE_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_JIL_FEATURE_DEVICE;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_JIL_DEVICE_PROPERTY_PATH, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Jil_Device_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Jil_Device_Register", "Widget.Device is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JIL_DEVICE */

