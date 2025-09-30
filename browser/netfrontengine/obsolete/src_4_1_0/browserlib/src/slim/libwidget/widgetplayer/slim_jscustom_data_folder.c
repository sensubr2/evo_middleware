/*
	slim_jscustom_data_folder.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_DATA_FOLDER
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>

#define SLIM_JSCUSTOM_DATA_FOLDER_METHODS	3
#define SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEME SLIM_T("file:///")
#define SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN 8

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_IMAGE_FOLDER
#define SLIM_WIDGET_FEATURE_IMAGE_FOLDER SLIM_T("http://access-company.com/nfw/api/1.0/imageFolder");
#define SLIM_WIDGET_FEATURE_IMAGE_FOLDER_SELECTFILE SLIM_T("http://access-company.com/nfw/api/1.0/imageFolder.selectFile");
#define SLIM_WIDGET_FEATURE_IMAGE_FOLDER_GETITEMS SLIM_T("http://access-company.com/nfw/api/1.0/imageFolder.getItems");
#define SLIM_WIDGET_FEATURE_IMAGE_FOLDER_GETITEMINFO SLIM_T("http://access-company.com/nfw/api/1.0/imageFolder.getItemInfo");
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_IMAGE_FOLDER */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_MOVIE_FOLDER
#define SLIM_WIDGET_FEATURE_MOVIE_FOLDER SLIM_T("http://access-company.com/nfw/api/1.0/movieFolder");
#define SLIM_WIDGET_FEATURE_MOVIE_FOLDER_SELECTFILE SLIM_T("http://access-company.com/nfw/api/1.0/movieFolder.selectFile");
#define SLIM_WIDGET_FEATURE_MOVIE_FOLDER_GETITEMS SLIM_T("http://access-company.com/nfw/api/1.0/movieFolder.getItems");
#define SLIM_WIDGET_FEATURE_MOVIE_FOLDER_GETITEMINFO SLIM_T("http://access-company.com/nfw/api/1.0/movieFolder.getItemInfo");
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_MOVIE_FOLDER */

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_MUSIC_FOLDER
#define SLIM_WIDGET_FEATURE_MUSIC_FOLDER SLIM_T("http://access-company.com/nfw/api/1.0/musicFolder");
#define SLIM_WIDGET_FEATURE_MUSIC_FOLDER_SELECTFILE SLIM_T("http://access-company.com/nfw/api/1.0/musicFolder.selectFile");
#define SLIM_WIDGET_FEATURE_MUSIC_FOLDER_GETITEMS SLIM_T("http://access-company.com/nfw/api/1.0/musicFolder.getItems");
#define SLIM_WIDGET_FEATURE_MUSIC_FOLDER_GETITEMINFO SLIM_T("http://access-company.com/nfw/api/1.0/musicFolder.getItemInfo");
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_MUSIC_FOLDER */

struct iTJSCustomDataFolderObject_ {
	slim_int fState;
	slim_opaque fAppHandle;
	slim_opaque fInstanceID;
	TString fPath;
};
typedef struct iTJSCustomDataFolderObject_ iTJSCustomDataFolderObject;
typedef struct iTJSCustomDataFolderObject_ **TJSCustomDataFolderObject;

enum {
	SLIM_JSCUSTOM_DATA_FOLDER_STATE_DORMANT = 0,
	SLIM_JSCUSTOM_DATA_FOLDER_STATE_WAITING,
	SLIM_JSCUSTOM_DATA_FOLDER_STATE_SELECTED,
	SLIM_JSCUSTOM_DATA_FOLDER_STATES
};
	
#define TJSCustomDataFolderObject_Lock(self)		((iTJSCustomDataFolderObject *)slim_handle_lock((slim_handle)(self)))
#define TJSCustomDataFolderObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TJSCustomDataFolderObject_Locate(self)		((iTJSCustomDataFolderObject *)slim_handle_locate((slim_handle)(self)))
#define TJSCustomDataFolderObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

static slim_int
JSCustom_DataFolder_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
						slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_handle obj;
	iTJSCustomDataFolderObject *iobj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	obj = slim_handle_alloc(sizeof(iTJSCustomDataFolderObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	iobj = slim_handle_locate(obj);
	iobj->fState = SLIM_JSCUSTOM_DATA_FOLDER_STATE_DORMANT;
	iobj->fPath = slim_nil;
	slim_handle_unlocate(obj);

	*out_object = (slim_opaque)obj;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_New", "Custom Object (%08X)", obj);

	return SLIM_E_OK;
}

static void
JSCustom_DataFolder_Delete(slim_char *in_type, slim_opaque in_user_data, slim_opaque in_object)
{
	TJSCustomDataFolderObject folder;
	iTJSCustomDataFolderObject *ifolder;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_Calendar_Delete", "Custom Object (%08X)", in_object);

	folder = (TJSCustomDataFolderObject)in_object;
	SLIM_ASSERT(folder != slim_nil);

	ifolder = TJSCustomDataFolderObject_Lock(folder);
	if (ifolder->fState == SLIM_JSCUSTOM_DATA_FOLDER_STATE_WAITING) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO3("JSCustom_Calendar_Delete",
			"Call slimJSCustomDataFolderObjectCancelSelectFilePeer() with InstanceID (%08X), in_type (%s), AppHandle (%08X)",
			ifolder->fInstanceID, in_type, ifolder->fAppHandle);
		slimJSCustomDataFolderObjectCancelSelectFilePeer(in_user_data, ifolder->fInstanceID, in_type,
			ifolder->fAppHandle);
	}
	if (ifolder->fPath != slim_nil) {
		TString_Delete(ifolder->fPath);
	}
	TJSCustomDataFolderObject_Unlock(folder);

	slim_handle_free((slim_handle)folder);
}

static void
JSCustom_DataFolder_Callback(slim_opaque in_folder, slim_char *in_path)
{
	slim_int state;
	TString path;
	TJSCustomDataFolderObject folder;
	iTJSCustomDataFolderObject *ifolder;

	folder = (TJSCustomDataFolderObject)in_folder;
	SLIM_ASSERT(folder != slim_nil);

	ifolder = TJSCustomDataFolderObject_Locate(folder);
	state = ifolder->fState;
	TJSCustomDataFolderObject_Unlocate(folder);

	if (state != SLIM_JSCUSTOM_DATA_FOLDER_STATE_WAITING) {
		SLIM_ASSERT(slim_false);
		return;
	}

	if (in_path == slim_nil) {
		/* means the user cancels the file selection */
		path = slim_nil;
	} else {
		path = String_NewCS(in_path);
		SLIM_ASSERT(path != slim_nil);
	}
	
	ifolder = TJSCustomDataFolderObject_Locate(folder);
	ifolder->fState = SLIM_JSCUSTOM_DATA_FOLDER_STATE_SELECTED;
	SLIM_ASSERT(ifolder->fPath == slim_nil);
	ifolder->fPath = path;
	TJSCustomDataFolderObject_Unlocate(folder);
}

static slim_char *
JSCustom_DataFolder_createURLFromFullPath(slim_opaque in_user_data, slim_opaque in_instance_id, TJSThread in_thread, TString in_path)
{
	TJSContext context;
	TDOMBind *dom_bind;
	TURLSchemeInfoClass *info_class;
	slim_char *fullpath_url;
	TURLString urlstring;
	slim_int platform_chset, err, len;
	
	platform_chset = slimJSCustomPlatformCharSetPeer(in_user_data, in_instance_id);
	
	context = TJSThread_Context(in_thread);
	SLIM_ASSERT(context != slim_nil);
	dom_bind = (TDOMBind *)TJSContext_UserData(context);
	info_class = TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(dom_bind->fSelfPane));

	len = TString_Length(in_path);
	fullpath_url = slim_memory_alloc(len + SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN);
	if (fullpath_url == slim_nil) {
		return slim_nil;
	}
	slim_strncpy(fullpath_url, SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEME, SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN);
	slim_strncpy(fullpath_url + SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN, TString_Locate(in_path), len);
	TString_Unlocate(in_path);

	err = URLSchemeInfo_MakeNormalizedURL(info_class, fullpath_url, len + SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN, platform_chset,
		platform_chset, SLIM_URL_NORMALIZE_DEFAULT_NOIDN, &urlstring);

	slim_memory_free(fullpath_url);
	if (err != SLIM_E_OK) {
		return slim_nil;
	}

	len = TURLString_Length(urlstring) + 1;
	fullpath_url = slim_memory_alloc(len);
	if (fullpath_url == slim_nil) {
		TURLString_Delete(urlstring);
		return slim_nil;
	}

	slim_strncpy(fullpath_url, TURLString_Locate(urlstring), len);
	TURLString_Unlocate(urlstring);
	TURLString_Delete(urlstring);
	
	return fullpath_url;
}

static slim_int
JSCustom_DataFolder_selectFile(slim_char *in_type, slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_char *path;
	slim_int state, result;
	slim_opaque app_handle;
	TJSCustomDataFolderObject folder;
	iTJSCustomDataFolderObject *ifolder;

	SLIM_ASSERT(in_argc == 0);

	folder = (TJSCustomDataFolderObject)in_object;
	SLIM_ASSERT(folder != slim_nil);

	ifolder = TJSCustomDataFolderObject_Locate(folder);
	state = ifolder->fState;
	TJSCustomDataFolderObject_Unlocate(folder);

	switch (state) {
	case SLIM_JSCUSTOM_DATA_FOLDER_STATE_DORMANT:
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_DataFolder_selectFile", "DORMANT");
		result = slimJSCustomDataFolderObjectSelectFilePeer(in_user_data, in_instance_id, in_type,
			(slim_opaque)folder, JSCustom_DataFolder_Callback, &app_handle);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_selectFile",
			"Call slimJSCustomDataFolderObjectSelectFilePeer(): result (%d), app_handle (%08X)",
			result, app_handle);
		if (result == SLIM_E_OK) {
			ifolder = TJSCustomDataFolderObject_Locate(folder);
			ifolder->fState = SLIM_JSCUSTOM_DATA_FOLDER_STATE_WAITING;
			ifolder->fAppHandle = app_handle;
			TJSCustomDataFolderObject_Unlocate(folder);
			result = SLIM_E_WOULDBLOCK;
		}
		break;
	case SLIM_JSCUSTOM_DATA_FOLDER_STATE_WAITING:
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_DataFolder_selectFile", "WAITING");
		result = SLIM_E_WOULDBLOCK;
		break;
	case SLIM_JSCUSTOM_DATA_FOLDER_STATE_SELECTED:
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_DataFolder_selectFile", "SELECTED");
		ifolder = TJSCustomDataFolderObject_Lock(folder);
		if (ifolder->fPath == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_DataFolder_selectFile", "Canceled");
			TJSCustomValue_SetUndefined(out_result);
		} else {
			path = JSCustom_DataFolder_createURLFromFullPath(in_user_data, in_instance_id, (TJSThread)in_thread, ifolder->fPath);
			if (path == slim_nil) {
				TString_Delete(ifolder->fPath);
				ifolder->fPath = slim_nil;
				TJSCustomDataFolderObject_Unlock(folder);
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_selectFile",
					"Insufficient memory");
				return SLIM_E_NOMEM;
			}
			SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_selectFile", "Path (%s)", path);
			TJSCustomValue_SetString(out_result, path);
			TString_Delete(ifolder->fPath);
			ifolder->fPath = slim_nil;
			slim_memory_free(path);
			if (TJSCustomValue_Type(out_result) == SLIM_JSCUSTOMVALUE_TYPE_ERROR) {
				TJSCustomDataFolderObject_Unlock(folder);
				return SLIM_E_NOMEM;
			}
		}
		result = SLIM_E_OK;
		ifolder->fState = SLIM_JSCUSTOM_DATA_FOLDER_STATE_DORMANT;
		TJSCustomDataFolderObject_Unlock(folder);
		break;
	default:
		SLIM_ASSERT(slim_false);
		result = SLIM_E_GENERIC;
		break;
	}

	return result;
}

static slim_char *
JSCustom_DataFolder_createFullPathFromURL(slim_opaque in_user_data, slim_opaque in_instance_id, TJSThread in_thread, slim_char *in_url)
{
	slim_char *fullpath;
	TJSContext context;
	TDOMBind *dom_bind;
	TURLSchemeInfoClass *info_class;
	TString fullpath_url;
	TURLString urlstring;
	slim_int platform_chset, err, len;

	SLIM_ASSERT(slim_strlen(in_url) > SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN);

	platform_chset = slimJSCustomPlatformCharSetPeer(in_user_data, in_instance_id);
	
	urlstring = URLString_NewCS(in_url);
	if (urlstring == slim_nil) {
		return slim_nil;
	}
	
	context = TJSThread_Context(in_thread);
	SLIM_ASSERT(context != slim_nil);
	dom_bind = (TDOMBind *)TJSContext_UserData(context);
	info_class = TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(dom_bind->fSelfPane));
	err = URLSchemeInfo_ConvertURLReadable(info_class, urlstring, platform_chset, platform_chset,
		SLIM_URL_READABLE_DEFAULT_NOIDN, &fullpath_url);
	if (err != SLIM_E_OK) {
		return slim_nil;
	}
	len = TString_Length(fullpath_url) - SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN + 1;
	fullpath = slim_memory_alloc(len);
	if (fullpath == slim_nil) {
		TString_Delete(fullpath_url);
		TURLString_Delete(urlstring);
		return slim_nil;
	}
	slim_url_format_unescape_ss(fullpath, TString_Lock(fullpath_url) + SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN, len);
	TString_Unlock(fullpath_url);
	
	TString_Delete(fullpath_url);
	TURLString_Delete(urlstring);
	
	return fullpath;
}

static slim_int
JSCustom_DataFolder_getItems(slim_char *in_type, slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_bool ok;
	slim_char *url, *str, *fullpath, *path;
	slim_int type, len, platform_chset, err;
	slim_opaque iter, item;
	TURLString urlstring;
	TString expr;
	TStringFormatCookie cookie;
	TJSContext context;
	TDOMBind *dom_bind;
	TURLSchemeInfoClass *info_class;

	SLIM_ASSERT(in_argc == 1);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		url = TJSCustomValue_String(&in_argv[0]);
		SLIM_ASSERT(url != slim_nil);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_getItems",
			"url (%s) from in_argv[0]", url);
		if (slim_strcmp(url, SLIM_T("null")) == 0||
			slim_strcmp(url, SLIM_T("undefined")) == 0) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_DataFolder_getItems",
				"null or undefined");
			url = slim_nil;
		} else if (!slim_ss_prefix_ss(url, slim_strlen(url), SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEME, SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN)) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_DataFolder_getItems",
				"url must be file URI");
			TJSCustomValue_SetUndefined(out_result);
			return SLIM_E_OK;
		}
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_DataFolder_getItems", "null or undefined");
		url = slim_nil;
	}

	fullpath = slim_nil;
	if (url != slim_nil) {
		fullpath = JSCustom_DataFolder_createFullPathFromURL(in_user_data, in_instance_id, (TJSThread)in_thread, url);
		if (fullpath == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_getItems",
				"Insufficient memory");
			return SLIM_E_NOMEM;
		}
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_getItems", "Full Path (%s)",
			fullpath);
	}

	platform_chset = slimJSCustomPlatformCharSetPeer(in_user_data, in_instance_id);
	context = TJSThread_Context((TJSThread)in_thread);
	SLIM_ASSERT(context != slim_nil);
	dom_bind = (TDOMBind *)TJSContext_UserData(context);
	info_class = TBrowser_URLSchemeInfoClass(TBrowserPane_Browser(dom_bind->fSelfPane));
	
	expr = String_NewCS(SLIM_T("["));
	if (expr == slim_nil) {
		if (fullpath != slim_nil) {
			slim_memory_free(fullpath);
		}
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_getItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	TString_StartFormat(expr, &cookie);

	if (slimJSCustomDataFolderObjectStartEnumerateItemPeer(in_user_data, in_instance_id, in_type, fullpath, &iter)) {
		while (slimJSCustomDataFolderObjectNextItemPeer(in_user_data, in_instance_id, iter, &item)) {
			len = slimJSCustomDataFolderObjectItemPathPeer(in_user_data, in_instance_id, item, slim_nil);
			if (len < 0)
				goto error_enum;
			path = slim_memory_alloc(len + SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN);
			if (path == slim_nil) {
				goto error_enum;
			}
			slim_strncpy(path, SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEME, SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN);
			slimJSCustomDataFolderObjectItemPathPeer(in_user_data, in_instance_id, item, path + SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN);
 			err = URLSchemeInfo_MakeNormalizedURL(info_class, path, len + SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN, platform_chset, platform_chset, 
				SLIM_URL_NORMALIZE_DEFAULT_NOIDN, &urlstring);

			slim_memory_free(path);
			if (err != SLIM_E_OK) {
				goto error_enum;
			}
			if (TString_Length(expr) == 1) {
				ok = TString_FormatCS(expr, &cookie, SLIM_T("'"));
			} else {
				ok = TString_FormatCS(expr, &cookie, SLIM_T("','"));
			}
			ok = ok && TString_FormatSS(expr, &cookie, TURLString_Lock(urlstring), TURLString_Length(urlstring));
			TURLString_Unlock(urlstring);
			TURLString_Delete(urlstring);
			if (!ok) {
				goto error_enum;
			}
		}

		slimJSCustomDataFolderObjectEndEnumerateItemPeer(in_user_data, in_instance_id, iter);
	}
	if (fullpath != slim_nil) {
		slim_memory_free(fullpath);
	}

	if (TString_Length(expr) == 1) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("]"));
	} else {
		ok = TString_FormatCS(expr, &cookie, SLIM_T("']"));
	}
	if (!ok)
		goto error_format;
	TString_EndFormat(expr, &cookie);

	str = TString_Lock(expr);
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_getItems", "JSON (%s)", str);
	TJSCustomValue_SetEval(out_result, str);
	TString_Unlock(expr);
	TString_Delete(expr);

	if (TJSCustomValue_Type(out_result) != SLIM_JSCUSTOMVALUE_TYPE_EVAL) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_getItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;

error_enum:
	if (fullpath != slim_nil) {
		slim_memory_free(fullpath);
	}
	slimJSCustomDataFolderObjectEndEnumerateItemPeer(in_user_data, in_instance_id, iter);
error_format:
	TString_EndFormat(expr, &cookie);
	TString_Delete(expr);
	SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_getItems", "Insufficient memory");
	return SLIM_E_NOMEM;
}

static slim_int
JSCustom_DataFolder_getItemInfo(slim_char *in_type, slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_bool ok;
	slim_char *url, *str, *name, *fullpath;
	slim_split_ss ss;
	slim_int type, len, from_chset, to_chset;
	slim_opaque item;
	TJSCustomDataFolderItemInfo info;
	TString expr;
	TStringFormatCookie cookie;

	SLIM_ASSERT(in_argc == 1);
	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		url = TJSCustomValue_String(&in_argv[0]);
		SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_getItemInfo",
			"url (%s) from in_argv[0]", url);
		if (!slim_ss_prefix_ss(url, slim_strlen(url), SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEME, SLIM_JSCUSTOM_DATA_FOLDER_FILE_SCHEMELEN)) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_DataFolder_getItemInfo",
				"url must be file URI");
			TJSCustomValue_SetUndefined(out_result);
			return SLIM_E_OK;
		}
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_DataFolder_getItemInfo",
			"in_argv[0] must be STRING");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	fullpath = JSCustom_DataFolder_createFullPathFromURL(in_user_data, in_instance_id, (TJSThread)in_thread, url);
	if (fullpath == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_getItemInfo", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_getItemInfo", "Full Path (%s)", fullpath);

	if (!slimJSCustomDataFolderObjectOpenItemPeer(in_user_data, in_instance_id, in_type, fullpath, &item)) {
		slim_memory_free(fullpath);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_DataFolder_getItemInfo",
			"slimJSCustomDataFolderObjectOpenItemPeer() failed");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}
	slim_memory_free(fullpath);
	ok = slimJSCustomDataFolderObjectGetItemInfoPeer(in_user_data, in_instance_id, item, &info);

	if (!ok) {
		slimJSCustomDataFolderObjectCloseItemPeer(in_user_data, in_instance_id, item);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("JSCustom_DataFolder_getItemInfo",
			"slimJSCustomDataFolderObjectGetItemInfoPeer() failed");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	expr = String_NewCS(SLIM_T("({"));
	if (expr == slim_nil) {
		goto error_format;
	}

	TString_StartFormat(expr, &cookie);

	/* name */
	ok = TString_FormatCS(expr, &cookie, SLIM_T("name:'"));
	if (!ok)
		goto error_format;

	len = slimJSCustomDataFolderObjectItemNamePeer(in_user_data, in_instance_id, item, slim_nil);
	if (len < 0)
		goto error_format;
	ss.s = slim_memory_alloc(len);
	if (ss.s == slim_nil)
		goto error_format;
	slimJSCustomDataFolderObjectItemNamePeer(in_user_data, in_instance_id, item, ss.s);
	ss.len = len;

	from_chset = slimJSCustomPlatformCharSetPeer(in_user_data, in_instance_id);
	to_chset = TJSThread_CharSet((TJSThread)in_thread);
	len = CharSet_Convert(slim_nil, &ss, to_chset, from_chset);
	if (len > 0) {
		name = slim_memory_alloc(len);
		if (name == slim_nil) {
			slim_memory_free(ss.s);
			goto error_format;
		}
		CharSet_Convert(name, &ss, to_chset, from_chset);
		slim_memory_free(ss.s);

		ok = TString_FormatSS(expr, &cookie, name, len);
		slim_memory_free(name);
		if (!ok)
			goto error_format;
	}
	ok = TString_FormatCS(expr, &cookie, SLIM_T("'"));
	if (!ok)
		goto error_format;
	/* folder */
	if (info.fFlag & SLIM_JSCUSTOM_DATAFOLDERITEMINFO_FOLDER) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T(",folder:"));
		if (!ok)
			goto error_format;
		if (info.fFolder) {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("true"));
		} else {
			ok = TString_FormatCS(expr, &cookie, SLIM_T("false"));
		}
		if (!ok)
			goto error_format;
	}
	/* size */
	if (info.fFlag & SLIM_JSCUSTOM_DATAFOLDERITEMINFO_SIZE) {
		ok = TString_FormatCS(expr, &cookie, SLIM_T(",size:"));
		if (!ok)
			goto error_format;
		/* size */
		ok = TString_FormatInt(expr, &cookie, info.fSize);
		if (!ok)
			goto error_format;
	}
	if (info.fFlag & SLIM_JSCUSTOM_DATAFOLDERITEMINFO_CREATEDTIME) {
		/* createdDate */
		ok = TString_FormatCS(expr, &cookie, SLIM_T(",createdDate:"));
		if (!ok)
			goto error_format;
		ok = TString_JSCustom_FormatTime(expr, &cookie, &info.fCreatedTime);
		if (!ok)
			goto error_format;
	}
	if (info.fFlag & SLIM_JSCUSTOM_DATAFOLDERITEMINFO_MODIFIEDTIME) {
		/* modifiedDate */
		ok = TString_FormatCS(expr, &cookie, SLIM_T(",modifiedDate:"));
		if (!ok)
			goto error_format;
		ok = TString_JSCustom_FormatTime(expr, &cookie, &info.fModifiedTime);
		if (!ok)
			goto error_format;
	}
	ok = TString_FormatCS(expr, &cookie, SLIM_T("})"));
	if (!ok)
		goto error_format;

	TString_EndFormat(expr, &cookie);

	slimJSCustomDataFolderObjectCloseItemPeer(in_user_data, in_instance_id, item);

	str = TString_Lock(expr);
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_getItemInfo", "JSON (%s)", str);
	TJSCustomValue_SetEval(out_result, str);
	TString_Unlock(expr);
	TString_Delete(expr);

	if (TJSCustomValue_Type(out_result) != SLIM_JSCUSTOMVALUE_TYPE_EVAL) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_getItemInfo", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;

error_format:
	SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_getItemInfo", "Insufficient memory");
	slimJSCustomDataFolderObjectCloseItemPeer(in_user_data, in_instance_id, item);
	TString_EndFormat(expr, &cookie);
	TString_Delete(expr);
	return SLIM_E_NOMEM;
}

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_IMAGE_FOLDER
static void
JSCustom_DataFolder_imageFolder_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_imageFolder_Delete",
		"Custom Object (%08X)", in_object);

	JSCustom_DataFolder_Delete(SLIM_T("image"), in_user_data, in_object);
}

static slim_int
JSCustom_DataFolder_imageFolder_selectFile(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_imageFolder_selectFile",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	return JSCustom_DataFolder_selectFile(SLIM_T("image"), in_user_data, in_instance_id, in_object,
		in_thread, in_argc, in_argv, out_result);
}

static slim_int
JSCustom_DataFolder_imageFolder_getItems(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_imageFolder_getItems",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	return JSCustom_DataFolder_getItems(SLIM_T("image"), in_user_data, in_instance_id, in_object,
		in_thread, in_argc, in_argv, out_result);
}

static slim_int
JSCustom_DataFolder_imageFolder_getItemInfo(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_imageFolder_getItemInfo",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	return JSCustom_DataFolder_getItemInfo(SLIM_T("image"), in_user_data, in_instance_id, in_object,
		in_thread, in_argc, in_argv, out_result);
}
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_MOVIE_FOLDER
static void
JSCustom_DataFolder_movieFolder_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_movieFolder_Delete",
		"Custom Object (%08X)", in_object);

	JSCustom_DataFolder_Delete(SLIM_T("movie"), in_user_data, in_object);
}

static slim_int
JSCustom_DataFolder_movieFolder_selectFile(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_movieFolder_selectFile",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	return JSCustom_DataFolder_selectFile(SLIM_T("movie"), in_user_data, in_instance_id, in_object,
		in_thread, in_argc, in_argv, out_result);
}

static slim_int
JSCustom_DataFolder_movieFolder_getItems(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_movieFolder_getItems",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	return JSCustom_DataFolder_getItems(SLIM_T("movie"), in_user_data, in_instance_id, in_object,
		in_thread, in_argc, in_argv, out_result);
}

static slim_int
JSCustom_DataFolder_movieFolder_getItemInfo(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_movieFolder_getItemInfo",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	return JSCustom_DataFolder_getItemInfo(SLIM_T("movie"), in_user_data, in_instance_id, in_object,
		in_thread, in_argc, in_argv, out_result);
}
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_MUSIC_FOLDER
static void
JSCustom_DataFolder_musicFolder_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("JSCustom_DataFolder_musicFolder_Delete",
		"Custom Object (%08X)", in_object);

	JSCustom_DataFolder_Delete(SLIM_T("music"), in_user_data, in_object);
}

static slim_int
JSCustom_DataFolder_musicFolder_selectFile(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_musicFolder_selectFile",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	return JSCustom_DataFolder_selectFile(SLIM_T("music"), in_user_data, in_instance_id, in_object,
		in_thread, in_argc, in_argv, out_result);
}

static slim_int
JSCustom_DataFolder_musicFolder_getItems(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_musicFolder_getItems",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	return JSCustom_DataFolder_getItems(SLIM_T("music"), in_user_data, in_instance_id, in_object,
		in_thread, in_argc, in_argv, out_result);
}

static slim_int
JSCustom_DataFolder_musicFolder_getItemInfo(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("JSCustom_DataFolder_musicFolder_getItemInfo",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	return JSCustom_DataFolder_getItemInfo(SLIM_T("music"), in_user_data, in_instance_id, in_object,
		in_thread, in_argc, in_argv, out_result);
}
#endif

slim_bool
JSCustom_DataFolder_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	slim_int result;
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_JSCUSTOM_DATA_FOLDER_METHODS];

	result = SLIM_E_OK;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_JSCUSTOM_DATA_FOLDER_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("selectFile");
	method_list[0].fArgs = 0;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_STRING;

	method_list[1].fName = SLIM_T("getItems");
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_EVAL;
	
	method_list[2].fName = SLIM_T("getItemInfo");
	method_list[2].fArgs = 1;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_EVAL;
	
	object_info.fName = SLIM_T("DataFolder");
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = JSCustom_DataFolder_New;
	object_info.fMethods = SLIM_JSCUSTOM_DATA_FOLDER_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = 0;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_IMAGE_FOLDER
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fInvokeProc = JSCustom_DataFolder_imageFolder_selectFile;
	method_list[0].fFeature = SLIM_WIDGET_FEATURE_IMAGE_FOLDER_SELECTFILE;

	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fInvokeProc = JSCustom_DataFolder_imageFolder_getItems;
	method_list[1].fFeature = SLIM_WIDGET_FEATURE_IMAGE_FOLDER_GETITEMS;

	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fInvokeProc = JSCustom_DataFolder_imageFolder_getItemInfo;
	method_list[2].fFeature = SLIM_WIDGET_FEATURE_IMAGE_FOLDER_GETITEMINFO;

	object_info.fDeleteProc = JSCustom_DataFolder_imageFolder_Delete;
	object_info.fFeature = SLIM_WIDGET_FEATURE_IMAGE_FOLDER;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_T("widget.system.imageFolder"), &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_Register", "Failed");
		return slim_false;
	}
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_DataFolder_Register", "widget.system.imageFolder is registered");
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_MOVIE_FOLDER
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fInvokeProc = JSCustom_DataFolder_movieFolder_selectFile;
	method_list[0].fFeature = SLIM_WIDGET_FEATURE_MOVIE_FOLDER_SELECTFILE;

	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fInvokeProc = JSCustom_DataFolder_movieFolder_getItems;
	method_list[1].fFeature = SLIM_WIDGET_FEATURE_MOVIE_FOLDER_GETITEMS;

	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fInvokeProc = JSCustom_DataFolder_movieFolder_getItemInfo;
	method_list[2].fFeature = SLIM_WIDGET_FEATURE_MOVIE_FOLDER_GETITEMINFO;

	object_info.fDeleteProc = JSCustom_DataFolder_movieFolder_Delete;
	object_info.fFeature = SLIM_WIDGET_FEATURE_MOVIE_FOLDER;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_T("widget.system.movieFolder"), &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_Register", "Failed");
		return slim_false;
	}
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_DataFolder_Register", "widget.system.movieFolder is registered");
#endif

#ifdef SLIM_CONFIG_USE_JS_CUSTOM_MUSIC_FOLDER
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fInvokeProc = JSCustom_DataFolder_musicFolder_selectFile;
	method_list[0].fFeature = SLIM_WIDGET_FEATURE_MUSIC_FOLDER_SELECTFILE;

	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fInvokeProc = JSCustom_DataFolder_musicFolder_getItems;
	method_list[1].fFeature = SLIM_WIDGET_FEATURE_MUSIC_FOLDER_GETITEMS;

	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fInvokeProc = JSCustom_DataFolder_musicFolder_getItemInfo;
	method_list[2].fFeature = SLIM_WIDGET_FEATURE_MUSIC_FOLDER_GETITEMINFO;

	object_info.fDeleteProc = JSCustom_DataFolder_musicFolder_Delete;
	object_info.fFeature = SLIM_WIDGET_FEATURE_MUSIC_FOLDER;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_T("widget.system.musicFolder"), &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("JSCustom_DataFolder_Register", "Failed");
		return slim_false;
	}
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("JSCustom_DataFolder_Register", "widget.system.musicFolder is registered");
#endif

	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM_DATA_FOLDER */
