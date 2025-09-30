/*
  slim_viewer_data.c
  Copyright(c) 1996-2006 ACCESS CO., LTD.
  All rights are reserved by ACCESS CO., LTD., whether the whole or
  part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/www/viewer.h>

/*
 * ViewerContent
 */

/* private */
struct TViewerContentForeachCompURLArg {
	TViewerContentClass *fClass;
	slim_split_ss fURL;
};

static slim_int
ViewerContent_ForeachCompareURL(slim_pix in_pix, TMultiContentItem *in_item, slim_opaque in_arg)
{
	struct TViewerContentForeachCompURLArg *arg = (struct TViewerContentForeachCompURLArg *)in_arg;
	TURLString url;

	url = TContentSpec_OriginalURL(in_item->fContentSpec);
	if(!url)
		url = TContentSpec_URL(in_item->fContentSpec);
	SLIM_ASSERT(url != slim_nil);
	if(url && (*arg->fClass->fCompareURL)(arg->fClass, url, arg->fURL.s, arg->fURL.len)){
		return SLIM_FOREACH_E_BREAK;
	}
	return SLIM_FOREACH_E_CONTINUE;
}

static slim_pix
iTViewerContent_FindItemByURL(iTViewerContent *self, slim_char *in_s, slim_int in_len)
{
	slim_pix pix;
	struct TViewerContentForeachCompURLArg arg;
	SLIM_SPLIT_SS_SET(arg.fURL, in_s, in_len);
	arg.fClass = iTViewerContent_Class(self);
	pix = iTMultiContent_ForeachItem(&self->fBase.fBase, slim_pix_nil, ViewerContent_ForeachCompareURL, (slim_opaque)&arg);
	return pix;
}

slim_bool
iTViewerContent_InitItem(iTUserContent *base, TUserContentItem *in_item)
{
	TViewerContentItem *item = (TViewerContentItem *)in_item;
	if(!iTUserContent_InitItem(base, in_item))
		return slim_false;
	item->fFlag = SLIM_FLAG_NONE;
	return slim_true;
}

slim_int
iTViewerContent_NewContentSpec(iTMultiContent *base, TContentRequest *in_req, TContentSpec *out_spec)
{
	TURLString url;
	slim_pix pix;
	iTViewerContent *self = (iTViewerContent *)base;
	TViewerContentItem *item;

	if(!in_req){
		/* root content */
		pix = self->fDummyRootItem;
	}else{
		/* find item */
		url = TContentRequest_URL(in_req);
		SLIM_ASSERT(url != slim_nil);
		pix = iTViewerContent_FindItemByURL(self, TURLString_Lock(url), TURLString_Length(url));
		TURLString_Unlock(url);
	}
	if(!pix)
		return SLIM_E_NOTFOUND;
	item = iTMultiContent_LocateItem(base, pix);
	*out_spec = item->fBase.fBase.fContentSpec;
	TContentSpec_Use(*out_spec);
	iTMultiContent_UnlocateItem(base, pix);
	return SLIM_E_OK;
}

/* protected */
slim_bool
ViewerContent_DefaultCompareURL(TViewerContentClass *in_class, TURLString in_url, slim_char *in_s, slim_int in_len)
{
	return URLSchemeInfo_CompareURLSS(in_class->fBase.fBase.fContentClass->fURLSchemeInfoClass,
		in_url, in_s, in_len, SLIM_URLSS_CMP_ALL);
}

slim_bool
iTViewerContent_Init(iTViewerContent *self, TViewerContent in_handle, TViewerContentClass *in_class)
{
	slim_bool ok;
	TViewerContentItem *item;

	if(!iTUserContent_Init(&self->fBase, (TUserContent)in_handle, &in_class->fBase))
		return slim_false;

	self->fDummyRootItem = iTMultiContent_NewItem(&self->fBase.fBase, sizeof(*item));
	if(!self->fDummyRootItem)
		goto err_exit;
	item = iTMultiContent_LockItem(&self->fBase.fBase, self->fDummyRootItem);
	ok = iTUserContent_PrepareItem(&self->fBase, &item->fBase, slim_nil, 0, slim_nil, 0, SLIM_MIME_APPLICATION_X_VIEWER_ROOT);
	item->fFlag = SLIM_FLAG_NONE;
	iTMultiContent_UnlockItem(&self->fBase.fBase, self->fDummyRootItem);

	if(!ok)
		goto err_exit;

	self->fRootDocURL = slim_nil;
	self->fRootDocURLCharSet = SLIM_CHARSET_UNKNOWN;
	self->fNumOfTextItems = 0;
	return slim_true;

err_exit:
	if(self->fDummyRootItem)
		iTMultiContent_DeleteItem(&self->fBase.fBase, self->fDummyRootItem);
	iTUserContent_Tidy(&self->fBase.fBase);
	return slim_false;
}

void
iTViewerContent_Tidy(iTMultiContent *base)
{
	iTViewerContent *self = (iTViewerContent *)base;
	TViewerContentItem *item;

	item = iTMultiContent_LockItem(base, self->fDummyRootItem);
	iTMultiContent_TidyItem(base, &item->fBase.fBase);
	iTMultiContent_UnlockItem(base, self->fDummyRootItem);
	iTMultiContent_DeleteItem(base, self->fDummyRootItem);

	if(self->fRootDocURL)
		TURLString_Delete(self->fRootDocURL);
	iTUserContent_Tidy(&self->fBase.fBase);
}


/* public */

slim_int
TViewerContent_GetTextItem(TViewerContent self, slim_int in_textdataindex)
{
	iTViewerContent *iself;
	slim_pix pix;
	slim_int index;

	if(in_textdataindex < 0 || TViewerContent_TextDataItems(self) <= in_textdataindex)
		return -1;

	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iself->fTextItem[in_textdataindex].fPix;
	index = iTMultiContent_ItemIndex(&iself->fBase.fBase, pix);
	TMultiContent_Unlocate((TMultiContent)self);
	return index;
}

slim_int
TViewerContent_AddDataFromContent(TViewerContent self, TContent in_content)
{
	iTViewerContent *iself;
	slim_pix pix, tmp_pix;
	slim_int index, item_size;
	TViewerContentItem *item, *tmp_item;
	TURLString url;
	TContentSpec spec;

	SLIM_PTR_UNINITIALIZE(tmp_item);

	if(!in_content || !TContent_CheckDone(in_content))
		return -1;

	spec = TContent_ContentSpec(in_content);
	url = TContentSpec_OriginalURL(spec);
	if(!url)
		url = TContentSpec_URL(spec);
	SLIM_ASSERT(url != slim_nil);

	iself = TMultiContent_Lock((TMultiContent)self);
	item_size = iTUserContent_Class(&iself->fBase)->fItemSize;

	tmp_pix = iTMultiContent_NewItem(&iself->fBase.fBase, item_size);
	if(tmp_pix){
		tmp_item = iTMultiContent_LockItem(&iself->fBase.fBase, tmp_pix);
		if(!iTUserContent_InitItem(&iself->fBase, &tmp_item->fBase)){
			iTMultiContent_UnlockItem(&iself->fBase.fBase, tmp_pix);
			iTMultiContent_DeleteItem(&iself->fBase.fBase, tmp_pix);
			tmp_pix = slim_pix_nil;
		}
	}
	if(!tmp_pix){
		TMultiContent_Unlock((TMultiContent)self);
		return -1;
	}

	tmp_item->fBase.fBase.fContentSpec = spec;
	TContentSpec_Use(tmp_item->fBase.fBase.fContentSpec);

	pix = iTViewerContent_FindItemByURL(iself, TURLString_Lock(url), TURLString_Length(url));
	TURLString_Unlock(url);
	if(!pix){
		/* append */
		pix = iTMultiContent_AppendItem(&iself->fBase.fBase, &tmp_item->fBase.fBase, item_size);
		if(!pix){
			iTMultiContent_TidyItem(&iself->fBase.fBase, &tmp_item->fBase.fBase);
		}
	}else{
		/* replace */
		item = iTMultiContent_LockItem(&iself->fBase.fBase, pix);
		iTMultiContent_TidyItem(&iself->fBase.fBase, &item->fBase.fBase);
		slim_memcpy(item, tmp_item, item_size);
		iTMultiContent_UnlockItem(&iself->fBase.fBase, pix);
	}
	iTMultiContent_UnlockItem(&iself->fBase.fBase, tmp_pix);
	iTMultiContent_DeleteItem(&iself->fBase.fBase, tmp_pix);
	index = iTMultiContent_ItemIndex(&iself->fBase.fBase, pix);
	TMultiContent_Unlock((TMultiContent)self);
	return index;
}


SLIM_API slim_bool
TViewerContent_SetRootDocURL(TViewerContent self, TURLString in_url)
{
	iTViewerContent *iself;
	TURLString url;
	TMultiContentItem *item;

	url = URLString_NewUS(in_url);
	if(!url)
		return slim_false;
	iself = TMultiContent_Lock((TMultiContent)self);
	if(iself->fRootDocURL)
		TURLString_Delete(iself->fRootDocURL);
	iself->fRootDocURL = url;
	if(iself->fDummyRootItem){
		/* update url */
		url = URLString_NewUS(in_url);
		if(!url){
			TMultiContent_Unlock((TMultiContent)self);
			return slim_false;
		}
		item = iTMultiContent_LockItem(&iself->fBase.fBase, iself->fDummyRootItem);
		SLIM_ASSERT(item->fContentSpec);
		TContentSpec_SetURL(item->fContentSpec, url);
		iTMultiContent_UnlockItem(&iself->fBase.fBase, iself->fDummyRootItem);
	}
	TMultiContent_Unlock((TMultiContent)self);
	return slim_true;
}

SLIM_API void
TViewerContent_SetRootDocURLCharSet(TViewerContent self, slim_int in_chset)
{
	iTViewerContent *iself;

	iself = TMultiContent_Locate((TMultiContent)self);
	iself->fRootDocURLCharSet = in_chset;
	TMultiContent_Unlocate((TMultiContent)self);
}

SLIM_API TURLString
(TViewerContent_RootDocURL)(TViewerContent self)
{
	return TViewerContent_RootDocURL(self);
}

SLIM_API slim_int
(TViewerContent_RootDocURLCharSet)(TViewerContent self)
{
	return TViewerContent_RootDocURLCharSet(self);
}

SLIM_API slim_int
(TViewerContent_TextDataItems)(TViewerContent self)
{
	return TViewerContent_TextDataItems(self);
}

SLIM_API TURLString
TViewerContent_GetURL(TViewerContent self, slim_int in_index)
{
	slim_pix pix;
	iTViewerContent *iself;
	TMultiContentItem *item;
	TURLString url;

	url = slim_nil;
	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iTMultiContent_NthItem(&iself->fBase.fBase, in_index);
	if(pix){
		item = iTMultiContent_LocateItem(&iself->fBase.fBase, pix);
		url = TContentSpec_OriginalURL(item->fContentSpec);
		if(!url)
			url = TContentSpec_URL(item->fContentSpec);
		iTMultiContent_UnlocateItem(&iself->fBase.fBase, pix);
	}
	TMultiContent_Unlocate((TMultiContent)self);
	if(!url)
		return slim_nil;
	return URLString_NewUS(url);
}

SLIM_API slim_int
TViewerContent_GetIndex(TViewerContent self, slim_char *in_url, slim_int in_len)
{
	slim_pix pix;
	slim_int index;
	iTViewerContent *iself;

	if(!in_url || in_len < 1)
		return -1;

	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iTViewerContent_FindItemByURL(iself, in_url, in_len);
	index = iTMultiContent_ItemIndex(&iself->fBase.fBase, pix);
	TMultiContent_Unlocate((TMultiContent)self);
	return index;
}

SLIM_API slim_int
TViewerContent_AddData(TViewerContent self, slim_char *in_url, slim_int in_url_len, slim_int in_mime_type, void *in_data, slim_int in_data_len, slim_int in_flag)
{
	slim_int index;
	slim_pix pix;
	TViewerContentItem *item;
	iTViewerContent *iself;

	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iTViewerContent_FindItemByURL(iself, in_url, in_url_len);
	TMultiContent_Unlocate((TMultiContent)self);
	
	pix = TUserContent_AddDataX((TUserContent)self, in_url, in_url_len, in_mime_type, in_data, in_data_len, pix);
	if(!pix)
		return -1;
	iself = TMultiContent_Locate((TMultiContent)self);
	item = iTMultiContent_LocateItem(&iself->fBase.fBase, pix);
	item->fFlag = in_flag;
	iTMultiContent_UnlocateItem(&iself->fBase.fBase, pix);
	index = iTMultiContent_ItemIndex(&iself->fBase.fBase, pix);
	TMultiContent_Unlocate((TMultiContent)self);
	return index;
}

SLIM_API slim_bool
TViewerContent_AppendTextItem(TViewerContent self, slim_int in_index, slim_int in_charset)
{
	slim_pix pix;
	iTViewerContent *iself;
	iself = TMultiContent_Locate((TMultiContent)self);
	if (iself->fNumOfTextItems >= SLIM_VWRCNT_MAX_TEXT_ITEMS) {
		TMultiContent_Unlocate((TMultiContent)self);
		return slim_false;
	}
	pix = iTMultiContent_NthItem(&iself->fBase.fBase, in_index);
	if(pix){
		iself->fTextItem[iself->fNumOfTextItems].fPix = pix;
		iself->fTextItem[iself->fNumOfTextItems].fCharSet = in_charset;
		iself->fNumOfTextItems++;
	}
	TMultiContent_Unlocate((TMultiContent)self);
	return (pix != slim_pix_nil);
}

SLIM_API void
TViewerContent_ClearTextItem(TViewerContent self)
{
	iTViewerContent *iself;
	iself = TMultiContent_Locate((TMultiContent)self);
	iself->fNumOfTextItems = 0;
	TMultiContent_Unlocate((TMultiContent)self);
}

SLIM_API slim_int
TViewerContent_SetGetClearFlag(TViewerContent self, slim_int in_index, slim_int in_flag, slim_int in_which)
{
	slim_int flag;
	slim_pix pix;
	iTViewerContent *iself;
	TViewerContentItem *item;

	flag = SLIM_FLAG_NONE;
	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iTMultiContent_NthItem(&iself->fBase.fBase, in_index);
	if(pix){
		item = iTMultiContent_LocateItem(&iself->fBase.fBase, pix);
		switch(in_which){
		case SLIM_VWRCNT_SET_FLAG:
			item->fFlag |= in_flag;
			break;
		case SLIM_VWRCNT_CLEAR_FLAG:
			item->fFlag &= ~in_flag;
			break;
		}
		flag = item->fFlag;
		iTMultiContent_UnlocateItem(&iself->fBase.fBase, pix);
	}
	TMultiContent_Unlocate((TMultiContent)self);
	return flag;
}

SLIM_API slim_int
TViewerContent_GetSetMIMEType(TViewerContent self, slim_int in_index, slim_int in_mime_type, slim_bool in_set)
{
	slim_pix pix;
	iTViewerContent *iself;

	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iTMultiContent_NthItem(&iself->fBase.fBase, in_index);
	TMultiContent_Unlocate((TMultiContent)self);
	return TUserContent_GetSetContentType((TUserContent)self, pix, in_mime_type, in_set);
}

SLIM_API slim_int
TViewerContent_GetSetCharSet(TViewerContent self, slim_int in_index, slim_int in_charset, slim_bool in_set)
{
	slim_int charset, i;
	slim_pix pix;
	iTViewerContent *iself;

	charset = SLIM_CHARSET_UNKNOWN;
	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iTMultiContent_NthItem(&iself->fBase.fBase, in_index);
	if(pix){
		for(i=0; i < iself->fNumOfTextItems; i++){
			if(iself->fTextItem[i].fPix == pix){
				if(in_set)
					iself->fTextItem[i].fCharSet = in_charset;
				charset = iself->fTextItem[i].fCharSet;
				break;
			}
		}
	}
	TMultiContent_Unlocate((TMultiContent)self);
	return charset;
}

SLIM_API void
TViewerContent_SetFontSize(TViewerContent self, slim_int in_index, slim_int in_size)
{
	if(in_size < SLIM_VIEWERDATA_FONTSIZE_XXSMALL || SLIM_VIEWERDATA_FONTSIZE_XXLARGE < in_size)
		return;

	TViewerContent_ClearFlag(self, in_index, SLIM_VIEWERDATA_MASK_FONTSIZE);
	TViewerContent_SetFlag(self, in_index, ((in_size << SLIM_VIEWERDATA_SHIFT_FONTSIZE) & SLIM_VIEWERDATA_MASK_FONTSIZE));
}

SLIM_API void *
TViewerContent_LockUnlockDataByIndex(TViewerContent self, slim_int in_index, slim_int *out_length, slim_int *out_mime_type, slim_int *out_flag, slim_bool in_lock)
{
	void *buf;
	slim_pix pix;
	iTViewerContent *iself;
	TViewerContentItem *item;

	buf = slim_nil;
	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iTMultiContent_NthItem(&iself->fBase.fBase, in_index);
	if(pix){
		item = iTMultiContent_LocateItem(&iself->fBase.fBase, pix);
		if(out_mime_type)
			*out_mime_type = TContentSpec_ContentType(item->fBase.fBase.fContentSpec);
		if(out_length)
			*out_length = TContentSpec_ContentLength(item->fBase.fBase.fContentSpec);
		if(out_flag)
			*out_flag = item->fFlag;
		if(TContentSpec_Content(item->fBase.fBase.fContentSpec)){
			if(in_lock)
				buf = slim_vhandle_lock(TContentSpec_Content(item->fBase.fBase.fContentSpec));
			else
				slim_vhandle_unlock(TContentSpec_Content(item->fBase.fBase.fContentSpec));
		}
		iTMultiContent_UnlocateItem(&iself->fBase.fBase, pix);
	}
	TMultiContent_Unlocate((TMultiContent)self);
	return buf;
}

SLIM_API void *
TViewerContent_LockUnlockDataByURL(TViewerContent self, slim_char *in_url, slim_int in_url_len, slim_int *out_length, slim_int *out_mime_type, slim_int *out_flag, slim_bool in_lock)
{
	slim_int index;
	index = TViewerContent_GetIndex(self, in_url, in_url_len);
	if(index < 0)
		return slim_nil;
	return TViewerContent_LockUnlockDataByIndex(self, index, out_length, out_mime_type, out_flag, in_lock);
}

slim_int
TViewerContent_OpenContentByIndex(TViewerContent self, slim_int in_index, TContent *out_cont)
{
	slim_pix pix;
	iTViewerContent *iself;
	iself = TMultiContent_Locate((TMultiContent)self);
	pix = iTMultiContent_NthItem(&iself->fBase.fBase, in_index);
	TMultiContent_Unlocate((TMultiContent)self);
	return TMultiContent_OpenContentByPix((TMultiContent)self, pix, out_cont);
}

SLIM_API TViewerContent
ViewerContent_New(TViewerContentClass *in_class)
{
	slim_bool ok;
	TViewerContent self;
	iTViewerContent *iself;

	self = (TViewerContent)MultiContent_New0(sizeof(*iself));
	if(!self)
		return slim_nil;

	iself = TMultiContent_Lock((TMultiContent)self);
	ok = iTViewerContent_Init(iself, self, in_class);
	TMultiContent_Unlock((TMultiContent)self);
	if(!ok){
		TMultiContent_Delete0(self);
		return slim_nil;
	}
	return self;
}

void
ViewerContent_Initialize(TViewerContentClass *in_class, TContentClass *in_cont_cls, TDataArena *in_arena, TMultiContentChannelClass *in_channelcls)
{
	UserContent_Initialize(&in_class->fBase, in_cont_cls, in_arena, in_channelcls);
	in_class->fBase.fBase.fClassID = SLIM_MULTICONT_CLSID_VIEWER;
	in_class->fBase.fBase.fTidy = iTViewerContent_Tidy;
	in_class->fBase.fBase.fNewContentSpec = iTViewerContent_NewContentSpec;

	in_class->fBase.fInitItem = iTViewerContent_InitItem;
	in_class->fBase.fItemSize = sizeof(TViewerContentItem);

	in_class->fCompareURL = ViewerContent_DefaultCompareURL;
}

void
ViewerContent_Finalize(TViewerContentClass *in_class)
{
	UserContent_Finalize(&in_class->fBase);
}

