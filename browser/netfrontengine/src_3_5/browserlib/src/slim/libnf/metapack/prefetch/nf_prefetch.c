/*
	nf_prefetch.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file nf_prefetch.c
 * @brief This file can use prefetching.
 */
#include <slim/libwww.h>
#include <slim/nf/metapack/metapack.h>

#ifdef SLIM_CONFIG_USE_PREFETCH

/**
 * Check URL and return PrefetchItem pix.
 */
static slim_pix
TPrefetchManager_SameURLItemPix(TPrefetchManager *self, TURLString in_url)
{
	TPrefetchItem *item;
	slim_pix pix;

	pix = TSpecList_First(&self->fItemList);
	while (pix != slim_pix_nil) {
		item = TSpecList_LockItem(&self->fItemList, pix);
		if (TURLString_EqualUS(item->fURL, in_url)) {
			TSpecList_UnlockItem(&self->fItemList, pix);
			return pix;
		}
		TSpecList_UnlockItem(&self->fItemList, pix);
		pix = TSpecList_Next(&self->fItemList, pix);
	}
	return slim_pix_nil;
}

/**
 *
 */
static slim_bool
TPrefetchManager_DefaultIsValidURL(TBrowser *in_browser, TURLString in_url)
{
	slim_bool ok;
	ok = TURLString_IsHTTP(in_url);
	return ok;
}

/**
 * Append PrefetchItem or Reference Counter up.
 */
static void
TPrefetchManager_AppendItem(TPrefetchManager *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	TPrefetchItem new_item, *exist_item;
	TPrefetchListHolder item_holder;
	TPrefetchListItem list_item;
	TURLString url1, url2;
	slim_bool ok;
	slim_int err;
	slim_pix pix;

	ok = TPrefetchListHolder_InitByPane(&item_holder, in_pane);
	/* TODO: disregard of no memory in prefetch */
	if (!ok) {
		return;
	}
	TPrefetchListHolder_GetItem(&item_holder, in_pix, &list_item);
	url1 = TPrefetchListItem_URL(&list_item);
	TPrefetchListHolder_Tidy(&item_holder);
	SLIM_ASSERT(self->fIsValidURLProc);
	ok = (*self->fIsValidURLProc)(self->fBrowser, url1);
	if (!ok) {
		return;
	}
	err = TURLString_MakeURLWithoutFragment(url1, TBrowser_URLSchemeInfoClass(self->fBrowser), &url2);
	/* TODO: disregard of no memory in prefetch */
	if (err != SLIM_E_OK) {
		return;
	}
	pix = TPrefetchManager_SameURLItemPix(self, url2);
	if (pix != slim_pix_nil) {
		TURLString_Delete(url2);
		exist_item = TSpecList_LocateItem(&self->fItemList, pix);
		exist_item->fRefCount++;
		TSpecList_UnlocateItem(&self->fItemList, pix);
	} else {
		new_item.fURL = url2;
		err = TURLString_MakeURLWithoutUserinfo(TBrowserPane_URL(in_pane), &new_item.fReferer);
		if (err != SLIM_E_OK) {
			TURLString_Delete(url2);
			return;
		}
		new_item.fCharSet = TBrowserPane_InternalCharSet(in_pane);
		new_item.fRefCount = 1;
		new_item.fState = SLIM_PREFETCH_READY;
		new_item.fMetaContentPix = slim_pix_nil;
		pix = TSpecList_Append(&self->fItemList, &new_item);
		/* TODO: disregard of no memory in prefetch */
		if (pix == slim_pix_nil) {
			TURLString_Delete(url2);
			TURLString_Delete(new_item.fReferer);
			return;
		}
	}
}

/**
 * This function removes PrefetchItem, if reference counter equals 0.
 * Or reference counter down, if PrefetchItem has same URL.
 */
static void
TPrefetchManager_RemoveItem(TPrefetchManager *self, TBrowserPane *in_pane, slim_pix in_pix)
{
	TPrefetchItem *item;
	TPrefetchListHolder item_holder;
	TPrefetchListItem list_item;
	TURLString url1, url2;
	slim_int ref_count, err;
	slim_bool ok;
	slim_pix pix;

	ok = TPrefetchListHolder_InitByPane(&item_holder, in_pane);
	/* TODO: disregard of no memory in prefetch */
	if (!ok) {
		return;
	}
	TPrefetchListHolder_GetItem(&item_holder, in_pix, &list_item);
	url1 = TPrefetchListItem_URL(&list_item);
	TPrefetchListHolder_Tidy(&item_holder);
	err = TURLString_MakeURLWithoutFragment(url1, TBrowser_URLSchemeInfoClass(self->fBrowser), &url2);
	/* TODO: disregard of no memory in prefetch */
	if (err != SLIM_E_OK) {
		return;
	}
	pix = TPrefetchManager_SameURLItemPix(self, url2);
	if (pix != slim_pix_nil) {
		item = TSpecList_LocateItem(&self->fItemList, pix);
		item->fRefCount--;
		ref_count = item->fRefCount;
		SLIM_ASSERT(ref_count >= 0);
		TSpecList_UnlocateItem(&self->fItemList, pix);
		if (ref_count == 0) {
			item = TSpecList_LocateItem(&self->fItemList, pix);
			TURLString_Delete(item->fURL);
			TURLString_Delete(item->fReferer);
			TSpecList_UnlocateItem(&self->fItemList, pix);
			TSpecList_Remove(&self->fItemList, pix);
		}
	}
	TURLString_Delete(url2);
}

/**
 * get URL with callback
 * This callback function is set by TBrowser_SetNotifyProcLinkPrefetchDetection.
 */
SLIM_API void
TPrefetchManager_MakePrefetchItem(slim_opaque in_notifier, slim_pix in_pix, slim_int in_item_num, 
						slim_int in_operation, slim_opaque in_userdata)
{
	TPrefetchManager *self;

	self = (TPrefetchManager *)in_userdata;
	switch (in_operation) {
	case SLIM_METAINFO_NTFY_ADD:
		TPrefetchManager_AppendItem(self, (TBrowserPane *)in_notifier, in_pix);
		break;
	case SLIM_METAINFO_NTFY_REMOVE:
		TPrefetchManager_RemoveItem(self, (TBrowserPane *)in_notifier, in_pix);
		break;
	case SLIM_METAINFO_NTFY_UPDATE:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

/**
 * Add http header. If success added http header, this function returns SLIM_E_OK.
 * This function is callback, when request content was just made.
 */
static slim_int
TPrefetchManager_DefaultPrepareRequest(TMetaObjectPool *in_meta_obj_pool, slim_pix in_pix)
{
	TMetaObject obj;
	slim_int err;

	obj = TMetaObjectPool_GetMetaObject(in_meta_obj_pool, in_pix, slim_nil);
	err = TMetaObject_AddHTTPHeader(obj, SLIM_PREFETCH_DEFAULT_NAME, SLIM_PREFETCH_DEFAULT_NAME_LEN,
		SLIM_PREFETCH_DEFAULT_VALUE, SLIM_PREFETCH_DEFAULT_VALUE_LEN);

	return err;
}

/**
 * expires check
 */
static void
TPrefetchManager_SetExpires(TPrefetchManager *self, TMetaObjectPool *in_meta_obj_pool, slim_pix in_pix)
{
	TMetaContent meta_cont;
	TContent content;
	slim_time time;
	slim_int type;
	slim_bool ok = slim_false;

	meta_cont = (TMetaContent)TMetaObjectPool_GetMetaObject(in_meta_obj_pool, in_pix, slim_nil);
	content = TMetaContent_Content(meta_cont);
	if (!content) {
		return;
	}
	TContent_Expires(content, &type, &time);
	if (type == SLIM_CONTENT_EXPIRE_NONE) {
		ok = slim_time_currenttime(&time);
	}
	if (!ok) {
		return;
	}
	slim_time_offset_sec(&time, self->fExpiresTime);
	TContentSpec_SetExpiresX(TContent_ContentSpec(content), SLIM_CONTENT_EXPIRE_VALID, &time);
}

/**
 * This function makes request contents. If it made request contents, returns SLIM_E_OK.
 */
static slim_int
TPrefetchManager_MakeRequestContent(TPrefetchManager *self, slim_pix in_pix)
{
	slim_int err, len, req_flag, chset;
	slim_char *url;
	slim_pix pix;
	TPrefetchItem *item;

	req_flag = SLIM_CONTENT_CACHE_USEDEFAULT | SLIM_CONTENT_BY_USER;

	item = TSpecList_LockItem(&self->fItemList, in_pix);
	url = TURLString_Lock(item->fURL);
	len = TURLString_Length(item->fURL);
	chset = item->fCharSet;
	err = TMetaObjectPool_RequestMetaContent(&self->fMetaObjectPool, &self->fMetaContentClass, url,
		len, chset, req_flag, item->fReferer, (slim_opaque)slim_nil, &pix);
	TURLString_Unlock(item->fURL);
	TSpecList_UnlockItem(&self->fItemList, in_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	SLIM_ASSERT(self->fPrepareRequestProc);
	err = (*self->fPrepareRequestProc)(&self->fMetaObjectPool, pix);
	if (err != SLIM_E_OK) {
		TMetaObjectPool_RemoveMetaObject(&self->fMetaObjectPool, pix);
		return err;
	}
	item = TSpecList_LocateItem(&self->fItemList, in_pix);
	item->fMetaContentPix = pix;
	item->fState = SLIM_PREFETCH_REQUESTING;
	TSpecList_UnlocateItem(&self->fItemList, in_pix);
	return SLIM_E_OK;
}

/**
 * change prefetch state
 */
static void
TPrefetchManager_ChangeState(TPrefetchManager *self, slim_pix in_metaobj_pix, slim_int in_state)
{
	TPrefetchItem *item;
	slim_pix pix;

	pix = TSpecList_First(&self->fItemList);
	while (pix != slim_pix_nil) {
		item = TSpecList_LocateItem(&self->fItemList, pix);
		if (item->fMetaContentPix == in_metaobj_pix) {
			item->fState = in_state;
			TSpecList_UnlocateItem(&self->fItemList, pix);
			break;
		}
		TSpecList_UnlocateItem(&self->fItemList, pix);
		pix = TSpecList_Next(&self->fItemList, pix);
	}
}

/**
 * request & change state
 */
static slim_int
TPrefetchManager_RequestProgress(TPrefetchManager *self)
{
	slim_pix pix, next_pix;
	slim_int poll, sleep, min_sleep;
	TMetaObject meta_obj;
	poll = SLIM_POLL_DONE;
	min_sleep = SLIM_INT_MAX;

	pix = TMetaObjectPool_FirstObjectPix(&self->fMetaObjectPool);
	while (pix) {
		next_pix = TMetaObjectPool_NextObjectPix(&self->fMetaObjectPool, pix);
		meta_obj = TMetaObjectPool_GetMetaObject(&self->fMetaObjectPool, pix, slim_nil);
		poll = TMetaContent_Progress(meta_obj, &sleep);
		min_sleep = SLIM_MIN(min_sleep, sleep);

		if (poll == SLIM_POLL_DONE) {
			if (TMetaObject_CheckAborted(meta_obj)) {
				TPrefetchManager_ChangeState(self, pix, SLIM_PREFETCH_ABORTED);
			} else if (TMetaObject_CheckError(meta_obj)) {
				TPrefetchManager_ChangeState(self, pix, SLIM_PREFETCH_ERROR);
			} else if (TMetaObject_CheckComplete(meta_obj)) {
				TPrefetchManager_ChangeState(self, pix, SLIM_PREFETCH_COMPLETED);
				TPrefetchManager_SetExpires(self, &self->fMetaObjectPool, pix);
			} else {
				SLIM_ASSERT(slim_false);
			}
			TMetaObjectPool_RemoveMetaObject(&self->fMetaObjectPool, pix);
		} else if (poll == SLIM_POLL_ERROR) {
			/* disregard SLIM_POLL_ERROR in prefetch */
			TMetaObjectPool_RemoveMetaObject(&self->fMetaObjectPool, pix);
		}
		pix = next_pix;
	}

	return min_sleep;
}

/**
 * Checking prefetch state. If fState is SLIM_PREFETCH_READY, returns slim_false. The other pattern, returns slim_true.
 */
static slim_bool
TPrefetchManager_IsStateReady(TPrefetchManager *self, slim_pix in_pix)
{
	TPrefetchItem *item;
	slim_int state;

	item = TSpecList_LockItem(&self->fItemList, in_pix);
	state = item->fState;
	TSpecList_UnlockItem(&self->fItemList, in_pix);

	if (state == SLIM_PREFETCH_READY) {
		return slim_true;
	} else {
		return slim_false;
	}
}

/**
 * stop prefetching & delete SpecList & prefetch state changes SLIM_PREFETCH_READY.
 */
static void
TPrefetchManager_SuspendRequesting(TPrefetchManager *self)
{
	slim_pix pix, next_pix;
	TPrefetchItem *item;

	pix = TMetaObjectPool_FirstObjectPix(&self->fMetaObjectPool);
	while (pix) {
		next_pix = TMetaObjectPool_NextObjectPix(&self->fMetaObjectPool, pix);
		TMetaObjectPool_RemoveMetaObject(&self->fMetaObjectPool, pix);
		pix = next_pix;
	}
	pix = TSpecList_First(&self->fItemList);
	if (pix == slim_pix_nil) {
		return;
	}
	while (pix != slim_pix_nil) {
		item = TSpecList_LocateItem(&self->fItemList, pix);
		if (item->fState == SLIM_PREFETCH_REQUESTING) {
			item->fState = SLIM_PREFETCH_READY;
		}
		TSpecList_UnlocateItem(&self->fItemList, pix);
		pix = TSpecList_Next(&self->fItemList, pix);
	}
	return;
}

/**
 * TPrefetchManager_Initialize initializes TPrefetchManager.
 *
 * @param[in]	self		Pointer to the TPrefetchManager.
 * @param[in]	in_browser	Pointer to the TBrowser.
 *
 * @retval !slim_false	Succeeded
 * @retval slim_false	Failed
 */
SLIM_API slim_bool
TPrefetchManager_Initialize(TPrefetchManager *self, TBrowser *in_browser)
{
	slim_memset(self, 0, sizeof(TPrefetchManager));
	if (!TSpecList_Initialize(&self->fItemList, sizeof(TPrefetchItem))) {
		return slim_false;
	}
	if (!MetaContent_Initialize(&self->fMetaContentClass, in_browser)) {
		TSpecList_Finalize(&self->fItemList);
		return slim_false;
	}
	if (!TMetaObjectPool_Initialize(&self->fMetaObjectPool, in_browser)) {
		TSpecList_Finalize(&self->fItemList);
		MetaContent_Finalize(&self->fMetaContentClass);
		return slim_false;
	}
	self->fBrowser = in_browser;
	self->fExpiresTime = SLIM_PREFETCH_EXPIRES_TIME;
	self->fIsValidURLProc = TPrefetchManager_DefaultIsValidURL;
	/* fIsValidURLProc is set TPrefetchManager_DefaultIsValidURL. It's default.					*
	 * If you need to change process in URL, you implement callback function, and set it to use	*
	 * TPrefetchManager_SetIsValidURLProc.														*/
	self->fPrepareRequestProc = TPrefetchManager_DefaultPrepareRequest;
	/* TPrefetchManager_DefaultPrepareRequest is default callback. If you need add other HTTP header,	*
	 * you implement callback function, and set it to use TPrefetchManager_SetPrepareRequestProc.		*/
	TBrowser_SetNotifyProcLinkPrefetchDetection(in_browser, TPrefetchManager_MakePrefetchItem, (slim_opaque)self);
	return slim_true;
}

/**
 * TPrefetchManager_Finalize finalizes TPrefetchManager.
 *
 * @param[in]	self		Pointer to the TPrefetchManager.
 */
SLIM_API void
TPrefetchManager_Finalize(TPrefetchManager *self)
{
	TPrefetchItem *item;
	slim_pix pix;

	pix = TSpecList_First(&self->fItemList);
	while (pix != slim_pix_nil) {
		item = TSpecList_LockItem(&self->fItemList, pix);
		TURLString_Delete(item->fURL);
		TURLString_Delete(item->fReferer);
		TSpecList_UnlockItem(&self->fItemList, pix);
		pix = TSpecList_Next(&self->fItemList, pix);
	}
	TSpecList_Finalize(&self->fItemList);
	TMetaObjectPool_Finalize(&self->fMetaObjectPool);
	MetaContent_Finalize(&self->fMetaContentClass);
}

/**
 * TPrefetchManager_Progress prefetch.
 *
 * @param[in]	self			Pointer to the TPrefetchManager.
 *
 * @retval		sleep_time		Possible sleep time(ms).
 *
 * Get prefetch URL & request contents.
 */
SLIM_API slim_int
TPrefetchManager_Progress(TPrefetchManager *self)
{
	slim_pix pix, next_pix;
	slim_bool ok;
	slim_int err, sleep;

	sleep = SLIM_INT_MAX;
	if (TBrowser_NumOfProgressingWindows(self->fBrowser)) {
		TPrefetchManager_SuspendRequesting(self);
		return SLIM_INT_MAX;
	}

	sleep = TPrefetchManager_RequestProgress(self);

	pix = TSpecList_First(&self->fItemList);
	while (pix != slim_pix_nil) {
		next_pix = TSpecList_Next(&self->fItemList, pix);
		ok = TPrefetchManager_IsStateReady(self, pix);
		if (ok) {
			err = TPrefetchManager_MakeRequestContent(self, pix);
			if (err != SLIM_E_OK) {
				/* TODO: Post error, if return SLIM_E_NOMEM. */
				return SLIM_INT_MAX;
			}
		}
		pix = next_pix;
	}
	return sleep;
}

#endif
