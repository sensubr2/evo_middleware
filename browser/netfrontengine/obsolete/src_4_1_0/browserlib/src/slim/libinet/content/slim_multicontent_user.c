/*
	slim_multicontent_user.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>

/* protected */

slim_bool
iTUserContent_PrepareItem(iTUserContent *self, TUserContentItem *out_item, slim_char *in_url, slim_int in_url_len, void *in_data, slim_int in_data_len, slim_int in_mime_type)
{
	void *buf;
	slim_int buf_len;
	TURLString url;

	if(!(*iTUserContent_Class(self)->fInitItem)(self, out_item))
		return slim_false;

	out_item->fBase.fContentSpec = Content_NewContentSpec(self->fBase.fClass->fContentClass, slim_nil);
	if(!out_item->fBase.fContentSpec)
		goto err_exit;

	url = URLString_NewSS(in_url, in_url_len);
	if(!url)
		goto err_exit;

	TContentSpec_SetURL(out_item->fBase.fContentSpec, url);

	TContentSpec_WriteOpen(out_item->fBase.fContentSpec, in_data_len);
	buf = TContentSpec_WriteStart(out_item->fBase.fContentSpec, in_data_len, &buf_len);
	if(buf && buf_len >= in_data_len){
		slim_memcpy(buf, in_data, in_data_len);
	}
	TContentSpec_WriteEnd(out_item->fBase.fContentSpec, in_data_len);
	TContentSpec_WriteClose(out_item->fBase.fContentSpec);
	if(!buf || buf_len < in_data_len)
		goto err_exit;

	TContentSpec_SetContentType(out_item->fBase.fContentSpec, in_mime_type);
	TContentSpec_SetTypeAvail(out_item->fBase.fContentSpec, slim_true);
	TContentSpec_SetFlag(out_item->fBase.fContentSpec, SLIM_CONTENT_DONE, slim_true);

	/* Ugh!: suitable state? */
	TContentSpec_SetChannelState(out_item->fBase.fContentSpec, SLIM_CONTENTSTATE_READINGCACHE);	
	return slim_true;

err_exit:
	iTMultiContent_TidyItem(&self->fBase, &out_item->fBase);
	return slim_false;
}

slim_bool
iTUserContent_InitItem(iTUserContent *self, TUserContentItem *out_item)
{
	out_item->fBase.fContentSpec = slim_nil;
	return slim_true;
}

slim_int
iTUserContent_NewContentSpec(iTMultiContent *base, TContentRequest *in_req, TContentSpec *out_spec)
{
	TURLString url;
	slim_pix pix;
	iTUserContent *self = (iTUserContent *)base;
	TUserContentItem *item;

	if(!in_req){
		pix = self->fRootItem;
		if(!pix)
			pix = iTMultiContent_FirstItem(base);
	}else{
		/* find item */
		url = TContentRequest_URL(in_req);
		SLIM_ASSERT(url != slim_nil);
		pix = iTMultiContent_FindItemByURL(base, slim_pix_nil, url);
	}
	if(!pix)
		return SLIM_E_NOTFOUND;
	item = iTMultiContent_LocateItem(base, pix);
	*out_spec = item->fBase.fContentSpec;
	TContentSpec_Use(*out_spec);
	iTMultiContent_UnlocateItem(base, pix);
	return SLIM_E_OK;
}

slim_bool
iTUserContent_Init(iTUserContent *self, TUserContent in_handle, TUserContentClass *in_class)
{
	if(!iTMultiContent_Init(&self->fBase, (TMultiContent)in_handle, &in_class->fBase))
		return slim_false;

	self->fRootItem = slim_pix_nil;
	return slim_true;
}

void
iTUserContent_Tidy(iTMultiContent *base)
{
	iTMultiContent_Tidy(base);
}


/* API */
SLIM_API slim_pix
TUserContent_AddDataX(TUserContent self, slim_char *in_url, slim_int in_url_len, slim_int in_mime_type, void *in_data, slim_int in_data_len, slim_pix in_index)
{
	slim_pix pix, tmp_pix;
	TUserContentItem *tmp_item, *item;
	iTUserContent *iself;
	slim_int item_size;

	SLIM_PTR_UNINITIALIZE(tmp_item);

	pix = slim_pix_nil;

	iself = TMultiContent_Lock((TMultiContent)self);
	item_size = iTUserContent_Class(iself)->fItemSize;
	tmp_pix = iTMultiContent_NewItem(&iself->fBase, item_size);
	if(tmp_pix){
		tmp_item = iTMultiContent_LockItem(&iself->fBase, tmp_pix);
		if(!iTUserContent_PrepareItem(iself, tmp_item, in_url, in_url_len, in_data, in_data_len, in_mime_type)){
			iTMultiContent_UnlockItem(&iself->fBase, tmp_pix);
			iTMultiContent_DeleteItem(&iself->fBase, tmp_pix);
			tmp_pix = slim_pix_nil;
		}
	}
	if(!tmp_pix){
		TMultiContent_Unlock((TMultiContent)self);
		return slim_pix_nil;
	}

	if(!in_index){
		/* append */
		pix = iTMultiContent_AppendItem(&iself->fBase, &tmp_item->fBase, item_size);
		if(!pix){
			iTMultiContent_TidyItem(&iself->fBase, &tmp_item->fBase);
		}
	}else{
		/* replace */
		pix = in_index;
		item = iTMultiContent_LockItem(&iself->fBase, pix);
		iTMultiContent_TidyItem(&iself->fBase, &item->fBase);
		slim_memcpy(item, tmp_item, item_size);
		iTMultiContent_UnlockItem(&iself->fBase, pix);
	}

	iTMultiContent_UnlockItem(&iself->fBase, tmp_pix);
	iTMultiContent_DeleteItem(&iself->fBase, tmp_pix);
	TMultiContent_Unlock((TMultiContent)self);
	return pix;
}

SLIM_API slim_int
TUserContent_ListLength(TUserContent self)
{
	slim_int len;
	iTUserContent *iself;
	iself = TMultiContent_Locate((TMultiContent)self);
	len = iTMultiContent_ListLength(&iself->fBase);
	TMultiContent_Unlocate((TMultiContent)self);
	return len;
}

SLIM_API void
TUserContent_SetRootItem(TUserContent self, slim_pix in_pix)
{
	iTUserContent *iself;
	iself = TMultiContent_Locate((TMultiContent)self);
	iself->fRootItem = in_pix;
	TMultiContent_Unlocate((TMultiContent)self);
}

SLIM_API TURLString /* copy */
TUserContent_GetURL(TUserContent self, slim_pix in_index)
{
	TURLString url;
	TUserContentItem *item;
	iTUserContent *iself;

	if(!in_index)
		return slim_nil;

	url = slim_nil;
	iself = TMultiContent_Locate((TMultiContent)self);
	item = iTMultiContent_LocateItem(&iself->fBase, in_index);
	SLIM_ASSERT(item->fBase.fContentSpec != slim_nil);
	url = TContentSpec_URL(item->fBase.fContentSpec);
	iTMultiContent_UnlocateItem(&iself->fBase, in_index);
	TMultiContent_Unlocate((TMultiContent)self);
	if(url)
		url = URLString_NewUS(url);
	return url;
}

SLIM_API slim_pix
TUserContent_FindItemByURL(TUserContent self, slim_char *in_url, slim_int in_len)
{
	slim_pix pix;
	TURLString url;
	iTUserContent *iself;

	url = URLString_NewSS(in_url, in_len);
	if(!url)
		return slim_pix_nil;
	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iTMultiContent_FindItemByURL(&iself->fBase, slim_pix_nil, url);
	TMultiContent_Unlocate((TMultiContent)self);
	TURLString_Delete(url);
	return pix;
}

SLIM_API slim_int
TUserContent_GetSetContentType(TUserContent self, slim_pix in_index, slim_int in_mime_type, slim_bool in_set)
{
	slim_int mimetype;
	iTUserContent *iself;
	TUserContentItem *item;

	if(!in_index)
		return SLIM_MIME_UNKNOWN;

	mimetype = SLIM_MIME_UNKNOWN;
	iself = TMultiContent_Locate((TMultiContent)self);
	item = iTMultiContent_LocateItem(&iself->fBase, in_index);
	if(in_set)
		TContentSpec_SetContentType(item->fBase.fContentSpec, in_mime_type);
	mimetype = TContentSpec_ContentType(item->fBase.fContentSpec);
	iTMultiContent_UnlocateItem(&iself->fBase, in_index);
	TMultiContent_Unlocate((TMultiContent)self);
	return mimetype;
}

SLIM_API slim_int
TUserContent_OpenContentX(TUserContent self, slim_char *in_url, slim_int in_len, slim_pix in_index, TContent *out_cont)
{
	slim_pix pix;
	pix = in_index;
	if(in_url){
		pix = TUserContent_FindItemByURL(self, in_url, in_len);
	}
	if(!pix)
		return SLIM_E_NOTFOUND;
	return TMultiContent_OpenContentByPix((TMultiContent)self, pix, out_cont);
}

SLIM_API TUserContent
UserContent_New(TUserContentClass *in_class)
{
	slim_bool ok;
	TUserContent self;
	iTUserContent *iself;

	self = (TUserContent)MultiContent_New0(sizeof(*iself));
	if(!self)
		return slim_nil;
	iself = TMultiContent_Lock((TMultiContent)self);
	ok = iTUserContent_Init(iself, self, in_class);
	TMultiContent_Unlock((TMultiContent)self);
	if(!ok){
		TMultiContent_Delete0(self);
		return slim_nil;
	}
	return self;
}

SLIM_API void
TUserContent_Close(TUserContent self)
{
	TMultiContent_Close((TMultiContent)self);
}


SLIM_API void
UserContent_Initialize(TUserContentClass *in_class, TContentClass *in_cont_cls, TDataArena *in_arena, TMultiContentChannelClass *in_channelcls)
{
	MultiContent_Initialize(&in_class->fBase, in_cont_cls, in_arena, in_channelcls);
	in_class->fBase.fClassID = SLIM_MULTICONT_CLSID_USER;
	in_class->fBase.fNewContentSpec = iTUserContent_NewContentSpec;
	in_class->fBase.fTidy = iTUserContent_Tidy;

	in_class->fItemSize = sizeof(TUserContentItem);
	in_class->fInitItem = iTUserContent_InitItem;
}

SLIM_API void
UserContent_Finalize(TUserContentClass *in_class)
{
	MultiContent_Finalize(&in_class->fBase);
}
