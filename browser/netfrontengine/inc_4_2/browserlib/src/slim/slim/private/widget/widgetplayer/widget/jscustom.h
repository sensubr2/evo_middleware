/*
	jscustom.h
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/private/widget/widgetplayer/widget/widgetjsglue.h>

#ifndef SLIM_JSCUSTOM_H_PRIVATE
#define SLIM_JSCUSTOM_H_PRIVATE

#ifdef SLIM_CONFIG_USE_JS_CUSTOM

SLIM_BEGIN_C_LINKAGE

/* TJSCustomProperty */

enum {
	SLIM_JSCUSTOMPROPERTY_TYPE_ROOT = 0,
	SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT,
	SLIM_JSCUSTOMPROPERTY_TYPE_METHOD,
	SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE,
	SLIM_JSCUSTOMPROPERTY_TYPES
};

#define SLIM_JSCUSTOMPROPERTY_COMMON_MEMBERS \
	slim_int fType;                          \
	slim_int fFlag;                          \
	TFixedString fName;                      \
	TFixedString fFeature;

struct TJSCustomProperty_Common_ {
	SLIM_JSCUSTOMPROPERTY_COMMON_MEMBERS
};
typedef struct TJSCustomProperty_Common_ TJSCustomProperty_Common;

struct TJSCustomProperty_Root_ {
	SLIM_JSCUSTOMPROPERTY_COMMON_MEMBERS
};
typedef struct TJSCustomProperty_Root_ TJSCustomProperty_Root;

struct TJSCustomProperty_Object_ {
	SLIM_JSCUSTOMPROPERTY_COMMON_MEMBERS
	slim_int fObjectType;
	TFixedString fObjectName;
	TJSCustomObjectNewProc fNewProc;
	TJSCustomObjectDeleteProc fDeleteProc;
	slim_opaque fUserData;
	slim_bool fReferableFromGlobal;
};
typedef struct TJSCustomProperty_Object_ TJSCustomProperty_Object;

struct TJSCustomProperty_Method_ {
	SLIM_JSCUSTOMPROPERTY_COMMON_MEMBERS
	slim_int fArgs;
	slim_byte fArgType[SLIM_JSCUSTOMMETHOD_MAX_ARGS];
	slim_int fReturnType;
	TJSCustomObjectInvokeProc fInvokeProc;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int fDeviceCaps;
	slim_handle fDeviceCapList; /* TFixedString */
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
};
typedef struct TJSCustomProperty_Method_ TJSCustomProperty_Method;

struct TJSCustomProperty_Attribute_ {
	SLIM_JSCUSTOMPROPERTY_COMMON_MEMBERS
	slim_int fValueType;
	TJSCustomObjectGetterProc fGetterProc;
	TJSCustomObjectSetterProc fSetterProc;
};
typedef struct TJSCustomProperty_Attribute_ TJSCustomProperty_Attribute;

union TJSCustomProperty_ {
	TJSCustomProperty_Common uCommon;
	TJSCustomProperty_Root uRoot;
	TJSCustomProperty_Object uObject;
	TJSCustomProperty_Method uMethod;
	TJSCustomProperty_Attribute uAttribute;
};
typedef union TJSCustomProperty_ TJSCustomProperty;

#ifdef SLIM_CONFIG_DEBUG
#define JSCUSTOM_ASSERT(test) ((test) ? (void)0 : slimDebugAssertFailPeer(#test, __FILE__, __LINE__, 0, 0))
#else
#define JSCUSTOM_ASSERT(test) ((void)0)
#endif

struct TJSCustom_UserObjectProperty_ {
	slim_int fDataType;			/* member type */
	slim_char *fName;			/* member name */
	slim_int fNameLen;			/* member name length */
	slim_int fOffSet;			/* member address offsetof */
	slim_int fEnableFlag;		/* enable flag */
	slim_bool fIsReadOnly;		/* read only */
};
typedef struct TJSCustom_UserObjectProperty_ TJSCustom_UserObjectProperty;

struct TJSCustom_MethodArgumentInfo_ {
	slim_int fType;			/* type */
	slim_opaque fDefault;	/* .idl default value */
};
typedef struct TJSCustom_MethodArgumentInfo_ TJSCustom_MethodArgumentInfo;

slim_int JSCustom_GetJSObjectProperty(slim_opaque in_obj, slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_opaque in_thread, TJSCustom_UserObjectProperty *in_property,
	slim_bool in_convert, TJSCustom_UserObjectBase *out_obj);

slim_int JSCustom_SetJSObjectProperty(TJSCustom_UserObjectBase *in_obj, slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_opaque in_thread, TJSCustom_UserObjectProperty *in_property,
	slim_opaque *out_obj);

/* TJSCustomFlagNameInfo */
struct TJSCustomFlagNameInfo_ {
	slim_int fFlag;
	slim_char *fName;
};
typedef struct TJSCustomFlagNameInfo_ TJSCustomFlagNameInfo;

slim_int JSCustomFlagNameInfo_GetName(slim_int in_flag, TJSCustomFlagNameInfo *in_info, TJSCustomValue *out_value);

slim_int JSCusstomFlagNameInfo_AppendArrayObject(slim_opaque in_thread, slim_int in_flag, slim_int in_num, TJSCustomFlagNameInfo *in_info, slim_opaque out_array_obj);

struct TJSCustomConstAttributeInfo_ {
	slim_char *fName;
	slim_int fNameLen;
	slim_int fType;
	slim_opaque fValue;
};
typedef struct TJSCustomConstAttributeInfo_ TJSCustomConstAttributeInfo;

TJSCustomManager *WidgetJS_CustomManager(TJSThread in_thread);
#define JSCustom_GetBrowserPane(thread) (WidgetJS_BrowserPane((TJSThread)(thread)))
#define JSCustom_GetBrowserWindow(thread) (WidgetJS_BrowserWindow((TJSThread)(thread)))
#define JSCustom_GetCustomManager(thread) (WidgetJS_CustomManager((TJSThread)(in_thread)))

slim_bool JSCustom_GetTime(slim_opaque in_thread, TJSCustomValue *in_value, slim_time *out_time);

slim_bool JSCustom_JSGlueValueToCustomValue(TJSThread in_thread, slim_int in_value_type,
				TJSGlueValue *in_value, TJSCustomValue *out_value);
slim_int JSCustom_CustomValueToJSGlueValue(slim_int in_value_type, TJSCustomValue *in_value, TJSThread in_thread, 
				slim_bool in_getter, TJSGlueValue *out_value);
slim_int JSCustom_SetConstAttribute(slim_opaque in_obj, slim_opaque in_thread, TJSCustomConstAttributeInfo *in_info);

slim_char* JSCustom_CharSet_Convert(slim_char *in_str, slim_int in_str_len, slim_int in_to_chset,
				slim_int in_from_chset, slim_int *out_len);
slim_char* JSCustom_ConvertToPlatformChar(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_thread, slim_char *in_str, slim_int in_str_len, slim_int *out_len);
slim_char* JSCustom_ConvertToThreadChar(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_thread, slim_char *in_str, slim_int in_str_len, slim_int *out_len);

slim_opaque JSCustomObject_New(slim_opaque in_thread, slim_char *in_name, slim_opaque in_custom_data);
slim_opaque TJSCustomObject_CustomObject(slim_opaque in_thread, slim_opaque in_object);
slim_opaque JSCustomObject_UserDataByPathCS(slim_opaque in_thread, slim_pix in_object_pix, slim_char *in_path);

slim_opaque JSCustom_NewJSObject(slim_opaque in_thread);
void JSCustom_JSObjectGCUnlock(slim_opaque in_thread, slim_opaque in_obj);

/* custom array object */

struct TJSCustomFoundInfo_ {
	slim_word fIndex;
	slim_opaque fUserData;
};
typedef struct TJSCustomFoundInfo_ TJSCustomFoundInfo;

typedef slim_int (*JSCustom_ArrayObject_FindProc)(slim_opaque in_object, slim_opaque in_thread,
							TJSCustomValue *in_value, slim_opaque in_arg, slim_opaque *out_user_data);

slim_opaque JSCustom_GetArrayObject(slim_opaque in_thread, TJSCustomValue *in_value);
slim_opaque JSCustom_ArrayObject_New(slim_opaque in_thread);
slim_int JSCustom_ArrayObject_Put(slim_opaque in_array_obj, slim_opaque in_thread, slim_char *in_prop,
				slim_int in_prop_len, TJSCustomValue *in_value);
slim_int JSCustom_ArrayObject_Append(slim_opaque in_array_obj, slim_opaque in_thread,
				TJSCustomValue *in_value, slim_word *out_index);
slim_int JSCustom_ArrayObject_RemoveIndex(slim_opaque in_array_obj, slim_opaque in_thread, slim_word in_index);
slim_int JSCustom_ArrayObject_RemoveAll(slim_opaque in_array_obj, slim_opaque in_thread);
slim_int JSCustom_ArrayObject_Find(slim_opaque in_array_obj, slim_opaque in_thread, slim_int in_value_type,
				JSCustom_ArrayObject_FindProc in_proc, slim_opaque in_arg, TJSCustomFoundInfo *out_found_info);
slim_int JSCustom_ArrayObject_GetCustomValue(slim_opaque in_array_obj, slim_opaque in_thread,
				slim_word in_index, slim_int in_type, TJSCustomValue *out_value);
#define JSCustom_ArrayObject_GetLength(in_array_obj, in_thread) (TJSGlueArrayObject_GetLength((TJSThread)(in_thread), (TJSObject)(in_array_obj)))

slim_bool JSCustom_NewCCodeObject(TJSThread in_thread, TJSObject in_object, slim_pix in_pix,
			TJSCustomProperty *in_property, TJSCCodeInfo *in_ccode_info, TJSGlueValue *out_value);

slim_opaque JSCustom_NewAsyncPendingObject(slim_opaque in_thread, slim_opaque in_data);
slim_bool JSCustom_IsFunctionObject(slim_opaque in_thread, slim_opaque in_fobj);
slim_int TBrowserPane_InvokeCallback(TBrowserPane *self, slim_opaque in_fobj, TJSCustomValue *in_argv, slim_int in_argc);
slim_int TBrowserWindow_InvokeCallback(TBrowserWindow *self, slim_opaque in_fobj,
				TJSCustomValue *in_argv, slim_int in_argc);
slim_int TBrowserPane_InvokeErrorCallback(TBrowserPane *self, slim_opaque in_fobj,
				slim_char *in_name, slim_char *in_message, slim_int in_code);
slim_int TBrowserWindow_InvokeErrorCallback(TBrowserWindow *self, slim_opaque in_fobj,
				slim_char *in_name, slim_char *in_message, slim_int in_code);
slim_int JSCustom_JSObject_PutCS_CustomValue(slim_opaque in_object, slim_opaque in_thread,
				slim_char *in_prop, TJSCustomValue *in_value, slim_bool in_readonly);
slim_int JSCustom_JSObject_PutCS_CS(slim_opaque in_object, slim_opaque in_thread, slim_char *in_prop,
					slim_char *in_value, slim_bool in_readonly);
slim_int JSCustom_JSObject_PutCS_JSObject(slim_opaque in_object, slim_opaque in_thread, slim_char *in_prop,
					slim_opaque in_src_obj, slim_bool in_readonly);
slim_int JSCustom_JSObject_Get(slim_opaque in_object, slim_opaque in_thread, slim_char *in_prop,
					TJSCustomValue *out_value);

struct TJSCustomEnumCookie_ {
	TJSObject fCurrentObj;
	slim_pix fCurrentPix;
	slim_int fEnumData;	/* user data for extension */
};
typedef struct TJSCustomEnumCookie_ TJSCustomEnumCookie;

struct TJSCustomEnumInfo_ {
	slim_opaque fThread;
	slim_opaque fJSObject;
	slim_opaque fFirstJSObject;
	TJSCustomEnumCookie fCookie;
};
typedef struct TJSCustomEnumInfo_ TJSCustomEnumInfo;

slim_int TJSCustomEnumInfo_Initialize(TJSCustomEnumInfo *self, slim_opaque in_thread, slim_opaque in_obj);
void TJSCustomEnumInfo_Finalize(TJSCustomEnumInfo *self);
slim_int TJSCustomEnumInfo_Enumerate(TJSCustomEnumInfo *self, TFixedString *out_id, TJSCustomValue *out_value);

/* async info*/

typedef struct iTJSCustomAsyncInfo_ **TJSCustomAsyncInfo;

typedef slim_int (*JSCustomAsyncNotifyProc)(slim_opaque in_custom_obj, TJSCustomAsyncInfo in_info,
							slim_int in_notify_type, slim_opaque in_result_data,
							JSCustomNotifyAsyncResultData_DeleteProc in_proc);
typedef slim_int (*JSCustomAsyncPendingProc)(slim_opaque in_custom_obj, TJSCustomAsyncInfo in_info,
											 slim_opaque in_thread, TJSCustomValue *out_result);
typedef void (*JSCustomAsyncInfoUserDataDeleteProc)(slim_opaque in_user_data);

struct TJSCustomAsyncParam_ {
	slim_int fAsyncMethodType;
	slim_int fFuncObjs;
	slim_opaque *fFuncObj;
	TBrowserPane *fPane;
	JSCustomAsyncNotifyProc fNotifyProc;
	JSCustomAsyncPendingProc fPendingProc;
	slim_opaque fCustomObject;
	slim_opaque fCustomJSObject;
	slim_opaque fAppHandle;
	slim_opaque fUserData;
	JSCustomAsyncInfoUserDataDeleteProc fUserDataDeleteProc;
};
typedef struct TJSCustomAsyncParam_ TJSCustomAsyncParam;

struct iTJSCustomAsyncInfo_ {
	slim_pix fItemPix; /* this is pix in list */
	slim_int fAsyncMethodType;
	slim_bool fIsNotified;
	slim_int fFuncObjs;
	slim_handle fFuncObjList; /* TJSObject list */
	TBrowserPane *fPane;
	JSCustomAsyncNotifyProc fNotifyProc;
	JSCustomAsyncPendingProc fPendingProc; /* for library callback */
	slim_opaque fCustomObject;
	TJSObject fCustomJSObject;
	slim_opaque fAppHandle;
	slim_opaque fUserData; /* for library */
	JSCustomAsyncInfoUserDataDeleteProc fUserDataDeleteProc;
	slim_opaque fAsyncUserData;
	JSCustomAsyncUserData_CancelProc fAsyncUserDataCancelProc; /* for application callback(cancelPeer) */
	JSCustomAsyncUserData_DeleteProc fAsyncUserDataDeleteProc;	
};
typedef struct iTJSCustomAsyncInfo_ iTJSCustomAsyncInfo;

#define TJSCustomAsyncInfo_Lock(self)		((iTJSCustomAsyncInfo *)slim_handle_lock((slim_handle)(self)))
#define TJSCustomAsyncInfo_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TJSCustomAsyncInfo_Locate(self)	((iTJSCustomAsyncInfo *)slim_handle_locate((slim_handle)(self)))
#define TJSCustomAsyncInfo_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TJSCustomAsyncInfo_ItemPix(self) (slim_handle_peek_pix((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fItemPix)))
#define TJSCustomAsyncInfo_AsyncMethodType(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fAsyncMethodType)))
#define TJSCustomAsyncInfo_IsNotified(self) ((slim_bool)slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fIsNotified)))
#define TJSCustomAsyncInfo_CustomObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fCustomObject)))
#define TJSCustomAsyncInfo_CustomJSObject(self) ((TJSObject)slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fCustomJSObject)))
#define TJSCustomAsyncInfo_AppHandle(self) ((TJSObject)slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fAppHandle)))
#define TJSCustomAsyncInfo_FuncObjs(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fFuncObjs)))
#define TJSCustomAsyncInfo_FuncObjList(self) (slim_handle_peek_handle((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fFuncObjList)))
#define TJSCustomAsyncInfo_Pane(self) ((TBrowserPane *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fPane)))
#define TJSCustomAsyncInfo_UserData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fUserData)))
#define TJSCustomAsyncInfo_AsyncUserData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTJSCustomAsyncInfo, fAsyncUserData)))

JSCustomAsyncPendingProc TJSCustomAsyncInfo_PendingProc(TJSCustomAsyncInfo self);
JSCustomAsyncNotifyProc TJSCustomAsyncInfo_NotifyProc(TJSCustomAsyncInfo self);
JSCustomAsyncInfoUserDataDeleteProc TJSCustomAsyncInfo_UserDataDeleteProc(TJSCustomAsyncInfo self);
JSCustomAsyncUserData_CancelProc TJSCustomAsyncInfo_AsyncUserDataCancelProc(TJSCustomAsyncInfo self);
JSCustomAsyncUserData_DeleteProc TJSCustomAsyncInfo_AsyncUserDataDeleteProc(TJSCustomAsyncInfo self);

TJSCustomAsyncInfo JSCustomAsyncInfo_New(TJSCustomAsyncParam *in_param);
void TJSCustomAsyncInfo_Delete(TJSCustomAsyncInfo self);
void TJSCustomAsyncInfo_SetItemPix(TJSCustomAsyncInfo self, slim_pix in_pix);
void TJSCustomAsyncInfo_GCMark(TJSCustomAsyncInfo self, TJSClass *in_class);

slim_pix JSCustom_NewAsyncInfo(slim_opaque in_thread, TJSCustomAsyncParam *in_param, slim_int *out_index);
void JSCustom_DeleteAsyncInfo(slim_opaque in_thread, slim_pix in_pix);
slim_bool JSCustom_DeleteAsyncInfoByIndex(slim_opaque in_thread, slim_int in_index);
TJSCustomAsyncInfo JSCustom_GetAsyncInfo(slim_opaque in_thread, slim_pix in_pix);
slim_int JSCustom_GetAsyncInfoIndex(slim_opaque in_thread, slim_pix in_pix);

/* GCmark object */

slim_pix JSCustom_AddMarkObject(slim_opaque in_thread, slim_opaque in_obj);
void JSCustom_RemoveMarkObject(slim_opaque in_thread, slim_pix in_pix);
slim_opaque JSCustom_GetMarkObject(slim_opaque in_thread, slim_pix in_pix);
slim_opaque TBrowserWindow_GetMarkObject(TBrowserWindow *self, slim_pix in_pix);
void TBrowserWindow_JSCustomRemoveMarkObject(TBrowserWindow *self, slim_pix in_pix);
slim_opaque TBrowserPane_GetMarkObject(TBrowserPane *self, slim_pix in_pix);
void TBrowserPane_JSCustomRemoveMarkObject(TBrowserPane *self, slim_pix in_pix);

/* new() operator */

typedef slim_opaque (*JSCustom_JSCustomObjectNewProc)(slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv);

/* ProgressEntry */

typedef slim_int (*JSCustom_ProgressEntryProgressProc)(slim_opaque in_user_data, slim_int in_max_staytime, slim_int *out_sleep);

typedef void (*JSCustom_ProgressEntryFinalizeProc)(slim_opaque in_user_data, slim_int in_err);

struct TJSCustomProgressEntryParam_ {
	slim_opaque fUserData;
	JSCustom_ProgressEntryProgressProc fProgressProc;
	JSCustom_ProgressEntryFinalizeProc fFinalizeProc;
};
typedef struct TJSCustomProgressEntryParam_ TJSCustomProgressEntryParam;

struct TJSCustomProgressEntry_ {
	TDOMBindProgressEntry fBase;
	TJSCustomProgressEntryParam fParam;
};
typedef struct TJSCustomProgressEntry_ TJSCustomProgressEntry;

slim_int JSCustom_AddProgressEntry(TBrowserPane *in_pane, TJSCustomProgressEntryParam *in_param);

slim_int JSCustom_GetMaxStayTime(slim_opaque in_thread);

#define JSCustom_DeleteJSThread(thread) TJSThread_Delete((TJSThread)thread);
slim_opaque JSCustom_NewJSThread(TBrowserPane *in_pane);
slim_opaque JSCustom_GetObjectSS(slim_opaque in_thread, slim_char *in_path, slim_int in_len);
slim_int JSCustom_InvokeCallback(slim_opaque in_thread, slim_opaque in_fobj,
					TJSCustomValue *in_argv, slim_int in_argc);
slim_int JSCustom_InvokeCallbackCS(slim_opaque in_thread, slim_char *in_path, slim_char *in_method,
						TJSCustomValue *in_argv, slim_int in_argc);
slim_int JSCustom_InvokeCallbackByMethodName(slim_opaque in_thread, slim_opaque in_obj,
						slim_char *in_method, TJSCustomValue *in_argv, slim_int in_argc);

void JSCustom_ThrowSecurityException(TJSThread in_thread, TJSCustomManager *in_manager, slim_pix in_object_pix);
slim_int JSCustom_InvokeCustomMethod_CheckFeature(TJSThread in_thread, TJSCustomManager *in_custom_manager,
					slim_pix in_object_pix, slim_pix in_method_pix);
slim_int JSCustom_InvokeCustomMethod_CheckBONDI(TJSThread in_thread, TJSCustomManager *in_manager, slim_pix in_object_pix,
					slim_pix in_method_pix, TJSCustomValue *in_argv, slim_int in_argc, slim_int *out_policy) ;

/* TJSCustomValue */

void TJSCustomValue_Initialize(TJSCustomValue *self);
void TJSCustomValue_Finalize(TJSCustomValue *self);

/**
 * Gets a type of value
 *
 * @param  self  JavaScript custom value instance
 *
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED          undefined
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_NAN                NaN
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY  Positive infinity
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY  Negative infinity
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_NULL               null
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN            Boolean
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_INTEGER            Integer
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_DOUBLE             Double
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_STRING             String
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_EVAL               Eval
 * @retval  SLIM_JSCUSTOMVALUE_TYPE_OBJECT             Object
 */

slim_int TJSCustomValue_Type(TJSCustomValue *self);
void TJSCustomValue_ShallowCopy(TJSCustomValue *self, TJSCustomValue *out_value, slim_bool in_release);
slim_bool TJSCustomValue_Boolean(TJSCustomValue *self);
slim_int TJSCustomValue_Integer(TJSCustomValue *self);
slim_double TJSCustomValue_Double(TJSCustomValue *self);
slim_char *TJSCustomValue_String(TJSCustomValue *self);
slim_opaque TJSCustomValue_Object(TJSCustomValue *self);
slim_time *TJSCustomValue_Time(TJSCustomValue *self);
void TJSCustomValue_SetUndefined(TJSCustomValue *self);
void TJSCustomValue_SetNaN(TJSCustomValue *self);
void TJSCustomValue_SetPositiveInfinity(TJSCustomValue *self);
void TJSCustomValue_SetNegativeInfinity(TJSCustomValue *self);
void TJSCustomValue_SetNull(TJSCustomValue *self);
void TJSCustomValue_SetBoolean(TJSCustomValue *self, slim_bool in_boolean);
void TJSCustomValue_SetInteger(TJSCustomValue *self, slim_int in_integer);
void TJSCustomValue_SetDouble(TJSCustomValue *self, slim_double in_double);
void TJSCustomValue_SetString(TJSCustomValue *self, slim_char *in_string);
void TJSCustomValue_SetAllocString(TJSCustomValue *self, slim_char *in_string);
void TJSCustomValue_SetConstString(TJSCustomValue *self, slim_char *in_string);
void TJSCustomValue_SetEval(TJSCustomValue *self, slim_char *in_string);
void TJSCustomValue_SetObject(TJSCustomValue *self, slim_opaque in_arg);
void TJSCustomValue_SetTime(TJSCustomValue *self, slim_time *in_time);
void TJSCustomValue_SetDefault(TJSCustomValue *self);
void TJSCustomValue_SetException(TJSCustomValue *self, slim_opaque in_arg);
slim_bool TJSCustomValue_ConvertToInteger(TJSCustomValue *self, TJSThread in_thread);
slim_bool TJSCustomValue_ConvertToString(TJSCustomValue *self);
slim_bool TJSCustomValue_ConvertToBoolean(TJSCustomValue *self, TJSThread in_Thread);

slim_int TJSCustomValue_ToJSGlueValue(TJSCustomValue *self, TJSThread in_thread, TJSGlueValue *out_value);

/* TJSCustomManager */

/**
 * Initializes a JavaScript custom manager instance
 *
 * @param      self      JavaScript custom manager instance
 * @param[in]  in_arena  TDataArena instance
 * @param[in]  in_js_class  TJSClass instance
 *
 * @retval  slim_true
 * @retval  slim_false
 */
slim_bool TJSCustomManager_Initialize(TJSCustomManager *self, TDataArena *in_arena, TJSClass *in_js_class);

/**
 * Finalizes a JavaScript custom manager instance
 */
void TJSCustomManager_Finalize(TJSCustomManager *self);

/**
 * Register a JavaScript custom property
 *
 * @param      self     JavaScript custom manager instance
 * @param[in]  in_path  Property path
 * @param[in]  in_info  JavaScript custom object information to be registered
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_INVAL    Invalid property path
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 */
slim_int TJSCustomManager_RegisterProperty(TJSCustomManager *self, slim_char *in_path,
	TJSCustomObjectInfo *in_info);

/**
 */
slim_int TJSCustomManager_AddCustomObjectProperty(TJSCustomManager *self, slim_pix in_object_pix,
	TJSCustomObjectInfo *in_info);

slim_int TJSCustomManager_AddCustomObject(TJSCustomManager *self, slim_pix in_parent_pix, slim_char *in_name,
	slim_int in_len, TJSCustomObjectInfo *in_info, slim_int in_obj_type);

slim_bool TJSCustomManager_NewContext(TJSCustomManager *self, TPageDepotScriptEngine *in_script);

void TJSCustomManager_DeleteContext(TJSCustomManager *self, TPageDepotScriptEngine *in_script);


struct TJSCustomAsyncItem_ {
	slim_int fIndex;
	TJSCustomAsyncInfo fAsyncInfo;
};
typedef struct TJSCustomAsyncItem_ TJSCustomAsyncItem;

slim_pix TJSCustomManager_AddAsyncInfo(TJSCustomManager *self, TJSCustomAsyncParam *in_param, slim_int *out_index);

void TJSCustomManager_RemoveAsyncInfo(TJSCustomManager *self, slim_pix in_pix);

slim_pix TJSCustomManager_FindAsyncInfo(TJSCustomManager *self, slim_int in_index);

TJSCustomAsyncInfo TJSCustomManager_AsyncInfo(TJSCustomManager *self, slim_pix in_pix);

slim_int TJSCustomManager_AsyncInfoIndex(TJSCustomManager *self, slim_pix in_pix);

struct TJSCustomMarkItem_ {
	TJSObject fJSObject;
	TBrowserPane *fPane;
	slim_bool fNeedMark;
};
typedef struct TJSCustomMarkItem_ TJSCustomMarkItem;

slim_pix TJSCustomManager_AddMarkItem(TJSCustomManager *self, TJSCustomMarkItem *in_item);

void TJSCustomManager_RemoveMarkItem(TJSCustomManager *self, slim_pix in_pix);

TJSObject TJSCustomManager_MarkItemObject(TJSCustomManager *self, slim_pix in_pix);

typedef slim_opaque (*TJSCustomNewErrorObjectProc)(slim_opaque in_thrd);

struct TJSCustomExceptionItem_ {
    slim_int fObjectType;
    TJSCustomNewErrorObjectProc fNewErrorObjectProc;
};
typedef struct TJSCustomExceptionItem_ TJSCustomExceptionItem;

slim_int TJSCustomManager_AddExceptionItem(TJSCustomManager *self, slim_int in_object_type, TJSCustomNewErrorObjectProc in_proc);

void TJSCustomManager_RemoveExceptionItem(TJSCustomManager *self, slim_pix in_pix);

/**
 * Finds a custom property of a specified object by name
 *
 * @param      self           JavaScript custom manager instance
 * @param[in]  in_object_pix  Pix pointing to a TJSCustomProperty_Object instance
 * @param[in]  in_name        Property name
 *
 * @retval  !=slim_pix_nil  Found
 * @retval  ==slim_pix_nil  Not found
 *
 * This API returns pix pointing to a TJSCustomProperty instance.
 *
 * JavaScript custom manager instance finds the property under the root if in_object_pix is equal to
 * slim_pix_nil.
 */
slim_pix TJSCustomManager_FindProperty(TJSCustomManager *self, slim_pix in_object_pix, TFixedString in_name);

slim_pix TJSCustomManager_FindPropertyCS(TJSCustomManager *self, slim_pix in_object_pix, slim_char *in_name);

#ifdef SLIM_CONFIG_LOOM
slim_pix TJSCustomManager_FindPropertyWSS(TJSCustomManager *self, slim_pix in_object_pix, sii_wchar *in_name, slim_int in_len);
#endif /* SLIM_CONFIG_LOOM */

slim_int TJSCustomManager_GetObjectType(TJSCustomManager *self, slim_pix in_object_pix);

/**
 */
void TJSCustomManager_GetProperty(TJSCustomManager *self, slim_pix in_pix,
	TJSCustomProperty *out_property);

/**
 */
slim_opaque TJSCustomManager_ObjectUserData(TJSCustomManager *self, slim_pix in_object_pix);

slim_opaque TJSCustomManager_ObjectUserDataCS(TJSCustomManager *self, slim_pix in_object_pix, slim_char *in_path);

slim_opaque TJSCustomManager_ObjectUserDataByMethod(TJSCustomManager *self, slim_pix in_pix);

#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>

/**
 * Get permission from security policy XML
 *
 * @param      self            JavaScript custom manager instance
 * @param[in]  in_widget       instance of TWidget
 * @param[in]  in_property     instance of TJSCustomPropety that checks permission.
 * @param[in]  in_property_pix Pix pointing to a TJSCustomProperty instance
 * @param[in]  in_name         Property name
 * @param[out] out_permission  Permission
 *
 * @retval  slim_true
 * @retval  slim_false
 */
slim_bool TJSCustomManager_CheckPermission(TJSCustomManager *self, TWidget in_widget, TJSCustomProperty *in_property, slim_pix in_property_pix,
								 TFixedString in_name, slim_int *out_permission);

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
slim_int TJSCustomManager_CheckSecurityPolicy(TJSCustomManager *self, TWidget in_widget, slim_pix in_method_pix,
									 TJSCustomValue *in_argv, slim_int in_argc, slim_int *out_policy);
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#define TJSCustomManager_LockItem(self,pix) (TDataArena_LockItem((self)->fArena,(pix)))
#define TJSCustomManager_UnlockItem(self,pix) (TDataArena_UnlockItem((self)->fArena,(pix)))
#define TJSCustomManager_LocateItem(self,pix) (TDataArena_LocateItem((self)->fArena,(pix)))
#define TJSCustomManager_UnlocateItem(self,pix) (TDataArena_UnlocateItem((self)->fArena,(pix)))

typedef TTreeTraverse TJSCustomManagerTraverse;
#define TJSCustomManagerTraverse_Initialize(trav,pix,dir) (TTreeTraverse_Initialize((trav),(pix),(dir)))
#define TJSCustomManagerTraverse_Next(trav,self,pix,dir) (TTreeTraverse_Next((trav),&((self)->fArena->fArenaTree),(pix),(dir)))
#define TJSCustomManagerTraverse_Prev(trav,self,pix,dir) (TTreeTraverse_Prev((trav),&((self)->fArena->fArenaTree),(pix),(dir)))
#define TJSCustomManagerTraverse_Visited(trav,pix,dir) (TTreeTraverse_Visited((trav),(pix),(dir)))

/* TJSProxyObjectClass */

enum {
	SLIM_JSCUSTOM_OBJCLASS_JS_PROXY = SLIM_OBJCLASS_JS_enums + 141, /* @todo */
	SLIM_JSCUSTOM_OBJCLASS_JS_MARK,
	SLIM_JSCUSTOM_OBJCLASS_JS_enums
};

enum {
	SLIM_PROXY_OBJCLASS_TYPE_WIDGET = 0,
	SLIM_PROXY_OBJCLASS_TYPES
};

enum {
	SLIM_JSPROXYOBJECT_TYPE_NONE = JS_PRM_USERDATA,
	SLIM_JSPROXYOBJECT_TYPE_PROPERTY,
	SLIM_JSPROXYOBJECT_TYPES
};

/* You can use the following functions to modify behaviors of JS proxy object */
slim_char *TJSProxyObject_NameProc(TJSClass *in_class, TJSObject self);
slim_bool TJSProxyObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSGlueValue *out_v);
slim_bool TJSProxyObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSGlueValue *in_v, slim_int in_attr);
slim_int TJSProxyObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput);
slim_bool TJSProxyObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr);
void TJSProxyObject_Finalize(TJSClass *in_class, TJSObject in_obj);
void JSProxyObject_InvokeCustomMethod(TJSThread in_engine, TJSObject in_this, TJSObject in_function, TJSRegArray *in_reg);

void JSProxyObject_Initialize(TJSProxyObjectClass *in_proxy_class, TBrowser *in_browser, TJSCustomManager *in_jscustom_manager);
void JSProxyObject_Finalize(TJSProxyObjectClass *in_proxy_class);
slim_opaque TJSProxyObject_CustomObject(TJSClass *in_class, TJSObject in_object);

slim_bool TJSProxyObject_InvokeNewProxyObject(TJSThread in_thread, TJSObject in_object,
	TJSProxyObjectClass *in_object_class,  slim_pix in_pix, TJSCustomProperty_Object *in_property,
	TJSGlueValue *out_value);

slim_bool TJSProxyObject_UserData(TJSClass *in_class, TJSObject in_object,
	slim_opaque *out_custom_object, slim_pix *out_object_pix);

void TJSProxyObjectClass_SetClassTable(TJSProxyObjectClass *in_class);

TJSObject TJSProxyObjectClass_PutBaseObject(TJSProxyObjectClass *in_proxy_class, TJSThread in_thread, TJSObject in_global_object, slim_char *in_name, slim_pix in_object_pix);

/* TBRLocalParam_JSCustom */

enum {
	SLIM_BRLCPRM_JSCUSTOM = SLIM_BRLCPRM_USER_start + 38222	/** @todo */
};

struct TBRLocalParam_JSCustom_ {
	TBRLocalParam fBase;
	TJSCustomClass *fJSCustomClass;
};
typedef struct TBRLocalParam_JSCustom_ TBRLocalParam_JSCustom;

/* widget Object */
slim_bool JSCustom_Widget_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);

/* System Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_SYSTEM
slim_bool JSCustom_System_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif

/* Power Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_POWER
slim_bool JSCustom_Power_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif

/* Wireless Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_WIRELESS
slim_bool JSCustom_Wireless_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif

/* Sound Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_SOUND
slim_bool JSCustom_Sound_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif

/* DataFolder Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_DATA_FOLDER
slim_bool JSCustom_DataFolder_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif

/* Calendar Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_CALENDAR
slim_bool JSCustom_Calendar_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif

/* Location Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_LOCATION
slim_bool JSCustom_Location_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
slim_bool JSCustom_LocationAGps_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif

/* Bondi Object */
#ifdef SLIM_CONFIG_USE_BONDI
slim_bool JSCustom_Bondi_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* #ifdef SLIM_CONFIG_USE_BONDI */

/* Jil Object */
#ifdef SLIM_CONFIG_USE_JIL_SILVER
slim_bool JSCustom_Jil_Register(TJSCustomManager *in_manager, slim_opaque in_user_data);
#endif /* SLIM_CONFIG_USE_JIL_SILVER */

SLIM_END_C_LINKAGE

#endif /* SLIM_CONFIG_USE_JS_CUSTOM */

#endif /* SLIM_JSCUSTOM_H_PRIVATE */
