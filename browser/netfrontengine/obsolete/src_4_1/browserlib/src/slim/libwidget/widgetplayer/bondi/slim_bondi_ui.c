/*
	jscustom_bondi_ui.c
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

#ifdef SLIM_CONFIG_USE_BONDI_UI

#define SLIM_BONDI_UI_MANAGER SLIM_T("bondi.ui")
#define SLIM_BONDI_UI_MENU SLIM_T("bondi.ui.menu")

#define SLIM_BONDI_UI_METHODS 10
#define SLIM_BONDI_UI_ATTRIBUTES 6

#define SLIM_BONDI_MENU_METHODS 5
#define SLIM_BONDI_MENU_ATTRIBUTES 2

#define SLIM_BONDI_UI_CONSATTRIBUTES 9
SLIM_PRIVATE SLIM_ROM TJSCustomConstAttributeInfo cSlimConstAttributeInfo_BondiUi[] = {
	{SLIM_T("LEFT_SOFT_KEY"), 13, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_UI_LEFTSOFTKEY},
	{SLIM_T("RIGHT_SOFT_KEY"), 14, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_UI_RIGHTSOFTKEY},
	{SLIM_T("NAVIGATION_CURSOR"), 17, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_UI_NAVIGATIONCURSOR},
	{SLIM_T("NAVIGATION_TABBED"), 17, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_UI_NAVIGATIONTABBED},
	{SLIM_T("INFINITE_DURATION"), 17, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_UI_INFINITE_DURATION},
	{SLIM_T("ORIENTATION_0"), 13, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_UI_ORIENTATION_0},
	{SLIM_T("ORIENTATION_90"), 14, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_UI_ORIENTATION_90},
	{SLIM_T("ORIENTATION_180"), 15, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_UI_ORIENTATION_180},
	{SLIM_T("ORIENTATION_270"), 15, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_UI_ORIENTATION_270}
};

/* bondi.ui::menu */

struct TBondiMenu_ {
	slim_opaque fSelectCallback;
	TBondiMenuItem fItem;
};
typedef struct TBondiMenu_ TBondiMenu;

struct iTBondiMenuObject_ {
	slim_int fId;
	TJSCustomString fText;
	slim_opaque fJSObject;
	slim_opaque fAppHandle;
	slim_opaque fInstanceId;
	slim_opaque fMenuItems;
	slim_opaque fSelectCallback;
	slim_pix fSelectCallbackPix;
	TBrowserPane *fPane;
	TJSCustomManager *fCustomManager;
};
typedef struct iTBondiMenuObject_ iTBondiMenuObject;
typedef struct iTBondiMenuObject_ **TBondiMenuObject;

#define TBondiMenuObject_Lock(self)		((iTBondiMenuObject *)slim_handle_lock((slim_handle)(self)))
#define TBondiMenuObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TBondiMenuObject_Locate(self)		((iTBondiMenuObject *)slim_handle_locate((slim_handle)(self)))
#define TBondiMenuObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiMenuObject_Id(self) (slim_handle_peek_int((slim_handle)(self), SLIM_OFFSETOF(iTBondiMenuObject, fId)))
#define TBondiMenuObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiMenuObject, fJSObject)))
#define TBondiMenuObject_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiMenuObject, fAppHandle)))
#define TBondiMenuObject_MenuItems(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiMenuObject, fMenuItems)))
#define TBondiMenuObject_SelectCallback(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiMenuObject, fSelectCallback)))
#define TBondiMenuObject_BrowserPane(self) ((TBrowserPane *)slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiMenuObject, fPane)))

slim_int
TBrowser_WidgetMenuItemNotifySelect(TBrowser *self, TBrowserWindow *in_window, slim_opaque in_menu_obj)
{
	TBondiMenuObject menu_obj;
	TBrowserPane *pane;
	slim_opaque fobj;
	slim_int ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("TBrowser_WindowBondiMenuOnSelect",
		"TBrowserWindow (%08X), Menu Object (%08X)", in_window, in_menu_obj);

	menu_obj = (TBondiMenuObject)in_menu_obj;
	pane = TBondiMenuObject_BrowserPane(menu_obj);
	fobj = TBondiMenuObject_SelectCallback(menu_obj);

	ret = TBrowserPane_InvokeCallback(pane, fobj, slim_nil, 0);

	return ret;
}

static slim_int
Bondi_Menu_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_handle obj;
	iTBondiMenuObject *iobj;
	TBrowserPane *pane;
	slim_opaque app_handle, array_obj;
	TJSCustomValue value;
	TBondiMenu *menu;
	slim_char *text, *conv_text;
	slim_pix pix;
	slim_int ret, conv_len;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Menu_New",
		"InstanceID (%08X), Object (%08X)", in_instance_id, in_custom_data);

	pix = slim_pix_nil;

	obj = slim_handle_alloc(sizeof(iTBondiMenuObject));
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	array_obj = JSCustom_ArrayObject_New(in_thread);
	if (array_obj == slim_nil) {
		slim_handle_free(obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_New", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, array_obj);
	ret = JSCustom_JSObject_PutCS_CustomValue(in_js_object, in_thread, SLIM_T("menuItems"), &value, slim_true);
	TJSCustomValue_Finalize(&value);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_New", "Insufficient memory");
		goto error;
	}

	pane = JSCustom_GetBrowserPane(in_thread);
	menu = (TBondiMenu *)in_custom_data;
	app_handle = slim_nil;

	if (menu->fSelectCallback != slim_nil) {
		pix = JSCustom_AddMarkObject(in_thread, menu->fSelectCallback);
		if (pix == slim_pix_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_New", "Insufficient memory");
			ret = SLIM_E_NOMEM;
			goto error;
		}
	}

	menu->fItem.fMenuObj = (slim_opaque)obj;
	text = menu->fItem.fText;

	if (text != slim_nil) {
		conv_text = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread,
								text, slim_strlen(text), &conv_len);
		if (conv_text == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_New", "Insufficient memory");
			ret = SLIM_E_NOMEM;
			goto error;
		}
	} else {
		conv_text = slim_nil;
	}

	menu->fItem.fText = conv_text;
	ret = slimBondiMenuItemNewPeer(in_user_data, in_instance_id, TBrowserPane_BrowserWindow(pane), 
									(TBondiMenuItem *)&menu->fItem, &app_handle);
	if (conv_text != slim_nil) {
		slim_memory_free(conv_text);
	}
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_New", "failed");
		goto error;
	}

	iobj = TBondiMenuObject_Lock(obj);
	iobj->fId = menu->fItem.fId;
	iobj->fJSObject = in_js_object;
	iobj->fAppHandle = app_handle;
	iobj->fInstanceId = in_instance_id;
	iobj->fPane = pane;
	iobj->fSelectCallback = menu->fSelectCallback;
	iobj->fSelectCallbackPix = pix;
	iobj->fMenuItems = array_obj;
	iobj->fCustomManager = JSCustom_GetCustomManager(in_thread);
	TJSCustomString_Initialize(&iobj->fText);
	ret = TJSCustomString_SetString(&iobj->fText, text);
	TBondiMenuObject_Unlock(obj);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_New", "Insufficient memory");
		ret = SLIM_E_NOMEM;
		goto error;
	}

	JSCustom_JSObjectGCUnlock(in_thread, array_obj);

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;

error:
	if (pix != slim_pix_nil) {
		JSCustom_RemoveMarkObject(in_thread, pix);
	}
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);
	slim_handle_free(obj);

	return ret;
}

static void
Bondi_Menu_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiMenuObject menu_obj;
	iTBondiMenuObject *imenu_obj;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Menu_Delete", "Custom Object (%08X)", in_object);

	menu_obj = (TBondiMenuObject)in_object;

	imenu_obj = TBondiMenuObject_Locate(menu_obj);

	TJSCustomString_Finalize(&imenu_obj->fText);

	if (imenu_obj->fSelectCallbackPix != slim_pix_nil) {
		JSCUSTOM_ASSERT(imenu_obj->fSelectCallback != slim_nil);
		TJSCustomManager_RemoveMarkItem(imenu_obj->fCustomManager, imenu_obj->fSelectCallbackPix);
	}

	app_handle = TBondiMenuObject_AppHandle(in_object);
	
	slimBondiMenuItemDeletePeer(in_user_data, app_handle);

	TBondiMenuObject_Unlocate(menu_obj);

	slim_handle_free((slim_handle)menu_obj);
}

static slim_int
Bondi_Menu_setOnSelect(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiMenuObject menu_obj;
	iTBondiMenuObject *imenu_obj;
	slim_int type;
	slim_opaque error_obj, fobj;
	slim_pix pix;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Menu_setOnSelect", "Custom Object (%08X)", in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	menu_obj = (TBondiMenuObject)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_setOnSelect", "in_argv[0] must be OBJECT");
		goto arg_error;
	}

	fobj = TJSCustomValue_Object(&in_argv[0]);
	if (!JSCustom_IsFunctionObject(in_thread, fobj)) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_setOnSelect", "in_argv[0] must be function object");
		goto arg_error;
	}

	pix = slim_pix_nil;
	if (fobj != slim_nil) {
		pix = JSCustom_AddMarkObject(in_thread, fobj);
		if (pix == slim_pix_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_setOnSelect", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
	}

	imenu_obj = TBondiMenuObject_Locate(menu_obj);
	if (imenu_obj->fSelectCallbackPix != slim_pix_nil) {
		JSCUSTOM_ASSERT(imenu_obj->fSelectCallback != slim_nil);
		JSCustom_RemoveMarkObject(in_thread, imenu_obj->fSelectCallbackPix);
	}
	imenu_obj->fSelectCallbackPix = pix;
	imenu_obj->fSelectCallback = fobj;
	TBondiMenuObject_Unlocate(menu_obj);

	return SLIM_E_OK;
arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
								JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_setOnSelect", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Menu_FindMenuItemById(slim_opaque in_array_object, slim_opaque in_thread, TJSCustomValue *in_value,
				slim_opaque in_arg, slim_opaque *out_user_data)
{
	slim_opaque js_obj;
	TBondiMenuObject menu_obj;
	slim_int id;

	JSCUSTOM_ASSERT(TJSCustomValue_Type(in_value) == SLIM_JSCUSTOMVALUE_TYPE_OBJECT);
	if (TJSCustomValue_Type(in_value) != SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		return SLIM_E_GENERIC;
	}

	js_obj = TJSCustomValue_Object(in_value);
	menu_obj = (TBondiMenuObject)TJSCustomObject_CustomObject(in_thread, js_obj);
	JSCUSTOM_ASSERT(menu_obj != slim_nil);

	id = TBondiMenuObject_Id(menu_obj);
	if (id == (slim_int)in_arg) {
		*out_user_data = js_obj;
		return SLIM_E_OK;
	}

	return SLIM_E_NOTFOUND;
}

static slim_int
Bondi_Menu_getMenuItemById(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiMenuObject menu_obj;
	slim_opaque array_obj;
	slim_int type, id, result;
	TJSCustomFoundInfo found_info;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Menu_getMenuItemById",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	menu_obj = (TBondiMenuObject)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		TJSCustomValue_SetUndefined(out_result);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_getMenuItemById", "in_argv[0] must be INTEGER");
		return SLIM_E_OK;
	}

	id = TJSCustomValue_Integer(&in_argv[0]);
	array_obj = TBondiMenuObject_MenuItems(menu_obj);

	result = JSCustom_ArrayObject_Find(array_obj, in_thread, SLIM_JSCUSTOMVALUE_TYPE_OBJECT,
							Bondi_Menu_FindMenuItemById, (slim_opaque)id, &found_info);
	if (result == SLIM_E_NOTFOUND) {
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_getMenuItemById", "failed");
		return result;
	}

	TJSCustomValue_SetObject(out_result, found_info.fUserData);

	return SLIM_E_OK;
}

static slim_int
Bondi_Menu_addMenuItem(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiMenuObject menu_obj;
	slim_int type, ret, id, loop;
	slim_word index;
	slim_char *text;
	TJSCustomFoundInfo found_info;
	TBondiMenu menu;
	slim_opaque js_obj, func_obj, child_obj, menu_items;
	slim_opaque app_handle, child_app_handle, error_obj;
	TJSCustomValue value;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Menu_addMenuItem",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	SLIM_ASSERT(in_argc == 3);

	menu_obj = (TBondiMenuObject)in_object;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		id = TJSCustomValue_Integer(&in_argv[0]);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_addMenuItem", "in_argv[0] must be INTEGER");
		goto arg_error;
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		text = TJSCustomValue_String(&in_argv[1]);
	} else if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL ||
			   type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED ||
			   type == SLIM_JSCUSTOMVALUE_TYPE_DEFAULT) {
		text = slim_nil;
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_addMenuItem", "in_argv[1] must be STRING");
		goto arg_error;
	}

	type = TJSCustomValue_Type(&in_argv[2]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		func_obj = TJSCustomValue_Object(&in_argv[2]);
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_addMenuItem", "in_argv[2] must be OBJECT");
		goto arg_error;
	}

	menu_items = TBondiMenuObject_MenuItems(menu_obj);

	/* check id */
	if (id != 0) {
		ret = JSCustom_ArrayObject_Find(menu_items, in_thread, SLIM_JSCUSTOMVALUE_TYPE_OBJECT,
								Bondi_Menu_FindMenuItemById, (slim_opaque)id, &found_info);
		if (ret == SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_addMenuItem", "id overlapped");
			goto arg_error;
		}
		if (ret != SLIM_E_NOTFOUND) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_addMenuItem", "failed");
			return ret;
		}
	} else {
		loop = 0;
		do {
			/* for prevent infinite loop. */
			if (loop >= 10) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_addMenuItem", "id overlapped");
				goto arg_error;
			}
			/* Automatic operations ID are SLIM_INT_MAX / 2 - SLIM_INT_MAX. */
			id = slim_random(SLIM_INT_MAX / 2) + SLIM_INT_MAX / 2;
			ret = JSCustom_ArrayObject_Find(menu_items, in_thread, SLIM_JSCUSTOMVALUE_TYPE_OBJECT,
									Bondi_Menu_FindMenuItemById, (slim_opaque)id, &found_info);
			loop++;
			SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Menu_addMenuItem", "id = %d\tloop = %d", id, loop);
		} while (ret == SLIM_E_OK);
		JSCUSTOM_ASSERT(ret == SLIM_E_NOTFOUND);
		if (ret != SLIM_E_NOTFOUND) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_addMenuItem", "failed");
			return ret;
		}
	}

	menu.fItem.fId = id;
	menu.fItem.fType = SLIM_BONDI_MENU_TYPE_NORMAL;
	menu.fItem.fText = text;
	menu.fSelectCallback = func_obj;

	js_obj = JSCustomObject_New(in_thread, SLIM_BONDI_UI_MENU, (slim_opaque)&menu);
	if (js_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_addMenuItem", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	child_obj = TJSCustomObject_CustomObject(in_thread, js_obj);

	app_handle = TBondiMenuObject_AppHandle(in_object);
	child_app_handle = TBondiMenuObject_AppHandle(child_obj);

	ret =  slimBondiMenuItemAddMenuItemPeer(in_user_data, in_instance_id, app_handle, child_app_handle);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, js_obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_addMenuItem",
			"slimBondiMenuItemAddMenuItemPeer()" "failed");
		return ret;
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, js_obj);
	ret = JSCustom_ArrayObject_Append(menu_items, in_thread, &value, &index);
	TJSCustomValue_Finalize(&value);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, js_obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_addMenuItem", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	JSCustom_JSObjectGCUnlock(in_thread, js_obj);

	TJSCustomValue_SetObject(out_result, js_obj);
	
	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
								JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_addMenuItem", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Menu_removeMenuItem(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, id, result;
	slim_opaque error_obj;
	TBondiMenuObject menu_obj;
	slim_opaque app_handle, child_app_handle, menu_items;
	TJSCustomFoundInfo found_info;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Menu_removeMenuItem",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 1);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_removeMenuItem", "in_argv[0] must be INTEGER");
		goto arg_error;
	}

	id = TJSCustomValue_Integer(&in_argv[0]);

	menu_items = TBondiMenuObject_MenuItems(in_object);
	app_handle = TBondiMenuObject_AppHandle(in_object);

	result = JSCustom_ArrayObject_Find(menu_items, in_thread, SLIM_JSCUSTOMVALUE_TYPE_OBJECT,
								Bondi_Menu_FindMenuItemById, (slim_opaque)id, &found_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_removeMenuItem", "Not found menu item");
		goto arg_error;
	}

	menu_obj = (TBondiMenuObject)TJSCustomObject_CustomObject(in_thread, found_info.fUserData);
	child_app_handle = TBondiMenuObject_AppHandle(menu_obj);

	TJSCustomValue_SetUndefined(out_result);

	slimBondiMenuItemRemoveMenuItemPeer(in_user_data, in_instance_id, app_handle, child_app_handle);

	result = JSCustom_ArrayObject_RemoveIndex(menu_items, in_thread, found_info.fIndex);

	return result;
arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
								JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_removeMenuItem", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Menu_removeAllMenuItems(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_opaque app_handle, menu_items;
	slim_int result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Menu_removeAllMenuItems",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	app_handle = TBondiMenuObject_AppHandle(in_object);
	slimBondiMenuItemRemoveAllMenuItemPeer(in_user_data, in_instance_id, app_handle);

	menu_items = TBondiMenuObject_MenuItems(in_object);
	result = JSCustom_ArrayObject_RemoveAll(menu_items, in_thread);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_removeAllMenuItems", "failed");
	}
	
	return result;
}

static slim_int
Bondi_Menu_id_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	TBondiMenuObject menu_obj;
	slim_int id;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Menu_id_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	menu_obj = (TBondiMenuObject)in_object;
	id = TBondiMenuObject_Id(menu_obj);

	TJSCustomValue_SetInteger(out_value, id);

	return SLIM_E_OK;
}

static slim_int
Bondi_Menu_text_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	TBondiMenuObject menu_obj;
	iTBondiMenuObject *imenu_obj;
	slim_char *text;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Menu_text_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	menu_obj = (TBondiMenuObject)in_object;
	imenu_obj = TBondiMenuObject_Locate(menu_obj);
	text = TJSCustomString_String(&imenu_obj->fText);
	TBondiMenuObject_Unlocate(menu_obj);

	TJSCustomValue_SetConstString(out_value, text);

	return SLIM_E_OK;
}

static slim_int
Bondi_Menu_text_Setter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *in_value)
{
	TBondiMenuObject menu_obj;
	iTBondiMenuObject *imenu_obj;
	slim_char *text, *conv_text;
	slim_int type, ret, conv_len;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Menu_text_Setter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(in_value);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Menu_text_Setter",
			"in_value must be STRING");
		return SLIM_E_OK;
	}

	text = TJSCustomValue_String(in_value);

	if (text != slim_nil) {
		conv_text = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, in_thread,
								text, slim_strlen(text), &conv_len);
		if (conv_text == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_text_Setter", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
	} else {
		conv_text = slim_nil;
		conv_len = 0;
	}

	menu_obj = (TBondiMenuObject)in_object;
	app_handle = TBondiMenuObject_AppHandle(menu_obj);

	ret = slimBondiMenuItemSetTextPeer(in_user_data, in_instance_id, app_handle, conv_text, conv_len);
	if (conv_text != slim_nil) {
		slim_memory_free(conv_text);
	}
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_text_Setter", "failed");
		return ret;
	}

	imenu_obj = TBondiMenuObject_Lock(menu_obj);
	TJSCustomString_Finalize(&imenu_obj->fText);
	TJSCustomString_Initialize(&imenu_obj->fText);
	ret = TJSCustomString_SetString(&imenu_obj->fText, text);
	TBondiMenuObject_Unlock(menu_obj);

	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_text_Setter", "Insufficient memory");
	}

	return ret;
}

static slim_bool
Bondi_Menu_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_MENU_METHODS];
	TJSCustomAttributeInfo attr_list[SLIM_BONDI_MENU_ATTRIBUTES];
	slim_int result;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_MENU_METHODS);
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_BONDI_MENU_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("setOnSelect");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[0].fInvokeProc = Bondi_Menu_setOnSelect;

	method_list[1].fName = SLIM_T("getMenuItemById");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fInvokeProc = Bondi_Menu_getMenuItemById;

	method_list[2].fName = SLIM_T("appendMenuItem");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 3;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[2].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	method_list[2].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fInvokeProc = Bondi_Menu_addMenuItem;

	method_list[3].fName = SLIM_T("removeMenuItem");
	method_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[3].fArgs = 1;
	method_list[3].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[3].fInvokeProc = Bondi_Menu_removeMenuItem;

	method_list[4].fName = SLIM_T("removeAllMenuItems");
	method_list[4].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[4].fArgs = 0;
	method_list[4].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[4].fInvokeProc = Bondi_Menu_removeAllMenuItems;

	attr_list[0].fName = SLIM_T("id");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[0].fGetterProc = Bondi_Menu_id_Getter;
	attr_list[0].fSetterProc = slim_nil;

	attr_list[1].fName = SLIM_T("text");
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_STRING;
	attr_list[1].fGetterProc = Bondi_Menu_text_Getter;
	attr_list[1].fSetterProc = Bondi_Menu_text_Setter;

	object_info.fName = SLIM_T("Menu");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Bondi_Menu_New;
	object_info.fDeleteProc = Bondi_Menu_Delete;
	object_info.fMethods = SLIM_BONDI_MENU_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_MENU_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_UI_MENU, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Menu_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_Menu_Register", "menu is registered");
	return slim_true;
}

/* bondi.ui */

struct iTBondiUiManager_ {
	slim_pix fLeftPix;
	slim_pix fRightPix;
	slim_opaque fLeftKey;
	slim_opaque fRightKey;
	TBrowserPane *fPane;
	slim_opaque fAppHandle;
	slim_pix fOnActivatePix;
	slim_pix fOnDeactivatePix;
	slim_pix fKeyPressPix;
	slim_opaque fUserData;
	slim_opaque fInstanceId;
	TJSCustomManager *fJSCustomManager;
};
typedef struct iTBondiUiManager_ iTBondiUiManager;
typedef struct iTBondiUiManager_ **TBondiUiManager;

#define TBondiUiManager_Lock(self)		((iTBondiUiManager *)slim_handle_lock((slim_handle)(self)))
#define TBondiUiManager_Unlock(self)	(slim_handle_unlock((slim_handle)(self)))
#define TBondiUiManager_Locate(self)	((iTBondiUiManager *)slim_handle_locate((slim_handle)(self)))
#define TBondiUiManager_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiUiManager_AppHandle(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiUiManager, fAppHandle)))
#define TBondiUiManager_Pane(self) ((TBrowserPane *)slim_handle_peek_ptr((slim_handle)(self), SLIM_OFFSETOF(iTBondiUiManager, fPane)))
#define TBondiUiManager_OnActivatePix(self) ((slim_pix)slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiUiManager, fOnActivatePix)))
#define TBondiUiManager_OnDeactivatePix(self) ((slim_pix)slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiUiManager, fOnDeactivatePix)))
#define TBondiUiManager_KeyPressPix(self) ((slim_pix)slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiUiManager, fKeyPressPix)))
#define TBondiUiManager_UserData(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiUiManager, fUserData)))
#define TBondiUiManager_InstanceId(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiUiManager, fInstanceId)))

slim_int
TBrowser_WidgetNotifyActivate(TBrowser *self, TBrowserWindow *in_window, slim_bool in_activate)
{
	slim_opaque thread;
	slim_opaque manager_obj;
	TBondiUiManager manager;
	slim_pix pix;
	slim_opaque fobj;
	slim_int ret;

	thread = JSCustom_NewJSThread(TBrowserWindow_RootPane(in_window));
	if (thread == slim_nil) {
		return SLIM_E_INVAL;
	}
	manager_obj = JSCustom_GetObjectSS(thread, SLIM_T("bondi.ui"), 8);
	if (manager_obj == slim_nil) {
		JSCustom_DeleteJSThread(thread);
		/* Not do anything. */
		return SLIM_E_OK;
	}

	manager = (TBondiUiManager)TJSCustomObject_CustomObject(thread, manager_obj);
	JSCUSTOM_ASSERT(manager != slim_nil);

	if (in_activate) {
		pix = TBondiUiManager_OnActivatePix(manager);
	} else {
		pix = TBondiUiManager_OnDeactivatePix(manager);
	}

	if (pix == slim_pix_nil) {
		JSCustom_DeleteJSThread(thread);
#ifdef SLIM_CONFIG_DEBUG_WIDGET
		if (in_activate) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("TBrowser_UiManagerNotifyActivate", "OnActivate is nil.");
		} else {
			SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("TBrowser_UiManagerNotifyActivate", "OnDeactivate is nil.");
		}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */
		return SLIM_E_OK;
	}

	fobj = JSCustom_GetMarkObject(thread, pix);
	JSCUSTOM_ASSERT(fobj != slim_nil);

	ret = JSCustom_InvokeCallback(thread, fobj, slim_nil, 0);

	if (ret != SLIM_E_OK) {
		JSCustom_DeleteJSThread(thread);
	}

	return ret;
}

slim_int
TBrowser_WidgetNotifyKeyPress(TBrowser *self, TBrowserWindow *in_window, slim_int in_keycode)
{
	slim_opaque thread, manager_obj;
	slim_opaque app_handle, user_data, instance_id;
	TBondiUiManager manager;
	slim_pix pix;
	slim_opaque fobj;
	TJSCustomValue value;
	slim_int mode, code, ret;

	thread = JSCustom_NewJSThread(TBrowserWindow_RootPane(in_window));
	if (thread == slim_nil) {
		return SLIM_E_INVAL;
	}
	manager_obj = JSCustom_GetObjectSS(thread, SLIM_T("bondi.ui"), 8);
	if (manager_obj == slim_nil) {
		JSCustom_DeleteJSThread(thread);
		/* Not do anything. */
		return SLIM_E_OK;
	}

	manager = (TBondiUiManager)TJSCustomObject_CustomObject(thread, manager_obj);
	JSCUSTOM_ASSERT(manager != slim_nil);

	app_handle = TBondiUiManager_AppHandle(manager);
	user_data = TBondiUiManager_UserData(manager);
	instance_id = TBondiUiManager_InstanceId(manager);

	ret = slimBondiUiManagerGetNavigationModePeer(user_data, instance_id, app_handle, &mode);
	if (ret != SLIM_E_OK) {
		JSCustom_DeleteJSThread(thread);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerGetNavigationModePeer", "Failed");
		return ret;
	}

	if (mode != SLIM_BONDI_UI_NAVIGATIONTABBED) {
		JSCustom_DeleteJSThread(thread);
		/* Not do anything. */
		return SLIM_E_OK;
	}

	pix = TBondiUiManager_KeyPressPix(manager);
	if (pix == slim_pix_nil) {
		JSCustom_DeleteJSThread(thread);
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("TBrowser_UiManagerNotifyKeyPress", "onKeyPress is nil.");
		return SLIM_E_OK;
	}

	fobj = JSCustom_GetMarkObject(thread, pix);
	JSCUSTOM_ASSERT(fobj != slim_nil);

	code = in_keycode & ~SLIM_VKBASE;

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetInteger(&value, code);
	ret = JSCustom_InvokeCallback(thread, fobj, &value, 1);
	TJSCustomValue_Finalize(&value);

	if (ret != SLIM_E_OK) {
		JSCustom_DeleteJSThread(thread);
	}

	return ret;
}

static slim_int
Bondi_Ui_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	TBondiUiManager manager;
	iTBondiUiManager *imanager;
	TBrowserPane *pane;
	slim_opaque app_handle;
	slim_int i, result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	for (i = 0; i < SLIM_BONDI_UI_CONSATTRIBUTES; i++) {
		result = JSCustom_SetConstAttribute(in_js_object, in_thread, (TJSCustomConstAttributeInfo *)&cSlimConstAttributeInfo_BondiUi[i]);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_New", "Failed");
			return result;
		}
	}

	manager = (TBondiUiManager)slim_handle_alloc(sizeof(iTBondiUiManager));
	if (manager == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_New", "Failed");
		return SLIM_E_OK;
	}

	pane = JSCustom_GetBrowserPane(in_thread);

	result = slimBondiUiManagerNewPeer(in_user_data, in_instance_id, TBrowserPane_BrowserWindow(pane), &app_handle);
	if (result != SLIM_E_OK) {
		slim_handle_free((slim_handle)manager);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_New", "Failed");
		return result;
	}

	imanager = TBondiUiManager_Locate(manager);
	imanager->fLeftPix = slim_pix_nil;
	imanager->fRightPix = slim_pix_nil;
	imanager->fLeftKey = slim_nil;
	imanager->fRightKey = slim_nil;
	imanager->fPane = pane;
	imanager->fAppHandle = app_handle;
	imanager->fOnActivatePix = slim_pix_nil;
	imanager->fOnDeactivatePix = slim_pix_nil;
	imanager->fKeyPressPix = slim_pix_nil;
	imanager->fUserData = in_user_data;
	imanager->fInstanceId = in_instance_id;
	imanager->fJSCustomManager = WidgetJS_CustomManager((TJSThread)in_thread);
	TBondiUiManager_Unlocate(manager);

	*out_object = (slim_opaque)manager;

	return SLIM_E_OK;
}

static void
Bondi_Ui_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	TBondiUiManager manager;
	iTBondiUiManager *imanager;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Ui_Delete", "Custom Object (%08X)", in_object);

	manager = (TBondiUiManager)in_object;

	imanager = TBondiUiManager_Locate(manager);
	if (imanager->fLeftPix != slim_pix_nil) {
		JSCUSTOM_ASSERT(imanager->fLeftKey != slim_nil);
		TJSCustomManager_RemoveMarkItem(imanager->fJSCustomManager, imanager->fLeftPix);
	}
	if (imanager->fRightPix != slim_pix_nil) {
		JSCUSTOM_ASSERT(imanager->fRightKey != slim_nil);
		TJSCustomManager_RemoveMarkItem(imanager->fJSCustomManager, imanager->fRightPix);
	}
	app_handle = imanager->fAppHandle;
	TBondiUiManager_Unlocate(manager);

	slimBondiUiManagerDeletePeer(in_user_data, app_handle);
	slim_handle_free((slim_handle)in_object);
}

/* Method */
static slim_int
Bondi_Ui_getSoftKey(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiUiManager manager;
	iTBondiUiManager *imanager;
	TBondiMenu menu;
	slim_opaque obj;
	slim_int type, id;
	slim_pix pix;

	SLIM_ASSERT(in_argc == 1);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_getSoftKey",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_getSoftKey", "in_argv[0] must be INTEGER");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	id = TJSCustomValue_Integer(&in_argv[0]);
	if (id != SLIM_BONDI_UI_LEFTSOFTKEY &&
		id != SLIM_BONDI_UI_RIGHTSOFTKEY) {
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	manager = (TBondiUiManager)in_object;

	imanager = TBondiUiManager_Locate(manager);
	if (id == SLIM_BONDI_UI_LEFTSOFTKEY) {
		obj = imanager->fLeftKey;
	} else {
		obj = imanager->fRightKey;
	}
	TBondiUiManager_Unlocate(manager);

	if (obj != slim_nil) {
		TJSCustomValue_SetObject(out_result, obj);
		return SLIM_E_OK;
	}

	if (id == SLIM_BONDI_UI_LEFTSOFTKEY) {
		menu.fItem.fType = SLIM_BONDI_MENU_TYPE_LEFT;
	} else {
		menu.fItem.fType = SLIM_BONDI_MENU_TYPE_RIGHT;
	}
	menu.fItem.fId = 0;
	menu.fItem.fText = slim_nil;
	menu.fSelectCallback = slim_nil;

	obj = JSCustomObject_New(in_thread, SLIM_BONDI_UI_MENU, (slim_opaque)&menu);
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_getSoftKey", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	pix = JSCustom_AddMarkObject(in_thread, obj);
	if (pix == slim_pix_nil) {
		JSCustom_JSObjectGCUnlock(in_thread, obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_getSoftKey", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	imanager = TBondiUiManager_Locate(manager);
	if (id == SLIM_BONDI_UI_LEFTSOFTKEY) {
		imanager->fLeftKey = obj;
		imanager->fLeftPix = pix;
	} else {
		imanager->fRightKey = obj;
		imanager->fRightPix = pix;
	}
	TBondiUiManager_Unlocate(manager);

	TJSCustomValue_SetObject(out_result, obj);
	JSCustom_JSObjectGCUnlock(in_thread, obj);
	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_setOnDeactivate(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiUiManager manager;
	iTBondiUiManager *imanager;
	slim_int type;
	slim_opaque fobj, error_obj;
	slim_pix pix;

	SLIM_ASSERT(in_argc == 1);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_getSoftKey",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	/* todo:
	 * NOT_SUPPORTED_ERROR if called from a web-page rather than a widget
	 */

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnDeactivate", "in_argv[0] must be OBJECT");
		goto arg_error;
	}

	fobj = TJSCustomValue_Object(&in_argv[0]);
	if (!JSCustom_IsFunctionObject(in_thread, fobj)) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnDeactivate", "in_argv[0] must be function object");
		goto arg_error;
	}

	manager = (TBondiUiManager)in_object;
	pix = JSCustom_AddMarkObject(in_thread, fobj);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnDeactivate", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	imanager = TBondiUiManager_Locate(manager);
	if (imanager->fOnDeactivatePix != slim_nil) {
		JSCustom_RemoveMarkObject(in_thread, imanager->fOnDeactivatePix);
	}
	imanager->fOnDeactivatePix = pix;
	TBondiUiManager_Unlocate(manager);

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
								JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnDeactivate", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_setOnActivate(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiUiManager manager;
	iTBondiUiManager *imanager;
	slim_int type;
	slim_opaque fobj, error_obj;
	slim_pix pix;

	SLIM_ASSERT(in_argc == 1);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_getSoftKey",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	/* todo:
	 * NOT_SUPPORTED_ERROR if called from a web-page rather than a widget
	 */

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnActivate", "in_argv[0] must be OBJECT");
		goto arg_error;
	}

	fobj = TJSCustomValue_Object(&in_argv[0]);
	if (!JSCustom_IsFunctionObject(in_thread, fobj)) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnActivate", "in_argv[0] must be function object");
		goto arg_error;
	}

	manager = (TBondiUiManager)in_object;
	pix = JSCustom_AddMarkObject(in_thread, fobj);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnActivate", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	imanager = TBondiUiManager_Locate(manager);
	if (imanager->fOnActivatePix != slim_nil) {
		JSCustom_RemoveMarkObject(in_thread, imanager->fOnActivatePix);
	}
	imanager->fOnActivatePix = pix;
	TBondiUiManager_Unlocate(manager);

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
								JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnActivate", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_setOnKeyPress(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	TBondiUiManager manager;
	iTBondiUiManager *imanager;
	slim_int type;
	slim_opaque fobj, error_obj;
	slim_pix pix;

	SLIM_ASSERT(in_argc == 1);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_setOnKeyPress",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	/* todo:
	 * NOT_SUPPORTED_ERROR if called from a web-page rather than a widget
	 */

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnKeyPress", "in_argv[0] must be OBJECT");
		goto arg_error;
	}

	fobj = TJSCustomValue_Object(&in_argv[0]);
	if (!JSCustom_IsFunctionObject(in_thread, fobj)) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnKeyPress", "in_argv[0] must be function object");
		goto arg_error;
	}

	manager = (TBondiUiManager)in_object;
	pix = JSCustom_AddMarkObject(in_thread, fobj);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnActivate", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	imanager = TBondiUiManager_Locate(manager);
	if (imanager->fKeyPressPix != slim_nil) {
		JSCustom_RemoveMarkObject(in_thread, imanager->fKeyPressPix);
	}
	imanager->fKeyPressPix = pix;
	TBondiUiManager_Unlocate(manager);

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;

arg_error:
	error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
								JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
	if (error_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_setOnKeyPress", "Insufficient memory");
		return SLIM_E_NOMEM;
	}
	TJSCustomValue_SetException(out_result, error_obj);
	JSCustom_JSObjectGCUnlock(in_thread, error_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_beep(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, duration, frequency, ret;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_beep",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_beep", "in_argv[0] must be INTEGER");
		return SLIM_E_OK;
	}

	duration = TJSCustomValue_Integer(&in_argv[0]);

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_beep", "in_argv[1] must be INTEGER");
		return SLIM_E_OK;
	}

	frequency = TJSCustomValue_Integer(&in_argv[1]);

	/* duration and frequency parameters are ignored in this implementation.  */
	duration = frequency = 0;

	app_handle = TBondiUiManager_AppHandle(in_object);

	ret = slimBondiUiManagerBeepPeer(in_user_data, in_instance_id, app_handle, duration, frequency);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerBeepPeer", "Failed");
	}

	return ret;
}

static slim_int
Bondi_Ui_startVibrate(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, duration, intensity, ret;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_startVibrate",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_startVibrate", "in_argv[0] must be INTEGER");
		return SLIM_E_OK;
	}

	duration = TJSCustomValue_Integer(&in_argv[0]);

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_startVibrate", "in_argv[1] must be INTEGER");
		return SLIM_E_OK;
	}

	intensity = TJSCustomValue_Integer(&in_argv[1]);
	if (0 > intensity || intensity > 100 ) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_startVibrate", "in_argv[1] must be (0-100)");
		return SLIM_E_OK;
	}

	/* intensity parameter is ignored in this implementation. */
	intensity = 0;

	app_handle = TBondiUiManager_AppHandle(in_object);

	ret = slimBondiUiManagerStartVibratePeer(in_user_data, in_instance_id, app_handle, duration, intensity);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerStartVibratePeer", "Failed");
	}

	return ret;
}

static slim_int
Bondi_Ui_stopVibrate(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int ret;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_stopVibrate",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	app_handle = TBondiUiManager_AppHandle(in_object);

	ret = slimBondiUiManagerStopVibratePeer(in_user_data, in_instance_id, app_handle);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerStopVibratePeer", "Failed");
	}

	return ret;
}

static slim_int
Bondi_Ui_setOnOrientationChange(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_setOnOrientationChange",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	/* not implemented in v1.0. */

	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_lightOn(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, duration, intensity, ret;
	slim_bool fadeIn;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_lightOn",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_lightOn", "in_argv[0] must be INTEGER");
		return SLIM_E_OK;
	}

	duration = TJSCustomValue_Integer(&in_argv[0]);

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_lightOn", "in_argv[1] must be INTEGER");
		return SLIM_E_OK;
	}

	intensity = TJSCustomValue_Integer(&in_argv[1]);
	if (0 > intensity || intensity > 100 ) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_lightOn", "in_argv[1] must be (0-100)");
		return SLIM_E_OK;
	}

	type = TJSCustomValue_Type(&in_argv[2]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_lightOn", "in_argv[2] must be BOOLEAN");
		return SLIM_E_OK;
	}

	fadeIn = TJSCustomValue_Boolean(&in_argv[2]);

	/* intensity and fadeIn parameters are ignored in this implementation. */
	intensity = 0;
	fadeIn = slim_false;

	app_handle = TBondiUiManager_AppHandle(in_object);

	ret = slimBondiUiManagerLightOnPeer(in_user_data, in_instance_id, app_handle, duration, intensity, fadeIn);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerLightOnPeer", "Failed");
	}

	return ret;
}

static slim_int
Bondi_Ui_lightOff(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_int type, ret;
	slim_bool fadeOut;
	slim_opaque app_handle;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_lightOff",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	TJSCustomValue_SetUndefined(out_result);

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_lightOff", "in_argv[0] must be BOOLEAN");
		return SLIM_E_OK;
	}

	fadeOut = TJSCustomValue_Boolean(&in_argv[0]);

	/*fadeOut parameter ignored in this implementation. */
	fadeOut = slim_false;

	app_handle = TBondiUiManager_AppHandle(in_object);

	ret = slimBondiUiManagerLightOffPeer(in_user_data, in_instance_id, app_handle, fadeOut);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerLightOffPeer", "Failed");
	}

	return ret;
}

/* Attribute */

static slim_int
Bondi_Ui_isActive_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_bool active;
	slim_int ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_isActive_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerGetIsActivePeer(in_user_data, in_instance_id, app_handle, &active);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerGetIsActivePeer", "Failed");
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Ui_isActive_Getter", "isActive (%d)", active);

	TJSCustomValue_SetBoolean(out_value, active);
	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_isActive_Setter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *in_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_int type, ret;
	slim_bool active;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_isActive_Setter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(in_value);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_isActive_Setter", "in_value must be BOOLEAN");
		return SLIM_E_OK;
	}
	active = TJSCustomValue_Boolean(in_value);

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerSetIsActivePeer(in_user_data, in_instance_id, app_handle, active);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerSetIsActivePeer", "Failed");
	}

	return ret;
}

static slim_int
Bondi_Ui_navigationMode_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_int mode, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_navigationMode_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	/* todo:
	 * NOT_SUPPORTED_ERROR if called from a web-page rather than a widget
	 */

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerGetNavigationModePeer(in_user_data, in_instance_id, app_handle, &mode);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerGetNavigationModePeer", "Failed");
		return ret;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Ui_navigationMode_Getter", "navigationMode (%d)", mode);

	TJSCustomValue_SetInteger(out_value, mode);

	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_navigationMode_Setter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *in_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle, error_obj;
	slim_int type, mode, ret;;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_navigationMode_Setter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	/* todo:
	 * NOT_SUPPORTED_ERROR if called from a web-page rather than a widget
	 */

	type = TJSCustomValue_Type(in_value);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_navigationMode_Setter", "in_value must be INTEGER");
		return SLIM_E_OK;
	}

	mode = TJSCustomValue_Integer(in_value);
	if (mode != SLIM_BONDI_UI_NAVIGATIONCURSOR &&
		mode != SLIM_BONDI_UI_NAVIGATIONTABBED) {
		error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
								JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
		if (error_obj == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_navigationMode_Setter", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(in_value, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);

		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_navigationMode_Setter",
			"in_value must be SLIM_BONDI_UI_NAVIGATIONCURSOR of SLIM_BONDI_UI_NAVIGATIONTABBED");

		return SLIM_E_OK;
	}

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerSetNavigationModePeer(in_user_data, in_instance_id, app_handle, mode);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerSetIsActivePeer", "Failed");
	}

	return ret;
}

static slim_int
Bondi_Ui_isRotationSupported_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_bool supported;
	slim_int ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_isRotationSupported_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerIsRotationSupportedPeer(in_user_data, in_instance_id, app_handle, &supported);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerIsRotationSupportedPeer", "Failed");
		return ret;
	}

	TJSCustomValue_SetBoolean(out_value, supported);
	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_displayOrientation_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_int orientation, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_displayOrientation_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerGetDisplayOrientationPeer(in_user_data, in_instance_id, app_handle, &orientation);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerGetDisplayOrientationPeer", "Failed");
		return ret;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Ui_displayOrientation_Getter",
		"displayOrientation (%d)", orientation);

	TJSCustomValue_SetInteger(out_value, orientation);

	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_displayOrientation_Setter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *in_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_int type, orientation, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_displayOrientation_Setter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	type = TJSCustomValue_Type(in_value);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_displayOrientation_Setter", "in_value must be INTEGER");
		return SLIM_E_OK;
	}

	orientation = TJSCustomValue_Integer(in_value);
	if (orientation != SLIM_BONDI_UI_ORIENTATION_0 &&
		orientation != SLIM_BONDI_UI_ORIENTATION_90 &&
		orientation != SLIM_BONDI_UI_ORIENTATION_180 &&
		orientation != SLIM_BONDI_UI_ORIENTATION_270) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_displayOrientation_Setter",
						"in_value must be SLIM_BONDI_UI_ORIENTATION_0 or"
						"SLIM_BONDI_UI_ORIENTATION_90 or"
						"SLIM_BONDI_UI_ORIENTATION_180 or"
						"SLIM_BONDI_UI_ORIENTATION_270");
		return SLIM_E_OK;
	}

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerSetDisplayOrientationPeer(in_user_data, in_instance_id, app_handle, orientation);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerSetDisplayOrientationPeer", "Failed");
	}

	return ret;
}

static slim_int
Bondi_Ui_softKeysVisible_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_bool visible;
	slim_int ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_softKeysVisible_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	/* todo:
	 * NOT_SUPPORTED_ERROR if called from a web-page rather than a widget
	 */

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerGetSoftKeysVisiblePeer(in_user_data, in_instance_id, app_handle, &visible);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerGetSoftKeysVisiblePeer", "Failed");
		return ret;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Ui_softKeysVisible_Getter",
		"softKeysVisible (%d)", visible);

	TJSCustomValue_SetBoolean(out_value, visible);

	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_softKeysVisible_Setter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *in_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_bool visible;
	slim_int type, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_softKeysVisible_Setter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	/* todo:
	 * NOT_SUPPORTED_ERROR if called from a web-page rather than a widget
	 */

	type = TJSCustomValue_Type(in_value);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_softKeysVisible_Setter", "in_value must be BOOLEAN");
		return SLIM_E_OK;
	}
	visible = TJSCustomValue_Boolean(in_value);

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerSetSoftKeysVisiblePeer(in_user_data, in_instance_id, app_handle, visible);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerSetSoftKeysVisiblePeer", "Failed");
	}

	return ret;
}

static slim_int
Bondi_Ui_statusBarVisible_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_bool visible;
	slim_int ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_statusBarVisible_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	/* todo:
	 * NOT_SUPPORTED_ERROR if called from a web-page rather than a widget
	 */

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerGetStatusBarVisiblePeer(in_user_data, in_instance_id, app_handle, &visible);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerGetStatusBarVisiblePeer", "Failed");
		return ret;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Ui_statusBarVisible_Getter",
		"statusBarVisible (%d)", visible);

	TJSCustomValue_SetBoolean(out_value, visible);

	return SLIM_E_OK;
}

static slim_int
Bondi_Ui_statusBarVisible_Setter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *in_value)
{
	TBondiUiManager manager;
	slim_opaque app_handle;
	slim_bool visible;
	slim_int type, ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Ui_statusBarVisible_Setter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	/* todo:
	 * NOT_SUPPORTED_ERROR if called from a web-page rather than a widget
	 */

	type = TJSCustomValue_Type(in_value);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Ui_statusBarVisible_Setter", "in_value must be BOOLEAN");
		return SLIM_E_OK;
	}
	visible = TJSCustomValue_Boolean(in_value);

	manager = (TBondiUiManager)in_object;
	app_handle = TBondiUiManager_AppHandle(manager);

	ret = slimBondiUiManagerSetStatusBarVisiblePeer(in_user_data, in_instance_id, app_handle, visible);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("slimBondiUiManagerSetStatusBarVisiblePeer", "Failed");
	}

	return ret;
}

slim_bool
Bondi_Ui_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_UI_METHODS];
	TJSCustomAttributeInfo attr_list[SLIM_BONDI_UI_ATTRIBUTES];
	slim_int result;
	slim_bool ok;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_UI_METHODS);
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_BONDI_UI_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getSoftKey");
	method_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[0].fArgs = 1;
	method_list[0].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Bondi_Ui_getSoftKey;

	method_list[1].fName = SLIM_T("setOnDeactivate");
	method_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[1].fArgs = 1;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[1].fInvokeProc = Bondi_Ui_setOnDeactivate;

	method_list[2].fName = SLIM_T("setOnActivate");
	method_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[2].fArgs = 1;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[2].fInvokeProc = Bondi_Ui_setOnActivate;

	method_list[3].fName = SLIM_T("setOnKeyPress");
	method_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[3].fArgs = 1;
	method_list[3].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[3].fInvokeProc = Bondi_Ui_setOnKeyPress;

	method_list[4].fName = SLIM_T("beep");
	method_list[4].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[4].fArgs = 2;
	method_list[4].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[4].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[4].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[4].fInvokeProc = Bondi_Ui_beep;

	method_list[5].fName = SLIM_T("startVibrate");
	method_list[5].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[5].fArgs = 2;
	method_list[5].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[5].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[5].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[5].fInvokeProc = Bondi_Ui_startVibrate;

	method_list[6].fName = SLIM_T("stopVibrate");
	method_list[6].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[6].fArgs = 0;
	method_list[6].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[6].fInvokeProc = Bondi_Ui_stopVibrate;

	method_list[7].fName = SLIM_T("setOnOrientationChange");
	method_list[7].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[7].fArgs = 1;
	method_list[7].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[7].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[7].fInvokeProc = Bondi_Ui_setOnOrientationChange;

	method_list[8].fName = SLIM_T("lightOn");
	method_list[8].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[8].fArgs = 3;
	method_list[8].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[8].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[8].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[8].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[8].fInvokeProc = Bondi_Ui_lightOn;

	method_list[9].fName = SLIM_T("lightOff");
	method_list[9].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[9].fArgs = 1;
	method_list[9].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	method_list[9].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[9].fInvokeProc = Bondi_Ui_lightOff;

	attr_list[0].fName = SLIM_T("isActive");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[0].fGetterProc = Bondi_Ui_isActive_Getter;
	attr_list[0].fSetterProc = Bondi_Ui_isActive_Setter;

	attr_list[1].fName = SLIM_T("navigationMode");
	attr_list[1].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[1].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[1].fGetterProc = Bondi_Ui_navigationMode_Getter;
	attr_list[1].fSetterProc = Bondi_Ui_navigationMode_Setter;

	attr_list[2].fName = SLIM_T("isRotationSupported");
	attr_list[2].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[2].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[2].fGetterProc = Bondi_Ui_isRotationSupported_Getter;
	attr_list[2].fSetterProc = slim_nil;

	attr_list[3].fName = SLIM_T("displayOrientation");
	attr_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[3].fValueType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	attr_list[3].fGetterProc = Bondi_Ui_displayOrientation_Getter;
	attr_list[3].fSetterProc = Bondi_Ui_displayOrientation_Setter;

	attr_list[4].fName = SLIM_T("softKeysVisible");
	attr_list[4].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[4].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[4].fGetterProc = Bondi_Ui_softKeysVisible_Getter;
	attr_list[4].fSetterProc = Bondi_Ui_softKeysVisible_Setter;

	attr_list[5].fName = SLIM_T("statusBarVisible");
	attr_list[5].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[5].fValueType = SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN;
	attr_list[5].fGetterProc = Bondi_Ui_statusBarVisible_Getter;
	attr_list[5].fSetterProc = Bondi_Ui_statusBarVisible_Setter;

	object_info.fName = SLIM_T("Ui");
	object_info.fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Bondi_Ui_New;
	object_info.fDeleteProc = Bondi_Ui_Delete;
	object_info.fMethods = SLIM_BONDI_UI_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_UI_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_UI_MANAGER, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_Register", "Failed");
		return slim_false;
	}

	ok = Bondi_Menu_Register(in_manager, in_user_data);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Ui_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_Ui_Register", "bondi.ui is registered");
	return slim_true;
}

#endif /* SLIM_CONFIG_USE_BONDI_UI */
#endif /* SLIM_CONFIG_USE_BONDI */
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
