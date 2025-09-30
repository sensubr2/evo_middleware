/*
	jscustom.h
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#ifndef SLIM_JSCUSTOM_H
#define SLIM_JSCUSTOM_H

#include <slim/widget/widgetplayer/widget/widgetbase.h>

SLIM_BEGIN_C_LINKAGE

/*  TJSCustomValue */

/**
 * TJSCustomValue's type.
 */
 enum {
	SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED = 0,
	SLIM_JSCUSTOMVALUE_TYPE_NAN,
	SLIM_JSCUSTOMVALUE_TYPE_POSITIVE_INFINITY,
	SLIM_JSCUSTOMVALUE_TYPE_NEGATIVE_INFINITY,
	SLIM_JSCUSTOMVALUE_TYPE_NULL,
	SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN,
	SLIM_JSCUSTOMVALUE_TYPE_INTEGER,
	SLIM_JSCUSTOMVALUE_TYPE_DOUBLE,
	SLIM_JSCUSTOMVALUE_TYPE_STRING,
	SLIM_JSCUSTOMVALUE_TYPE_EVAL,
	SLIM_JSCUSTOMVALUE_TYPE_OBJECT,
	SLIM_JSCUSTOMVALUE_TYPE_TIME,
	SLIM_JSCUSTOMVALUE_TYPE_ERROR,
	SLIM_JSCUSTOMVALUE_TYPE_DEFAULT,
	SLIM_JSCUSTOMVALUE_TYPE_EXCEPTION,
	SLIM_JSCUSTOMVALUE_TYPES
};

/**
 * TJSCustomValue is a structure to exchange data between a custom object and NFB JavaScript engine.
 * Unlike the variable of the JavaScript, TJSCustomValue's data is typed statically.
 *
 * For example, 
 * 
 *   var obj = new Object();
 *   alert(obj);
 * 
 * When data except String type is passed to a function demanding String type, toString() is executed implicitly.
 * TJSCustomValue has multiple types. They are defined in enumeration of SLIM_JSCUSTOMVALUE_TYPE_XXX.
 */
struct TJSCustomValue_ {
	slim_int fType; /**< type of data */
	slim_bool fNeedRelease; /**< need to release buffer  */
	union {
		slim_bool Boolean;
		slim_int Integer;
		slim_double Double;
		slim_char *String;
		slim_opaque Object; /**< JS Object (Hash) */
		slim_time Time;
	} u;  /**< union of data */
};

typedef struct TJSCustomValue_ TJSCustomValue;

/* TJSCustomString */

#define TJSCustomString TJSCustomValue

void TJSCustomString_Initialize(TJSCustomString *self);
void TJSCustomString_Finalize(TJSCustomString *self);
slim_int TJSCustomString_SetString(TJSCustomString *self, slim_char *in_string);
void TJSCustomString_SetAllocString(TJSCustomString *self, slim_char *in_string);
void TJSCustomString_SetConstString(TJSCustomString *self, slim_char *in_string);
slim_char *TJSCustomString_String(TJSCustomString *self);

/* TJSCustomMapItemInfo */

struct TJSCustomMapItemInfo_ {
	slim_char *fName;
	slim_bool fNeedRelease;
	slim_bool fIsSet;
	TJSCustomValue fValue;
};
typedef struct TJSCustomMapItemInfo_ TJSCustomMapItemInfo;

SLIM_API void TJSCustomMapItemInfo_Initialize(TJSCustomMapItemInfo *self);
SLIM_API void TJSCustomMapItemInfo_Finalize(TJSCustomMapItemInfo *self);
SLIM_API slim_int TJSCustomMapItemInfo_Type(TJSCustomMapItemInfo *self);
SLIM_API slim_int TJSCustomMapItemInfo_SetName(TJSCustomMapItemInfo *self, slim_char *in_name);
SLIM_API void TJSCustomMapItemInfo_SetAllocName(TJSCustomMapItemInfo *self, slim_char *in_name);
SLIM_API void TJSCustomMapItemInfo_SetConstName(TJSCustomMapItemInfo *self, slim_char *in_name);
SLIM_API void TJSCustomMapItemInfo_SetValueInt(TJSCustomMapItemInfo *self, slim_int in_value);
SLIM_API void TJSCustomMapItemInfo_SetValueBool(TJSCustomMapItemInfo *self, slim_bool in_value);
SLIM_API slim_int TJSCustomMapItemInfo_SetValueString(TJSCustomMapItemInfo *self, slim_char *in_value);
SLIM_API void TJSCustomMapItemInfo_SetValueAllocString(TJSCustomMapItemInfo *self, slim_char *in_value);
SLIM_API void TJSCustomMapItemInfo_SetValueConstString(TJSCustomMapItemInfo *self, slim_char *in_value);
SLIM_API void TJSCustomMapItemInfo_SetValueTime(TJSCustomMapItemInfo *self, slim_time *in_time);
SLIM_API void TJSCustomMapItemInfo_SetValueDouble(TJSCustomMapItemInfo *self, slim_double in_double);
SLIM_API void TJSCustomMapItemInfo_SetValue(TJSCustomMapItemInfo *self, TJSCustomValue *in_value);
SLIM_API slim_char * TJSCustomMapItemInfo_Name(TJSCustomMapItemInfo *self);
SLIM_API slim_int TJSCustomMapItemInfo_ValueInt(TJSCustomMapItemInfo *self);
SLIM_API slim_bool TJSCustomMapItemInfo_ValueBool(TJSCustomMapItemInfo *self);
SLIM_API slim_char *TJSCustomMapItemInfo_ValueString(TJSCustomMapItemInfo *self);
SLIM_API slim_time *TJSCustomMapItemInfo_ValueTime(TJSCustomMapItemInfo *self);
SLIM_API slim_double TJSCustomMapItemInfo_ValueDouble(TJSCustomMapItemInfo *self);
#define TJSCustomMapItemInfo_ValueIsSet(self) (self->fIsSet)

/* TJSProxyObjectInterface */

/**
 * Progress function of async function
 * @param[in]   in_bind           the value of inside NFB Core. Do not modify.
 * @param[in]   in_user_data      in_user_data TJSCustomObjectInfo::fUserData
 * @param[in]   in_object         out_object of TJSCustomObjectNewProc
 * @param[in]   in_data           in_data passed from TJSProxyInvokeAsyncProc
 * @param[in]   in_limit_time     passed (slimGetTickCount() + max_staytime).
 * @param[out]  out_sleep         sleep time
 *
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_NOMEM
 */
typedef slim_int (*TJSCustomObjectAsyncProgressProc)(slim_opaque in_bind, slim_opaque in_user_data, 
		slim_opaque in_object, slim_opaque in_data, slim_int in_limit_time, slim_int *out_sleep);

/**
 * Finalize function of async function
 * @param[in]   in_object         out_object created by TJSCustomObjectNewProc 
 * @param[in]   in_data           in_data passed from TJSProxyObjectInvokeAsyncProc
 * @param[in]   in_callback       JS property name that wants to be callback
 *
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_NOMEM
 */
typedef void (*TJSCustomObjectAsyncFinalizeProc)(slim_opaque in_object, slim_opaque in_data);

/**
 * Creates String buffer
 */
typedef slim_char *(*TJSProxyCreateStringProc)(slim_char *in_string);

/**
 * Release String buffer
 */
typedef void (*TJSProxyReleaseStringProc)(slim_char *in_string);

/**
 * Creates JS Object (JS Hash)
 */
typedef slim_bool (*TJSProxyCreateObjectProc)(slim_opaque in_thread, slim_opaque *out_object);

/**
 * Release JS Object (JS Hash)
 */
typedef void (*TJSProxyReleaseObjectProc)(slim_opaque in_thread, slim_opaque in_object);

/**
 * Function pointers for DLL exports
 */
struct TJSProxyInterface_ {
	slim_int fSize;
	slim_int fVersion;
	TJSProxyCreateStringProc fCreateStringProc;
	TJSProxyReleaseStringProc fReleaseStringProc;
	TJSProxyCreateObjectProc fCreateObjectProc;
	TJSProxyReleaseObjectProc fReleaseObjectProc;
};
typedef struct TJSProxyInterface_ TJSProxyInterface;

#define SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY		0x00000001
#define SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG 0x00000002
#define SLIM_JSCUTOMPROPERTY_FLAG_CONSTRUCTOR		0x00000004

/* TJSCustomMethodInfo */

#define SLIM_JSCUSTOMMETHOD_MAX_ARGS 16
#define SLIM_JSCUSTOMMETHOD_MAX_DEVICECAPS 8

/**
 * C function related to JS method.
 * This function pointer is called when corresponded JS method is invoked.
 *
 * @param[in]   in_user_data      user data
 * @param[in]   in_instance_id    instance id
 * @param[in]   in_object         in_js_object passed from TJSCustomObjectNewProc
 * @param[in]   in_thread         in_thread passed from TJSCustomObjectInvokeProc.
 * @param[in]   in_argc           number of arguments
 * @param[in]   in_argv           arguments. Type transformation is finished according to TJSCustomMethodInfo::fArgType.
 * @param[out]  out_result        return value. This is already initialized according to TJSCustomMethodInfo::fReturnType.
 *
 * @retval  SLIM_E_OK          finished method.
 * @retval  SLIM_E_WOULDBLOCK  not finished. This function pointer will be called again.
 * @retval  SLIM_E_INVAL       invalid error. Return value is set to "Undefined"
 * @retval  SLIM_E_NOMEM       no memory. Memory error is occurred.
 */
typedef slim_int (*TJSCustomObjectInvokeProc)(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result);

/**
 * Method information of JS Method
 */
struct TJSCustomMethodInfo_ {
	slim_char *fName; /**< method name */
	slim_int fFlag; /**< flag */
	slim_int fArgs;   /**< number of arguments */
	slim_byte fArgType[SLIM_JSCUSTOMMETHOD_MAX_ARGS];  /**< argument types (SLIM_JSCUSTOMVALUE_TYPE_XXX) */
	slim_int fReturnType;  /**< type of return value (SLIM_JSCUSTOMVALUE_TYPE_XXX) */
	TJSCustomObjectInvokeProc fInvokeProc; /**< function pointer of C function */
	slim_char *fFeature; /**< Feature URI */
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	slim_int fDeviceCaps; /**< number of DeviceCaps */
	slim_char *fDeviceCap[SLIM_JSCUSTOMMETHOD_MAX_DEVICECAPS];
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
};
typedef struct TJSCustomMethodInfo_ TJSCustomMethodInfo;

/* TJSCustomAttributeInfo */

/**
 * Getter of JS attribute
 * 
 * @param[in]   in_user_data      user data
 * @param[in]   in_instance_id    instance id
 * @param[in]   in_object         in_js_object passed from TJSCustomObjectNewProc
 * @param[in]   in_thread         in_thread passed from TJSCustomObjectGetterProc.
 * @param[out]  out_value         output value. This is already initialized according to TJSCustomAttrInfo::fType
 */
typedef slim_int (*TJSCustomObjectGetterProc)(slim_opaque in_user_data, slim_opaque in_instance_id,
							slim_opaque in_object, slim_opaque in_thread, TJSCustomValue *out_value);

/**
 * Setter of JS attribute
 * 
 * @param[in]   in_user_data      user data
 * @param[in]   in_instance_id    instance id
 * @param[in]   in_object         in_js_object passed from TJSCustomObjectNewProc
 * @param[in]   in_thread         in_thread passed from TJSCustomObjectSetterProc
 * @param[in]   in_value          value to set. This is already transformed according to TJSCustomAttrInfo::fType
 */
typedef slim_int (*TJSCustomObjectSetterProc)(slim_opaque in_user_data, slim_opaque in_instance_id,
							slim_opaque in_object, slim_opaque in_thread, TJSCustomValue *in_value);

/**
 * Attribute information of JS Attribute
 */
struct TJSCustomAttributeInfo_ {
	slim_char *fName; /**< attribute name */
	slim_int fFlag; /**< flag */
	slim_int fValueType;  /** type of value (SLIM_JSCUSTOMVALUE_TYPE_XXX) */
	TJSCustomObjectGetterProc fGetterProc;  /**< Getter function */ /* __defineGetter__(fName, fGetterProc) */
	TJSCustomObjectSetterProc fSetterProc;  /**< Setter function */ /* __defineSetter__(fName, fSetterProc) */
	slim_char *fFeature; /**< Feature URI */
};
typedef struct TJSCustomAttributeInfo_ TJSCustomAttributeInfo;

/* TJSCustomObjectInfo */

/**
 * Constructor of CustomObject
 *
 * @param[in]  in_user_data    user data
 * @param[in]  in_instance_id  instance id
 * @param[in]  in_js_object    The JavaScript object which an NFB core manages. 
 *                             This must be stored in the custom object implementation side to use  async JS method.
 * @param[in]  in_custom_data  custom data
 * @param[out] out_object      User can define this object. This is passed when JS method or property are called.
 */
typedef slim_int (*TJSCustomObjectNewProc)(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
										   slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object);

/**
 * Destructor of CustomObject
 * 
 * @param[in]  in_user_data    user data
 * @param[in]  in_object       object created by TJSCustomObjectNewProc
 */
typedef void (*TJSCustomObjectDeleteProc)(slim_opaque in_user_data, slim_opaque in_object);

/**
 * CustomObject information
 */

struct TJSCustomObjectInfo_ {
	slim_char *fName;                       /**< name of CustomObject */
	slim_int fFlag;                         /**< flag */
	slim_bool fReferableFromGlobal;         /**< refer from global */
	TJSCustomObjectNewProc fNewProc;        /**< constructor of CustomObject */
	TJSCustomObjectDeleteProc fDeleteProc;  /**< destructor of CustomObject */
	slim_int fMethods;                      /**< number of methods */
	TJSCustomMethodInfo *fMethodList;       /**< method informations */
	slim_int fAttributes;                   /**< number of attributes */
	TJSCustomAttributeInfo *fAttributeList; /**< attribute informations */
	slim_opaque fUserData;                  /**< user data */
	slim_char *fFeature; /**< Feature URI */
};
typedef struct TJSCustomObjectInfo_ TJSCustomObjectInfo;

/* TJSCustomManager */

/** private */
struct TJSCustomManager_ {
	TDataArena *fArena;
	slim_pix fCustomObjRoot;
	slim_pix fAsyncInfoRoot;
	slim_pix fMarkRoot;
	slim_pix fSecurityExceptionRoot;
	slim_int fNextAsyncItemIdex;
	TJSObjectClass fObjectClass;
	TJSObject fMarkObject;
};
typedef struct TJSCustomManager_ TJSCustomManager;

#define TJSCustomManager_NewItem(self, size)		\
	(TDataArena_ZeroNewItem((self)->fArena, (size)))

#define TJSCustomManager_FirstChild(self, pix)	\
	(TDataArena_FirstChild((self)->fArena, (pix)))

#define TJSCustomManager_NextItem(self, pix)		\
	(TDataArena_NextItem((self)->fArena, (pix)))

#define TJSCustomManager_ChainChildLast(self, parent, pix)		\
	(TDataArena_ChainChildLast((self)->fArena, (parent), (pix)))

#define TJSCustomManager_ParentItem(self, pix)		\
	(TDataArena_ParentItem((self)->fArena, (pix)))

#define TJSCustomManager_RemoveItem(self, pix)		\
	(TDataArena_RemoveItem((self)->fArena, (pix)))

/* TJSProxyObjectClass */

/** private */
struct TJSProxyObjectClass_ {
	TJSObjectClass fBase;
#ifndef SLIM_CONFIG_LOOM
	TJSCCodeInfo fMethodCCodeInfo;
#endif /* SLIM_CONFIG_LOOM */
	TJSCCodeInfo fAsyncPendingCCodeInfo;
	TJSProxyInterface fInterface;
	TJSCustomManager *fCustomManager;
#ifdef SLIM_CONFIG_LOOM
	jsFCellObject_vtbl *fVTable;
	jsFOwnPropertyRef_vtbl *fPropRefVTableNotFound;
	jsFOwnPropertyRef_vtbl *fPropRefVTableFound;
#endif /* SLIM_CONFIG_LOOM */
};
typedef struct TJSProxyObjectClass_ TJSProxyObjectClass;

/* TJSCustomClass */

struct TJSCustomClass_ {
	TDataArena fDataArena;
	TJSCustomManager fJSCustomManager;
	TJSProxyObjectClass fJSProxyObjectClass;
};
typedef struct TJSCustomClass_ TJSCustomClass;


void TJSCustomClass_Initialize(TJSCustomClass *self, TBrowser *in_browser);
void TJSCustomClass_Finalize(TJSCustomClass *self);
slim_bool TJSCustomClass_NewContext(TJSCustomClass *self, TPageDepotScriptEngine *in_script);
void TJSCustomClass_DeleteContext(TJSCustomClass *self, TPageDepotScriptEngine *in_script);



/* TBrowser Extensions */

/**
 * Gets a pointer to a JavaScript proxy interface structure
 *
 * @param  self  Browser Engine instance
 *
 * @return  Pointer to the JavaScript proxy interface structure
 *
 * This API never fail.
 */
SLIM_API TJSProxyInterface *TBrowser_JSProxyInterface(TBrowser *self);

/**
 * Registers a JavaScript custom object information to a specified property path
 *
 * @param      self     Browser Engine instance
 * @param[in]  in_path  Property path
 * @param[in]  in_info  JavaScript custom object information to be registered
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_INVAL    Invalid property path
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 */
SLIM_API slim_int TBrowser_RegisterJSCustomProperty(TBrowser *self, slim_char *in_path,
	TJSCustomObjectInfo *in_info);

/* TWidgetClass */

/**
 * Registers built-in JavaScript custom properties
 *
 * @param      self          Browser Engine instance
 * @param[in]  in_user_data  User data
 *
 * @retval  slim_true   Succeeded
 * @retval  slim_false  Failed
 *
 * This API registers the built-in JavaScript custom properties defined by NFB Widgets
 * specification according to the following configuration symbols.
 *
 *   SLIM_CONFIG_USE_JS_CUSTOM_SYSTEM
 *     widget.system
 *
 *   SLIM_CONFIG_USE_JS_CUSTOM_POWER
 *     widget.system.power
 *
 *   SLIM_CONFIG_USE_JS_CUSTOM_WIRELESS
 *     widget.system.wireless
 *
 *   SLIM_CONFIG_USE_JS_CUSTOM_SOUND
 *     widget.system.sound
 *
 *   SLIM_CONFIG_USE_JS_CUSTOM_IMAGE_FOLDER
 *     widget.system.imageFolder
 *
 *   SLIM_CONFIG_USE_JS_CUSTOM_MOVIE_FOLDER
 *     widget.system.movieFolder
 *
 *   SLIM_CONFIG_USE_JS_CUSTOM_MUSIC_FOLDER
 *     widget.system.musicFolder
 *
 *   SLIM_CONFIG_USE_JS_CUSTOM_LOCATION
 *     widget.location
 *
 *   SLIM_CONFIG_USE_JS_CUSTOM_CALENDAR
 *     widget.calendar
 *
 * in_user_data is passed to all peer functions.
 */
SLIM_API slim_bool TBrowser_RegisterBuiltinJSCustomProperties(TBrowser *self,
	slim_opaque in_user_data);

/**
 * Format in_time into TString.
 *
 * @param[in]   self TString that will have converted string of in_time
 * @param[in]   inout_cookie cookie of self
 * @param[in]   in_time this value will be formatted
 *
 * @retval  slim_true when it succeeded
 */
slim_bool TString_JSCustom_FormatTime(TString self, TStringFormatCookie *inout_cookie, slim_time *in_time);

/**
 * Gets CharSet of Platform.
 * Widget library converts a string to CharSet of widget contents from this CharSet.
 *
 * @param[in]   in_user_data TWidgetInitInfo::fUserData 
 *
 * @retval  CharSet ID (SLIM_CHARSET_XX)
 */
SLIM_API slim_int slimJSCustomPlatformCharSetPeer(slim_opaque in_user_data, slim_opaque in_instance_id);

enum {
	SLIM_JSCUSTOM_NOTIFY_TYPE_SUCCESS = 0,
	SLIM_JSCUSTOM_NOTIFY_TYPE_ERROR,
	SLIM_JSCUSTOM_NOTIFY_TYPE_CANCEL,
	SLIM_JSCUSTOM_NOTIFY_TYPES
};

/**
 * Checked whether the asynchronization processing was discontinued.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 *
 * @retval  != slim_false   Deleted
 * @retval  == slim_false   Not deleted
 */
SLIM_API slim_bool TBrowser_JSCustomAsyncIsDeleted(TBrowser *self, slim_opaque in_async_info);

/**
 * Get application handle of asynchronization processing.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 *
 * @retval  Application handle
 */
SLIM_API slim_opaque TBrowser_JSCustomGetAsyncAppHandle(TBrowser *self, slim_opaque in_async_info);

/**
 * Get TBrowserWindow of asynchronization processing.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 *
 * @retval  Application handle
 */
SLIM_API TBrowserWindow *TBrowser_JSCustomGetAsyncWindow(TBrowser *self, slim_opaque in_async_info);

/**
 * Set user data of asynchronization infomation.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 * @param[in]      in_user_data      user data.
 *
 * @retval  None
 */
SLIM_API void TBrowser_JSCustomSetAsyncUserData(TBrowser *self, slim_opaque in_async_info, slim_opaque in_user_data);

/**
 * Get user data of asynchronization infomation.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 *
 * @retval  User data
 */
SLIM_API slim_opaque TBrowser_JSCustomGetAsyncUserData(TBrowser *self, slim_opaque in_async_info);

typedef void (*JSCustomAsyncUserData_CancelProc)(slim_opaque in_user_data);
typedef void (*JSCustomAsyncUserData_DeleteProc)(slim_opaque in_user_data);

/**
 * Set user data cancel callback of asynchronization infomation.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 * @param[in]      in_proc           user data cancel callback.
 *
 * @retval  None
 */
SLIM_API void TBrowser_JSCustomSetAsyncUserDataCancelProc(TBrowser *self, slim_opaque in_async_info, JSCustomAsyncUserData_CancelProc in_proc);

/**
 * Get user data cancel callback of asynchronization infomation.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 *
 * @retval  User data cancel callback
 */
SLIM_API JSCustomAsyncUserData_CancelProc TBrowser_JSCustomGetAsyncUserDataCancelProc(TBrowser *self, slim_opaque in_async_info);

/**
 * Set user data delete callback of asynchronization infomation.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 * @param[in]      in_proc           user data delete callback.
 *
 * @retval  None
 */
SLIM_API void TBrowser_JSCustomSetAsyncUserDataDeleteProc(TBrowser *self, slim_opaque in_async_info, JSCustomAsyncUserData_DeleteProc in_proc);

/**
 * Get user data delete callback of asynchronization infomation.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 *
 * @retval  User data delete callback
 */
SLIM_API JSCustomAsyncUserData_DeleteProc TBrowser_JSCustomGetAsyncUserDataDeleteProc(TBrowser *self, slim_opaque in_async_info);

typedef void (*JSCustomNotifyAsyncResultData_DeleteProc)(slim_opaque in_result_data);

/**
 * Notify asynchronization processing.
 *
 * @param[in]      self              Browser Engine instance
 * @param[in]      in_async_info     Asynchronization infomation. gotten from library.
 * @param[in]      in_notify_type    Notify type.
 * @param[in]      in_result_data    Passes library. 
 * @param[in]      in_proc           Delete in_result_data callback function.
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_INVAL    Invalid argument
 * @retval  SLIM_E_NOMEM    Insufficient memory
 * @retval  SLIM_E_GENERIC  Other error
 */
SLIM_API slim_int TBrowser_JSCustomNotifyAsync(TBrowser *self, slim_opaque in_async_info, slim_int in_notify_type,
							slim_opaque in_result_data, JSCustomNotifyAsyncResultData_DeleteProc in_proc);

struct TJSCustom_UserObjectBase_ {
	slim_int fFlag;
};
typedef struct TJSCustom_UserObjectBase_ TJSCustom_UserObjectBase;
/* System Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_SYSTEM
/**
 * Gets a value of a system property
 *
 * @param[in]   in_user_data  User data
 * @param[in]   in_name       Name of the system property
 * @param[out]  out_value     Buffer for the value of the system property
 * @param[out]  out_len       Length of the value of the system property
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_GENERIC  Failed
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 *
 * This peer function returns only length of the value when out_value is equal to slim_nil.
 *
 *   Sample Code
 *     slimJSCustomSystemObjectGetPropertyPeer(user_data, SLIM_T("foobar"), slim_nil, &len);
 *     buf = malloc(len + 1);
 *     slimJSCustomSystemObjectGetPropertyPeer(user_data, SLIM_T("foobar"), buf, &len);
 */
SLIM_API slim_int slimJSCustomSystemObjectGetPropertyPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_char *in_name, slim_char *out_value, slim_int *out_len);

/**
 * Set a value of a system property
 *
 * @param[in]   in_user_data  User data
 * @param[in]   in_name       Name of the system property
 * @param[in]   in_value      Buffer of the value of the system property
 * @param[in]   in_len        Length of the value of the system property
 *
 * @retval  SLIM_E_OK       Succeeded
 * @retval  SLIM_E_GENERIC  Failed
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_int slimJSCustomSystemObjectSetPropertyPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_char *in_name, slim_char *in_value, slim_int in_len);
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_SYSTEM */

/* Power Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_POWER
/**
 * Gets a battery charge state
 *
 * @param[in]  in_user_data  User data
 *
 * @retval  slim_true   Charging
 * @retval  slim_false  Not charging
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_bool slimJSCustomPowerObjectChargingPeer(slim_opaque in_user_data, slim_opaque in_instance_id);

/**
 * Get percentage of remaining of a battery power
 *
 * @param[in]   in_user_data  User data
 * @param[out]  Percentage
 *
 * @retval  slim_true
 * @retval  slim_false  No battery
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_bool slimJSCustomPowerObjectRemainingPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_int *out_remaining);
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_POWER */

/* Wireless Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_WIRELESS
/**
 * @param[in]  in_user_data  User data
 *
 * @retval  slim_true   Available
 * @retval  slim_false  Not available
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_bool slimJSCustomWirelessObjectAvailablePeer(slim_opaque in_user_data, slim_opaque in_instance_id);

/**
 * @param[in]   in_user_data  User data
 * @param[out]  out_strength  Percentage of the signal strength
 *
 * @retval  slim_true
 * @retval  slim_false  Unavailable
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_bool slimJSCustomWirelessObjectSignalStrengthPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_int *out_strength);
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_WIRELESS */

/* Sound Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_SOUND
/**
 * @param[in]  in_user_data  User data
 *
 * @retval  slim_true
 * @retval  slim_false
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_bool slimJSCustomSoundObjectMutedPeer(slim_opaque in_user_data, slim_opaque in_instance_id);

/**
 * @param[in]   in_user_data  User data
 * @param[out]  out_volume    Percentage of the volume
 *
 * @retval  slim_true
 * @retval  slim_false  Unavailable
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_bool slimJSCustomSoundObjectVolumePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_int *out_volume);
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_SOUND */

/* DataFolder Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_DATA_FOLDER
/**
 */
#define SLIM_JSCUSTOM_DATAFOLDERITEMINFO_FOLDER         0x00000001
#define SLIM_JSCUSTOM_DATAFOLDERITEMINFO_SIZE           0x00000002
#define SLIM_JSCUSTOM_DATAFOLDERITEMINFO_CREATEDTIME    0x00000004
#define SLIM_JSCUSTOM_DATAFOLDERITEMINFO_MODIFIEDTIME   0x00000008
struct TJSCustomDataFolderItemInfo_ {
	slim_int fFlag;
	slim_bool fFolder;
	slim_int fSize;
	slim_time fCreatedTime; /* UTC */
	slim_time fModifiedTime; /* UTC */
};
typedef struct TJSCustomDataFolderItemInfo_ TJSCustomDataFolderItemInfo;

/**
 * Callback called when file selection is done.
 * If the user cancels the file selection, the callback function is called with in_path(slim_nil).
 */
typedef void (*JSCustomDataFolderNotifySelectProc)(slim_opaque in_object, slim_char *in_path);

/**
 * Opens file selection screen(dialog).
 *
 * @param[in]   in_user_data    User data (== TWidgetInitInfo::fUserData)
 * @param[in]   in_type         "image" or "movie" or "music"
 * @param[in]   in_object       Custom Object created by TJSCustomObjectInfo::fNewProc
 * @param[in]   in_proc         Callback called when file selection is done
 * @param[out]  out_app_handle  Thread identification handle for file selection
 *                               The file selection processing is done by another thread. 
 *                               When file selection is canceled, it is necessary to cancel together. 
 * @retval  SLIM_E_OK
 * @retval  SLIM_E_WOULDBLOCK
 * @retval  SLIM_E_GENERIC
 */
SLIM_API slim_int slimJSCustomDataFolderObjectSelectFilePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_char *in_type, slim_opaque in_object, JSCustomDataFolderNotifySelectProc in_proc,
	slim_opaque *out_app_handle);

/**
 * Cancels file selection
 * @param[in]   in_user_data    User data (== TWidgetInitInfo::fUserData)
 * @param[in]   in_type         "image" or "movie" or "music"
 * @param[in]   in_app_handle   app_handle got from slimJSCustomDataFolderObjectSelectFilePeer()
 */
SLIM_API void slimJSCustomDataFolderObjectCancelSelectFilePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_char *in_type, slim_opaque in_app_handle);

/**
 * Prepares to get folder items
 * @param[in]   in_user_data   TWidgetInitInfo::fUserData
 * @param[in]   in_type        "image" or "movie" or "music"
 * @param[in]   in_path        folder path to be enumerated
 * @param[out]  out_iter       head item handle
 *
 * @retval  slim_true
 * @retval  slim_false
 */
SLIM_API slim_bool slimJSCustomDataFolderObjectStartEnumerateItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_char *in_type, slim_char *in_path, slim_opaque *out_iter);

/**
 * Gets next item
 * @param[in]   in_user_data   TWidgetInitInfo::fUserData
 * @param[in]   in_iter        iterator got from slimJSCustomDataFolderObjectStartEnumerateItemPeer()
 * @param[out]  out_item       next item handle
 *
 * @retval  slim_true
 * @retval  slim_false
 */
 SLIM_API slim_bool slimJSCustomDataFolderObjectNextItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_iter, slim_opaque *out_item);

/**
 * Terminates enumerating folder item
 * @param[in]   in_user_data   TWidgetInitInfo::fUserData
 * @param[in]   in_iter        iterator got from slimJSCustomDataFolderObjectStartEnumerateItemPeer()
 *
 */
SLIM_API void slimJSCustomDataFolderObjectEndEnumerateItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_iter);

/**
 * Gets full path of item. 
 * This peer function returns only length of the path when out_value is equal to slim_nil.
 *
 * @param[in]   in_user_data TWidgetInitInfo::fUserData 
 * @param[in]   in_item      item handle
 * @param[out]  out_path     full path
 * 
 * @retval  >= 0 path length
 * @retval  <    error
*/
SLIM_API slim_int slimJSCustomDataFolderObjectItemPathPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_item, slim_char *out_path);

/**
 * Gets a name of item. 
 * This peer function returns only length of the value when out_value is equal to slim_nil.
 * @param[in]   in_user_data TWidgetInitInfo::fUserData
 * @param[in]   in_item      item handle
 * @param[out]  out_item     name of item
 *
 * @retval  >= 0 buffer length
 * @retval  <    error
*/
SLIM_API slim_int slimJSCustomDataFolderObjectItemNamePeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_item, slim_char *out_name);

/**
 * Opens item to get item information
 * @param[in]   in_user_data   TWidgetInitInfo::fUserData
 * @param[in]   in_item        item handle
 * @param[out]  out_name       item name
 *
 * @retval  slim_true
 * @retval  slim_false
 */
SLIM_API slim_bool slimJSCustomDataFolderObjectOpenItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_char *in_type, slim_char *in_path, slim_opaque *out_item);

/**
 * Gets item information
 * @param[in]   in_user_data TWidgetInitInfo::fUserData
 * @param[in]   in_item      item handle
 * @param[out]  out_info     item information
 *
 * @retval  slim_true
 * @retval  slim_false
 */
SLIM_API slim_bool slimJSCustomDataFolderObjectGetItemInfoPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_item, TJSCustomDataFolderItemInfo *out_info);

/**
 * Closes item
 * @param[in]   in_user_data TWidgetInitInfo::fUserData
 * @param[in]   in_item      item handle
 *
 */
SLIM_API void slimJSCustomDataFolderObjectCloseItemPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
	slim_opaque in_item);
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_DATA_FOLDER */

/* Location Object */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_LOCATION

enum {
	SLIM_JSCUSTOM_LOCATION_TYPE_CELLID = 0,
	SLIM_JSCUSTOM_LOCATION_TYPE_GPS,
	SLIM_JSCUSTOM_LOCATION_TYPES
};

#define SLIM_JSCUSTOM_LOCATIONINFO_ALTITUDE  0x00000001
#define SLIM_JSCUSTOM_LOCATIONINFO_LATITUDE  0x00000002
#define SLIM_JSCUSTOM_LOCATIONINFO_LONGITUDE 0x00000004
#define SLIM_JSCUSTOM_LOCATIONINFO_ACCURACY  0x00000008

enum {
	SLIM_JSCUSTOM_LOCATION_ACCURACY_LOW    = 1,
	SLIM_JSCUSTOM_LOCATION_ACCURACY_MIDDLE = 2,
	SLIM_JSCUSTOM_LOCATION_ACCURACY_HIGH   = 3,
	SLIM_JSCUSTOM_LOCATION_ACCURACY_tail
};

/* obsolete: for backward compatibility */
#define SLIM_JS_CUSTOM_LOCATIONINFO_ALTITUDE	SLIM_JSCUSTOM_LOCATIONINFO_ALTITUDE
#define SLIM_JS_CUSTOM_LOCATIONINFO_LATITUDE	SLIM_JSCUSTOM_LOCATIONINFO_LATITUDE
#define SLIM_JS_CUSTOM_LOCATIONINFO_LONGITUDE	SLIM_JSCUSTOM_LOCATIONINFO_LONGITUDE

struct TJSCustomLocationObjectClass_ {
	slim_word fNextSerialNumber;
	slim_opaque fUserData;
};
typedef struct TJSCustomLocationObjectClass_ TJSCustomLocationObjectClass;

/**
 * Structure to store location information
 *
 * fFlag        Data to be able to acquire the value normally puts up bit
 *              (SLIM_JSCUSTOM_LOCATIONINFO_XX)
 * fTimeStamp   updated time stamp
 * fAltitude
 * fLatitude
 * fLongitude
 */
 struct TJSCustomLocationInfo_ {
	slim_int fFlag;
	slim_time fTimeStamp;
	slim_double fAltitude;
	slim_double fLatitude;
	slim_double fLongitude;
	slim_int fAccuracy;
};
typedef struct TJSCustomLocationInfo_ TJSCustomLocationInfo;

/**
 * Returns status whether location device is available.
 *
 * @param[in]  in_user_data  User data
 * @param[in]  in_instance_id
 * @param[in]  in_type
 *
 * @retval  slim_true
 * @retval  slim_false  Unavailable
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_bool slimJSCustomLocationObjectMeasurablePeer(slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_int in_type);

/**
 * Requests to update location information
 *
 * @param[in]  in_user_data    User data
 * @param[in]  in_instance_id
 * @param[in]  in_type
 * @param[in]  in_object
 *
 * @retval  slim_true
 * @retval  slim_false
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API slim_bool slimJSCustomLocationObjectRequestUpdatePeer(slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_int in_type, slim_opaque in_object);

/**
 * Cancels to update
 *
 * @param[in]  in_user_data    User data
 * @param[in]  in_instance_id
 * @param[in]  in_type
 * @param[in]  in_object
 *
 * @return  None
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 */
SLIM_API void slimJSCustomLocationObjectCancelUpdatePeer(slim_opaque in_user_data,
	slim_opaque in_instance_id, slim_int in_type, slim_opaque in_object);

/**
 */
SLIM_API void TBrowser_WidgetLocationNotifyUpdate(TBrowser *self, slim_int in_type,
	slim_opaque in_object, TJSCustomLocationInfo *in_info);
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_LOCATION */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_CALENDAR

#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_DAILY 0
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_WEEKLY 1
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_MONTHLY 2
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_YEARLY 3

#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_PRIVATE 0
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_PUBLIC 1
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_CONFIDENTIAL 2

#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_JANUARY   0x00000001
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FEBRUARY  0x00000002
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_MARCH     0x00000004
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_APRIL     0x00000008
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_MAY       0x00000010
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_JUNE      0x00000020
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_JULY      0x00000040
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_AUGUST    0x00000080
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SEPTEMBER 0x00000100
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_OCTOBER   0x00000200
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_NOVEMBER  0x00000400
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_DECEMBER  0x00000800

#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SUNDAY    0x00000001
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_MONDAY    0x00000002
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_TUESDAY   0x00000004
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_WEDNESDAY 0x00000008
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_THURSDAY  0x00000010
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FRIDAY    0x00000020
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SATURDAY  0x00000040

#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FIRST      0x00000001
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SECOND     0x00000002
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_THIRD      0x00000004
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FOURTH     0x00000008
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FIFTH      0x00000010
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_LAST       0x00000020
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_SECONDLAST 0x00000040
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_THIRDLAST  0x00000080
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FOURTHLAST 0x00000100
#define SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_FIFTHLAST  0x00000200

/**
  TJSCustomCalendarEventInfo represents event object in Calendar.
 */
#define SLIM_JSCUSTOM_CALENDAREVENTINFO_ALARM         0x00000001
#define SLIM_JSCUSTOM_CALENDAREVENTINFO_CLASS         0x00000002
#define SLIM_JSCUSTOM_CALENDAREVENTINFO_STARTTIME     0x00000004
#define SLIM_JSCUSTOM_CALENDAREVENTINFO_ENDTIME       0x00000008
#define SLIM_JSCUSTOM_CALENDAREVENTINFO_LOCATION      0x00000010
#define SLIM_JSCUSTOM_CALENDAREVENTINFO_NOTE          0x00000020
#define SLIM_JSCUSTOM_CALENDAREVENTINFO_REVISIONTIME  0x00000040
#define SLIM_JSCUSTOM_CALENDAREVENTINFO_SUMMARY       0x00000080
#define SLIM_JSCUSTOM_CALENDAREVENTINFO_UID           0x00000100

struct TJSCustomCalendarEventInfo_ {
	slim_int fFlag;
	slim_int fAlarm;
	slim_int fClass; /* SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_(PRIVATE|PUBLIC|CONFIDENTIAL) */
	slim_time fStartTime; /* UTC time */
	slim_time fEndTime; /* UTC time */
	slim_char *fLocation;
	slim_char *fNote;
	slim_time fRevisionTime; /* UTC time */
	slim_char *fSummary;
	slim_int fUid;
};
typedef struct TJSCustomCalendarEventInfo_ TJSCustomCalendarEventInfo;

/**
   TJSCustomCalendarEventRepeatInfo represents repeat event object in Calendar.
 */
#define SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_FREQUENCY   0x00000001
#define SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_COUNT       0x00000002
#define SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_INTERVAL    0x00000004
#define SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_ENDTIME     0x00000008
#define SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_MONTHINYEAR 0x00000010
#define SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_DAYINWEEK   0x00000020
#define SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_WEEKINMONTH 0x00000040
#define SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_DAYINMONTH  0x00000080
#define SLIM_JSCUSTOM_CALENDAREVENTREPEATINFO_DAYINYEAR   0x00000100

struct TJSCustomCalendarEventRepeatInfo_ {
	slim_int fFlag;
	slim_int fFrequency; /* SLIM_JSCUSTOM_CALENDAR_ATTRIBUTE_(DAILY|WEEKLY|MONTHLY|YEARLY) */
	slim_int fCount;
	slim_int fInterval;
	slim_time fEndTime; /* UTC time */
	slim_int fMonthInYear;
	slim_int fDayInWeek;
	slim_int fWeekInMonth;
	slim_int fDayInMonth;
	slim_int fDayInYear;
};
typedef struct TJSCustomCalendarEventRepeatInfo_ TJSCustomCalendarEventRepeatInfo;

/**
 * Gets iterator for listing events in Calendar.
 *
 * @param[in] in_user_data User data
 * @param[in] in_start_time event starts from this UTC time. The iterator returns events after this time.
 * @param[in] in_end_time event ends in this this UTC time. The iterator returns events before this time.
 * @param[in] in_initial_only 
 * @param[out] out_iter iterator for events
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 * This peer returns iterator that has event list between in_start_date and in_end_date.
 * in_start_date is included in event duration, but in_end_date is not.
 * This peer is called when widget.calendar.getEvent(Date startDate, Date endDate, Boolean initialOnly) is executed.
 * in_start_date may be slim_nil in the case of widget.calendar.getEvent(null, ..., ...);
 * in_end_date is same.
 *
 * @retval  slim_true   Succeeded
 * @retval  slim_false  Failed
 */
SLIM_API slim_bool slimJSCustomCalendarStartEnumerateEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
															   slim_time *in_start_time,
															   slim_time *in_end_time,
															   slim_bool in_initial_only,
															   slim_opaque *out_iter);

/**
 * Get next event from the iterator
 *
 * @param[in] in_user_data User data
 * @param[in] in_iter The iterator by slimJSCustomCalendarStartEnumerateEventPeer()
 * @param[out] out_info next event
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 * This peer is called when widget.calendar.getEvent(Date startDate, Date endDate, Boolean initialOnly) is executed.
 * 
 * @retval  slim_true   Succeeded
 * @retval  slim_false  Failed
 */
SLIM_API slim_bool slimJSCustomCalendarNextEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
													 slim_opaque in_iter,
													 TJSCustomCalendarEventInfo *out_info);

/**
 * Finalize the iterator
 *
 * @param[in] in_user_data User data
 * @param[in] in_iter The iterator by slimJSCustomCalendarStartEnumerateEventPeer()
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 * This peer is called when widget.calendar.getEvent(Date startDate, Date endDate, Boolean initialOnly) is executed.
 */
SLIM_API void slimJSCustomCalendarEndEnumerateEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
														 slim_opaque in_iter);

/**
 * Set event object
 *
 * @param[in] in_user_data User data
 * @param[inout] inout_info event information. inout_info->fUid must be updated by peer when it is succeeded.
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 *
 * @retval  slim_true   Succeeded
 * @retval  slim_false  Failed
 */
SLIM_API slim_bool slimJSCustomCalendarSetEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
												TJSCustomCalendarEventInfo *inout_info);

/**
 * Remove event object
 *
 * @param[in] in_user_data User data
 * @param[in] in_uid event identifier. This is equals to "event.uid".
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 * This peer is called when widget.calendar.removeEvent(Number uid) is executed.
 */
SLIM_API void slimJSCustomCalendarRemoveEventPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
											  slim_int in_uid);

/**
 * Get event repetition information
 *
 * @param[in] in_user_data User data
 * @param[in] in_uid event identifier. This is equals to "event.uid".
 * @param[out] out_info repetition infomation
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 * This peer is called when widget.calendar.getEventRepeat(Number uid) is executed.
 *
 * @retval  slim_true   Succeeded
 * @retval  slim_false  Failed
 */
SLIM_API slim_bool slimJSCustomCalendarGetEventRepeatPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
														  slim_int in_uid,
														  TJSCustomCalendarEventRepeatInfo *out_info);
/**
 * Set evnet repetition information
 *
 * @param[in] in_user_data User data
 * @param[in] in_uid event identifier. This is equals to "event.uid" in widget.calendar.setEvent().
 * @param[in] in_info repetition infomation.
 *
 * in_user_data is equal to the user data which is passed to
 * Widget_RegisterBuiltinJSCustomProperties().
 * This peer is called when widget.calendar.setEventRepeat(Number uid, Object repeat) is executed.
 *
 * @retval  slim_true   Succeeded
 * @retval  slim_false  Failed
 */
SLIM_API slim_bool slimJSCustomCalendarSetEventRepeatPeer(slim_opaque in_user_data, slim_opaque in_instance_id,
														  slim_int in_uid,
														  TJSCustomCalendarEventRepeatInfo *in_info);

#endif /* SLIM_CONFIG_USE_JS_CUSTOM_CALENDAR */

/* JSErrorCode */
enum {
	SLIM_PEER_E_DENY		= SLIM_E_enum_tail - 1,
	SLIM_PEER_E_BUSY		= SLIM_E_enum_tail - 2,
	SLIM_PEER_E_enum_tail	= SLIM_E_enum_tail - 3
};

/* for Test */
void JSProxyObject_TEST(TBrowser *in_browser,
				   TJSProxyObjectClass *in_proxy_class, TJSCustomManager *in_jscustom_manager, TDataArena *in_jscustom_manager_dataarena);

void JSProxyObject_TEST_Finalize(TBrowser *in_browser,
							 TJSProxyObjectClass *in_proxy_class, TJSCustomManager *in_jscustom_manager, TDataArena *in_jscustom_manager_dataarena);

SLIM_END_C_LINKAGE

#endif /* SLIM_JSCUSTOM_H */
