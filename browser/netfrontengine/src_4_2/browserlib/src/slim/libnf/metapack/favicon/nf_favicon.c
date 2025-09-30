/*
	nf_favicon.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/nf/metapack/metapack.h>

#ifdef SLIM_CONFIG_USE_FAVICON

/* Utils */

static slim_int
TFaviconManager_MakeDefaultFaviconURL(TFaviconManager *self, TURLString in_url, TURLString *out_url)
{
	TURLString root_url, default_url;
	slim_int err, dummy;

	err = TURLString_MakeCanonicalRootURL(in_url, &self->fBrowser->fURLSchemeInfoClass, &root_url);
	if (err != SLIM_E_OK)
		return err;

	err = URLString_MakeAbsoluteURL(root_url, SLIM_T("/favicon.ico"), 12, self->fBrowser->fContentClass.fURLSchemeInfoClass, &default_url, &dummy);
	if (err != SLIM_E_OK)
		return err;

	TURLString_Delete(root_url);

	if(out_url)
		*out_url = default_url;

	return err;
}

static slim_bool
TFaviconManager_RedirectDefaultFavicon(TFaviconManager *self, slim_pix in_item_pix)
{
	slim_opaque userdata;
	TFaviconRequestCtx *req_ctx;
	TMetaObjectClass *obj_cls;
	TMetaObject meta_obj;
	iTMetaObject *iobj;
	TURLString redirect_url;
	slim_int err, req_flag, url_len;
	slim_char* url;

	meta_obj = TMetaObjectPool_GetMetaObject(&self->fMetaObjectPool, in_item_pix, &userdata);

	req_ctx = (TFaviconRequestCtx *)userdata;
	if (req_ctx->fIsRetry == slim_true)
		return slim_false;
	
	iobj = TMetaObject_Locate(meta_obj);
	obj_cls = iobj->fClass;
	TMetaObject_Unlocate(meta_obj);

	err = TFaviconManager_MakeDefaultFaviconURL(self, req_ctx->fRequestURL, &redirect_url);
	if (err != SLIM_E_OK)
		return slim_false;
	
	TURLString_Delete(req_ctx->fRequestURL);
	req_ctx->fRequestURL = redirect_url;
	req_ctx->fIsRetry = slim_true;
	req_flag = SLIM_CONTENT_CACHE_USEDEFAULT|SLIM_CONTENT_BY_USER;

	url = TURLString_Lock(req_ctx->fRequestURL);
	url_len = TURLString_Length(req_ctx->fRequestURL);
	err = TMetaObjectPool_RedirectMetaContent(&self->fMetaObjectPool, in_item_pix, obj_cls, url, url_len, req_ctx->fURLCharset, req_flag, slim_nil);
	TURLString_Unlock(req_ctx->fRequestURL);

	if (err != SLIM_E_OK)
		return slim_false;

	return slim_true;
}

static void
TFaviconRequestCtx_Initialize(TFaviconRequestCtx *self, TURLString in_url, slim_int in_charset, slim_opaque in_req_key)
{
	self->fRequestURL = URLString_NewUS(in_url);
	self->fURLCharset = in_charset;
	self->fRequestKey = in_req_key;
	self->fIsRetry = slim_false;
}

static void
TFaviconRequestCtx_Finalize(TFaviconRequestCtx *self)
{
	if (self->fRequestURL)
		TURLString_Delete(self->fRequestURL);
}

/* API */

SLIM_API slim_bool
TFaviconManager_Initialize(TFaviconManager *self, TBrowser *in_browser)
{
	slim_memset(self, 0, sizeof(TFaviconManager));
	self->fBrowser = in_browser;
	self->fNotifyCallback = slim_nil;
	self->fNotifyCallbackAux = (slim_opaque)slim_nil;
	MetaContent_Initialize(&self->fMetaContentClass, self->fBrowser);
	MetaImage_Initialize(&self->fMetaImageClass, self->fBrowser);
	MetaImage_RegisterStandardDecoders(&self->fMetaImageClass, self->fBrowser);

	return TMetaObjectPool_Initialize(&self->fMetaObjectPool, self->fBrowser);
}

SLIM_API void
TFaviconManager_Finalize(TFaviconManager *self)
{
	TFaviconManager_DeleteAllFavicon(self);
	SLIM_ASSERT(TMetaObjectPool_MetaObjects(&self->fMetaObjectPool) == 0);
	TMetaObjectPool_Finalize(&self->fMetaObjectPool);
	MetaImage_Finalize(&self->fMetaImageClass);
	MetaContent_Finalize(&self->fMetaContentClass);
}

slim_int
TFaviconManager_RequestFaviconX(TFaviconManager *self, TURLString in_favicon_url, slim_int in_charset, slim_int in_req_type, slim_opaque in_req_key, slim_opaque *out_req_id)
{
	TFaviconRequestCtx *req_ctx;
	slim_pix item_pix;
	slim_int err, req_flag, url_len;
	slim_char* url;

	SLIM_PIX_UNINITIALIZE(item_pix);

	req_ctx = FaviconRequestCtx_New();
	if (req_ctx == slim_nil)
		return SLIM_E_NOMEM;

	TFaviconRequestCtx_Initialize(req_ctx, in_favicon_url, in_charset, in_req_key);

	/* new meta content or image */
	req_flag = SLIM_CONTENT_CACHE_USEDEFAULT|SLIM_CONTENT_BY_USER;
	url = TURLString_Lock(in_favicon_url);
	url_len = TURLString_Length(in_favicon_url);
	if (in_req_type == SLIM_FAVICON_TYPE_CONTENT) {
		err = TMetaObjectPool_RequestMetaContent(&self->fMetaObjectPool, &self->fMetaContentClass, url, url_len,
			in_charset, req_flag, slim_nil, (slim_opaque)req_ctx, &item_pix);
	} else if (in_req_type == SLIM_FAVICON_TYPE_IMAGE){
		err = TMetaObjectPool_RequestMetaImage(&self->fMetaObjectPool, &self->fMetaImageClass, url, url_len,
			in_charset, req_flag, slim_nil, (slim_opaque)req_ctx, &item_pix);
	} else {
		err = SLIM_E_GENERIC;
		SLIM_ASSERT(slim_false);
	}
	TURLString_Unlock(in_favicon_url);
	if (err != SLIM_E_OK) {
		TFaviconRequestCtx_Finalize(req_ctx);
		TFaviconRequestCtx_Delete(req_ctx);
		return err;
	}

	if (out_req_id)
		*out_req_id = (slim_opaque)item_pix;

#ifdef SLIM_CONFIG_DEBUG
	{
		slim_char *url_str;
		url_str = TURLString_Lock(in_favicon_url);
		SLIM_DP(("Favicon is requested. Request ID: %x, Request-Type: %x, URL: %s", item_pix, in_req_type, url_str));
		TURLString_Unlock(in_favicon_url);
	}
#endif

	return SLIM_E_OK;
}

SLIM_API slim_int
TFaviconManager_RequestFavicon(TFaviconManager *self, TBrowserPane* in_pane, slim_int in_req_type, slim_opaque in_req_key, slim_opaque *out_req_id)
{
	TFaviconListHolder item_holder;
	TFaviconListItem item;
	slim_int err;
	slim_bool result;
	TURLString favicon_url;

	err = SLIM_E_OK;

	if (!TBrowserPane_IsStarted(in_pane))
		return SLIM_E_GENERIC;
	result = TFaviconListHolder_InitByPane(&item_holder, in_pane);
	if (result && TFaviconListHolder_Items(&item_holder) > 0) {
		/* Ugh!: which item we should use? */
		TFaviconListHolder_GetItem(&item_holder, TFaviconListHolder_FirstPix(&item_holder), &item);
		favicon_url = TFaviconListItem_URL(&item);
		err = TFaviconManager_RequestFaviconX(self, favicon_url, TBrowserPane_InternalCharSet(in_pane), in_req_type, in_req_key, out_req_id);
	} else {
		/* request favicon to default url */
		err = TFaviconManager_MakeDefaultFaviconURL(self, TBrowserPane_URL(in_pane), &favicon_url);
		if (err == SLIM_E_OK) {
			err = TFaviconManager_RequestFaviconX(self, favicon_url, TBrowserPane_InternalCharSet(in_pane), in_req_type, in_req_key, out_req_id);
			TURLString_Delete(favicon_url);
		}
	}
	TFaviconListHolder_Tidy(&item_holder);

	return err;
}

SLIM_API slim_int
TFaviconManager_GetRequestKey(TFaviconManager *self, slim_opaque in_req_id, slim_opaque *out_req_key)
{
	slim_opaque userdata;
	TFaviconRequestCtx *req_ctx;

	TMetaObjectPool_GetMetaObject(&self->fMetaObjectPool, (slim_pix)in_req_id, &userdata);

	req_ctx = (TFaviconRequestCtx *)userdata;
	if (out_req_key)
		*out_req_key = req_ctx->fRequestKey;

	return SLIM_E_OK;
}

SLIM_API slim_int
TFaviconManager_GetFavicon(TFaviconManager *self, slim_opaque in_req_id, TFavicon *out_favicon)
{
	TMetaObject meta_obj;
	iTMetaObject *iobj;
	slim_pix item_pix;
	slim_int obj_type, err;

	item_pix = (slim_pix)in_req_id;

	meta_obj = TMetaObjectPool_GetMetaObject(&self->fMetaObjectPool, item_pix, slim_nil);

	iobj = TMetaObject_Locate(meta_obj);
	obj_type = iobj->fClass->fType;
	TMetaObject_Unlocate(meta_obj);

	out_favicon->fType = obj_type;
	if (TMetaObject_CheckAborted(meta_obj) || TMetaObject_CheckError(meta_obj))
		return SLIM_E_INVAL;

	err = SLIM_E_OK;

	switch (obj_type) {
	case SLIM_METAOBJ_TYPE_IMAGE:
		out_favicon->u.fImage = TMetaImage_WWWImage((TMetaImage)meta_obj);
#ifdef SLIM_CONFIG_DEBUG
		{
			slim_int width, height;
			
			width = height = -1;
			TMetaImage_DecodedSize((TMetaImage)meta_obj, &width, &height);
			SLIM_DP(("Return Favicon Image. Request ID: %x", item_pix));
			SLIM_DP(("Decoded Width: %d, Decoded Height: %d", width, height));
		}
#endif
		break;
	case SLIM_METAOBJ_TYPE_CONTENT:
		out_favicon->u.fContent = TMetaContent_Content((TMetaContent)meta_obj);
#ifdef SLIM_CONFIG_DEBUG
		{
			slim_int cont_type, mime_type;

			cont_type = TMetaContent_ContentType((TMetaContent)meta_obj);
			mime_type = TMetaContent_HeaderMIMEType((TMetaContent)meta_obj);
			SLIM_DP(("Return Favicon Content. Request ID: %x", item_pix));
			SLIM_DP(("Content-Type: %d, Header MIME-Type: %d", cont_type, mime_type));
		}
#endif
		break;
	default:
#ifdef SLIM_CONFIG_DEBUG
		{
			SLIM_ASSERT(slim_false);
			SLIM_DP(("This request type isn't handled. Request ID: %x", item_pix));
		}
		err = SLIM_E_NOTSUPPORTED;
#endif
		break;
	}

	return err;
}

SLIM_API slim_int
TFaviconManager_DeleteFavicon(TFaviconManager *self, slim_opaque in_req_id)
{
	slim_pix item_pix, next_pix;
	slim_opaque userdata;

	item_pix = TMetaObjectPool_FirstObjectPix(&self->fMetaObjectPool);
	while (item_pix) {
		next_pix = TMetaObjectPool_NextObjectPix(&self->fMetaObjectPool, item_pix);
		if (item_pix == (slim_pix)in_req_id) {
			TMetaObjectPool_GetMetaObject(&self->fMetaObjectPool, item_pix, &userdata);
			TFaviconRequestCtx_Finalize((TFaviconRequestCtx *)userdata);
			TFaviconRequestCtx_Delete((TFaviconRequestCtx *)userdata);
			TMetaObjectPool_RemoveMetaObject(&self->fMetaObjectPool, item_pix);
#ifdef SLIM_CONFIG_DEBUG
			{
				SLIM_DP(("Favicon is deleted. Request ID: %x", item_pix));
			}
#endif
			return SLIM_E_OK;
		}
		item_pix = next_pix;
	}
	
	return SLIM_E_NOTFOUND;
}

void
TFaviconManager_DeleteAllFavicon(TFaviconManager *self)
{
	slim_pix item_pix, next_pix;
	slim_opaque userdata;

	item_pix = TMetaObjectPool_FirstObjectPix(&self->fMetaObjectPool);
	while (item_pix) {
		next_pix = TMetaObjectPool_NextObjectPix(&self->fMetaObjectPool, item_pix);
		TMetaObjectPool_GetMetaObject(&self->fMetaObjectPool, item_pix, &userdata);
		TFaviconRequestCtx_Finalize((TFaviconRequestCtx *)userdata);
		TFaviconRequestCtx_Delete((TFaviconRequestCtx *)userdata);
		TMetaObjectPool_RemoveMetaObject(&self->fMetaObjectPool, item_pix);
		item_pix = next_pix;
	}
}

SLIM_API slim_int
TFaviconManager_Progress(TFaviconManager *self)
{
	TMetaObject meta_obj;
	slim_pix item_pix, next_pix;
	slim_int poll, sleep, min_sleep, result;

	poll = SLIM_POLL_DONE;
	min_sleep = SLIM_INT_MAX;

	item_pix = TMetaObjectPool_FirstObjectPix(&self->fMetaObjectPool);
	while (item_pix) {
		next_pix = TMetaObjectPool_NextObjectPix(&self->fMetaObjectPool, item_pix);
		meta_obj = TMetaObjectPool_GetMetaObject(&self->fMetaObjectPool, item_pix, slim_nil);
		poll = TMetaObject_Progress(meta_obj, &sleep);
		SLIM_MIN(min_sleep, sleep);
		if (poll == SLIM_POLL_DONE) {
			if (TMetaObject_CheckComplete(meta_obj)){
				result = SLIM_FAVICON_COMPLETED;
			} else {
				if (TMetaObject_CheckAborted(meta_obj)) {
					result = SLIM_FAVICON_ABORTED;
				} else if (TMetaObject_CheckError(meta_obj)) {
					/* retry default location */
					if (TFaviconManager_RedirectDefaultFavicon(self, item_pix))
						return SLIM_POLL_CONTINUE;
					result = SLIM_FAVICON_ERROR;
				} else {
					result = SLIM_FAVICON_ERROR;
					SLIM_ASSERT(slim_false);
				}
			}
			if (self->fNotifyCallback)
				(*self->fNotifyCallback)(self->fNotifyCallbackAux, (slim_opaque)item_pix, result);
			TFaviconManager_DeleteFavicon(self, (slim_opaque)item_pix);
		}
		item_pix = next_pix;
	}

	return poll;
}

SLIM_API void
TFaviconManager_SetNotifyCallback(TFaviconManager *self, FaviconManager_NotifyCallback in_callback, slim_opaque in_aux)
{
	self->fNotifyCallback = in_callback;
	self->fNotifyCallbackAux = in_aux;
}

#endif
