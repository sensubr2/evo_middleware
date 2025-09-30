/*
	slim_jscustom_location.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_LOCATION
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#define SLIM_JSCUSTOM_LOCATION_METHODS		2
#define SLIM_JSCUSTOM_LOCATION_ATTRIBUTES	1

#define SLIM_WIDGET_FEATURE_LOCATION SLIM_T("http://access-company.com/nfw/api/1.0/location");
#define SLIM_WIDGET_FEATURE_LOCATION_GETINFO SLIM_T("http://access-company.com/nfw/api/1.0/location.getInfo");
#define SLIM_WIDGET_FEATURE_LOCATION_UPDATE SLIM_T("http://access-company.com/nfw/api/1.0/location.update");
#define SLIM_WIDGET_FEATURE_LOCATION_MEASURABLE SLIM_T("http://access-company.com/nfw/api/1.0/location.measurable");
#define SLIM_WIDGET_FEATURE_LOCATIONAGPS SLIM_T("http://access-company.com/nfw/api/1.0/locationAGps");

struct iTJSCustomLocationObject_ {
	slim_opaque fInstanceID;
	slim_word fSerialNumber;
	slim_int fType;			/* SLIM_JSCUSTOM_LOCATION_TYPE_XXX */
	slim_bool fAvailable;	/* means fInfo is available or not */
	TJSCustomLocationInfo fInfo;
};
typedef struct iTJSCustomLocationObject_ iTJSCustomLocationObject;
typedef struct iTJSCustomLocationObject_ **TJSCustomLocationObject;

#define TJSCustomLocationObject_Lock(self)		((iTJSCustomLocationObject *)slim_handle_lock((slim_handle)(self)))
#define TJSCustomLocationObject_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TJSCustomLocationObject_Locate(self)	((iTJSCustomLocationObject *)slim_handle_locate((slim_handle)(self)))
#define TJSCustomLocationObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

static slim_int
JSCustom_Location_NewX(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_int in_type, slim_opaque *out_object)
{
	slim_handle obj;
	TJSCustomLocationObjectClass *obj_class;
	iTJSCustomLocationObject *iobj;

	obj_class = (TJSCustomLocationObjectClass *)in_user_data;
	SLIM_ASSERT(obj_class != slim_nil);

	obj = slim_handle_alloc(sizeof(iTJSCustomLocationObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Location_NewX", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	iobj = slim_handle_lock(obj);
	iobj->fInstanceID = in_instance_id;
	iobj->fSerialNumber = obj_class->fNextSerialNumber;
	iobj->fType = in_type;
	iobj->fAvailable = slim_false;
	slim_memset(&iobj->fInfo, 0, sizeof(TJSCustomLocationInfo));
	slim_handle_unlock(obj);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Location_NewX",
		"Custom Object (%08X), SerNo (%d)", obj, obj_class->fNextSerialNumber);

	obj_class->fNextSerialNumber++;

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
}

static slim_int
JSCustom_Location_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
					  slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Location_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	return JSCustom_Location_NewX(in_user_data, in_instance_id, in_js_object,
		SLIM_JSCUSTOM_LOCATION_TYPE_CELLID, out_object);
}

static slim_int
JSCustom_LocationGPS_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
						 slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_LocationGPS_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	return JSCustom_Location_NewX(in_user_data, in_instance_id, in_js_object,
		SLIM_JSCUSTOM_LOCATION_TYPE_GPS, out_object);
}

static void
JSCustom_Location_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TJSCustomLocationObjectClass *obj_class;
	TJSCustomLocationObject obj;
	iTJSCustomLocationObject *iobj;

	obj_class = (TJSCustomLocationObjectClass *)in_user_data;
	SLIM_ASSERT(obj_class != slim_nil);

	obj = (TJSCustomLocationObject)in_object;
	SLIM_ASSERT(obj != slim_nil);

	iobj = TJSCustomLocationObject_Lock(obj);
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO3("JSCustom_Location_Delete",
		"Call slimJSCustomLocationObjectCancelUpdatePeer() with InstanceID (%08X), Type (%d), SerNo (%d) ",
		iobj->fInstanceID, iobj->fType, iobj->fSerialNumber);
	slimJSCustomLocationObjectCancelUpdatePeer(obj_class->fUserData, iobj->fInstanceID, iobj->fType,
		(slim_opaque)iobj->fSerialNumber);
	TJSCustomLocationObject_Unlock(obj);

	slim_handle_free((slim_handle)obj);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Location_Delete", "Custom Object (%08X)", in_object);
}

static slim_bool
TString_JSCustomLocation_FormatDouble(TString self, TStringFormatCookie *inout_cookie, slim_double in_double)
{
	slim_int len;
	slim_char buf[64];	/* see also TJSNumberPrototype_toString() in jsnum.c */

	len = js_double_tostring(in_double, 10, buf);
	if(!TString_FormatReserve(self, inout_cookie, len)) {
		return slim_false;
	}

	slim_memcpy(inout_cookie->fBuf + inout_cookie->fOffset, buf, len);
	inout_cookie->fOffset += len;

	return slim_true;
}

static slim_int
JSCustom_Location_measurable_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	slim_bool measurable;
	TJSCustomLocationObjectClass *obj_class;
	TJSCustomLocationObject obj;
	iTJSCustomLocationObject *iobj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Location_measurable_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	obj_class = (TJSCustomLocationObjectClass *)in_user_data;
	SLIM_ASSERT(obj_class != slim_nil);

	obj = (TJSCustomLocationObject)in_object;
	SLIM_ASSERT(obj != slim_nil);

	iobj = TJSCustomLocationObject_Lock(obj);
	measurable = slimJSCustomLocationObjectMeasurablePeer(obj_class->fUserData, in_instance_id,
		iobj->fType);
	TJSCustomLocationObject_Unlock(obj);

	TJSCustomValue_SetBoolean(out_value, measurable);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Location_measurable_Getter", "Measurable (%d)",
		measurable);

	return SLIM_E_OK;
}

static slim_int
JSCustom_Location_getInfo(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_bool available, ok;
	slim_char *str;
	TString json;
	TStringFormatCookie cookie;
	TJSCustomLocationObject obj;
	iTJSCustomLocationObject *iobj;

	SLIM_ASSERT(in_argc == 0);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Location_getInfo",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	obj = (TJSCustomLocationObject)in_object;
	SLIM_ASSERT(obj != slim_nil);

	iobj = TJSCustomLocationObject_Locate(obj);
	available = iobj->fAvailable;
	TJSCustomLocationObject_Unlocate(obj);
	if (!available) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_Location_getInfo", "Not available");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	/*
	 * To avoid syntax error when performing eval(), JSON string must be enclosed with parentheses
	 *
	 *   eval("({timeStamp:...})");
	 */
	json = String_NewCS(SLIM_T("({"));
	if (json == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Location_getInfo", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	TString_StartFormat(json, &cookie);

	iobj = TJSCustomLocationObject_Lock(obj);

	/* timeStamp */
	ok = TString_FormatCS(json, &cookie, SLIM_T("timeStamp:"));
	if (!ok) {
		goto end;
	}
	ok = TString_JSCustom_FormatTime(json, &cookie, &iobj->fInfo.fTimeStamp);
	if (!ok) {
		goto end;
	}

	/* altitude */
	if (iobj->fInfo.fFlag & SLIM_JSCUSTOM_LOCATIONINFO_ALTITUDE) {
		ok = TString_FormatCS(json, &cookie, SLIM_T(",altitude:"));
		if (!ok) {
			goto end;
		}
		ok = TString_JSCustomLocation_FormatDouble(json, &cookie, iobj->fInfo.fAltitude);
		if (!ok) {
			goto end;
		}
	}

	/* latitude */
	if (iobj->fInfo.fFlag & SLIM_JSCUSTOM_LOCATIONINFO_LATITUDE) {
		ok = TString_FormatCS(json, &cookie, SLIM_T(",latitude:"));
		if (!ok) {
			goto end;
		}
		ok = TString_JSCustomLocation_FormatDouble(json, &cookie, iobj->fInfo.fLatitude);
		if (!ok) {
			goto end;
		}
	}

	/* longitude */
	if (iobj->fInfo.fFlag & SLIM_JSCUSTOM_LOCATIONINFO_LONGITUDE) {
		ok = TString_FormatCS(json, &cookie, SLIM_T(",longitude:"));
		if (!ok) {
			goto end;
		}
		ok = TString_JSCustomLocation_FormatDouble(json, &cookie, iobj->fInfo.fLongitude);
		if (!ok) {
			goto end;
		}
	}

	/* accuracy */
	if (iobj->fType == SLIM_JSCUSTOM_LOCATION_TYPE_GPS &&
		iobj->fInfo.fFlag & SLIM_JSCUSTOM_LOCATIONINFO_ACCURACY) {
		ok = TString_FormatCS(json, &cookie, SLIM_T(",accuracy:"));
		if (!ok) {
			goto end;
		}
		ok = TString_FormatInt(json, &cookie, iobj->fInfo.fAccuracy);
		if (!ok) {
			goto end;
		}
	}

	ok = TString_FormatCS(json, &cookie, SLIM_T("})"));

end:
	TJSCustomLocationObject_Unlock(obj);

	TString_EndFormat(json, &cookie);

	if (!ok) {
		TString_Delete(json);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Location_getInfo", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	str = TString_Lock(json);
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Location_getInfo", "JSON (%s)", str);
	TJSCustomValue_SetEval(out_result, str);
	TString_Unlock(json);
	TString_Delete(json);

	if (TJSCustomValue_Type(out_result) != SLIM_JSCUSTOMVALUE_TYPE_EVAL) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Location_getInfo", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
JSCustom_Location_update(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_bool ok;
	TJSCustomLocationObjectClass *obj_class;
	TJSCustomLocationObject obj;
	iTJSCustomLocationObject *iobj;

	SLIM_ASSERT(in_argc == 0);

	obj_class = (TJSCustomLocationObjectClass *)in_user_data;
	SLIM_ASSERT(obj_class != slim_nil);

	obj = (TJSCustomLocationObject)in_object;
	SLIM_ASSERT(obj != slim_nil);

	iobj = TJSCustomLocationObject_Lock(obj);
	ok = slimJSCustomLocationObjectRequestUpdatePeer(obj_class->fUserData, in_instance_id,
		iobj->fType, (slim_opaque)iobj->fSerialNumber);
	TJSCustomLocationObject_Unlock(obj);

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_Location_update",
			"InstanceID (%08X), Custom Object (%08X): Requested", in_instance_id, in_object);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN2("JSCustom_Location_update",
			"InstanceID (%08X), Custom Object (%08X): Failed", in_instance_id, in_object);
	}
#endif

	TJSCustomValue_SetBoolean(out_result, ok);

	return SLIM_E_OK;
}

slim_bool
JSCustom_Location_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JSCUSTOM_LOCATION_METHODS];
	TJSCustomAttributeInfo attr_list[SLIM_JSCUSTOM_LOCATION_ATTRIBUTES];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JSCUSTOM_LOCATION_METHODS);
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JSCUSTOM_LOCATION_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getInfo");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 0;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_EVAL;
	method_list[0].fInvokeProc = JSCustom_Location_getInfo;
	method_list[0].fFeature = SLIM_WIDGET_FEATURE_LOCATION_GETINFO;

	method_list[1].fName = SLIM_T("update");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 0;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[1].fInvokeProc = JSCustom_Location_update;
	method_list[1].fFeature = SLIM_WIDGET_FEATURE_LOCATION_UPDATE;

	attr_list[0].fName = SLIM_T("measurable");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[0].fGetterProc = JSCustom_Location_measurable_Getter;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_WIDGET_FEATURE_LOCATION_MEASURABLE;

	object_info.fName = SLIM_T("Location");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = JSCustom_Location_New;
	object_info.fDeleteProc = JSCustom_Location_Delete;
	object_info.fMethods = SLIM_JSCUSTOM_LOCATION_METHODS;;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JSCUSTOM_LOCATION_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_WIDGET_FEATURE_LOCATION;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_T("widget.location"), &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_Location_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_Location_Register", "widget.location is registered");
	return slim_true;
}

slim_bool
JSCustom_LocationAGps_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JSCUSTOM_LOCATION_METHODS];
	TJSCustomAttributeInfo attr_list[SLIM_JSCUSTOM_LOCATION_ATTRIBUTES];

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JSCUSTOM_LOCATION_METHODS);
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_JSCUSTOM_LOCATION_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getInfo");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 0;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_EVAL;
	method_list[0].fInvokeProc = JSCustom_Location_getInfo;
	method_list[0].fFeature = SLIM_WIDGET_FEATURE_LOCATION_GETINFO;

	method_list[1].fName = SLIM_T("update");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 0;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[1].fInvokeProc = JSCustom_Location_update;
	method_list[1].fFeature = SLIM_WIDGET_FEATURE_LOCATION_UPDATE;

	attr_list[0].fName = SLIM_T("measurable");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[0].fGetterProc = JSCustom_Location_measurable_Getter;
	attr_list[0].fSetterProc = slim_nil;
	attr_list[0].fFeature = SLIM_WIDGET_FEATURE_LOCATION_MEASURABLE;

	object_info.fName = SLIM_T("LocationAGps");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = JSCustom_LocationGPS_New;
	object_info.fDeleteProc = JSCustom_Location_Delete;
	object_info.fMethods = SLIM_JSCUSTOM_LOCATION_METHODS;;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_JSCUSTOM_LOCATION_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_WIDGET_FEATURE_LOCATIONAGPS;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_T("widget.locationAGps"), &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_LocationAGps_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_LocationAGps_Register",
		"widget.locationAGps is registered");
	return slim_true;
}

/*
 * @retval  SLIM_E_OK        Succeeded in updating location information
 * @retval  SLIM_E_NOTFOUND  Target custom object is not found
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_GENERIC   Other error
 */
static slim_int
TBrowserPane_WidgetLocationNotifyUpdate(TBrowserPane *self, TWidgetClass *in_widget_class,
	slim_int in_type, slim_opaque in_object_id, TJSCustomLocationInfo *in_info)
{
	slim_bool ok;
	slim_int result;
	slim_pix pix;
	slim_opaque custom_obj;
	TPageDepot *depot;
	TPageDepotScriptEngine *script_engine;
	TJSContext context;
	TJSClass *js_class;
	TJSThread thread;
	TJSObject gobj, obj, fobj;
	TJSObjectClass *obj_class;
	TJSCustomProperty property;
	iTJSCustomLocationObject *ilocation;
	TJSGlueValue value;

	depot = TBrowserPane_PageDepot(self);
	script_engine = TPageDepot_FindScriptEngine(depot, SLIM_MIME_TEXT_JAVASCRIPT, slim_false);
	SLIM_ASSERT(script_engine != slim_nil);
	if (script_engine == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	context = (TJSContext)script_engine->fContext;
	if (context == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	js_class = TJSContext_JSClass(context);
	SLIM_ASSERT(js_class != slim_nil);

	gobj = TJSContext_GObj(context);
	SLIM_ASSERT(gobj != slim_nil);

	thread = JSThread_New(context);
	if (thread == slim_nil) {
		return SLIM_E_NOMEM;
	}
#ifdef SLIM_CONFIG_LOOM_DEBUG
	
	if(thread)
	{
		thread->fPageDepotScriptEngine = (slim_opaque)script_engine;
	}
#endif

	/* find target proxy object */

	ok = TJSObject_InvokeGetSS(thread, gobj, SLIM_T("widget"), 6, &value);
	if (!ok) {
		TJSThread_Delete(thread);
		return SLIM_E_NOTFOUND;
	}

	if (!TJSGlueValue_IsObj(&value)) {
		TJSGlueValue_DeleteNTS(&value);
		TJSThread_Delete(thread);
		return SLIM_E_NOTFOUND;
	}

	obj = TJSGlueValue_Obj(&value);
	if (obj == slim_nil) {
		TJSThread_Delete(thread);
		return SLIM_E_NOTFOUND;
	}

	if (in_type == SLIM_JSCUSTOM_LOCATION_TYPE_CELLID) {
		ok = TJSObject_InvokeGetSS(thread, obj, SLIM_T("location"), 8, &value);
	} else {
		ok = TJSObject_InvokeGetSS(thread, obj, SLIM_T("locationAGps"), 12, &value);
	}
	if (!ok) {
		TJSThread_Delete(thread);
		return SLIM_E_NOTFOUND;
	}

	if (!TJSGlueValue_IsObj(&value)) {
		TJSGlueValue_DeleteNTS(&value);
		TJSThread_Delete(thread);
		return SLIM_E_NOTFOUND;
	}

	obj = TJSGlueValue_Obj(&value);
	if (obj == slim_nil) {
		TJSThread_Delete(thread);
		return SLIM_E_NOTFOUND;
	}

	/* check proxy object */

	obj_class = TJSObject_Class(js_class, obj);
	if (obj_class->fID != SLIM_JSCUSTOM_OBJCLASS_JS_PROXY) {
		TJSThread_Delete(thread);
		return SLIM_E_NOTFOUND;
	}

	ok = TJSProxyObject_UserData(js_class, obj, &custom_obj, &pix);
	SLIM_ASSERT(ok);
	if (!ok) {
		TJSThread_Delete(thread);
		return SLIM_E_NOTFOUND;
	}

	ilocation = TJSCustomLocationObject_Locate((TJSCustomLocationObject)custom_obj);
	ok = (ilocation->fSerialNumber == (slim_word)in_object_id);
	TJSCustomLocationObject_Unlocate((TJSCustomLocationObject)custom_obj);
	if (!ok) {
		TJSThread_Delete(thread);
		return SLIM_E_NOTFOUND;
	}

	TJSCustomManager_GetProperty(&in_widget_class->fJSCustomClass.fJSCustomManager, pix, &property);
	SLIM_ASSERT(property.uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT);
	if (property.uCommon.fType != SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT) {
		TJSThread_Delete(thread);
		return SLIM_E_GENERIC;
	}

	if (in_type == SLIM_JSCUSTOM_LOCATION_TYPE_CELLID) {
		SLIM_ASSERT(TFixedString_EqualSS(property.uObject.fObjectName, SLIM_T("Location"), 8));
		if (!TFixedString_EqualSS(property.uObject.fObjectName, SLIM_T("Location"), 8)) {
			TJSThread_Delete(thread);
			return SLIM_E_GENERIC;
		}
	} else {
		SLIM_ASSERT(TFixedString_EqualSS(property.uObject.fObjectName, SLIM_T("LocationAGps"), 12));
		if (!TFixedString_EqualSS(property.uObject.fObjectName, SLIM_T("LocationAGps"), 12)) {
			TJSThread_Delete(thread);
			return SLIM_E_GENERIC;
		}
	}

	/* update location info */

	ilocation = TJSCustomLocationObject_Lock((TJSCustomLocationObject)custom_obj);
	if (in_info == slim_nil) {
		ilocation->fAvailable = slim_false;
	} else {
		ilocation->fAvailable = slim_true;
		slim_memcpy(&ilocation->fInfo, in_info, sizeof(TJSCustomLocationInfo));
	}
	TJSCustomLocationObject_Unlock((TJSCustomLocationObject)custom_obj);

	/* invoke event handler */

	ok = TJSObject_InvokeGetSS(thread, obj, SLIM_T("onupdate"), 8, &value);
	if (!ok) {
		TJSThread_Delete(thread);
		return SLIM_E_OK;
	}

	if (!TJSGlueValue_IsObj(&value)) {
		TJSGlueValue_DeleteNTS(&value);
		TJSThread_Delete(thread);
		return SLIM_E_OK;
	}

	fobj = TJSGlueValue_FObj(&value);
	if (fobj == slim_nil) {
		TJSThread_Delete(thread);
		return SLIM_E_OK;
	}

	ok = TJSThread_Begin(thread);
	if (!ok) {
		TJSThread_Delete(thread);
		return SLIM_E_NOMEM;
	}

	ok = TJSThread_DoCall(thread, obj, fobj, slim_nil, 0);
	if (!ok) {
		TJSThread_End(thread);
		TJSThread_Delete(thread);
		return SLIM_E_NOMEM;
	}

	result = TPageDepot_NewPageThread_Timer(depot, script_engine, (slim_opaque)thread, slim_nil,
		slim_nil, slim_nil, &pix);
	if (result != SLIM_E_OK) {
		SLIM_ASSERT(result == SLIM_E_NOMEM || result == SLIM_E_GENERIC);
		TJSThread_End(thread);
		TJSThread_Delete(thread);
		return result;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("TBrowserPane_WidgetLocationNotifyUpdate",
		"onupdate event handler has been invoked on JavaScript object (%08X)", obj);

	/* TJSThread will be deleted just after the event handler finishes */

	return SLIM_E_OK;
}

/*
 * @retval  SLIM_E_OK        Succeeded in updating location information
 * @retval  SLIM_E_NOTFOUND  Target custom object is not found
 * @retval  SLIM_E_NOMEM     Insufficient memory
 * @retval  SLIM_E_GENERIC   Other error
 */
static slim_int
TBrowserWindow_WidgetLocationNotifyUpdate(TBrowserWindow *self, TWidgetClass *in_widget_class,
	slim_int in_type, slim_opaque in_object_id, TJSCustomLocationInfo *in_info)
{
	slim_int result, dir;
	TWidget widget;
	TBrowserPane *root, *pane;
	TBrowserPaneTraverse trav;

	widget = TBrowserWindow_Widget(self);
	if (widget == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	root = TBrowserWindow_RootPane(self);
	if (root == slim_nil) {
		return SLIM_E_NOTFOUND;
	}

	result = SLIM_E_NOTFOUND;

	TBrowserPaneTraverse_Initialize(&trav, root, SLIM_DOWN);
	while (!TBrowserPaneTraverse_Visited(&trav, root, SLIM_UP)) {
		TBrowserPaneTraverse_Next(&trav, &pane, &dir);
		if (dir != SLIM_DOWN || TBrowserPane_IsFrameSet(pane)) {
			continue;
		}

		result = TBrowserPane_WidgetLocationNotifyUpdate(pane, in_widget_class, in_type,
			in_object_id, in_info);
		if (result != SLIM_E_NOTFOUND) {
			break;
		}
	}

	return result;
}

SLIM_API void
TBrowser_WidgetLocationNotifyUpdate(TBrowser *self, slim_int in_type, slim_opaque in_object_id,
	TJSCustomLocationInfo *in_info)
{
	slim_int result;
	TWidgetClass *widget_class;
	TBrowserWindow *window, *cur_window, *start_window;

	widget_class = TBrowser_WidgetClass(self);
	SLIM_ASSERT(widget_class != slim_nil);
	if (widget_class == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("TBrowser_WidgetLocationNotifyUpdate",
			"TBrowser_WidgetInitialize() must be called");
		return;
	}

	result = SLIM_E_NOTFOUND;
	window = self->fBrowserWindowClass.fBrowserWindow;
	cur_window = self->fCurrentProcessingWindow;
	start_window = window;

	while (window != slim_nil) {
		self->fCurrentProcessingWindow = window;
		result = TBrowserWindow_WidgetLocationNotifyUpdate(window, widget_class, in_type,
			in_object_id, in_info);
		if (result != SLIM_E_NOTFOUND) {
			break;
		}
		window = window->fNext;
		if (start_window == window) {
			break;
		}
	}

	self->fCurrentProcessingWindow = cur_window;

	if (result == SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("TBrowser_WidgetLocationNotifyUpdate",
			"Call TBrowser_WakeUpApplication()");
		TBrowser_WakeUpApplication(self);
	}
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_LOCATION */
