/*
	slim_bondi_gallery.c
	Copyright(c) 2009-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_BONDI_GALLERY
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/bondi/bondi.h>

#define SLIM_BONDI_GALLERY_METHODS 1
#define SLIM_BONDI_GALLERY_ATTRIBUTES 0

#define SLIM_BONDI_GALLERY_GALLERY_METHODS 7
#define SLIM_BONDI_GALLERY_GALLERY_ATTRIBUTES 1

#define SLIM_BONDI_GALLERY_MANAGER SLIM_T("bondi.gallery")
#define SLIM_BONDI_GALLERY_GALLERY SLIM_T("bondi.gallery.gallery")

#define SLIM_BONDI_FEATURE_GALLERY SLIM_T("http://bondi.omtp.org/api/gallery")
#define SLIM_BONDI_FEATURE_GALLERY_READ SLIM_T("http://bondi.omtp.org/api/gallery.read")
#define SLIM_BONDI_DEVICECAP_GALLERY_NUMS 1
#define SLIM_BONDI_DEVICECAP_GALLERY0 SLIM_T("io.file.read")

struct iTBondiGalleryObject_ {
	slim_int fState;
	slim_opaque fAppHandle;
	slim_opaque fJSObject;
	slim_pix fItemsPix;
	TBrowserPane *fPane;
	TBondiGalleryViewOptions *fViewOption;
	TJSCustomManager *fCustomManager;
};
typedef struct iTBondiGalleryObject_ iTBondiGalleryObject;
typedef struct iTBondiGalleryObject_ **TBondiGalleryObject;

#define TBondiGalleryObject_Lock(self)		((iTBondiGalleryObject *)slim_handle_lock((slim_handle)(self)))
#define TBondiGalleryObject_Unlock(self)		(slim_handle_unlock((slim_handle)(self)))
#define TBondiGalleryObject_Locate(self)		((iTBondiGalleryObject *)slim_handle_locate((slim_handle)(self)))
#define TBondiGalleryObject_Unlocate(self)	(slim_handle_unlocate((slim_handle)(self)))

#define TBondiGalleryObject_JSObject(self) (slim_handle_peek_opaque((slim_handle)(self), SLIM_OFFSETOF(iTBondiGalleryObject, fJSObject)))

enum {
	SLIM_BONDI_GALLERY_STATE_NONE = 0,
	SLIM_BONDI_GALLERY_STATE_OPEN,
	SLIM_BONDI_GALLERY_STATE_OPENED,
	SLIM_BONDI_GALLERY_STATE_REFRESH,
	SLIM_BONDI_GALLERY_STATE_CHANGEVIEW,
	SLIM_BONDI_GALLERY_STATES
};

enum {
	SLIM_BONDI_GALLERY_ASYNC_TYPE_OPEN = 0,
	SLIM_BONDI_GALLERY_ASYNC_TYPE_REFRESH,
	SLIM_BONDI_GALLERY_ASYNC_TYPE_CHANGEVIEW,
	SLIM_BONDI_GALLERY_ASYNC_TYPES
};

#define SLIM_BONDI_GALLERY_CANCEL_TYPE_OPEN SLIM_BONDI_GALLERY_ASYNC_TYPE_OPEN
#define SLIM_BONDI_GALLERY_CANCEL_TYPE_REFRESH SLIM_BONDI_GALLERY_ASYNC_TYPE_REFRESH
#define SLIM_BONDI_GALLERY_CANCEL_TYPE_CHANGEVIEW SLIM_BONDI_GALLERY_ASYNC_TYPE_CHANGEVIEW

#define SLIM_BONDI_GALLERY_CONSATTRIBUTES 14

SLIM_PRIVATE SLIM_ROM TJSCustomConstAttributeInfo cSlimConstAttributeInfo_BondiGallery[] = {
	{SLIM_T("MEDIA_ITEM_TYPE_UNDEFINED"), 25, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_ITEM_TYPE_UNDEFINED},
	{SLIM_T("MEDIA_ITEM_TYPE_AUDIO"), 21, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_ITEM_TYPE_AUDIO},
	{SLIM_T("MEDIA_ITEM_TYPE_VIDEO"), 21, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_ITEM_TYPE_VIDEO},
	{SLIM_T("MEDIA_ITEM_TYPE_IMAGE"), 21, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_ITEM_TYPE_IMAGE},
	{SLIM_T("MEDIA_SORT_NONE"), 15, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_NONE},
	{SLIM_T("MEDIA_SORT_BY_FILENAME"), 22, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_BY_FILENAME},
	{SLIM_T("MEDIA_SORT_BY_FILEDATE"), 22, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_BY_FILEDATE},
	{SLIM_T("MEDIA_SORT_BY_TYPE"), 18, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_BY_TYPE},
	{SLIM_T("MEDIA_SORT_BY_TITLE"), 19, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_BY_TITLE},
	{SLIM_T("MEDIA_SORT_BY_AUTHOR"), 20, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_BY_AUTHOR},
	{SLIM_T("MEDIA_SORT_BY_ALBUM"), 19, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_BY_ALBUM},
	{SLIM_T("MEDIA_SORT_BY_DATE"), 18, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_BY_DATE},
	{SLIM_T("MEDIA_SORT_ASCENDING"), 20, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_ASCENDING},
	{SLIM_T("MEDIA_SORT_DESCENDING"), 21, SLIM_JSCUSTOMVALUE_TYPE_INTEGER, (slim_opaque)SLIM_BONDI_MEDIA_SORT_DESCENDING}
};

static void
TBondiGalleryViewOptions_Initialize(TBondiGalleryViewOptions *self)
{
	self->fFlag = 0;
	self->fOrder = -1;
	self->fPrimarySortOrder = -1;
	self->fSecondarySortOrder = -1;
	self->fFilterItemType = -1;
	self->fFilterFileName = slim_nil;
	self->fFilterMimeType = slim_nil;
	self->fFilterMetaTags = 0;
	self->fFilterMetaTagList = slim_nil;
	self->fFilterStartDate.day = 0;
	self->fFilterStartDate.msec = 0;
	self->fFilterEndDate.day = 0;
	self->fFilterEndDate.msec = 0;
}

static void
TBondiGalleryViewOptions_Finalize(TBondiGalleryViewOptions *self)
{
	slim_int i;

	if ((self->fFlag & SLIM_BONDI_GALLERY_VIEW_OPTION_FILENAME) &&
		self->fFilterFileName != slim_nil) {
		slim_memory_free(self->fFilterFileName);
	}
	self->fFilterFileName = slim_nil;
	if ((self->fFlag & SLIM_BONDI_GALLERY_VIEW_OPTION_MIMETYPE) &&
		self->fFilterMimeType != slim_nil) {
		slim_memory_free(self->fFilterMimeType);
	}
	self->fFilterMimeType = slim_nil;
	if ((self->fFlag & SLIM_BONDI_GALLERY_VIEW_OPTION_METATAG) &&
		self->fFilterMetaTags != 0) {
		for (i = 0; i < self->fFilterMetaTags; i++) {
			TJSCustomMapItemInfo_Finalize(&self->fFilterMetaTagList[i]);
		}
		slim_memory_free(self->fFilterMetaTagList);
	}
	self->fFilterMetaTags = 0;
}

static slim_int
TBondiGalleryObject_NotifySuccess(TBondiGalleryObject self, slim_opaque in_fobj, slim_int in_async_type)
{
	iTBondiGalleryObject *iself;
	TBrowserPane *pane;
	slim_int state, result;
	slim_bool invoke;

	iself = TBondiGalleryObject_Lock(self);

	pane = iself->fPane;
	JSCUSTOM_ASSERT(pane != slim_nil);

	invoke = slim_false;
	state = iself->fState;
	result = SLIM_E_OK;

	switch (in_async_type) {
	case SLIM_BONDI_GALLERY_ASYNC_TYPE_OPEN:
		JSCUSTOM_ASSERT(iself->fViewOption == slim_nil);
		if (state == SLIM_BONDI_GALLERY_STATE_OPEN) {
			invoke = slim_true;
		}
		break;
	case SLIM_BONDI_GALLERY_ASYNC_TYPE_REFRESH:
		JSCUSTOM_ASSERT(iself->fViewOption == slim_nil);
		if (state == SLIM_BONDI_GALLERY_STATE_REFRESH) {
			if (iself->fItemsPix != slim_pix_nil) {
				TJSCustomManager_RemoveMarkItem(iself->fCustomManager, iself->fItemsPix);
				iself->fItemsPix = slim_pix_nil;
			}
			invoke = slim_true;
		}
		break;
	case SLIM_BONDI_GALLERY_ASYNC_TYPE_CHANGEVIEW:
		if (state == SLIM_BONDI_GALLERY_STATE_CHANGEVIEW) {
			JSCUSTOM_ASSERT(iself->fViewOption != slim_nil);
			if (iself->fViewOption != slim_nil) {
				TBondiGalleryViewOptions_Finalize(iself->fViewOption);
				slim_memory_free(iself->fViewOption);
				iself->fViewOption = slim_nil;
			}
			if (iself->fItemsPix != slim_pix_nil) {
				TJSCustomManager_RemoveMarkItem(iself->fCustomManager, iself->fItemsPix);
				iself->fItemsPix = slim_pix_nil;
			}
			invoke = slim_true;
		}
		break;
	default:
		break;
	}

	JSCUSTOM_ASSERT(invoke);
	if (invoke) {
		if (in_fobj == js_obj_nil) {
			return SLIM_E_NOTFOUND;
		}
		result = TBrowserPane_InvokeCallback(pane, in_fobj, slim_nil, 0);
		if (result == SLIM_E_OK) {
			iself->fState = SLIM_BONDI_GALLERY_STATE_OPENED;
		}
	}

	TBondiGalleryObject_Unlock(self);

	return result;
}

static slim_int
TBondiGalleryObject_NotifyError(TBondiGalleryObject self, slim_opaque in_fobj, slim_int in_async_type)
{
	iTBondiGalleryObject *iself;
	TBrowserPane *pane;
	slim_char *message;
	slim_int state, result;
	slim_bool invoke;

	if (in_fobj == js_obj_nil) {
		return SLIM_E_NOTFOUND;
	}

	iself = TBondiGalleryObject_Lock(self);

	pane = iself->fPane;
	JSCUSTOM_ASSERT(pane != slim_nil);

	invoke = slim_false;
	state = iself->fState;
	result = SLIM_E_OK;
	message = slim_nil;

	switch (in_async_type) {
	case SLIM_BONDI_GALLERY_ASYNC_TYPE_OPEN:
		JSCUSTOM_ASSERT(iself->fViewOption == slim_nil);
		if (state == SLIM_BONDI_GALLERY_STATE_OPEN) {
			invoke = slim_true;
			state = SLIM_BONDI_GALLERY_STATE_NONE;
			message = SLIM_T("Cannot open the gallery.");
		}
		break;
	case SLIM_BONDI_GALLERY_ASYNC_TYPE_REFRESH:
		JSCUSTOM_ASSERT(iself->fViewOption == slim_nil);
		if (state == SLIM_BONDI_GALLERY_STATE_REFRESH) {
			invoke = slim_true;
			state = SLIM_BONDI_GALLERY_STATE_OPENED;
			message = SLIM_T("Cannot refresh the gallery.");
		}
		break;
	case SLIM_BONDI_GALLERY_ASYNC_TYPE_CHANGEVIEW:
		if (state == SLIM_BONDI_GALLERY_STATE_CHANGEVIEW) {
			invoke = slim_true;
			state = SLIM_BONDI_GALLERY_STATE_OPENED;
			message = SLIM_T("Cannot change the gallery view.");
			JSCUSTOM_ASSERT(iself->fViewOption != slim_nil);
			if (iself->fViewOption != slim_nil) {
				TBondiGalleryViewOptions_Finalize(iself->fViewOption);
				slim_memory_free(iself->fViewOption);
				iself->fViewOption = slim_nil;
			}
		}
		break;
	default:
		break;
	}

	JSCUSTOM_ASSERT(invoke);

	if (invoke) {
		result = TBrowserPane_InvokeErrorCallback(pane, in_fobj,
					SLIM_T("Error"), message, -1/* no code property */);
		if (result == SLIM_E_OK) {
			iself->fState = state;
		}
	}

	TBondiGalleryObject_Unlock(self);

	return result;
}

static slim_int
Bondi_Gallery_NotifyCallback(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_int in_notify_type,
					slim_opaque in_result_data, JSCustomNotifyAsyncResultData_DeleteProc in_proc)
{
	TBondiGalleryObject gallery;
	slim_handle func_list;
	slim_opaque *func_obj;
	slim_int type, ret;

	gallery = (TBondiGalleryObject)in_obj;
	func_list = TJSCustomAsyncInfo_FuncObjList(in_info);
	JSCUSTOM_ASSERT(func_list != slim_nil);
	type = TJSCustomAsyncInfo_AsyncMethodType(in_info);

	func_obj = (slim_opaque *)slim_handle_lock(func_list);

	if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_SUCCESS) {
		ret = TBondiGalleryObject_NotifySuccess(gallery, func_obj[0], type);
	} else if (in_notify_type == SLIM_JSCUSTOM_NOTIFY_TYPE_ERROR) {
		ret = TBondiGalleryObject_NotifyError(gallery, func_obj[1], type);
	} else {
		JSCUSTOM_ASSERT(slim_false);
		ret = SLIM_E_OK;
	}

	slim_handle_unlock(func_list);

	return ret;
}

static slim_int
TBondiGalleryObject_Cancel(TBondiGalleryObject self, slim_opaque in_thread, 
						   slim_int in_type, TJSCustomValue *out_result)
{
	iTBondiGalleryObject *iself;
	slim_int state;
	slim_bool ok;

	iself = TBondiGalleryObject_Locate(self);
	state = iself->fState;

	ok = slim_false;
	switch (in_type) {
	case SLIM_BONDI_GALLERY_CANCEL_TYPE_OPEN:
		if (state == SLIM_BONDI_GALLERY_STATE_OPEN) {
			state = SLIM_BONDI_GALLERY_STATE_NONE;
			ok = slim_true;
		}
		break;
	case SLIM_BONDI_GALLERY_CANCEL_TYPE_REFRESH:
		if (state == SLIM_BONDI_GALLERY_STATE_REFRESH) {
			state = SLIM_BONDI_GALLERY_STATE_OPENED;
			ok = slim_true;
		}
		break;
	case SLIM_BONDI_GALLERY_CANCEL_TYPE_CHANGEVIEW:
		if (state == SLIM_BONDI_GALLERY_STATE_CHANGEVIEW) {
			JSCUSTOM_ASSERT(iself->fViewOption != slim_nil);
			state = SLIM_BONDI_GALLERY_STATE_OPENED;
			if (iself->fViewOption != slim_nil) {
				TBondiGalleryViewOptions_Finalize(iself->fViewOption);
				slim_memory_free(iself->fViewOption);
				iself->fViewOption = slim_nil;
			}
			ok = slim_true;
		}
		break;
	default:
		state = SLIM_BONDI_GALLERY_STATE_NONE;
		JSCUSTOM_ASSERT(slim_false);
		break;
	}

	iself->fState = state;

	TBondiGalleryObject_Unlocate(self);

	TJSCustomValue_SetBoolean(out_result, ok);

	return SLIM_E_OK;
}

static slim_int
Bondi_Gallery_Cancel(slim_opaque in_obj, TJSCustomAsyncInfo in_info, slim_opaque in_thread,
					 TJSCustomValue *out_result)
{
	TBondiGalleryObject gallery;
	slim_int type;

	JSCUSTOM_ASSERT(in_info != slim_nil);

	gallery = (TBondiGalleryObject)in_obj;
	type = TJSCustomAsyncInfo_AsyncMethodType(in_info);

	return TBondiGalleryObject_Cancel(gallery, in_thread, type, out_result);
}

static slim_int
Bondi_Gallery_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_handle obj;
	iTBondiGalleryObject *iobj;
	TBrowserPane *pane;
	slim_opaque app_handle;
	slim_int i, result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Gallery_New",
		"InstanceID (%08X), Object (%08X)", in_instance_id, in_custom_data);

	obj = slim_nil;

	obj = slim_handle_alloc(sizeof(iTBondiGalleryObject));
	if (obj == slim_nil) {
		result = SLIM_E_NOMEM;
		goto error;
	}

	for (i = 0; i < SLIM_BONDI_GALLERY_CONSATTRIBUTES; i++) {
		result = JSCustom_SetConstAttribute(in_js_object, in_thread, (TJSCustomConstAttributeInfo *)&cSlimConstAttributeInfo_BondiGallery[i]);
		if (result != SLIM_E_OK) {
			goto error;
		}
	}

	pane = JSCustom_GetBrowserPane(in_thread);

	result = slimBondiGalleryObjectNewPeer(in_user_data, in_instance_id, TBrowserPane_BrowserWindow(pane),
						in_custom_data, &app_handle);
	if (result != SLIM_E_OK) {
		goto error;
	}

	iobj = TBondiGalleryObject_Lock(obj);
	iobj->fState = SLIM_BONDI_GALLERY_STATE_NONE;
	iobj->fAppHandle = app_handle;
	iobj->fJSObject = in_js_object;
	iobj->fPane = pane;
	iobj->fViewOption = slim_nil;
	iobj->fItemsPix = slim_pix_nil;
	iobj->fCustomManager = JSCustom_GetCustomManager(in_thread);
	TBondiGalleryObject_Unlock(obj);

	*out_object = (slim_opaque)obj;

	return SLIM_E_OK;
error:
	if (obj != slim_nil) {
		slim_handle_free(obj);
	}

#ifdef SLIM_CONFIG_DEBUG_WIDGET
	if (result == SLIM_E_NOMEM) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_New", "Insufficient memory");
	} else {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_New", "Failed");
	}
#endif /* SLIM_CONFIG_DEBUG_WIDGET */


	return result;
}

static void
Bondi_Gallery_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	iTBondiGalleryObject *igallery;
	slim_opaque app_handle;
	slim_int state;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Gallery_Delete", "Custom Object (%08X)", in_object);

	igallery = TBondiGalleryObject_Locate(in_object);
	app_handle = igallery->fAppHandle;
	state = igallery->fState;

	switch (state) {
	case SLIM_BONDI_GALLERY_STATE_NONE:
	case SLIM_BONDI_GALLERY_STATE_OPENED:
	case SLIM_BONDI_GALLERY_STATE_OPEN:
	case SLIM_BONDI_GALLERY_STATE_REFRESH:
		JSCUSTOM_ASSERT(igallery->fViewOption == slim_nil);
		break;
	case SLIM_BONDI_GALLERY_STATE_CHANGEVIEW:
		JSCUSTOM_ASSERT(igallery->fViewOption != slim_nil);
		break;
	default:
		JSCUSTOM_ASSERT(slim_false);
		break;
	}

	slimBondiGalleryObjectDeletePeer(in_user_data, app_handle);

	if (igallery->fViewOption != slim_nil) {
		TBondiGalleryViewOptions_Finalize(igallery->fViewOption);
		slim_memory_free(igallery->fViewOption);
	}
	igallery->fViewOption = slim_nil;
	if (igallery->fItemsPix != slim_pix_nil) {
		TJSCustomManager_RemoveMarkItem(igallery->fCustomManager, igallery->fItemsPix);
	}
	TBondiGalleryObject_Unlocate(in_object);

	slim_handle_free((slim_handle)in_object);
}

static slim_int
Bondi_Gallery_getNumberOfMediaItems(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiGalleryObject *igallery;
	slim_opaque app_handle, error_obj;
	slim_int state, result, number;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Gallery_getNumberOfMediaItems",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 0);

	igallery = TBondiGalleryObject_Locate(in_object);
	app_handle = igallery->fAppHandle;
	state = igallery->fState;
	JSCUSTOM_ASSERT(igallery->fViewOption == slim_nil);
	TBondiGalleryObject_Unlocate(in_object);

	if (state != SLIM_BONDI_GALLERY_STATE_OPENED) {
		error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_GALLERYERROR, 
								JS_BONDI_GALLERYERROR_NOT_OPEN_ERROR);
		if (error_obj == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	result = slimBondiGalleryObjectGetMediaItemsPeer(in_user_data, in_instance_id, app_handle, slim_nil, &number);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItems", "Failed");
		return result;
	}

	if (number < 0) {
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	TJSCustomValue_SetInteger(out_result, number);

	return SLIM_E_OK;
}

static slim_int
Bondi_Gallery_open(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_opaque app_handle, cancel_obj, error_obj, obj_list[2];
	iTBondiGalleryObject *igallery;
	TJSCustomAsyncParam param;
	slim_int state, ret, type, index;
	slim_pix pix;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Gallery_open",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 2);

	igallery = TBondiGalleryObject_Locate(in_object);
	app_handle = igallery->fAppHandle;
	state = igallery->fState;
	JSCUSTOM_ASSERT(igallery->fViewOption == slim_nil);
	TBondiGalleryObject_Unlocate(in_object);

	if (state != SLIM_BONDI_GALLERY_STATE_NONE) {
		if (state == SLIM_BONDI_GALLERY_STATE_OPENED) {
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_GALLERYERROR, 
								JS_BONDI_GALLERYERROR_OPEN_ERROR);
		} else {
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
								JS_BONDI_DEVICEAPIERROR_PENDING_OPERATION_ERROR);
		}
		if (error_obj == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	obj_list[0] = js_obj_nil;
	obj_list[1] = js_obj_nil;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj_list[0] = TJSCustomValue_Object(&in_argv[0]);
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj_list[1] = TJSCustomValue_Object(&in_argv[1]);
	}
	
	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = SLIM_BONDI_GALLERY_ASYNC_TYPE_OPEN;
	param.fCustomObject = in_object;
	param.fCustomJSObject = TBondiGalleryObject_JSObject((TBondiGalleryObject)in_object);
	param.fAppHandle = app_handle;
	param.fFuncObjs = 2;
	param.fFuncObj = obj_list;
	param.fNotifyProc = Bondi_Gallery_NotifyCallback;
	param.fPendingProc = Bondi_Gallery_Cancel;

	pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_open", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	cancel_obj = JSCustom_NewAsyncPendingObject(in_thread, (slim_opaque)index);
	if (cancel_obj == slim_nil) {
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_open", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	ret = slimBondiGalleryObjectOpenPeer(in_user_data, in_instance_id, app_handle,
									(slim_opaque)index);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_open", "Failed");
		return ret;
	}

	igallery = TBondiGalleryObject_Locate(in_object);
	igallery->fState = SLIM_BONDI_GALLERY_STATE_OPEN;
	TBondiGalleryObject_Unlocate(in_object);

	TJSCustomValue_SetObject(out_result, (slim_opaque)cancel_obj);
	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Gallery_refresh(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiGalleryObject *igallery;
	slim_opaque error_obj, app_handle, cancel_obj, obj_list[2];
	TJSCustomAsyncParam param;
	slim_int state, ret, type, index;
	slim_pix pix;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Gallery_refresh",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	igallery = TBondiGalleryObject_Locate(in_object);
	app_handle = igallery->fAppHandle;
	state = igallery->fState;
	JSCUSTOM_ASSERT(igallery->fViewOption == slim_nil);
	TBondiGalleryObject_Unlocate(in_object);

	if (state != SLIM_BONDI_GALLERY_STATE_OPENED) {
		if (state == SLIM_BONDI_GALLERY_STATE_NONE ||
			state == SLIM_BONDI_GALLERY_STATE_OPEN) {
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_GALLERYERROR, 
									JS_BONDI_GALLERYERROR_NOT_OPEN_ERROR);
		} else {
			JSCUSTOM_ASSERT(state == SLIM_BONDI_GALLERY_STATE_REFRESH ||
							state == SLIM_BONDI_GALLERY_STATE_CHANGEVIEW);
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_PENDING_OPERATION_ERROR);
		}

		if (error_obj == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	obj_list[0] = js_obj_nil;
	obj_list[1] = js_obj_nil;

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj_list[0] = TJSCustomValue_Object(&in_argv[0]);
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj_list[1] = TJSCustomValue_Object(&in_argv[1]);
	}

	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = SLIM_BONDI_GALLERY_ASYNC_TYPE_REFRESH;
	param.fCustomObject = in_object;
	param.fCustomJSObject = TBondiGalleryObject_JSObject((TBondiGalleryObject)in_object);
	param.fAppHandle = app_handle;
	param.fFuncObjs = 2;
	param.fFuncObj = obj_list;
	param.fNotifyProc = Bondi_Gallery_NotifyCallback;
	param.fPendingProc = Bondi_Gallery_Cancel;

	pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
	if (pix == slim_pix_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_refresh", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	cancel_obj = JSCustom_NewAsyncPendingObject(in_thread, (slim_opaque)index);
	if (cancel_obj == slim_nil) {
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_refresh", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	ret = slimBondiGalleryObjectRefreshPeer(in_user_data, in_instance_id, app_handle, (slim_opaque)index);
	if (ret != SLIM_E_OK) {
		JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_refresh", "Failed");
		return ret;
	}

	igallery = TBondiGalleryObject_Locate(in_object);
	igallery->fState = SLIM_BONDI_GALLERY_STATE_REFRESH;
	TBondiGalleryObject_Unlocate(in_object);

	TJSCustomValue_SetObject(out_result, (slim_opaque)cancel_obj);
	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Gallery_close(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiGalleryObject *igallery;
	slim_opaque error_obj, app_handle;
	slim_int state;
	slim_bool except;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Gallery_close",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	error_obj = slim_nil;
	igallery = TBondiGalleryObject_Locate(in_object);
	app_handle = igallery->fAppHandle;
	state = igallery->fState;
	TBondiGalleryObject_Unlocate(in_object);

	except = slim_false;
	switch (state) {
	case SLIM_BONDI_GALLERY_STATE_NONE:
		except = slim_true;
		error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_GALLERYERROR, 
									JS_BONDI_GALLERYERROR_NOT_OPEN_ERROR);
		break;
	case SLIM_BONDI_GALLERY_STATE_OPENED:
		break;
	case SLIM_BONDI_GALLERY_STATE_OPEN:
	case SLIM_BONDI_GALLERY_STATE_REFRESH:
	case SLIM_BONDI_GALLERY_STATE_CHANGEVIEW:
		except = slim_true;
		error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_PENDING_OPERATION_ERROR);
		break;
	default:
		JSCUSTOM_ASSERT(slim_false);
		break;
	}

	if (except) {
		if (error_obj == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	slimBondiGalleryObjectClosePeer(in_user_data, in_instance_id, app_handle);

	igallery = TBondiGalleryObject_Locate(in_object);
	igallery->fState = SLIM_BONDI_GALLERY_STATE_NONE;
	if (igallery->fViewOption != slim_nil) {
		TBondiGalleryViewOptions_Finalize(igallery->fViewOption);
		slim_memory_free(igallery->fViewOption);
	}
	igallery->fViewOption = slim_nil;
	if (igallery->fItemsPix != slim_pix_nil) {
		JSCustom_RemoveMarkObject(in_thread, igallery->fItemsPix);
		igallery->fItemsPix = slim_pix_nil;
	}
	TBondiGalleryObject_Unlocate(in_object);

	TJSCustomValue_SetUndefined(out_result);

	return SLIM_E_OK;
}

static slim_int
Bondi_Gallery_changeView_checkArgument(slim_opaque in_user_data, slim_opaque in_instance_id,
				slim_opaque in_thread, slim_opaque in_object, TBondiGalleryViewOptions *inout_options)
{
	TJSCustomEnumInfo info;
	TFixedString id;
	TJSCustomValue value;
	slim_char *str, *name_str, *value_str;
	TJSCustomMapItemInfo *map_info;
	slim_int result, len, type;

	result = TJSCustomEnumInfo_Initialize(&info, in_thread, in_object);
	if (result != SLIM_E_OK) {
		return result;
	}

	for (;;) {
		TJSCustomValue_Initialize(&value);
		result = TJSCustomEnumInfo_Enumerate(&info, &id, &value);
		if (result == SLIM_E_NOTFOUND) {
			result = SLIM_E_OK;
			goto exit;
		}
		if (result != SLIM_E_OK) {
			goto exit;
		}

		type = TJSCustomValue_Type(&value);
		if (type == SLIM_JSCUSTOMVALUE_TYPE_NULL ||
			type == SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED) {
			continue;
		}

		if (TFixedString_EqualSS(id, SLIM_T("order"), 5)) {
			if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
				if (!TJSCustomValue_ConvertToInteger(&value, (TJSThread)in_thread)) {
					result = SLIM_E_NOMEM;
					goto error;
				}
				type = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
			}
			if (TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_ASCENDING &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_DESCENDING) {
				result = SLIM_E_INVAL;
				goto error;
			}
			inout_options->fOrder = TJSCustomValue_Integer(&value);
			inout_options->fFlag |= SLIM_BONDI_GALLERY_VIEW_OPTION_ORDER;
		} else if (TFixedString_EqualSS(id, SLIM_T("primarySortOrder"), 16)) {
			if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
				if (!TJSCustomValue_ConvertToInteger(&value, (TJSThread)in_thread)) {
					result = SLIM_E_NOMEM;
					goto error;
				}
				type = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
			}
			if (TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_NONE &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_FILENAME &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_FILEDATE &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_TYPE &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_TITLE &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_AUTHOR &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_ALBUM &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_DATE) {
				result = SLIM_E_INVAL;
				goto error;
			}
			inout_options->fPrimarySortOrder = TJSCustomValue_Integer(&value);
			inout_options->fFlag |= SLIM_BONDI_GALLERY_VIEW_OPTION_PRIMARY_SORTORDER;
		} else if (TFixedString_EqualSS(id, SLIM_T("secondarySortOrder"), 18)) {
			if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
				if (!TJSCustomValue_ConvertToInteger(&value, (TJSThread)in_thread)) {
					result = SLIM_E_NOMEM;
					goto error;
				}
				type = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
			}
			if (TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_NONE &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_FILENAME &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_FILEDATE &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_TYPE &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_TITLE &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_AUTHOR &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_ALBUM &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_SORT_BY_DATE) {
				result = SLIM_E_INVAL;
				goto error;
			}
			inout_options->fSecondarySortOrder = TJSCustomValue_Integer(&value);
			inout_options->fFlag |= SLIM_BONDI_GALLERY_VIEW_OPTION_SECONDARY_SORTORDER;
		} else if (TFixedString_EqualSS(id, SLIM_T("filterStartDate"), 15)) {
			if (!JSCustom_GetTime(in_thread, &value, &inout_options->fFilterStartDate)) {
				result = SLIM_E_INVAL;
				goto error;
			}
			inout_options->fFlag |= SLIM_BONDI_GALLERY_VIEW_OPTION_START_DATE;
		} else if (TFixedString_EqualSS(id, SLIM_T("filterEndDate"), 13)) {
			if (!JSCustom_GetTime(in_thread, &value, &inout_options->fFilterEndDate)) {
				result = SLIM_E_INVAL;
				goto error;
			}
			inout_options->fFlag |= SLIM_BONDI_GALLERY_VIEW_OPTION_END_DATE;
		} else if (TFixedString_EqualSS(id, SLIM_T("filterItemType"), 14)) {
			if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
				if (!TJSCustomValue_ConvertToInteger(&value, (TJSThread)in_thread)) {
					result = SLIM_E_NOMEM;
					goto error;
				}
				type = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
			}
			if (TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_ITEM_TYPE_UNDEFINED &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_ITEM_TYPE_AUDIO &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_ITEM_TYPE_VIDEO &&
				TJSCustomValue_Integer(&value) != SLIM_BONDI_MEDIA_ITEM_TYPE_IMAGE) {
				result = SLIM_E_INVAL;
				goto error;
			}
			inout_options->fFilterItemType = TJSCustomValue_Integer(&value);
			inout_options->fFlag |= SLIM_BONDI_GALLERY_VIEW_OPTION_ITEM_TYPE;
		} else if (TFixedString_EqualSS(id, SLIM_T("filterFileName"), 14)) {
			if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
				result = SLIM_E_INVAL;
				goto error;
			}
			str = TJSCustomValue_String(&value);
			value_str = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, (slim_opaque)in_thread, 
							str, slim_strlen(str), &len);
			if (value_str == slim_nil) {
				result = SLIM_E_NOMEM;
				goto error;
			}
			inout_options->fFilterFileName = value_str;
			inout_options->fFlag |= SLIM_BONDI_GALLERY_VIEW_OPTION_FILENAME;
		} else if (TFixedString_EqualSS(id, SLIM_T("filterMimeType"), 14)) {
			if (type != SLIM_JSCUSTOMVALUE_TYPE_STRING) {
				result = SLIM_E_INVAL;
				goto error;
			}
			str = TJSCustomValue_String(&value);
			value_str = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, (slim_opaque)in_thread, 
							str, slim_strlen(str), &len);
			if (value_str == slim_nil) {
				result = SLIM_E_NOMEM;
				goto error;
			}
			inout_options->fFilterMimeType = value_str;
			inout_options->fFlag |= SLIM_BONDI_GALLERY_VIEW_OPTION_MIMETYPE;
		} else {
			name_str = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, (slim_opaque)in_thread, 
							TFixedString_Lock(id), TFixedString_Length(id), &len);
			TFixedString_Unlock(id);
			if (name_str == slim_nil) {
				result = SLIM_E_NOMEM;
				goto error;
			}
			if (inout_options->fFilterMetaTagList == slim_nil) {
				inout_options->fFilterMetaTagList = slim_memory_alloc(sizeof(TJSCustomMapItemInfo));
				if (inout_options->fFilterMetaTagList == slim_nil) {
					result = SLIM_E_NOMEM;
					goto error;
				}
				inout_options->fFilterMetaTags = 1;

				map_info = &inout_options->fFilterMetaTagList[0];				
			} else {
				map_info = slim_memory_realloc(inout_options->fFilterMetaTagList,
							(inout_options->fFilterMetaTags + 1) * sizeof(TJSCustomMapItemInfo));
				if (map_info == slim_nil) {
					result = SLIM_E_NOMEM;
					goto error;
				}
				inout_options->fFilterMetaTagList = map_info;
				inout_options->fFilterMetaTags++;

				map_info = &inout_options->fFilterMetaTagList[inout_options->fFilterMetaTags - 1];
			}

			TJSCustomMapItemInfo_Initialize(map_info);
			TJSCustomMapItemInfo_SetAllocName(map_info, name_str);

			switch(type) {
			case SLIM_JSCUSTOMVALUE_TYPE_INTEGER:
				TJSCustomMapItemInfo_SetValueInt(map_info, TJSCustomValue_Integer(&value));
				break;
			case SLIM_JSCUSTOMVALUE_TYPE_BOOLEAN:
				TJSCustomMapItemInfo_SetValueBool(map_info, TJSCustomValue_Boolean(&value));
				break;
			case SLIM_JSCUSTOMVALUE_TYPE_STRING:
				str = TJSCustomValue_String(&value);
				value_str = JSCustom_ConvertToPlatformChar(in_user_data, in_instance_id, (slim_opaque)in_thread, 
								str, slim_strlen(str), &len);
				if (value_str == slim_nil) {
					result = SLIM_E_NOMEM;
					goto error;
				}
				TJSCustomMapItemInfo_SetValueAllocString(map_info, value_str);
				break;
			case SLIM_JSCUSTOMVALUE_TYPE_TIME:
				TJSCustomMapItemInfo_SetValueTime(map_info, TJSCustomValue_Time(&value));
				break;
			default:
				result = SLIM_E_INVAL;
				goto error;
			}
			map_info->fIsSet = slim_true;
			inout_options->fFlag |= SLIM_BONDI_GALLERY_VIEW_OPTION_METATAG;
		}
		TFixedString_Delete(id);
		TJSCustomValue_Finalize(&value);
	}

exit:
	TJSCustomValue_Finalize(&value);
	TJSCustomEnumInfo_Finalize(&info);
	return result;
error:
	TFixedString_Delete(id);
	TJSCustomValue_Finalize(&value);
	TJSCustomEnumInfo_Finalize(&info);
	return result;
}

static slim_int
Bondi_Gallery_changeView(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiGalleryObject *igallery;
	TBondiGalleryViewOptions *view_opt;
	slim_opaque error_obj, app_handle, view_opt_obj, obj_list[2], cancel_obj;
	TJSCustomAsyncParam param;
	slim_int state, result, type, index;
	slim_pix pix;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Gallery_changeView",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	obj_list[0] = js_obj_nil;
	obj_list[1] = js_obj_nil;
	type = TJSCustomValue_Type(&in_argv[0]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj_list[0] = TJSCustomValue_Object(&in_argv[0]);
	}

	type = TJSCustomValue_Type(&in_argv[1]);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		obj_list[1] = TJSCustomValue_Object(&in_argv[1]);
	}

	type = TJSCustomValue_Type(&in_argv[2]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_OBJECT) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_WARN0("Bondi_Gallery_changeView", "in_argv[2] must be OBJECT");
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}

	view_opt_obj = TJSCustomValue_Object(&in_argv[2]);
	if (view_opt_obj == slim_nil) {
		error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
		if (error_obj == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	view_opt = slim_memory_alloc(sizeof(TBondiGalleryViewOptions));
	if (view_opt == slim_nil) {
		return SLIM_E_NOMEM;
	}
	TBondiGalleryViewOptions_Initialize(view_opt);

	result = Bondi_Gallery_changeView_checkArgument(in_user_data, in_instance_id,
						in_thread, view_opt_obj, view_opt);
	if (result == SLIM_E_INVAL) {
		TBondiGalleryViewOptions_Finalize(view_opt);
		slim_memory_free(view_opt);
		error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
		if (error_obj == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	if (result != SLIM_E_OK) {
		TBondiGalleryViewOptions_Finalize(view_opt);
		slim_memory_free(view_opt);
		return result;
	}

	igallery = TBondiGalleryObject_Locate(in_object);
	app_handle = igallery->fAppHandle;
	state = igallery->fState;
	JSCUSTOM_ASSERT(igallery->fViewOption == slim_nil);
	TBondiGalleryObject_Unlocate(in_object);

	if (state != SLIM_BONDI_GALLERY_STATE_OPENED) {
		TBondiGalleryViewOptions_Finalize(view_opt);
		slim_memory_free(view_opt);
		if (state == SLIM_BONDI_GALLERY_STATE_NONE ||
			state == SLIM_BONDI_GALLERY_STATE_OPEN) {
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_GALLERYERROR, 
									JS_BONDI_GALLERYERROR_NOT_OPEN_ERROR);
		} else {
			JSCUSTOM_ASSERT(state == SLIM_BONDI_GALLERY_STATE_REFRESH ||
							state == SLIM_BONDI_GALLERY_STATE_CHANGEVIEW);
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_PENDING_OPERATION_ERROR);
		}

		if (error_obj == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	slim_memset(&param, 0, sizeof(TJSCustomAsyncParam));
	param.fAsyncMethodType = SLIM_BONDI_GALLERY_ASYNC_TYPE_CHANGEVIEW;
	param.fCustomObject = in_object;
	param.fCustomJSObject = TBondiGalleryObject_JSObject((TBondiGalleryObject)in_object);
	param.fAppHandle = app_handle;
	param.fFuncObjs = 2;
	param.fFuncObj = obj_list;
	param.fNotifyProc = Bondi_Gallery_NotifyCallback;
	param.fPendingProc = Bondi_Gallery_Cancel;

	pix = JSCustom_NewAsyncInfo(in_thread, &param, &index);
	if (pix == slim_pix_nil) {
		TBondiGalleryViewOptions_Finalize(view_opt);
		slim_memory_free(view_opt);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_changeView", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	cancel_obj = JSCustom_NewAsyncPendingObject(in_thread, (slim_opaque)index);
	if (cancel_obj == slim_nil) {
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		TBondiGalleryViewOptions_Finalize(view_opt);
		slim_memory_free(view_opt);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_changeView", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	result = slimBondiGalleryObjectChangeViewPeer(in_user_data, in_instance_id, app_handle,
								(slim_opaque)index, view_opt);
	if (result != SLIM_E_OK) {
		JSCustom_DeleteAsyncInfo(in_thread, pix);
		TBondiGalleryViewOptions_Finalize(view_opt);
		slim_memory_free(view_opt);
		JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_changeView", "Failed");
		return result;
	}

	igallery = TBondiGalleryObject_Locate(in_object);
	igallery->fState = SLIM_BONDI_GALLERY_STATE_CHANGEVIEW;
	igallery->fViewOption = view_opt;
	TBondiGalleryObject_Unlocate(in_object);

	TJSCustomValue_SetObject(out_result, (slim_opaque)cancel_obj);
	JSCustom_JSObjectGCUnlock(in_thread, cancel_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Gallery_setMediaItemProperty(slim_opaque in_user_data, slim_opaque in_instance_id,
			slim_opaque in_thread, slim_opaque in_object, TBondiMediaItemInfo *in_item_info)
{
	TJSCustomValue value;
	slim_opaque metadata_obj;
	slim_char *str, *conv_str, *value_str, *name;
	slim_int result, i, len, type;

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetInteger(&value, in_item_info->fId);
	result = JSCustom_JSObject_PutCS_CustomValue(in_object, in_thread, SLIM_T("id"), &value, slim_true);
	TJSCustomValue_Finalize(&value);
	if (result != SLIM_E_OK) {
		return result;
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetInteger(&value, in_item_info->fType);
	result = JSCustom_JSObject_PutCS_CustomValue(in_object, in_thread, SLIM_T("type"), &value, slim_true);
	TJSCustomValue_Finalize(&value);
	if (result != SLIM_E_OK) {
		return result;
	}

	type = TJSCustomValue_Type(&in_item_info->fMimeType);
	JSCUSTOM_ASSERT(type == SLIM_JSCUSTOMVALUE_TYPE_STRING ||
					type == SLIM_JSCUSTOMVALUE_TYPE_NULL);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		str = TJSCustomValue_String(&in_item_info->fMimeType);
		JSCUSTOM_ASSERT(str != slim_nil);
		conv_str = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread, str,
							slim_strlen(str), &len);
		if (conv_str == slim_nil) {
			return SLIM_E_NOMEM;
		}

		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetAllocString(&value, conv_str);
		result = JSCustom_JSObject_PutCS_CustomValue(in_object, in_thread, SLIM_T("mimeType"), &value, slim_true);
		TJSCustomValue_Finalize(&value);
		if (result != SLIM_E_OK) {
			return result;
		}
	}

	type = TJSCustomValue_Type(&in_item_info->fFileName);
	JSCUSTOM_ASSERT(type == SLIM_JSCUSTOMVALUE_TYPE_STRING ||
					type == SLIM_JSCUSTOMVALUE_TYPE_NULL);
	if (type == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
		str = TJSCustomValue_String(&in_item_info->fFileName);
		JSCUSTOM_ASSERT(str != slim_nil);
		conv_str = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread, str,
							slim_strlen(str), &len);
		if (conv_str == slim_nil) {
			return SLIM_E_NOMEM;
		}

		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetAllocString(&value, conv_str);
		result = JSCustom_JSObject_PutCS_CustomValue(in_object, in_thread, SLIM_T("fileName"), &value, slim_true);
		TJSCustomValue_Finalize(&value);
		if (result != SLIM_E_OK) {
			return result;
		}
	}

	metadata_obj = JSCustom_NewJSObject(in_thread);
	if (metadata_obj == slim_nil) {
		return SLIM_E_NOMEM;
	}

	for (i = 0; i < in_item_info->fMetaDatas; i++) {
		name = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread,
					in_item_info->fMetaDataList[i].fName, slim_strlen(in_item_info->fMetaDataList[i].fName), &len);
		if (name == slim_nil) {
			result = SLIM_E_NOMEM;
			goto exit;
		}
		TJSCustomValue_Initialize(&value);
		TJSCustomValue_ShallowCopy(&in_item_info->fMetaDataList[i].fValue, &value, slim_false);
		if (TJSCustomValue_Type(&value) == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
			value_str = TJSCustomValue_String(&value);
			conv_str = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread,
								value_str, slim_strlen(value_str), &len);
			if (conv_str == slim_nil) {
				TJSCustomValue_Finalize(&value);
				result = SLIM_E_NOMEM;
				goto exit;
			}
			TJSCustomValue_SetAllocString(&value, conv_str);
		}
		result = JSCustom_JSObject_PutCS_CustomValue(metadata_obj, in_thread, name, &value, slim_true);
		TJSCustomValue_Finalize(&value);
		slim_memory_free(name);
		if (result != SLIM_E_OK) {
			goto exit;
		}
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, metadata_obj);
	result = JSCustom_JSObject_PutCS_CustomValue(in_object, in_thread, SLIM_T("metadata"), &value, slim_true);
	TJSCustomValue_Finalize(&value);

exit:
	JSCustom_JSObjectGCUnlock(in_thread, metadata_obj);

	return result;
}

static slim_int
Bondi_Gallery_NewMediaItemObject(slim_opaque in_user_data, slim_opaque in_instance_id,
		slim_opaque in_thread, slim_opaque in_item, slim_opaque *out_obj)
{
	TBondiMediaItemInfo item_info;
	slim_opaque item_obj;
	slim_int result, i;

	slim_memset(&item_info, 0, sizeof(TBondiMediaItemInfo));

	TJSCustomValue_Initialize(&item_info.fFileName);
	TJSCustomValue_Initialize(&item_info.fMimeType);

	result = slimBondiMediaItemObjectGetInfoPeer(in_user_data, in_instance_id, in_item, &item_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_NewMediaItemObject", "Failed");
		goto error_0;
	}
	JSCUSTOM_ASSERT(item_info.fMetaDatas >= 0);
	if (item_info.fMetaDatas < 0) {
		result = SLIM_E_GENERIC;
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_NewMediaItemObject", "Failed");
		goto error_0;
	}

	if (item_info.fMetaDatas > 0) {
		item_info.fMetaDataList = slim_memory_alloc(item_info.fMetaDatas * sizeof(TJSCustomMapItemInfo));
		if (item_info.fMetaDataList == slim_nil) {
			result = SLIM_E_NOMEM;
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_NewMediaItemObject", "Insufficient memory");
			goto error_0;
		}

		for (i = 0; i < item_info.fMetaDatas; i++) {
			TJSCustomMapItemInfo_Initialize(&item_info.fMetaDataList[i]);
		}

		result = slimBondiMediaItemObjectGetInfoPeer(in_user_data, in_instance_id, in_item, &item_info);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_NewMediaItemObject", "Failed");
			goto error_1;
		}
	}

	item_obj = JSCustom_NewJSObject(in_thread);
	if (item_obj == slim_nil) {
		result = SLIM_E_NOMEM;
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_NewMediaItemObject", "Insufficient memory");
		goto error_1;
	}

	result = Bondi_Gallery_setMediaItemProperty(in_user_data, in_instance_id, in_thread, item_obj, &item_info);

	if (item_info.fMetaDatas > 0) {
		for (i = 0; i < item_info.fMetaDatas; i++) {
			TJSCustomMapItemInfo_Finalize(&item_info.fMetaDataList[i]);
		}
		slim_memory_free(item_info.fMetaDataList);
	}

	TJSCustomValue_Finalize(&item_info.fFileName);
	TJSCustomValue_Finalize(&item_info.fMimeType);

	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_NewMediaItemObject", "Insufficient memory");
		JSCustom_JSObjectGCUnlock(in_thread, item_obj);
		return SLIM_E_NOMEM;
	}

	*out_obj = item_obj;

	return SLIM_E_OK;
error_1:
	if (item_info.fMetaDatas > 0) {
		for (i = 0; i < item_info.fMetaDatas; i++) {
			TJSCustomMapItemInfo_Finalize(&item_info.fMetaDataList[i]);
		}
		slim_memory_free(item_info.fMetaDataList);
	}
error_0:
	TJSCustomValue_Finalize(&item_info.fFileName);
	TJSCustomValue_Finalize(&item_info.fMimeType);

	return result;
}

static slim_int
Bondi_Gallery_getMediaItems(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiGalleryObject *igallery;
	slim_opaque app_handle, *items;
	slim_pix items_pix;
	slim_opaque items_obj, item_obj, error_obj;
	TJSCustomValue value;
	slim_int state, number, result, i;
	
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Gallery_getMediaItems",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	JSCUSTOM_ASSERT(in_argc == 0);

	items = slim_nil;
	igallery = TBondiGalleryObject_Locate(in_object);
	app_handle = igallery->fAppHandle;
	state = igallery->fState;
	items_pix = igallery->fItemsPix;
	TBondiGalleryObject_Unlocate(in_object);

	if (state != SLIM_BONDI_GALLERY_STATE_OPENED) {
		if (state == SLIM_BONDI_GALLERY_STATE_NONE ||
			state == SLIM_BONDI_GALLERY_STATE_OPEN) {
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_GALLERYERROR, 
									JS_BONDI_GALLERYERROR_NOT_OPEN_ERROR);
		} else {
			JSCUSTOM_ASSERT(state == SLIM_BONDI_GALLERY_STATE_REFRESH ||
							state == SLIM_BONDI_GALLERY_STATE_CHANGEVIEW);
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_PENDING_OPERATION_ERROR);
		}

		if (error_obj == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItems", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	if (items_pix != slim_pix_nil) {
		TJSCustomValue_SetObject(out_result, JSCustom_GetMarkObject(in_thread, items_pix));
		return SLIM_E_OK;
	}

	result = slimBondiGalleryObjectGetMediaItemsPeer(in_user_data, in_instance_id, app_handle, slim_nil, &number);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItems", "Failed");
		return result;
	}
	JSCUSTOM_ASSERT(number >= 0);

	if (number < 0) {
		return SLIM_E_GENERIC;
	}
	if (number > 0) {
		items = slim_memory_alloc(number * sizeof(slim_opaque));
		if (items == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItems", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		result = slimBondiGalleryObjectGetMediaItemsPeer(in_user_data, in_instance_id, app_handle, items, &number);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItems", "Failed");
			slim_memory_free(items);
			return result;
		}
		JSCUSTOM_ASSERT(number > 0);
	}

	items_obj = JSCustom_ArrayObject_New(in_thread);
	if (items_obj == slim_nil) {
		slim_memory_free(items);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	for (i = 0; i < number; i++) {
		result = Bondi_Gallery_NewMediaItemObject(in_user_data, in_instance_id, in_thread, items[i], &item_obj);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItems", "Failed");
			goto error_0;
		}

		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, (slim_opaque)item_obj);
		result = JSCustom_ArrayObject_Append(items_obj, in_thread, &value, slim_nil);
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(in_thread, item_obj);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItems", "Failed");
			goto error_0;
		}
	}

	if (number > 0) {
		slim_memory_free(items);
	}

	items_pix = JSCustom_AddMarkObject(in_thread, items_obj);
	if (items_pix == slim_pix_nil) {
		JSCustom_JSObjectGCUnlock(in_thread, items_obj);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItems", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	igallery = TBondiGalleryObject_Locate(in_object);
	igallery->fItemsPix = items_pix;
	TBondiGalleryObject_Unlocate(in_object);

	TJSCustomValue_SetObject(out_result, items_obj);
	JSCustom_JSObjectGCUnlock(in_thread, items_obj);

	return SLIM_E_OK;

error_0:
	slim_memory_free(items);
	JSCustom_JSObjectGCUnlock(in_thread, items_obj);
	return result;
}

static slim_int
Bondi_Gallery_getMediaItemById(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	iTBondiGalleryObject *igallery;
	slim_opaque app_handle, error_obj, item_obj;
	slim_opaque item;
	slim_int state, type, id, result;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Gallery_getMediaItemById",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	igallery = TBondiGalleryObject_Locate(in_object);
	app_handle = igallery->fAppHandle;
	state = igallery->fState;
	TBondiGalleryObject_Unlocate(in_object);

	if (state != SLIM_BONDI_GALLERY_STATE_OPENED) {
		if (state == SLIM_BONDI_GALLERY_STATE_NONE ||
			state == SLIM_BONDI_GALLERY_STATE_OPEN) {
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_GALLERYERROR, 
									JS_BONDI_GALLERYERROR_NOT_OPEN_ERROR);
		} else {
			JSCUSTOM_ASSERT(state == SLIM_BONDI_GALLERY_STATE_REFRESH ||
							state == SLIM_BONDI_GALLERY_STATE_CHANGEVIEW);
			error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
									JS_BONDI_DEVICEAPIERROR_PENDING_OPERATION_ERROR);
		}

		if (error_obj == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	type = TJSCustomValue_Type(&in_argv[0]);
	if (type != SLIM_JSCUSTOMVALUE_TYPE_INTEGER) {
		error_obj = BondiJSErrorObject_New(in_thread, JS_BONDI_ERR_DEVICEAPIERROR, 
								JS_BONDI_DEVICEAPIERROR_INVALID_ARGUMENT_ERROR);
		if (error_obj == slim_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_SetException(out_result, error_obj);
		JSCustom_JSObjectGCUnlock(in_thread, error_obj);
		return SLIM_E_OK;
	}

	id = TJSCustomValue_Integer(&in_argv[0]);

	result = slimBondiGalleryObjectGetMediaItemByIdPeer(in_user_data, in_instance_id, app_handle, id, &item);
	if (result == SLIM_E_NOTFOUND) {
		TJSCustomValue_SetUndefined(out_result);
		return SLIM_E_OK;
	}
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItemById", "Failed");
		return result;
	}

	result = Bondi_Gallery_NewMediaItemObject(in_user_data, in_instance_id, in_thread, item, &item_obj);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_getMediaItemById", "Failed");
		return result;
	}

	TJSCustomValue_SetObject(out_result, (slim_opaque)item_obj);
	JSCustom_JSObjectGCUnlock(in_thread, item_obj);

	return SLIM_E_OK;
}

static slim_int
Bondi_Gallery_info_Getter(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, TJSCustomValue *out_value)
{
	iTBondiGalleryObject *igallery;
	slim_opaque app_handle, gallery_obj, obj, array_obj;
	TBondiGalleryInfo info;
	TJSCustomValue value;
	slim_char *str, *conv_str;
	slim_int result, len, i, type;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_Gallery_info_Getter",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	igallery = TBondiGalleryObject_Locate(in_object);
	app_handle = igallery->fAppHandle;
	gallery_obj = igallery->fJSObject;
	TBondiGalleryObject_Unlocate(in_object);

	info.fMimeTypeList = slim_nil;

	result = slimBondiGalleryObjectGetInfoPeer(in_user_data, in_instance_id, app_handle, &info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Failed");
		return result;
	}
	JSCUSTOM_ASSERT(info.fMimeTypes >= 0);

	if (info.fMimeTypes < 0) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Failed");
		return SLIM_E_GENERIC;
	}

	if (info.fMimeTypes > 0) {
		info.fMimeTypeList = slim_memory_alloc(info.fMimeTypes * sizeof(TJSCustomValue));
		if (info.fMimeTypeList == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		for (i = 0; i < info.fMimeTypes; i++) {
			TJSCustomValue_Initialize(&info.fMimeTypeList[i]);
		}
		result = slimBondiGalleryObjectGetInfoPeer(in_user_data, in_instance_id, app_handle, &info);
		if (result != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Failed");
			goto error_0;
		}
		JSCUSTOM_ASSERT(info.fMimeTypes > 0);
	}

	obj = JSCustom_NewJSObject(in_thread);
	if (obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Insufficient memory");
		result = SLIM_E_NOMEM;
		goto error_0;
	}

	switch (info.fLocationType) {
	case SLIM_BONDI_GALLERY_LOCATION_TYPE_REMOVABLE:
		str = SLIM_T("removable");
		break;
	case SLIM_BONDI_GALLERY_LOCATION_TYPE_DEVICE:
		str = SLIM_T("device");
		break;
	case SLIM_BONDI_GALLERY_LOCATION_TYPE_MIXED:
		str = SLIM_T("mixed");
		break;
	default:
		result = SLIM_E_GENERIC;
		goto error_1;
	}
	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetConstString(&value, str);
	result = JSCustom_JSObject_PutCS_CustomValue(obj, in_thread, SLIM_T("locationType"), &value, slim_true);
	TJSCustomValue_Finalize(&value);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Failed");
		goto error_1;
	}

	array_obj = JSCustom_ArrayObject_New(in_thread);
	if (array_obj == slim_nil) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Insufficient memory");
		result = SLIM_E_NOMEM;
		goto error_1;
	}

	for (i = 0; i < info.fMimeTypes; i++) {
		type = TJSCustomValue_Type(&info.fMimeTypeList[i]);
		JSCUSTOM_ASSERT(type == SLIM_JSCUSTOMVALUE_TYPE_STRING ||
						type == SLIM_JSCUSTOMVALUE_TYPE_NULL);
		if (type == SLIM_JSCUSTOMVALUE_TYPE_STRING) {
			str = TJSCustomValue_String(&info.fMimeTypeList[i]);
			JSCUSTOM_ASSERT(str != slim_nil);
			conv_str = JSCustom_ConvertToThreadChar(in_user_data, in_instance_id, in_thread,
						str, slim_strlen(str), &len);
			if (conv_str == slim_nil) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Insufficient memory");
				result = SLIM_E_NOMEM;
				goto error_2;
			}
			TJSCustomValue_Initialize(&value);
			TJSCustomValue_SetAllocString(&value, conv_str);
			result = JSCustom_ArrayObject_Append(array_obj, in_thread, &value, slim_nil);
			TJSCustomValue_Finalize(&value);
			if (result != SLIM_E_OK) {
				SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Failed");
				goto error_2;
			}
		}
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, array_obj);
	result = JSCustom_JSObject_PutCS_CustomValue(obj, in_thread, SLIM_T("mimeType"), &value, slim_true);
	TJSCustomValue_Finalize(&value);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Failed");
		goto error_2;
	}

	TJSCustomValue_Initialize(&value);
	TJSCustomValue_SetObject(&value, obj);
	result = JSCustom_JSObject_PutCS_CustomValue(gallery_obj, in_thread, SLIM_T("info"), &value, slim_true);
	TJSCustomValue_Finalize(&value);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_info_Getter", "Failed");
		goto error_2;
	}

	if (info.fMimeTypes > 0) {
		for (i = 0; i < info.fMimeTypes; i++) {
			TJSCustomValue_Finalize(&info.fMimeTypeList[i]);
		}
		slim_memory_free(info.fMimeTypeList);
	}

	JSCustom_JSObjectGCUnlock(in_thread, array_obj);
	JSCustom_JSObjectGCUnlock(in_thread, obj);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_Gallery_info_Getter", "gallery infomation (%d)", obj);

	TJSCustomValue_SetObject(out_value, obj);

	return SLIM_E_OK;

error_2:
	JSCustom_JSObjectGCUnlock(in_thread, array_obj);
error_1:
	JSCustom_JSObjectGCUnlock(in_thread, obj);
error_0:
	if (info.fMimeTypes > 0) {
		for (i = 0; i < info.fMimeTypes; i++) {
			TJSCustomValue_Finalize(&info.fMimeTypeList[i]);
		}
		slim_memory_free(info.fMimeTypeList);
	}

	return result;
}

static slim_bool
Bondi_Gallery_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_GALLERY_GALLERY_METHODS];
	TJSCustomAttributeInfo attr_list[SLIM_BONDI_GALLERY_GALLERY_ATTRIBUTES];
	slim_int result;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_GALLERY_GALLERY_METHODS);
	slim_memset(attr_list, 0, sizeof(TJSCustomAttributeInfo) * SLIM_BONDI_GALLERY_GALLERY_ATTRIBUTES);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getNumberOfMediaItems");
	method_list[0].fArgs = 0;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[0].fInvokeProc = Bondi_Gallery_getNumberOfMediaItems;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_GALLERY_READ;

	method_list[1].fName = SLIM_T("open");
	method_list[1].fArgs = 2;
	method_list[1].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[1].fInvokeProc = Bondi_Gallery_open;
	method_list[1].fFeature = SLIM_BONDI_FEATURE_GALLERY_READ;

	method_list[2].fName = SLIM_T("refresh");
	method_list[2].fArgs = 2;
	method_list[2].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[2].fInvokeProc = Bondi_Gallery_refresh;
	method_list[2].fFeature = SLIM_BONDI_FEATURE_GALLERY_READ;

	method_list[3].fName = SLIM_T("close");
	method_list[3].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	method_list[3].fArgs = 0;
	method_list[3].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_UNDEFINED;
	method_list[3].fInvokeProc = Bondi_Gallery_close;

	method_list[4].fName = SLIM_T("changeView");
	method_list[4].fArgs = 3;
	method_list[4].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fArgType[1] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fArgType[2] = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[4].fInvokeProc = Bondi_Gallery_changeView;
	method_list[4].fFeature = SLIM_BONDI_FEATURE_GALLERY_READ;

	method_list[5].fName = SLIM_T("getMediaItems");
	method_list[5].fArgs = 0;
	method_list[5].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[5].fInvokeProc = Bondi_Gallery_getMediaItems;
	method_list[5].fFeature = SLIM_BONDI_FEATURE_GALLERY_READ;

	method_list[6].fName = SLIM_T("getMediaItemById");
	method_list[6].fArgs = 1;
	method_list[6].fArgType[0] = SLIM_JSCUSTOMVALUE_TYPE_INTEGER;
	method_list[6].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[6].fInvokeProc = Bondi_Gallery_getMediaItemById;
	method_list[6].fFeature = SLIM_BONDI_FEATURE_GALLERY_READ;

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = SLIM_BONDI_DEVICECAP_GALLERY_NUMS;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_GALLERY0;

	method_list[1].fDeviceCaps = SLIM_BONDI_DEVICECAP_GALLERY_NUMS;
	method_list[1].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_GALLERY0;

	method_list[2].fDeviceCaps = SLIM_BONDI_DEVICECAP_GALLERY_NUMS;
	method_list[2].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_GALLERY0;

	method_list[4].fDeviceCaps = SLIM_BONDI_DEVICECAP_GALLERY_NUMS;
	method_list[4].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_GALLERY0;

	method_list[5].fDeviceCaps = SLIM_BONDI_DEVICECAP_GALLERY_NUMS;
	method_list[5].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_GALLERY0;

	method_list[6].fDeviceCaps = SLIM_BONDI_DEVICECAP_GALLERY_NUMS;
	method_list[6].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_GALLERY0;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	attr_list[0].fName = SLIM_T("info");
	attr_list[0].fFlag = SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY | SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_FEATURETAG;
	attr_list[0].fValueType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	attr_list[0].fGetterProc = Bondi_Gallery_info_Getter;
	attr_list[0].fSetterProc = slim_nil;

	object_info.fName = SLIM_T("Gallery");
	object_info.fReferableFromGlobal = slim_false;
	object_info.fNewProc = Bondi_Gallery_New;
	object_info.fDeleteProc = Bondi_Gallery_Delete;
	object_info.fMethods = SLIM_BONDI_GALLERY_GALLERY_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_GALLERY_GALLERY_ATTRIBUTES;
	object_info.fAttributeList = attr_list;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_GALLERY;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_GALLERY_GALLERY, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_Gallery_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_Gallery_Register", "bondi.gallery.gallery is registered");
	return slim_true;
}

/* bondi.ui */

static slim_int
Bondi_GalleryManager_New(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_js_object,
	slim_opaque in_custom_data, slim_opaque in_thread, slim_opaque *out_object)
{
	slim_int ret;

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_GalleryManager_New",
		"InstanceID (%08X), JavaScript Object (%08X)", in_instance_id, in_js_object);

	ret = slimBondiGalleryManagerNewPeer(in_user_data, in_instance_id, out_object);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_New", "Failed");
		return ret;
	}

	return SLIM_E_OK;
}

static void
Bondi_GalleryManager_Delete(slim_opaque in_user_data, slim_opaque in_object)
{
	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO1("Bondi_GalleryManager_Delete", "Custom Object (%08X)", in_object);

	slimBondiGalleryManagerDeletePeer(in_user_data, in_object);
}

/* Method */
static slim_int
Bondi_GalleryManager_getGalleries(slim_opaque in_user_data, slim_opaque in_instance_id, slim_opaque in_object,
	slim_opaque in_thread, slim_int in_argc, TJSCustomValue *in_argv, TJSCustomValue *out_result)
{
	slim_opaque galleries_obj, gallery_obj, *gallery_info;
	TJSCustomValue value;
	slim_int ret, gallery_number, i;

	JSCUSTOM_ASSERT(in_argc == 0);

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO2("Bondi_GalleryManager_getGalleries",
		"InstanceID (%08X), Custom Object (%08X)", in_instance_id, in_object);

	ret = slimBondiGalleryManagerGetGalleriesPeer(in_user_data, in_instance_id, in_object,
						slim_nil, &gallery_number);
	if (ret != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_getGalleries", "Failed");
		return ret;
	}
	JSCUSTOM_ASSERT(gallery_number >= 0);

	if (gallery_number < 0) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_getGalleries", "Failed");
		return SLIM_E_GENERIC;
	}

	gallery_info = slim_nil;
	if (gallery_number > 0) {
		gallery_info = slim_memory_alloc(gallery_number * sizeof(slim_opaque));
		if (gallery_info == slim_nil) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_getGalleries", "Insufficient memory");
			return SLIM_E_NOMEM;
		}

		ret = slimBondiGalleryManagerGetGalleriesPeer(in_user_data, in_instance_id, in_object,
							gallery_info, &gallery_number);
		if (ret != SLIM_E_OK) {
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_getGalleries", "Failed");
			return ret;
		}
		JSCUSTOM_ASSERT(gallery_number > 0);
	}

	galleries_obj = JSCustom_ArrayObject_New(in_thread);
	if (galleries_obj == slim_nil) {
		slim_memory_free(gallery_info);
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_getGalleries", "Insufficient memory");
		return SLIM_E_NOMEM;
	}

	for (i = 0; i < gallery_number; i++) {
		gallery_obj = JSCustomObject_New(in_thread, SLIM_BONDI_GALLERY_GALLERY, gallery_info[i]);
		if (gallery_obj == slim_nil) {
			JSCustom_JSObjectGCUnlock(in_thread, galleries_obj);
			slim_memory_free(gallery_info);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_getGalleries", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
		TJSCustomValue_Initialize(&value);
		TJSCustomValue_SetObject(&value, gallery_obj);
		ret = JSCustom_ArrayObject_Append(galleries_obj, in_thread, &value, slim_nil);
		TJSCustomValue_Finalize(&value);
		JSCustom_JSObjectGCUnlock(in_thread, gallery_obj);
		if (ret != SLIM_E_OK) {
			JSCustom_JSObjectGCUnlock(in_thread, galleries_obj);
			slim_memory_free(gallery_info);
			SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_getGalleries", "Insufficient memory");
			return SLIM_E_NOMEM;
		}
	}

	if (gallery_number > 0) {
		slim_memory_free(gallery_info);
	}

	TJSCustomValue_SetObject(out_result, galleries_obj);
	JSCustom_JSObjectGCUnlock(in_thread, galleries_obj);
	return SLIM_E_OK;
}

slim_bool
Bondi_GalleryManager_Register(TJSCustomManager *in_manager, slim_opaque in_user_data)
{
	TJSCustomObjectInfo object_info;
	TJSCustomMethodInfo method_list[SLIM_BONDI_GALLERY_METHODS];
	slim_int result;
	slim_bool ok;

	slim_memset(method_list, 0, sizeof(TJSCustomMethodInfo) * SLIM_BONDI_GALLERY_METHODS);
	slim_memset(&object_info, 0, sizeof(TJSCustomObjectInfo));

	method_list[0].fName = SLIM_T("getGalleries");
	method_list[0].fArgs = 0;
	method_list[0].fReturnType = SLIM_JSCUSTOMVALUE_TYPE_OBJECT;
	method_list[0].fInvokeProc = Bondi_GalleryManager_getGalleries;
	method_list[0].fFeature = SLIM_BONDI_FEATURE_GALLERY_READ;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	method_list[0].fDeviceCaps = SLIM_BONDI_DEVICECAP_GALLERY_NUMS;
	method_list[0].fDeviceCap[0] = SLIM_BONDI_DEVICECAP_GALLERY0;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	/* no attribute */

	object_info.fName = SLIM_T("GalleryManager");
	object_info.fReferableFromGlobal = slim_true;
	object_info.fNewProc = Bondi_GalleryManager_New;
	object_info.fDeleteProc = Bondi_GalleryManager_Delete;
	object_info.fMethods = SLIM_BONDI_GALLERY_METHODS;
	object_info.fMethodList = method_list;
	object_info.fAttributes = SLIM_BONDI_GALLERY_ATTRIBUTES;
	object_info.fAttributeList = slim_nil;
	object_info.fUserData = in_user_data;
	object_info.fFeature = SLIM_BONDI_FEATURE_GALLERY;

	result = TJSCustomManager_RegisterProperty(in_manager, SLIM_BONDI_GALLERY_MANAGER, &object_info);
	if (result != SLIM_E_OK) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_Register", "Failed");
		return slim_false;
	}

	ok = Bondi_Gallery_Register(in_manager, in_user_data);
	if (!ok) {
		SLIM_WIDGET_DEBUG_JSCUSTOM_ERROR0("Bondi_GalleryManager_Register", "Failed");
		return slim_false;
	}

	SLIM_WIDGET_DEBUG_JSCUSTOM_INFO0("Bondi_GalleryManager_Register", "bondi.gallery is registered");
	return slim_true;
}

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_BONDI_GALLERY */
