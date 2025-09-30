/*
	slim_jscustom_manager.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_JS_CUSTOM
#include <slim/widget/widgetplayer/widget/jscustom.h>
#include <slim/widget/widgetplayer/widget/widget.h>
#include <slim/private/widget/widgetplayer/widget/jscustom.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>

#ifdef SLIM_CONFIG_LOOM
static slim_int
slim_strncmp_wchar_and_char(sii_wchar *in_s, slim_char *in_t, slim_int in_n)
{
	slim_int s;

	if (in_n <= 0)
		return 0;

	s = *in_s;
	while (in_n > 1 && s == *in_t) {
		if (s != SLIM_C('\0')) {
			in_s++;
			in_t++;
			in_n--;
			s = *in_s;
		} else {
			return 0;
		}
	}
	
	return (s - *in_t);
}
#endif /* SLIM_CONFIG_LOOM */

static void
#ifdef SLIM_CONFIG_LOOM
TJSCustomManager_GCMark(TJSCustomManager *self, TJSClass *in_class, jsFGlobalState *in_gs)
#else /* start !SLIM_CONFIG_LOOM */
TJSCustomManager_GCMark(TJSCustomManager *self, TJSClass *in_class)
#endif /* end !SLIM_CONFIG_LOOM */
{
	slim_pix pix;
	TJSCustomAsyncInfo info;
	TJSCustomMarkItem *item;

	pix = TJSCustomManager_FirstChild(self, self->fAsyncInfoRoot);
	while (pix != slim_pix_nil) {
		info = TJSCustomManager_AsyncInfo(self, pix);
		TJSCustomAsyncInfo_GCMark(info, in_class);
		pix = TJSCustomManager_NextItem(self, pix);
	}

	pix = TJSCustomManager_FirstChild(self, self->fMarkRoot);
	while (pix != slim_pix_nil) {
		item = TJSCustomManager_LocateItem(self, pix);
		if (item->fNeedMark) {
#ifdef SLIM_CONFIG_LOOM
			TJSObject_SetGCGray(in_class, item->fJSObject, in_gs);
#else /* start !SLIM_CONFIG_LOOM */
			TJSObject_SetGCGray(in_class, item->fJSObject);
#endif /* end !SLIM_CONFIG_LOOM */
		}
		TJSCustomManager_UnlocateItem(self, pix);
		pix = TJSCustomManager_NextItem(self, pix);
	}
}

static TJSCustomManager *
TJSCustomMarkObject_Manager(TJSClass *in_class, TJSObject self)
{
	iTJSObject *iself;
	TJSCustomManager *manager;

	iself = TJSObject_Locate(in_class, self);
	SLIM_ASSERT(iself->fClass->fID == SLIM_JSCUSTOM_OBJCLASS_JS_MARK);
	manager = (TJSCustomManager *)iself->fValue.uUserData.fUserData;
	TJSObject_Unlocate(in_class, self);
	return manager;
}

static TJSObject
JSCustomMarkObject_New(TJSClass *in_class, TJSContext in_context, TJSCustomManager *in_manager)
{
	TJSObject obj;
	TJSValue value;

	obj = JSObject_NewY(in_class, in_context, JS_OBJ_GCLOCK);
	if (!obj) {
		return obj;
	}
	TJSObject_SetClass(in_class, obj, &in_manager->fObjectClass);
	value.uBase.fType = JS_PRM_USERDATA;
	value.uUserData.fUserData = (slim_opaque)in_manager;
	TJSObject_SetValue(in_class, obj, &value);

	return obj;
}

static slim_char *
TJSCustomMarkObject_NameProc(TJSClass *in_class, TJSObject self)
{
	return SLIM_T("Object");
}

static void
TJSCustomMarkObject_Finalize(TJSClass *in_class, TJSObject in_obj)
{
}

#ifdef SLIM_CONFIG_LOOM

static void
TJSCustomMarkObject_GCMark(TJSClass *in_class, TJSObject self, jsFGlobalState *in_gs)
{
	TJSCustomManager *manager;

	manager = TJSCustomMarkObject_Manager(in_class, self);
	TJSCustomManager_GCMark(manager, in_class, in_gs);	
}

#else /* start !SLIM_CONFIG_LOOM */

static void
TJSCustomMarkObject_GCMark(TJSClass *in_class, TJSObject self)
{
	TJSCustomManager *manager;

	manager = TJSCustomMarkObject_Manager(in_class, self);
	TJSCustomManager_GCMark(manager, in_class);	
}

static slim_bool
TJSCustomMarkObject_Get(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_flag, TJSValue *out_v)
{
	return slim_false;
}

static slim_bool
TJSCustomMarkObject_Put(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSValue *in_v, slim_int in_attr)
{
	return slim_true;
}

static slim_int
TJSCustomMarkObject_CanPut(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, TJSCanPutInfo *out_canput)
{
	return SLIM_E_NOTFOUND;
}

static slim_bool
TJSCustomMarkObject_HasProperty(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop, slim_int in_attr)
{
	return slim_false;
}

static slim_bool
TJSCustomMarkObject_Delete(TJSThread in_thrd, TJSObject in_obj, TFixedString in_prop)
{
	return slim_true;
}

static slim_int
TJSCustomMarkObject_DefaultValue(TJSThread in_thrd, TJSObject self, slim_int in_hint, slim_int in_retry)
{
	return SLIM_E_NOTFOUND;
}

static slim_int
TJSCustomMarkObject_Enumerate(TJSThread in_thrd, TJSObject in_obj, TJSEnumCookie *inout_enum, TFixedString *out_next_id)
{
	return SLIM_E_NOTFOUND;
}

#endif /* end !SLIM_CONFIG_LOOM */

static void
JSCustomMarkObject_Initialize(TJSObjectClass *in_class, TJSClass *in_js_class)
{
	/* for safety */
	slim_memset(in_class, 0, sizeof(TJSObjectClass));

	in_class->fID = SLIM_JSCUSTOM_OBJCLASS_JS_MARK;
	in_class->fNameProc = TJSCustomMarkObject_NameProc;
	/* in_class->fGCCount = slim_nil; */
	in_class->fGCMark = TJSCustomMarkObject_GCMark;
	in_class->fFinalize = TJSCustomMarkObject_Finalize;
#ifdef SLIM_CONFIG_LOOM
	in_class->fJSClass = in_js_class;
#else /* start !SLIM_CONFIG_LOOM */
	in_class->fTypeofProc = TJSObject_TypeofProc;
	in_class->fGet = TJSCustomMarkObject_Get;
	in_class->fPut = TJSCustomMarkObject_Put;
	in_class->fCanPut = TJSCustomMarkObject_CanPut;
	in_class->fHasProperty = TJSCustomMarkObject_HasProperty;
	in_class->fDelete = TJSCustomMarkObject_Delete;
	in_class->fDefaultValue = TJSCustomMarkObject_DefaultValue;
	/* in_class->fBase.fFirstEnumObject = slim_nil; */
	in_class->fEnumerate = TJSCustomMarkObject_Enumerate;
	/* in_class->fConstruct = slim_nil; */
	/* in_class->fCall = slim_nil; */
	/* in_class->fHasInstance = slim_nil; */
	/* in_class->fGCCount = slim_nil; */
	/* in_class->fApplyOperator = slim_nil; */
	/* in_class->fPeekDirectAccessor = slim_nil; */
	/* in_class->fIsUndetectable = slim_nil; */
	/* in_class->fDefineGetterSetter = slim_nil; */
	/* in_class->fParentClass = slim_nil; */
#endif /* end !SLIM_CONFIG_LOOM */
}

static void
JSCustomMarkObject_Finalize(TJSObjectClass *in_class)
{
}

static TJSObject
TJSCustomManaget_NewMarkObject(TJSCustomManager *self, TPageDepotScriptEngine *in_script)
{
	TJSContext context;
	TJSClass *js_class;
	TJSObject obj;

	context = (TJSContext)in_script->fContext;
	SLIM_ASSERT(context != slim_nil);
	js_class = TJSContext_JSClass(context);

	if (self->fMarkObject != js_obj_nil) {
		TJSObject_GCLock(js_class, self->fMarkObject);
		return self->fMarkObject;
	}

	obj = JSCustomMarkObject_New(js_class, context, self);
	if (obj == js_obj_nil) {
		return js_obj_nil;
	}

	self->fMarkObject = obj;

	return obj;
}

static void
TJSCustomManaget_DeleteMarkObject(TJSCustomManager *self, TPageDepotScriptEngine *in_script)
{
	TJSContext context;
	TJSClass *js_class;
	slim_int count;

	SLIM_ASSERT(self->fMarkObject != js_obj_nil);

	context = (TJSContext)in_script->fContext;
	SLIM_ASSERT(context != slim_nil);
	js_class = TJSContext_JSClass(context);

#ifdef SLIM_CONFIG_LOOM
	TJSObject_GCUnlock(js_class, self->fMarkObject);
	count = self->fMarkObject->fGCLockCount;
#else /* start !SLIM_CONFIG_LOOM */
	count = TJSObject_GCUnlock(js_class, self->fMarkObject);
#endif /* end !SLIM_CONFIG_LOOM */
	SLIM_ASSERT(count >= 0);
	if (count <= 0) {
		self->fMarkObject = js_obj_nil;
	}
}

slim_bool
TJSCustomManager_NewContext(TJSCustomManager *self, TPageDepotScriptEngine *in_script)
{
	TJSObject obj;

	obj = TJSCustomManaget_NewMarkObject(self, in_script);
	
	return (obj != js_obj_nil);
}

void
TJSCustomManager_DeleteContext(TJSCustomManager *self, TPageDepotScriptEngine *in_script)
{
	TBrowserPane *script_pane, *pane;
	slim_pix pix, next;
	TJSCustomAsyncInfo info;
	TJSCustomMarkItem *item;

	TJSCustomManaget_DeleteMarkObject(self, in_script);

	script_pane = in_script->fDOMBind.fSelfPane;

	pix = TJSCustomManager_FirstChild(self, self->fAsyncInfoRoot);
	while (pix != slim_pix_nil) {
		next = TJSCustomManager_NextItem(self, pix);
		info = TJSCustomManager_AsyncInfo(self, pix);
		pane = TJSCustomAsyncInfo_Pane(info);
		if (pane == script_pane) {
			TJSCustomManager_RemoveAsyncInfo(self, pix);
		}
		pix = next;
	}
	pix = TJSCustomManager_FirstChild(self, self->fMarkRoot);
	while (pix != slim_pix_nil) {
		item = TJSCustomManager_LocateItem(self, pix);
		if (item->fPane == script_pane) {
			item->fNeedMark = slim_false;
		}
		TJSCustomManager_UnlocateItem(self, pix);
		pix = TJSCustomManager_NextItem(self, pix);
	}
}

static void
JSCustomManager_TidyProperty(TTree *in_tree, slim_pix in_pix, slim_opaque in_arg)
{
	TJSCustomProperty *property;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	TFixedString *fixedstr;
	slim_int i;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	property = TTree_LockItem(in_tree, in_pix);
	if (property->uCommon.fName != slim_nil) {
		TFixedString_Delete(property->uCommon.fName);
	}
	switch (property->uCommon.fType) {
	case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
		if (property->uObject.fObjectName != slim_nil) {
			TFixedString_Delete(property->uObject.fObjectName);
		}
		if (property->uObject.fFeature != slim_nil) {
			TFixedString_Delete(property->uObject.fFeature);
		}
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
		if (property->uMethod.fFeature != slim_nil) {
			TFixedString_Delete(property->uMethod.fFeature);
		}
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
		if (property->uMethod.fDeviceCapList != slim_nil) {
			fixedstr = slim_handle_lock(property->uMethod.fDeviceCapList);
			for (i = 0; i < property->uMethod.fDeviceCaps; i++) {
				SLIM_ASSERT(*fixedstr != slim_nil);
				TFixedString_Delete(*fixedstr);
				fixedstr++;
			}
			slim_handle_unlock(property->uMethod.fDeviceCapList);
			slim_handle_free(property->uMethod.fDeviceCapList);
		}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
		if (property->uAttribute.fFeature != slim_nil) {
			TFixedString_Delete(property->uAttribute.fFeature);
		}
		break;
	default:
		break;
	}
	TTree_UnlockItem(in_tree, in_pix);
}

static void
TJSCustomManager_RemoveProperties(TJSCustomManager *self, slim_pix in_pix)
{
	TTree_TidyRemove(&self->fArena->fArenaTree, in_pix, JSCustomManager_TidyProperty, 0);
}

static void
TJSCustomManager_RemoveAsyncInfos(TJSCustomManager *self)
{
	slim_pix pix, next;

	pix = TJSCustomManager_FirstChild(self, self->fAsyncInfoRoot);
	while (pix != slim_pix_nil) {
		next = TJSCustomManager_NextItem(self, pix);
		TJSCustomManager_RemoveAsyncInfo(self, pix);
		pix = next;
	}

	TJSCustomManager_RemoveItem(self, self->fAsyncInfoRoot);
}

slim_pix
TJSCustomManager_AddAsyncInfo(TJSCustomManager *self, TJSCustomAsyncParam *in_param, slim_int *out_index)
{
	TJSCustomAsyncInfo info;
	TJSCustomAsyncItem *item;
	slim_pix pix;

	SLIM_ASSERT(in_param != slim_nil);
	SLIM_ASSERT(in_param->fNotifyProc != slim_nil);

	info = JSCustomAsyncInfo_New(in_param);
	if (info == slim_nil) {
		return slim_pix_nil;
	}

	pix = TJSCustomManager_NewItem(self, sizeof(TJSCustomAsyncItem));
	if (pix == slim_pix_nil) {
		TJSCustomAsyncInfo_Delete(info);
		return slim_pix_nil;
	}

	item = TJSCustomManager_LocateItem(self, pix);
	item->fIndex = self->fNextAsyncItemIdex;
	item->fAsyncInfo = info;
	TJSCustomManager_UnlocateItem(self, pix);

	TJSCustomAsyncInfo_SetItemPix(info, pix);

	TJSCustomManager_ChainChildLast(self, self->fAsyncInfoRoot, pix);

	if (out_index != slim_nil) {
		*out_index = self->fNextAsyncItemIdex;
	}

	self->fNextAsyncItemIdex++;

	return pix;
}

void
TJSCustomManager_RemoveAsyncInfo(TJSCustomManager *self, slim_pix in_pix)
{
	TJSCustomAsyncItem *item;

	item = TJSCustomManager_LocateItem(self, in_pix);
	TJSCustomAsyncInfo_Delete(item->fAsyncInfo);
	TJSCustomManager_UnlocateItem(self, in_pix);

	TJSCustomManager_RemoveItem(self, in_pix);
}

slim_pix
TJSCustomManager_FindAsyncInfo(TJSCustomManager *self, slim_int in_index)
{
	TJSCustomAsyncItem *item;
	slim_pix pix;

	pix = TJSCustomManager_FirstChild(self, self->fAsyncInfoRoot);
	while (pix != slim_pix_nil) {
		item = TJSCustomManager_LocateItem(self, pix);
		if (item->fIndex == in_index) {
			TJSCustomManager_UnlocateItem(self, pix);
			return pix;
		}
		TJSCustomManager_UnlocateItem(self, pix);
		pix = TJSCustomManager_NextItem(self, pix);
	}

	return slim_pix_nil; /* not found */
}

TJSCustomAsyncInfo
TJSCustomManager_AsyncInfo(TJSCustomManager *self, slim_pix in_pix)
{
	TJSCustomAsyncItem *item;
	TJSCustomAsyncInfo info;

	item = TJSCustomManager_LocateItem(self, in_pix);
	info = item->fAsyncInfo;
	TJSCustomManager_UnlocateItem(self, in_pix);

	return info;
}

slim_int
TJSCustomManager_AsyncInfoIndex(TJSCustomManager *self, slim_pix in_pix)
{
	TJSCustomAsyncItem *item;
	slim_int index;

	item = TJSCustomManager_LocateItem(self, in_pix);
	index = item->fIndex;
	TJSCustomManager_UnlocateItem(self, in_pix);

	return index;
}

void
TJSCustomManager_RemoveMarkItem(TJSCustomManager *self, slim_pix in_pix)
{
	TJSCustomManager_RemoveItem(self, in_pix);
}

static void
TJSCustomManager_RemoveMarkItems(TJSCustomManager *self)
{
	slim_pix pix, next;

	pix = TJSCustomManager_FirstChild(self, self->fMarkRoot);
	while (pix != slim_pix_nil) {
		next = TJSCustomManager_NextItem(self, pix);
		TJSCustomManager_RemoveMarkItem(self, pix);
		pix = next;
	}

	TJSCustomManager_RemoveItem(self, self->fMarkRoot);
}

slim_pix
TJSCustomManager_AddMarkItem(TJSCustomManager *self, TJSCustomMarkItem *in_item)
{
	slim_pix pix;
	TJSCustomMarkItem *item;

	pix = TJSCustomManager_NewItem(self, sizeof(TJSCustomMarkItem));
	if (pix == slim_pix_nil) {
		return slim_pix_nil;
	}

	item = TJSCustomManager_LocateItem(self, pix);
	item->fJSObject = in_item->fJSObject;
	item->fPane = in_item->fPane;
	item->fNeedMark = slim_true;
	TJSCustomManager_UnlocateItem(self, pix);

	TJSCustomManager_ChainChildLast(self, self->fMarkRoot, pix);

	return pix;
}

TJSObject
TJSCustomManager_MarkItemObject(TJSCustomManager *self, slim_pix in_pix)
{
	TJSCustomMarkItem *item;
	TJSObject obj;

	item = TJSCustomManager_LocateItem(self, in_pix);
	obj = item->fJSObject;
	TJSCustomManager_UnlocateItem(self, in_pix);

	return obj;
}

slim_int
TJSCustomManager_AddExceptionItem(TJSCustomManager *self, slim_int in_object_type, TJSCustomNewErrorObjectProc in_proc)
{
	TJSCustomExceptionItem *item;
	slim_pix pix;

	pix = TJSCustomManager_NewItem(self, sizeof(TJSCustomExceptionItem));
	if (pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}

	item = TJSCustomManager_LocateItem(self, pix);
	item->fObjectType = in_object_type;
	item->fNewErrorObjectProc = in_proc;
	TJSCustomManager_UnlocateItem(self, pix);

	TJSCustomManager_ChainChildLast(self, self->fSecurityExceptionRoot, pix);

	return SLIM_E_OK;
}

void
TJSCustomManager_RemoveExceptionItem(TJSCustomManager *self, slim_pix in_pix)
{
	TJSCustomManager_RemoveItem(self, in_pix);
}

static void
TJSCustomManager_RemoveExceptionItems(TJSCustomManager *self)
{
	slim_pix pix, next;

	pix = TJSCustomManager_FirstChild(self, self->fSecurityExceptionRoot);
	while (pix != slim_pix_nil) {
		next = TJSCustomManager_NextItem(self, pix);
		TJSCustomManager_RemoveExceptionItem(self, pix);
		pix = next;
	}

	TJSCustomManager_RemoveItem(self, self->fSecurityExceptionRoot);
}

static slim_pix
TJSCustomManager_NewCustomMethod(TJSCustomManager *self, TJSCustomMethodInfo *in_info)
{
	slim_int i;
	slim_pix pix;
	slim_handle devicecap_list;
	TFixedString name, feature;
	TJSCustomProperty_Method *property;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	TFixedString *devicecap;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	SLIM_ASSERT(in_info->fName != slim_nil);

	name = slim_nil;
	feature = slim_nil;
	devicecap_list = slim_nil;

	name = FixedString_NewCS(in_info->fName);
	if (name == slim_nil) {
		goto error_exit;
	}

	if (in_info->fFeature) {
		feature = FixedString_NewCS(in_info->fFeature);
		if (feature == slim_nil) {
			goto error_exit;
		}
	}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (in_info->fDeviceCaps > 0) {
		devicecap_list = slim_handle_zeroalloc(sizeof(TFixedString) * in_info->fDeviceCaps);
		if (devicecap_list == slim_nil) {
			goto error_exit;
		}
		devicecap = slim_handle_lock(devicecap_list);
		for (i = 0; i < in_info->fDeviceCaps; i++) {
			SLIM_ASSERT(in_info->fDeviceCap[i] != slim_nil);
			if (in_info->fDeviceCap[i] == slim_nil) {
				/* for safety */
				slim_handle_unlock(devicecap_list);
				goto error_exit;
			}
			*devicecap = URLString_NewCS(in_info->fDeviceCap[i]);
			if (*devicecap == slim_nil) {
				slim_handle_unlock(devicecap_list);
				goto error_exit;
			}
			devicecap++;
		}
		slim_handle_unlock(devicecap_list);
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

	pix = TJSCustomManager_NewItem(self, sizeof(TJSCustomProperty_Method));
	if (pix == slim_pix_nil) {
		goto error_exit;
	}

	property = TJSCustomManager_LocateItem(self, pix);
	property->fType = SLIM_JSCUSTOMPROPERTY_TYPE_METHOD;
	property->fFlag = in_info->fFlag;
	property->fName = name;
	property->fArgs = in_info->fArgs;
	for (i = 0; i < in_info->fArgs; i++) {
		property->fArgType[i] = in_info->fArgType[i];
	}
	property->fReturnType = in_info->fReturnType;
	property->fInvokeProc = in_info->fInvokeProc;
	property->fFeature = feature;
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	property->fDeviceCaps = in_info->fDeviceCaps;
	property->fDeviceCapList = devicecap_list;
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	TJSCustomManager_UnlocateItem(self, pix);

	return pix;

error_exit:
#ifdef SLIM_CONFIG_USE_BONDI_SECURITY
	if (devicecap_list != slim_nil) {
		devicecap = slim_handle_locate(devicecap_list);
		for (i = 0; i < in_info->fDeviceCaps; i++) {
			SLIM_ASSERT(*devicecap != slim_nil);
			TURLString_Delete(*devicecap);
			devicecap++;
		}
		slim_handle_unlocate(devicecap_list);
	}
#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */
	if (feature != slim_nil) {
		TFixedString_Delete(feature);
	}
	if (name != slim_nil) {
		TFixedString_Delete(name);
	}
	return slim_pix_nil;
}

static slim_pix
TJSCustomManager_NewCustomAttribute(TJSCustomManager *self, TJSCustomAttributeInfo *in_info)
{
	slim_pix pix;
	TFixedString name, feature;
	TJSCustomProperty_Attribute *property;

	name = FixedString_NewCS(in_info->fName);
	if (name == slim_nil) {
		return slim_pix_nil;
	}

	feature = slim_nil;
	if (in_info->fFeature) {
		feature = FixedString_NewCS(in_info->fFeature);
		if (feature == slim_nil) {
			TFixedString_Delete(name);
			return slim_pix_nil;
		}
	}

	pix = TJSCustomManager_NewItem(self, sizeof(TJSCustomProperty_Attribute));
	if (pix == slim_pix_nil) {
		if (feature != slim_nil) {
			TFixedString_Delete(feature);
		}
		TFixedString_Delete(name);
		return slim_pix_nil;
	}

	property = TJSCustomManager_LocateItem(self, pix);
	property->fType = SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE;
	property->fFlag = in_info->fFlag;
	property->fName = name;
	property->fValueType = in_info->fValueType;
	property->fGetterProc = in_info->fGetterProc;
	property->fSetterProc = in_info->fSetterProc;
	property->fFeature = feature;
	TJSCustomManager_UnlocateItem(self, pix);

	return pix;
}

slim_int
TJSCustomManager_AddCustomObjectProperty(TJSCustomManager *self, slim_pix in_object_pix,
	TJSCustomObjectInfo *in_info)
{
	slim_int i;
	slim_pix pix;

	SLIM_ASSERT(in_object_pix != slim_pix_nil);

	/*
	 * @todo  before adding, we must check whether there is a property which has the same name.
	 */

	for (i = 0; i < in_info->fMethods; i++) {
		pix = TJSCustomManager_NewCustomMethod(self, &in_info->fMethodList[i]);
		if (pix == slim_pix_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomManager_ChainChildLast(self, in_object_pix, pix);
	}

	for (i = 0; i < in_info->fAttributes; i++) {
		pix = TJSCustomManager_NewCustomAttribute(self, &in_info->fAttributeList[i]);
		if (pix == slim_pix_nil) {
			return SLIM_E_NOMEM;
		}
		TJSCustomManager_ChainChildLast(self, in_object_pix, pix);
	}

	return SLIM_E_OK;
}

slim_int
TJSCustomManager_AddCustomObject(TJSCustomManager *self, slim_pix in_parent_pix, slim_char *in_name,
	slim_int in_len, TJSCustomObjectInfo *in_info, slim_int in_obj_type)
{
	slim_int result;
	slim_pix pix;
	TFixedString name, object_name, feature;
	TJSCustomProperty *property;

	SLIM_ASSERT(in_parent_pix != slim_pix_nil);
	SLIM_ASSERT(in_name != slim_nil && in_len > 0);
	SLIM_ASSERT(in_info != slim_nil);

	name = slim_nil;
	object_name = slim_nil;
	feature = slim_nil;

	name = FixedString_NewSS(in_name, in_len);
	if (name == slim_nil) {
		goto error_exit;
	}

	object_name = FixedString_NewCS(in_info->fName);
	if (object_name == slim_nil) {
		goto error_exit;
	}

	if (in_info->fFeature != slim_nil) {
		feature = URLString_NewCS(in_info->fFeature);
		if (feature == slim_nil) {
			goto error_exit;
		}
	}

	pix = TJSCustomManager_NewItem(self, sizeof(TJSCustomProperty_Object));
	if (pix == slim_pix_nil) {
		goto error_exit;
	}

	property = TJSCustomManager_LocateItem(self, pix);
	property->uObject.fType = SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT;
	property->uObject.fFlag = in_info->fFlag;
	property->uObject.fName = name;
	property->uObject.fObjectType = in_obj_type;
	property->uObject.fObjectName = object_name;
	property->uObject.fNewProc = in_info->fNewProc;
	property->uObject.fDeleteProc = in_info->fDeleteProc;
	property->uObject.fUserData = in_info->fUserData;
	property->uObject.fFeature = feature;
	property->uObject.fReferableFromGlobal = in_info->fReferableFromGlobal;
	TJSCustomManager_UnlocateItem(self, pix);

	TJSCustomManager_ChainChildLast(self, in_parent_pix, pix);

	result = TJSCustomManager_AddCustomObjectProperty(self, pix, in_info);
	if (result == SLIM_E_NOMEM) {
		/* name and object_name are freed in TJSCustomManager_DeleteCustomObject() */
		TJSCustomManager_RemoveProperties(self, pix);
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;

error_exit:
	if (feature != slim_nil) {
		TFixedString_Delete(feature);
		feature = slim_nil;
	}
	if (object_name != slim_nil) {
		TFixedString_Delete(object_name);
		object_name = slim_nil;
	}
	if (name != slim_nil) {
		TFixedString_Delete(name);
		name = slim_nil;
	}
	return SLIM_E_NOMEM;
}

static slim_bool
TJSCustomManager_CheckPath(TJSCustomManager *self, slim_char *in_s, slim_int in_len,
	slim_pix *inout_pix)
{
	slim_bool found;
	slim_pix pix;
	TJSCustomProperty *property;

	SLIM_ASSERT(inout_pix != slim_nil);

	if (in_s == slim_nil || in_len <= 0) {
		return slim_false;
	}

	pix = *inout_pix;

	if (pix == slim_pix_nil) {
		pix = self->fCustomObjRoot;
		if (slim_ss_streq_cs(in_s, in_len, SLIM_T("window"))) {
			*inout_pix = self->fCustomObjRoot;
			return slim_true;
		}
	}

	found = slim_false;
	pix = TJSCustomManager_FirstChild(self, pix);
	while (pix != slim_pix_nil) {
		property = TJSCustomManager_LocateItem(self, pix);
		if (property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT ||
			property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_ROOT) {
			found = TFixedString_EqualSS(property->uCommon.fName, in_s, in_len);
		}
		TJSCustomManager_UnlocateItem(self, pix);
		if (found) {
			*inout_pix = pix;
			return slim_true;
		}
		pix = TJSCustomManager_NextItem(self, pix);
	}

	return slim_false;
}

slim_bool
TJSCustomManager_CheckPermission(TJSCustomManager *self, TWidget in_widget, TJSCustomProperty *in_property, slim_pix in_property_pix,
						   TFixedString in_name, slim_int *out_permission)
{
	slim_bool ok;
	slim_int result;
	slim_pix property_pix;

	ok = slim_true;
	result = SLIM_E_OK;
	*out_permission = SLIM_WIDGET_SECURITYPOLICY_PERMISSION_PROHIBIT;

	if (in_property->uCommon.fFlag & SLIM_JSCUTOMPROPERTY_FLAG_IGNORE_POLICY) {
		*out_permission = SLIM_WIDGET_SECURITYPOLICY_PERMISSION_ALLOW;
		return ok;
	}
	property_pix = slim_pix_nil;
	switch (in_property->uCommon.fType) {
	case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
		property_pix = in_property_pix;
	case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
	case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
		SLIM_ASSERT(in_property->uCommon.fFeature);
		result = TWidget_CheckSecurityPolicyByProperty(in_widget, in_property->uCommon.fFeature, self,
															property_pix, slim_nil, 0, out_permission);
		break;
	default:
		SLIM_ASSERT(slim_false);
		ok = slim_false;
		break;
	}
	if (result != SLIM_E_OK) {
		ok = slim_false;
	}
	return ok;
}

slim_bool
TJSCustomManager_Initialize(TJSCustomManager *self, TDataArena *in_arena, TJSClass *in_js_class)
{
	TJSCustomProperty_Root *root;
	slim_pix pix;

	/*
	 * Set the following member variables before calling APIs of TJSCustomManager
	 */
	self->fArena = in_arena;

	pix = TJSCustomManager_NewItem(self, sizeof(TJSCustomProperty_Root));
	if (pix == slim_pix_nil) {
		return slim_false;
	}

	root = TJSCustomManager_LocateItem(self, pix);
	root->fType = SLIM_JSCUSTOMPROPERTY_TYPE_ROOT;
	root->fName = slim_nil;
	TJSCustomManager_UnlocateItem(self, pix);

	self->fCustomObjRoot = pix;

	pix = TJSCustomManager_NewItem(self, 1);
	if (pix == slim_pix_nil) {
		TJSCustomManager_RemoveItem(self, self->fCustomObjRoot);
		return slim_false;
	}

	self->fAsyncInfoRoot = pix;
	self->fNextAsyncItemIdex = 0;

	pix = TJSCustomManager_NewItem(self, 1);
	if (pix == slim_pix_nil) {
		TJSCustomManager_RemoveItem(self, self->fCustomObjRoot);
		TJSCustomManager_RemoveItem(self, self->fAsyncInfoRoot);
		return slim_false;
	}

	self->fMarkRoot = pix;

	pix = TJSCustomManager_NewItem(self, 1);
	if (pix == slim_pix_nil) {
		TJSCustomManager_RemoveItem(self, self->fMarkRoot);
		TJSCustomManager_RemoveItem(self, self->fCustomObjRoot);
		TJSCustomManager_RemoveItem(self, self->fAsyncInfoRoot);
		return slim_false;
	}

	self->fSecurityExceptionRoot = pix;

	JSCustomMarkObject_Initialize(&self->fObjectClass, in_js_class);

	return slim_true;
}

void
TJSCustomManager_Finalize(TJSCustomManager *self)
{
	JSCustomMarkObject_Finalize(&self->fObjectClass);
	TJSCustomManager_RemoveMarkItems(self);
	TJSCustomManager_RemoveAsyncInfos(self);
	TJSCustomManager_RemoveExceptionItems(self);
	TJSCustomManager_RemoveProperties(self, self->fCustomObjRoot);
}

slim_int
TJSCustomManager_RegisterProperty(TJSCustomManager *self, slim_char *in_path,
	TJSCustomObjectInfo *in_info)
{
	slim_pix pix;
	slim_split_ss path[2];
	slim_int obj_type;

	pix = slim_pix_nil;
	path[0].s = in_path;
	path[0].len = slim_strlen(in_path);
	path[1].s = slim_nil;
	path[1].len = 0;

	while (slim_splboth_char(path, SLIM_C('.'))) {
		if (!TJSCustomManager_CheckPath(self, path[1].s, path[1].len, &pix)) {
			return SLIM_E_INVAL;
		}
	}

	if (path[1].s == slim_nil || path[1].len <= 0) {
		return SLIM_E_INVAL;
	}

	SLIM_ASSERT(pix != slim_pix_nil);
	if (pix == slim_pix_nil) {
		return SLIM_E_INVAL;
	}
	SLIM_ASSERT(pix != self->fCustomObjRoot);
	obj_type = TJSCustomManager_GetObjectType(self, pix);

	return TJSCustomManager_AddCustomObject(self, pix, path[1].s, path[1].len, in_info, obj_type);
}

slim_int
TJSCustomManager_GetObjectType(TJSCustomManager *self, slim_pix in_object_pix)
{
	TJSCustomProperty_Object *property_obj;
	slim_int type;

	SLIM_ASSERT(in_object_pix != slim_pix_nil);

	property_obj = TJSCustomManager_LocateItem(self, in_object_pix);
	SLIM_ASSERT(property_obj->fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT);
	type = property_obj->fObjectType;
	TJSCustomManager_UnlocateItem(self, in_object_pix);

	return type;
}

slim_pix
TJSCustomManager_FindProperty(TJSCustomManager *self, slim_pix in_object_pix, TFixedString in_name)
{
	slim_bool found;
	slim_pix pix;
	TJSCustomProperty_Object *property_obj;
	TJSCustomProperty *property;

#ifdef SLIM_CONFIG_DEBUG
	if (in_object_pix != slim_pix_nil) {
		property = TJSCustomManager_LockItem(self, in_object_pix);
		SLIM_ASSERT(property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT ||
					property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_ROOT);
		TJSCustomManager_UnlockItem(self, in_object_pix);
	}
#endif

	if (in_object_pix == slim_pix_nil) {
		pix = TJSCustomManager_FirstChild(self, self->fCustomObjRoot);
	} else {
		pix = TJSCustomManager_FirstChild(self, in_object_pix);
	}

	while (pix != slim_pix_nil) {
		property = TJSCustomManager_LockItem(self, pix);
		found = TFixedString_EqualFS(property->uCommon.fName, in_name);
		if (!found) {
			TJSCustomManager_UnlockItem(self, pix);
			pix = TJSCustomManager_NextItem(self, pix);
			continue;
		}
		if (property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT) {
			property_obj = (TJSCustomProperty_Object *)property;
			if (!property_obj->fReferableFromGlobal) {
				TJSCustomManager_UnlockItem(self, pix);
				return slim_pix_nil;
			}
		}
		TJSCustomManager_UnlockItem(self, pix);
		return pix;
	}

	return slim_pix_nil;
}

#ifdef SLIM_CONFIG_LOOM
slim_pix
TJSCustomManager_FindPropertyWSS(TJSCustomManager *self, slim_pix in_object_pix, sii_wchar *in_name, slim_int in_len)
{
	slim_bool found;
	slim_pix pix;
	TJSCustomProperty *property;
	slim_char *name;

#ifdef SLIM_CONFIG_DEBUG
	if (in_object_pix != slim_pix_nil) {
		property = TJSCustomManager_LockItem(self, in_object_pix);
		SLIM_ASSERT(property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT ||
			property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_ROOT);
		TJSCustomManager_UnlockItem(self, in_object_pix);
	}
#endif
	
	if (in_object_pix == slim_pix_nil) {
		pix = TJSCustomManager_FirstChild(self, self->fCustomObjRoot);
	} else {
		pix = TJSCustomManager_FirstChild(self, in_object_pix);
	}
	
	while (pix != slim_pix_nil) {
		property = TJSCustomManager_LockItem(self, pix);
		name = TFixedString_Locate(property->uCommon.fName);
		found = (TFixedString_Length(property->uCommon.fName) == in_len);
		found = found && (0 == slim_strncmp_wchar_and_char(in_name, name, in_len));
		TFixedString_Unlocate(property->uCommon.fName);
		if (!found) {
			TJSCustomManager_UnlockItem(self, pix);
			pix = TJSCustomManager_NextItem(self, pix);
			continue;
		}
		TJSCustomManager_UnlockItem(self, pix);
		return pix;
	}
	
	return slim_pix_nil;
}
#endif /* SLIM_CONFIG_LOOM */

static slim_pix
TJSCustomManager_FindPropertySSX(TJSCustomManager *self, slim_pix in_object_pix, slim_char *in_name, slim_int in_len)
{
	slim_bool found;
	slim_pix pix;
	TJSCustomProperty *property;

#ifdef SLIM_CONFIG_DEBUG
	if (in_object_pix != slim_pix_nil) {
		property = TJSCustomManager_LockItem(self, in_object_pix);
		SLIM_ASSERT(property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT ||
					property->uCommon.fType == SLIM_JSCUSTOMPROPERTY_TYPE_ROOT);
		TJSCustomManager_UnlockItem(self, in_object_pix);
	}
#endif

	if (in_object_pix == slim_pix_nil) {
		pix = TJSCustomManager_FirstChild(self, self->fCustomObjRoot);
	} else {
		pix = TJSCustomManager_FirstChild(self, in_object_pix);
	}

	while (pix != slim_pix_nil) {
		property = TJSCustomManager_LockItem(self, pix);
		found = TFixedString_EqualCS(property->uCommon.fName, in_name);
		TJSCustomManager_UnlockItem(self, pix);
		if (found) {
			break;
		}
		pix = TJSCustomManager_NextItem(self, pix);
	}

	return pix;
}

slim_pix
TJSCustomManager_FindPropertyCS(TJSCustomManager *self, slim_pix in_object_pix, slim_char *in_path)
{
	slim_pix pix;
	slim_split_ss path[2];

	pix = in_object_pix;
	path[0].s = in_path;
	path[0].len = slim_strlen(in_path);
	path[1].s = slim_nil;
	path[1].len = 0;

	while (slim_splboth_char(path, SLIM_C('.'))) {
		if (!TJSCustomManager_CheckPath(self, path[1].s, path[1].len, &pix)) {
			return slim_pix_nil;
		}
	}

	if (path[1].s == slim_nil || path[1].len <= 0) {
		return slim_pix_nil;
	}

	return TJSCustomManager_FindPropertySSX(self, pix, path[1].s, path[1].len);
}

void
TJSCustomManager_GetProperty(TJSCustomManager *self, slim_pix in_pix,
	TJSCustomProperty *out_property)
{
	TJSCustomProperty *property;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	property = TJSCustomManager_LockItem(self, in_pix);
	switch (property->uCommon.fType) {
	case SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT:
		slim_memcpy(out_property, property, sizeof(TJSCustomProperty_Object));
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_METHOD:
		slim_memcpy(out_property, property, sizeof(TJSCustomProperty_Method));
		break;
	case SLIM_JSCUSTOMPROPERTY_TYPE_ATTRIBUTE:
		slim_memcpy(out_property, property, sizeof(TJSCustomProperty_Attribute));
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TJSCustomManager_UnlockItem(self, in_pix);
}

slim_opaque
TJSCustomManager_ObjectUserData(TJSCustomManager *self, slim_pix in_object_pix)
{
	slim_opaque user_data;
	TJSCustomProperty_Object *property;

	SLIM_ASSERT(in_object_pix != slim_pix_nil);

	property = TJSCustomManager_LocateItem(self, in_object_pix);
	SLIM_ASSERT(property->fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT);
	user_data = property->fUserData;
	TJSCustomManager_UnlocateItem(self, in_object_pix);

	return user_data;
}

slim_opaque
TJSCustomManager_ObjectUserDataByMethod(TJSCustomManager *self, slim_pix in_pix)
{
	TJSCustomProperty_Method *method;
	slim_pix object_pix;

	SLIM_ASSERT(in_pix != slim_pix_nil);

	method = TJSCustomManager_LocateItem(self, in_pix);
	SLIM_ASSERT(method->fType == SLIM_JSCUSTOMPROPERTY_TYPE_METHOD);
	object_pix = TJSCustomManager_ParentItem(self, in_pix);
	SLIM_ASSERT(object_pix != slim_pix_nil);
	TJSCustomManager_UnlocateItem(self, in_pix);

	return TJSCustomManager_ObjectUserData(self, object_pix);
}

slim_opaque
TJSCustomManager_ObjectUserDataCS(TJSCustomManager *self, slim_pix in_object_pix, slim_char *in_path)
{
	slim_opaque user_data;
	TJSCustomProperty_Object *property;
	slim_pix pix;

	pix = TJSCustomManager_FindPropertyCS(self, in_object_pix, in_path);
	property = TJSCustomManager_LocateItem(self, pix);
	SLIM_ASSERT(property->fType == SLIM_JSCUSTOMPROPERTY_TYPE_OBJECT);
	user_data = property->fUserData;
	TJSCustomManager_UnlocateItem(self, pix);

	return user_data;
}

#ifdef SLIM_CONFIG_USE_BONDI_SECURITY

slim_int
TJSCustomManager_CheckSecurityPolicy(TJSCustomManager *self, TWidget in_widget, slim_pix in_method_pix,
									 TJSCustomValue *in_argv, slim_int in_argc, slim_int *out_policy)
{
	TURLString feature;
	slim_int result;
	TJSCustomProperty_Method *property;

	/* get feature */
	property = TJSCustomManager_LocateItem(self, in_method_pix);
	SLIM_ASSERT(property->fType == SLIM_JSCUSTOMPROPERTY_TYPE_METHOD);
	feature = property->fFeature;
	TJSCustomManager_UnlocateItem(self, in_method_pix);
	
	if (feature == slim_nil) {
		*out_policy = SLIM_BONDI_SECURITYPOLICY_PERMIT;
		return SLIM_E_OK;
	}
	result = TWidget_CheckSecurityPolicyByProperty(in_widget, feature, self, in_method_pix, in_argv, in_argc, out_policy);

	return result;
}

#endif /* SLIM_CONFIG_USE_BONDI_SECURITY */

#else
typedef slim_int avoid_compile_error;
#endif /* SLIM_CONFIG_USE_JS_CUSTOM */
