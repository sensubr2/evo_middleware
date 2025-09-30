/*
	slim_multicontent.c
	Copyright(c) 1996-2009 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libinet.h>


/*
 * MultiContentReviver
 */
/* private */
#define TMultiContentReviver_Delete0(self) (slim_handle_free((slim_handle)(self)))

/* protected */
void
iTMultiContentReviver_Init(iTMultiContentReviver *self, TMultiContentReviverClass *in_class)
{
	self->fClass = in_class;
	self->fRefCount = 1;
}

void
MultiContentReviver_Initialize(TMultiContentReviverClass *in_class, TMultiContentClass *in_contcls)
{
	in_class->fMultiContentClass = in_contcls;
	in_class->fNew = slim_nil;
	in_class->fEqual = slim_nil;
	in_class->fRevive = slim_nil;
	in_class->fTidy = slim_nil;
}

/* public */

slim_int
TMultiContentReviver_Revive(TMultiContentReviver self, TMultiContent *out_content)
{
	iTMultiContentReviver *iself;
	slim_int err;
	iself = TMultiContentReviver_Lock(self);
	if(iself->fClass->fRevive)
		err = (*iself->fClass->fRevive)(iself, out_content);
	else
		err = SLIM_E_INVAL;
	TMultiContentReviver_Unlock(self);
	return err;
}

slim_bool
TMultiContentReviver_IsEqual(TMultiContentReviver self, TMultiContentReviver in_another)
{
	iTMultiContentReviver *iself, *ianother;
	slim_bool equal;

	if(self == in_another)
		return slim_true;

	iself = TMultiContentReviver_Lock(self);
	ianother = TMultiContentReviver_Lock(in_another);
	if(iself->fClass == ianother->fClass &&
	   iself->fClass->fEqual &&
	   (*iself->fClass->fEqual)(iself, ianother))
		equal = slim_true;
	else
		equal = slim_false;
	TMultiContentReviver_Unlock(self);
	TMultiContentReviver_Unlock(in_another);
	return equal;
}

TMultiContentReviver
TMultiContentReviver_Copy(TMultiContentReviver self)
{
	iTMultiContentReviver *iself;
	iself = TMultiContentReviver_Lock(self);
	iself->fRefCount++;
	SLIM_ASSERT(iself->fRefCount > 0);
	TMultiContentReviver_Unlock(self);
	return self;
}

slim_int
MultiContentReviver_New(TMultiContentReviverClass *in_class, iTMultiContent *in_content, TMultiContentReviver *out_reviver)
{
	if(in_class->fNew)
		return (*in_class->fNew)(in_class, in_content, out_reviver);
	else
		return SLIM_E_INVAL;
}

void
TMultiContentReviver_Delete(TMultiContentReviver self)
{
	iTMultiContentReviver *iself;
	iself = TMultiContentReviver_Lock(self);
	iself->fRefCount--;
	SLIM_ASSERT(iself->fRefCount >= 0);
	if(iself->fRefCount <= 0){
		if(iself->fClass->fTidy)
			(*iself->fClass->fTidy)(iself);
		TMultiContentReviver_Unlock(self);
		TMultiContentReviver_Delete0(self);
	}else{
		TMultiContentReviver_Unlock(self);
	}
}

/*
 * MultiContentChannel
 */
#define TMultiContentChannel_Lock(self) ((iTMultiContentChannel *)slim_handle_lock((slim_handle)(self)))
#define TMultiContentChannel_Unlock(self) (slim_handle_unlock((slim_handle)(self)))

void
TMultiContentChannel_SetMultiContent(TMultiContentChannel self, TMultiContent in_cont)
{
	iTMultiContentChannel *iself;
	iself = TMultiContentChannel_Lock(self);
	if(iself->fContent)
		TMultiContent_Close(iself->fContent);
	iself->fContent = in_cont;
	TMultiContentChannel_Unlock(self);
}

static TContentChannel
MultiContentChannel_New(TContentChannelClass *in_class, TContentSpec in_spec, slim_int in_flag)
{
	TMultiContentChannel self;
	iTMultiContentChannel *iself;
	self = (TMultiContentChannel)slim_handle_zeroalloc(sizeof(iTMultiContentChannel));
	if(!self)
		return slim_nil;
	iself = TMultiContentChannel_Lock(self);
	iself->fBase.fClass = in_class;
	TMultiContentChannel_Unlock(self);
	return (TContentChannel)self;
}

static slim_int
TMultiContentChannel_Progress(TContentChannel base, TContentSpec in_spec, slim_int *out_sleep)
{
	iTMultiContentChannel *self;
	iTMultiContent *impcont;
	slim_int poll, err;

	*out_sleep = 0;
	self = TMultiContentChannel_Lock(base);
	impcont = TMultiContent_Lock(self->fContent);
	err = iTMultiContent_UpdateContentSpec(impcont, in_spec);
	TMultiContent_Unlock(self->fContent);
	TMultiContentChannel_Unlock(base);
	
	switch(err){
	case SLIM_E_OK:
		if(TContentSpec_IsDone(in_spec)){
			poll = SLIM_POLL_DONE;
			break;
		}
		/* fall through */
	case SLIM_E_WOULDBLOCK:
		poll = SLIM_POLL_CONTINUE;
		break;
	case SLIM_E_NOTFOUND:
		if (TContentSpec_IsReopen(in_spec)) {
			poll = SLIM_POLL_BREAK;
			break;
		}
		/* fall through */
	default:
		poll = SLIM_POLL_ERROR;
		TContentSpec_SetErrorCode(in_spec, err);
		break;
	}
	return poll;
}

static void
TMultiContentChannel_Delete(TContentChannel base, TContentSpec in_spec)
{
	slim_handle_free((slim_handle)base);
}

static void
TMultiContentChannel_Abort(TContentChannel base, TContentSpec in_spec)
{
}

void
MultiContentChannel_Initialize(TMultiContentChannelClass *in_class,
	TMIMEInfoClass *in_mime_class, TURLSchemeInfoClass *in_scheme_class)
{
	ContentChannel_Initialize(&in_class->fBase, in_mime_class, in_scheme_class);

	/* Override */
	in_class->fBase.fNewProc = MultiContentChannel_New;
	in_class->fBase.fDeleteProc = TMultiContentChannel_Delete;
	in_class->fBase.fProgressProc = TMultiContentChannel_Progress;
	in_class->fBase.fAbortProc = TMultiContentChannel_Abort;
}

/*
 * MultiContent
 */
/* private */
#define iTMultiContent_ChainChildLast(self,ppix,pix) TDataArena_ChainChildLast((self)->fClass->fArena,(ppix),(pix))
#define iTMultiContent_ParentItem(self,pix)	TDataArena_ParentItem((self)->fClass->fArena, (pix))
#define iTMultiContent_ChainChildFirst(self,ppix,pix)	TDataArena_ChainChildFirst((self)->fClass->fArena,(ppix),(pix))
#define iTMultiContent_RemoveItem(self,pix)	TDataArena_RemoveItem((self)->fClass->fArena,(pix))


/* protected */

slim_pix
iTMultiContent_NthItem(iTMultiContent *self, slim_int in_index)
{
	slim_int i;
	slim_pix pix;
	
	pix = iTMultiContent_FirstItem(self);
	
	for(i = 0; pix && i < in_index; i++){
		pix = iTMultiContent_NextItem(self, pix);
	}

	return pix;
}

slim_int
iTMultiContent_ItemIndex(iTMultiContent *self, slim_pix in_pix)
{
	slim_int i;
	slim_pix pix;
	pix = iTMultiContent_FirstItem(self);
	for(i=0; pix != slim_pix_nil; i++){
		if(pix == in_pix)
			break;
		pix = iTMultiContent_NextItem(self, pix);
	}
	if(!pix)
		return -1;
	return i;
}

slim_pix
iTMultiContent_AppendItemX(iTMultiContent *self, TMultiContentItem *in_item, slim_int in_size, slim_bool in_pending)
{
	slim_pix pix, root_pix;


	pix = iTMultiContent_NewItem(self, in_size);
	if(!pix)
		return slim_pix_nil;

	iTMultiContent_SetItem(self, pix, in_item, in_size);
	if(in_pending){
		root_pix = self->fPendingItemListPix;
		self->fPendingItemListLength++;
		SLIM_ASSERT(self->fPendingItemListLength > 0);
	}else{
		root_pix = self->fItemListPix;
		self->fItemListLength++;
		SLIM_ASSERT(self->fItemListLength > 0);
	}
	iTMultiContent_ChainChildLast(self, root_pix, pix);
	return pix;
}

void
iTMultiContent_InitItem(iTMultiContent *self, TMultiContentItem *in_item)
{
	in_item->fContentSpec = slim_nil;
}

void
iTMultiContent_TidyItemX(iTMultiContent *self, TMultiContentItem *in_item, slim_bool in_pending)
{
	if(self->fClass->fTidyItem)
		(*self->fClass->fTidyItem)(self, in_item, in_pending);
	if(in_item->fContentSpec)
		TContentSpec_Disuse(in_item->fContentSpec);
}

void
iTMultiContent_DeleteItem(iTMultiContent *self, slim_pix in_pix)
{

	void *item;
	slim_bool pending;

	if(iTMultiContent_ParentItem(self, in_pix) == self->fItemListPix){
		pending = slim_false;
	}else if(iTMultiContent_ParentItem(self, in_pix) == self->fPendingItemListPix){
		pending = slim_true;
	}else{
		/* must be unchained item.
		 * unchained item must be tidied before calling this function. 
		 */
		iTMultiContent_RemoveItem(self, in_pix);
		return;
	}
	
	item = iTMultiContent_LockItem(self, in_pix);
	iTMultiContent_TidyItemX(self, item, pending);
	iTMultiContent_UnlockItem(self, in_pix);

	if(!pending){
		self->fItemListLength--;
		SLIM_ASSERT(self->fItemListLength >= 0);
	}else{
		self->fPendingItemListLength--;
		SLIM_ASSERT(self->fPendingItemListLength >= 0);
	}
	iTMultiContent_RemoveItem(self, in_pix);
}

slim_pix
iTMultiContent_ForeachItemX(iTMultiContent *self, slim_pix in_start, MultiContent_ForeachItemProc in_proc, slim_opaque in_arg, slim_bool in_pending)
{
	slim_pix pix, found;
	slim_int err;
	void *item;
	TDataArenaVisit visit;

	pix = in_start;
	if(!pix){
		if(in_pending)
			pix = iTMultiContent_FirstChild(self, self->fPendingItemListPix);
		else
			pix = iTMultiContent_FirstChild(self, self->fItemListPix);
	}

	if(!pix)
		return slim_pix_nil;

	if(in_pending){
		SLIM_ASSERT(iTMultiContent_ParentItem(self, pix) == self->fPendingItemListPix);
	}else{
		SLIM_ASSERT(iTMultiContent_ParentItem(self, pix) == self->fItemListPix);
	}

	found = slim_pix_nil;
	if (TDataArena_BeginVisit(self->fClass->fArena, pix, &visit)) {
		item = TDataArena_VisitAt(self->fClass->fArena, pix, &visit);
		while(item){
			err = (*in_proc)(pix, item, in_arg);
			if(err == SLIM_FOREACH_E_BREAK){
				found = TTreeVisit_CurrentPix(&visit);
				break;
			}
			item = TDataArena_VisitNext(self->fClass->fArena, &visit);
		}
		TDataArena_EndVisit(self->fClass->fArena, &visit);
	}
	return found;
}

static slim_int
MultiContent_FindItemBySpec(slim_pix in_pix, TMultiContentItem *in_item, slim_opaque in_arg)
{
	if(in_item->fContentSpec == (TContentSpec)in_arg)
		return SLIM_FOREACH_E_BREAK;
	return SLIM_FOREACH_E_CONTINUE;
}

slim_pix
iTMultiContent_FindItemBySpecX(iTMultiContent *self, slim_pix in_start, TContentSpec in_spec, slim_bool in_pending)
{
	return iTMultiContent_ForeachItemX(self, in_start, MultiContent_FindItemBySpec, (slim_opaque)in_spec, in_pending);
}

static slim_int
MultiContent_FindItemByURL(slim_pix in_pix, TMultiContentItem *in_item, slim_opaque in_arg)
{
	if (in_item->fContentSpec && 
		URLSchemeInfo_CompareURL(TContentSpec_Class(in_item->fContentSpec)->fURLSchemeInfoClass,
			TContentSpec_URL(in_item->fContentSpec), (TURLString)in_arg, SLIM_URLSS_CMP_ALL)){
		return SLIM_FOREACH_E_BREAK;
	}
	return SLIM_FOREACH_E_CONTINUE;
}

slim_pix
iTMultiContent_FindItemByURLX(iTMultiContent *self, slim_pix in_start, TURLString in_url, slim_bool in_pending)
{
	return iTMultiContent_ForeachItemX(self, in_start, MultiContent_FindItemByURL, (slim_opaque)in_url, in_pending);
}

slim_int
iTMultiContent_NewPendingContentSpec(iTMultiContent *self, TContentRequest *in_req, TContentSpec *out_spec)
{
	slim_int err;
	TContentClass *contcls = self->fClass->fContentClass;
	iTContentSpec *ispec;

	if(in_req){
		if(TContentRequest_HTTPHeader(in_req)){
			/* remove HTTPHeader from in_req */
			TString header = TContentRequest_HTTPHeader(in_req);
			TContentRequest_ForgetHTTPHeader(in_req);
			TString_Delete(header);
		}
	}

	*out_spec = Content_NewContentSpec(contcls, in_req);
	if(!*out_spec)
		return SLIM_E_NOMEM;
		
	err = SLIM_E_OK;
	ispec = TContentSpec_Lock(*out_spec);
	if(!in_req){
		/* dummy url */
		ispec->fURL = URLString_NewSS(slim_nil, 0);
		if(!ispec->fURL)
			err = SLIM_E_NOMEM;
	}
	ispec->fChannelState = SLIM_CONTENTSTATE_READINGCACHE; /* Ugh! */
	ispec->fContentChannelClass = &self->fClass->fMultiContentChannelClass->fBase;
	ispec->fContentChannel = (*ispec->fContentChannelClass->fNewProc)(ispec->fContentChannelClass, *out_spec, SLIM_FLAG_NONE);
	if(!ispec->fContentChannel){
		err = SLIM_E_NOMEM;
	}else{
		iTMultiContentChannel *ichannel;
		ichannel = TMultiContentChannel_Lock(ispec->fContentChannel);
		ichannel->fContent = self->fHandle;
		TMultiContentChannel_Unlock(ispec->fContentChannel);
	}
	TContentSpec_Unlock(*out_spec);
	if(err != SLIM_E_OK){
		TContentSpec_Disuse(*out_spec);
		return SLIM_E_NOMEM;
	}
	TContentSpecList_Append(&contcls->fContentSpecList, *out_spec, SLIM_CONTSPCLIST_FLAG_INHIBIT_SHARE);
	return SLIM_E_OK;
}

slim_int
iTMultiContent_NewContentSpec(iTMultiContent *self, TContentRequest *in_req, TContentSpec *out_spec)
{
	slim_int err;

	if(self->fClass->fNewContentSpec)
		err = (*self->fClass->fNewContentSpec)(self, in_req, out_spec);
	else{
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
	}

	return err;
}

void
iTMultiContent_MovePendingSpec(iTMultiContent *self, slim_pix in_pend_pix, slim_pix in_pix)
{
	TMultiContentItem *pending_item, *item;
	/*
	 * In TContentSpec_Disuse, TContentChannelClass::fAbortProc is called if there exists content channel.
	 * It is possible to override TContentChannelClass::fAbortProc, so we should not assume that it's "locate-safe".
	 */
	
	item = iTMultiContent_LockItem(self, in_pix);
	pending_item = iTMultiContent_LockItem(self, in_pend_pix);
	if(item->fContentSpec){
		SLIM_ASSERT(slim_false);
		TContentSpec_Disuse(item->fContentSpec);
	}
	item->fContentSpec = pending_item->fContentSpec;
	TContentSpec_Use(item->fContentSpec);
	SLIM_ASSERT(TContentSpec_ContentChannel(item->fContentSpec) != slim_nil);
	iTMultiContent_UnlockItem(self, in_pend_pix);
	iTMultiContent_UnlockItem(self, in_pix);
	iTMultiContent_DeleteItem(self, in_pend_pix);
}

slim_pix
iTMultiContent_PendingRootItem(iTMultiContent *self)
{
	slim_pix pix, found;
	TMultiContentItem *item;

	pix = iTMultiContent_FirstPendingItem(self);
	if(!pix)
		return pix;

	item = iTMultiContent_LocateItem(self, pix);
	if(TContentSpec_ContentType(item->fContentSpec) == SLIM_MIME_APPLICATION_X_MULTICONT_PEND_ROOT)
		found = pix;
	else
		found = slim_pix_nil;
	iTMultiContent_UnlocateItem(self, pix);

	return found;
}

slim_pix
iTMultiContent_AddPendingRootItem(iTMultiContent *self)
{
	slim_int err;
	slim_pix pix;
	TContentRequest req;
	TURLString url;
	TMultiContentItem item;

	SLIM_STRUCT_UNINITIALIZE(item);

	pix = iTMultiContent_PendingRootItem(self);
	if(pix)
		return pix;

	url = URLString_NewSS(slim_nil, 0);
	if (url == slim_nil)
		return slim_pix_nil;
	err = TContentRequest_I18NInitializeUS(&req, self->fClass->fContentClass,
		SLIM_FLAG_NONE, SLIM_CONTENT_METHOD_GET, slim_nil, url, SLIM_CHARSET_US_ASCII, slim_nil);
	TURLString_Delete(url);

	if(err == SLIM_E_OK){
		err = iTMultiContent_NewPendingContentSpec(self, &req, &item.fContentSpec);
		TContentRequest_Finalize(&req);
	}

	if(err != SLIM_E_OK)
		return slim_pix_nil;

	TContentSpec_SetContentType(item.fContentSpec, SLIM_MIME_APPLICATION_X_MULTICONT_PEND_ROOT);

	pix = iTMultiContent_AppendPendingItem(self, &item, sizeof(item));
	if(!pix){
		TContentSpec_Disuse(item.fContentSpec);
		return slim_pix_nil;
	}

	iTMultiContent_ChainChildFirst(self, self->fPendingItemListPix, pix);
	return pix;
}

slim_bool
iTMultiContent_Init(iTMultiContent *self, TMultiContent in_handle, TMultiContentClass *in_class)
{
	self->fClass = in_class;
	self->fRefCount = 1;
	self->fHandle = in_handle;
	
	self->fItemListLength = 0;
	self->fItemListPix = iTMultiContent_NewItem(self, 1);
	if(!self->fItemListPix)
		return slim_false;

	self->fPendingItemListLength = 0;
	self->fPendingItemListPix = iTMultiContent_NewItem(self, 1);
	if(!self->fPendingItemListPix){
		iTMultiContent_RemoveItem(self, self->fItemListPix);
		return slim_false;
	}
	return slim_true;
}

void
iTMultiContent_Tidy(iTMultiContent *self)
{
	slim_pix cur, next;

	SLIM_ASSERT(self->fRefCount == 0);
	cur = iTMultiContent_FirstItem(self);
	while(cur){
		next = iTMultiContent_NextItem(self, cur);
		iTMultiContent_DeleteItem(self, cur);
		cur = next;
	}
	SLIM_ASSERT(iTMultiContent_ListLength(self) == 0);
	iTMultiContent_RemoveItem(self, self->fItemListPix);

	cur = iTMultiContent_FirstPendingItem(self);
	while(cur){
		next = iTMultiContent_NextItem(self, cur);
		iTMultiContent_DeleteItem(self, cur);
		cur = next;
	}
	SLIM_ASSERT(iTMultiContent_PendingListLength(self) == 0);
	iTMultiContent_RemoveItem(self, self->fPendingItemListPix);
}

void
MultiContent_Initialize(TMultiContentClass *in_class, TContentClass *in_contcls, TDataArena *in_arena, TMultiContentChannelClass *in_channelcls)
{
	in_class->fContentClass = in_contcls;
	in_class->fArena = in_arena;
	in_class->fClassID = SLIM_MULTICONT_CLSID_UNKNOWN;
	in_class->fMultiContentChannelClass = in_channelcls;
	in_class->fReviverClass = slim_nil;
	in_class->fTidy = slim_nil;
	in_class->fNewContentSpec = slim_nil;
	in_class->fTidyItem = slim_nil;
	in_class->fUpdateContentSpec = slim_nil;
	in_class->fAbort = slim_nil;
	in_class->fGetInfo = slim_nil;
}

void
MultiContent_Finalize(TMultiContentClass *in_class)
{
}

/* public */

slim_int
TMultiContent_OpenContentX(TMultiContent self, TContentRequest *in_req, slim_pix in_index, TContent *out_cont)
{
	iTMultiContent *iself;
	slim_int err;
	TContentSpec spec = slim_nil;
	TContentClass *contcls;

	iself = TMultiContent_Lock(self);
	contcls = iself->fClass->fContentClass;
	if(!in_index){
		err = iTMultiContent_NewContentSpec(iself, in_req, &spec);
	}else{ /* by pix */
		TMultiContentItem *item;
		err = SLIM_E_NOTFOUND;
		item = iTMultiContent_LocateItem(iself, in_index);
		if(item->fContentSpec){
			err = SLIM_E_OK;
			spec = item->fContentSpec;
			TContentSpec_Use(spec);
		}
		iTMultiContent_UnlocateItem(iself, in_index);
	}
	TMultiContent_Unlock(self);
	if(err != SLIM_E_OK)
		return err;
	*out_cont = Content_New(contcls, in_req);
	if(!*out_cont){
		TContentSpec_Disuse(spec);
		return SLIM_E_NOMEM;
	}
	TContent_SetContentSpec(*out_cont, spec);
	TContent_SetMultiContent(*out_cont, TMultiContent_Copy(self));
	return SLIM_E_OK;
}

TMultiContent
TMultiContent_Copy(TMultiContent self)
{
	iTMultiContent *iself;

	iself = TMultiContent_Lock(self);
	SLIM_ASSERT(iself->fRefCount >= 0);
	iself->fRefCount++;
	TMultiContent_Unlock(self);
	return self;
}

slim_int
TMultiContent_NewReviver(TMultiContent self, TMultiContentReviver *out_reviver)
{
	iTMultiContent *iself;
	slim_int err;

	iself = TMultiContent_Lock(self);
	if(iself->fClass->fReviverClass){
		err = MultiContentReviver_New(iself->fClass->fReviverClass, iself, out_reviver);
	}else{
		err = SLIM_E_INVAL;
	}
	TMultiContent_Unlock(self);
	return err;
}

void
TMultiContent_Close(TMultiContent self)
{
	iTMultiContent *iself;

	iself = TMultiContent_Lock(self);
	iself->fRefCount--;
	SLIM_ASSERT(iself->fRefCount >= 0);
	if(iself->fRefCount <= 0){
		(*iself->fClass->fTidy)(iself);
		TMultiContent_Unlock(self);
		TMultiContent_Delete0(self);
	}else{
		TMultiContent_Unlock(self);
	}
}

void
TMultiContent_Abort(TMultiContent self)
{
	iTMultiContent *iself;

	iself = TMultiContent_Lock(self);
	if (iself->fClass->fAbort != slim_nil) {
		(*iself->fClass->fAbort)(iself);
	}
	TMultiContent_Unlock(self);
}

/**
 * Gets information about a multi-content object.
 *
 * @param[in] self is a handle to the object.
 * @param[out] out_info is a pointer to TMultiContentInfo.
 *
 * @retval SLIM_E_OK Successful.
 * @retval SLIM_E_INVAL Invalid arguments.
 * @retval SLIM_E_NOTFOUND No content.
 *
 * - It is not necessary that a caller initializes out_info because the function will do it.
 * - out_info is useful only when the function returns SLIM_E_OK.
 */
slim_int
TMultiContent_GetInfo(TMultiContent self, TMultiContentInfo *out_info)
{
	slim_int result;
	iTMultiContent *iself;

	result = SLIM_E_INVAL;

	if (out_info != slim_nil) {
		out_info->fURL = slim_nil;
		out_info->fCertList = slim_nil;

		iself = TMultiContent_Lock(self);
		if (iself->fClass->fGetInfo != slim_nil) {
			result = (*iself->fClass->fGetInfo)(iself, out_info);
		}
		TMultiContent_Unlock(self);
	}

	return result;
}
