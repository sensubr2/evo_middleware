/*
	slim_svg_image_maker.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/private/www/ml/svg/svgimake.h>
#include <slim/private/www/ml/svg/svgread.h>
#include <slim/private/www/ml/svg/svgdom.h>
#include <slim/private/www/ml/svg/svgat.h>
#include <slim/private/www/ml/svg/svgkw.h>

#ifdef  SLIM_CONFIG_USE_SVG


static slim_int
TSVGImageMaker_Image_AppendDocument(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_parent_ditem)
{
	slim_pix pix;

	SLIM_ASSERT(!TSVGDisplay_FirstChildItem(&(self->fDisplay), in_parent_ditem));

	pix = TDocTravList_NewTranslateItem(&(self->fDocTravList), in_doc, TSVGDocument_Root(in_doc), in_parent_ditem);
	if (slim_pix_nil == pix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}
	
	if (!TSVGDocument_IsStarted(in_doc)) {
		TSVGPlayInfo_NotifyStartLoad(&(self->fPlayInfo));	
	}

	TDocTravList_ChainItemLast(&(self->fDocTravList), pix);

	return SLIM_E_OK;
}

void
TDocTravItem_Set(TDocTravItem* self, slim_int in_type, TSVGDocument* in_doc, slim_pix in_docroot, slim_pix in_dispparent)
{
	self->fType        = in_type;
	self->fInvisibleDepth = 0;
	self->fDocument    = in_doc;
	self->fRoot        = in_docroot;
	self->fDispParent  = in_dispparent;
	self->fDispCurrent = slim_pix_nil;
	self->fError       = slim_false;
	self->fBox         = slim_nil;
	self->fNumAnimate  = 0;
	TPageOutlineTraverse_Initialize(&(self->fTrav), in_docroot, SLIM_DOWN);
}

void
TDocTravItem_LockBox(TDocTravItem* self)
{
	self->fBox = TSVGDocument_LockBox(self->fDocument, self->fTrav.fPix);
}

void
TDocTravItem_UnlockBox(TDocTravItem* self)
{
	TSVGDocument_UnlockBox(self->fDocument, self->fTrav.fPix);
}

slim_bool
TDocTravList_Initialize(TDocTravList* self, TTree* in_allocator)
{
	self->fAllocator = in_allocator;
	self->fList = TTree_ZeroNewItem(self->fAllocator, 1);
	SLIM_SVG_TRACE_IF(!self->fList);

	return (slim_pix_nil != self->fList);
}

void
TDocTravList_Finalize(TDocTravList* self)
{
	TTree_Remove(self->fAllocator, self->fList);
	self->fList = slim_pix_nil; /* for safe */
}

slim_pix
TDocTravList_NewItem(TDocTravList* self, slim_int in_type, TSVGDocument* in_doc, slim_pix in_box, slim_pix in_disp)
{
	slim_pix ret;
	TDocTravItem* item;

	ret  = TTree_NewItem(self->fAllocator, sizeof(TDocTravItem));
	if (!ret) { 
		SLIM_SVG_TRACE();
		return slim_pix_nil; 
	}

	item = TTree_LocateItem(self->fAllocator, ret);
	TDocTravItem_Set(item, in_type, in_doc, in_box, in_disp);
	TTree_UnlocateItem(self->fAllocator, ret);

	return ret;
}

void
TDocTravList_Remove(TDocTravList* self, slim_pix in_item)
{
	TTree_Remove(self->fAllocator, in_item);
}

void
TDocTravList_Defer(TDocTravList* self, slim_pix in_item)
{
	TTree_Unchain(self->fAllocator, in_item);
	TTree_ChainChildLast(self->fAllocator, self->fList, in_item);
}

slim_pix
TDocTravList_SameDocItem(TDocTravList *self, TSVGDocument *in_doc, slim_int in_type)
{
	slim_pix pix;
	pix = TDocTravList_FirstChild(self);
	for (; slim_pix_nil != pix; pix = TDocTravList_Next(self, pix)) {
		TSVGDocument *doc;
		TDocTravItem *item;
		slim_int type;
		item = TDocTravList_LocateItem(self, pix);
		doc = item->fDocument;
		type = item->fType;
		TDocTravList_UnlocateItem(self, pix);
		if (doc == in_doc && type == in_type)
			return pix;
	}
	return slim_pix_nil;
}

static void
TDocAnimItem_Set(TDocAnimItem* self, TSVGDocument* in_doc, slim_int in_nexp)
{
	self->fDocument   = in_doc;
	self->fNextExpire = in_nexp;
	self->fVisited    = slim_false;
	self->fActive     = slim_true;
}

static void
TDocAnimItem_Deactivate(TDocAnimItem* self)
{
	self->fNextExpire = 0;
	self->fVisited    = slim_true;
	self->fActive     = slim_false;
}

static slim_bool
TDocAnimItem_IsActive(TDocAnimItem* self)
{
	return (self->fActive);
}

static slim_int
TDocAnimItem_NextExpire(TDocAnimItem* self)
{
	SLIM_ASSERT(TDocAnimItem_IsActive(self));
	return self->fNextExpire;
}

static void
TDocAnimItem_Activate(TDocAnimItem* self, slim_int in_nexp)
{
	self->fNextExpire = in_nexp;
	self->fVisited    = slim_false;
	self->fActive     = slim_true;
}

slim_int
TDocAnimList_ItemNextExpire(TDocAnimList* self, slim_pix in_pix)
{
	TDocAnimItem* item;
	slim_int nexp;

	item = TDocAnimList_LockItem(self, in_pix);
	nexp = TDocAnimItem_NextExpire(item);
	TDocAnimList_UnlockItem(self, in_pix);

	return nexp;
}

slim_int
TDocAnimList_ItemIsActive(TDocAnimList* self, slim_pix in_pix)
{
	TDocAnimItem* item;
	slim_int actv;

	item = TDocAnimList_LockItem(self, in_pix);
	actv = TDocAnimItem_IsActive(item);
	TDocAnimList_UnlockItem(self, in_pix);

	return actv;
}

static slim_bool
TDocAnimList_ItemPairIsOrderdLT(TDocAnimList* self, slim_pix in_prev, slim_pix in_next)
{
	slim_bool aprev, anext;

	aprev = TDocAnimList_ItemIsActive(self, in_prev);
	anext = TDocAnimList_ItemIsActive(self, in_next);
	
	if ((!aprev) && (!anext)) {
		return slim_true;
	} else if (!aprev) {
		return slim_false;
	} else if (!anext) {
		return slim_true;
	} else {
		return SLIM_SVG_TICK_LT(TDocAnimList_ItemNextExpire(self, in_prev), TDocAnimList_ItemNextExpire(self, in_next));
	}
}

#ifdef SLIM_CONFIG_DEBUG
static slim_bool
TDocAnimList_ItemPairIsOrderdLE(TDocAnimList* self, slim_pix in_prev, slim_pix in_next)
{
	slim_bool aprev, anext;

	aprev = TDocAnimList_ItemIsActive(self, in_prev);
	anext = TDocAnimList_ItemIsActive(self, in_next);
	
	if ((!aprev) && (!anext)) {
		return slim_true;
	} else if (!aprev) {
		return slim_false;
	} else if (!anext) {
		return slim_true;
	} else {
		return SLIM_SVG_TICK_LE(TDocAnimList_ItemNextExpire(self, in_prev), TDocAnimList_ItemNextExpire(self, in_next));
	}
}

static slim_bool
TDocAnimList_DebugIsValid(TDocAnimList* self)
{
	slim_pix item, prev;

	prev = slim_pix_nil;
	item = TDocAnimList_FirstItem(self);
	while (item) {
		slim_bool valid;
		
		if (prev) {
			valid = TDocAnimList_ItemPairIsOrderdLE(self, prev, item);
			if (!valid) {
				SLIM_ASSERT(slim_false);
				return slim_false;
			}
		}

		prev = item;
		item = TDocAnimList_Next(self, item);
	}

	return slim_true;
}
#endif

slim_bool
TDocAnimList_Initialize(TDocAnimList* self, TTree* in_alloc)
{
	self->fAllocator = in_alloc;
	self->fList      = TTree_NewItem(in_alloc, 1);
	SLIM_SVG_TRACE_IF(!self->fList);

	return (slim_pix_nil != self->fList);
}

static slim_bool
TDocAnimList_InitCopy(TDocAnimList* self, TTree* in_alloc, TDocAnimList* in_list)
{
	slim_bool ok;
	slim_pix  pix;

	/* share allocator */
	ok = TDocAnimList_Initialize(self, in_alloc);
	if (!ok) {
		return ok;
	}

	pix = TDocAnimList_FirstItem(in_list);
	while (pix) {
		TDocAnimItem* item;
		slim_pix copy;

		item = TDocAnimList_LockItem(in_list, pix);
		copy = TDocAnimList_New(self, item->fDocument, 0);
		TDocAnimList_UnlockItem(in_list, pix);

		if (copy) {
			if (TDocAnimItem_IsActive(item)) {
				item = TDocAnimList_LockItem(in_list, copy);
				TDocAnimItem_Activate(item, TDocAnimList_ItemNextExpire(in_list, pix));
				TDocAnimList_UnlockItem(in_list, copy);
			} else {
				item = TDocAnimList_LockItem(in_list, copy);
				TDocAnimItem_Deactivate(item);
				TDocAnimList_UnlockItem(in_list, copy);
			}
			TDocAnimList_Insert(self, copy, slim_pix_nil);
		} else {
			ok = slim_false;
			break;
		}

		pix = TDocAnimList_Next(in_list, pix);
	}

	if (!ok) {
		TDocAnimList_Finalize(self);
	}

	SLIM_ASSERT(TDocAnimList_DebugIsValid(self));
	return ok;
}

void
TDocAnimList_Finalize(TDocAnimList* self)
{
	TTree_Remove(self->fAllocator, self->fList);
	self->fList = slim_pix_nil;
}

slim_pix
TDocAnimList_New(TDocAnimList* self, TSVGDocument* in_doc, slim_int in_nexp)
{
	slim_pix ret;
	TDocAnimItem* item;

	ret  = TTree_NewItem(self->fAllocator, sizeof(TDocAnimItem));
	if (!ret) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	item = TTree_LocateItem(self->fAllocator, ret);
	TDocAnimItem_Set(item, in_doc, in_nexp);
	TTree_UnlocateItem(self->fAllocator, ret);

	return ret;
}

void
TDocAnimList_Remove(TDocAnimList* self, slim_pix in_item)
{
	TTree_Remove(self->fAllocator, in_item);
}

void
TDocAnimList_Unchain(TDocAnimList* self, slim_pix in_item)
{
	TTree_Unchain(self->fAllocator, in_item);
}


slim_int
TDocAnimList_Insert(TDocAnimList* self, slim_pix in_item, slim_pix in_sentinel)
{
	slim_pix pix;

	SLIM_ASSERT(!TTree_IsChained(self->fAllocator, in_item));

	pix = TDocAnimList_FirstItem(self);
	while (pix) {
		if (in_sentinel && pix == in_sentinel) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

		if (TDocAnimList_ItemPairIsOrderdLT(self, in_item, pix)) {
			break;
		}
 
		pix = TDocAnimList_Next(self, pix);
	}

	TTree_ChainChildBefore(self->fAllocator, self->fList, pix, in_item);
	SLIM_ASSERT(TDocAnimList_DebugIsValid(self));

	return SLIM_E_OK;
}

slim_pix
TDocAnimList_Add(TDocAnimList* self, TSVGDocument* in_doc, slim_int in_nexp)
{
	slim_pix pix;

	pix = TDocAnimList_New(self, in_doc, in_nexp);
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}
			
	TDocAnimList_Insert(self, pix, slim_pix_nil);

	return pix;
}


slim_bool
TDocAnimList_IsActive(TDocAnimList* self)
{
	slim_bool ret;
	slim_pix  pix;

	pix = TDocAnimList_FirstItem(self);
	if (!pix) {
		return slim_false;
	} else {
		ret = TDocAnimList_ItemIsActive(self, pix);
	}

	return ret;
}

slim_int
TDocAnimList_NextExpire(TDocAnimList* self)
{
	SLIM_ASSERT(TDocAnimList_IsActive(self));
	return TDocAnimList_ItemNextExpire(self, TDocAnimList_FirstItem(self));
}

static slim_int
TDocAnimList_SleepTime(TDocAnimList* self, slim_int in_curr)
{
	if (!TDocAnimList_IsActive(self)) {
		return SLIM_INT_MAX;
	}

	return SLIM_MAX(0, TDocAnimList_NextExpire(self) - in_curr);
}



static void
TDocAnimList_Wakeup(TDocAnimList* self, slim_int in_nexp)
{
	slim_pix pix;
	TDocAnimItem* item;

	pix = TDocAnimList_FirstItem(self);
	while (pix) {
		item = TDocAnimList_LockItem(self, pix);
		if(TDocAnimItem_IsActive(item)) {
			TDocAnimItem_Activate(item, SLIM_SVG_TICK_MIN(in_nexp, TDocAnimItem_NextExpire(item)));
		} else {
			TDocAnimItem_Activate(item, in_nexp);
		}
		TDocAnimList_UnlockItem(self, pix);
		pix = TDocAnimList_Next(self, pix);
	}

	SLIM_ASSERT(TDocAnimList_DebugIsValid(self));
}

static slim_pix
TDocAnimList_FindByDocument(TDocAnimList* self, TSVGDocument* in_doc)
{
	slim_pix pix;

	pix = TDocAnimList_FirstItem(self);
	while (pix) {
		TDocAnimItem* item;
		slim_bool found;

		item = TDocAnimList_LocateItem(self, pix);
		found = (item->fDocument == in_doc);
		TDocAnimList_UnlocateItem(self, pix);

		if (found) {
			break;
		}

		pix = TDocTravList_Next(self, pix);
	}

	return pix;
}


void
TDocAnimList_WakeupDocument(TDocAnimList* self, TSVGDocument *in_doc, slim_int in_nexp)
{
	slim_pix pix = TDocAnimList_FindByDocument(self, in_doc);
	TDocAnimItem *item;

	if (slim_pix_nil == pix)
		return;
	
	item = TDocAnimList_LocateItem(self, pix);
	TDocAnimItem_Activate(item, in_nexp);
	TDocAnimList_UnlocateItem(self, pix);

	TDocAnimList_Unchain(self, pix);
	TDocAnimList_Insert(self, pix, slim_pix_nil);

	SLIM_ASSERT(TDocAnimList_DebugIsValid(self));

}

static slim_bool
TDocAnimList_IsTimeProcessing(TDocAnimList *self)
{
	slim_pix pix;
	slim_bool ok;
	TDocAnimItem *item;
	TSMILTimingManager *timing;

	pix = TDocAnimList_FirstItem(self);
	while (pix) {
		item = TDocAnimList_LocateItem(self, pix);
		timing = TSVGDocument_Timing(item->fDocument);
		ok = TSMILTimingManager_HasNextTimer(timing);
		TDocAnimList_UnlocateItem(self, pix);
		if (ok)
			return slim_true;
		pix = TDocTravList_Next(self, pix);
	}

	return slim_false;
}

static slim_bool
TDocAnimItem_ShouldExpire(TDocAnimItem* self, slim_int in_curr)
{
	slim_int nexp;

	if (!TDocAnimItem_IsActive(self)) {
		return slim_false;
	}

	nexp = TDocAnimItem_NextExpire(self);

	if (SLIM_SVG_TICK_LT(nexp, in_curr)) {
		return slim_true; /* should expire if time is over */
	} else if (nexp == in_curr) {
		return !self->fVisited;
	} else {
		return slim_false;
	}
}

static void
TDocAnimItem_SetVisited(TDocAnimItem* self)
{
	self->fVisited = slim_true;
}

static slim_bool
TDocAnimList_ShouldExpire(TDocAnimList* self, slim_int in_curr)
{
	slim_pix pix;
	slim_bool ret;
	TDocAnimItem* item;

	pix = TDocAnimList_FirstItem(self);
	if (!pix) {
		return slim_false;
	} else {
		item = TDocAnimList_LocateItem(self, pix);
		ret = TDocAnimItem_ShouldExpire(item, in_curr);
		TDocAnimList_UnlocateItem(self, pix);
		return ret;
	}

}

void
TSVGPlayInfo_Clear(TSVGPlayInfo* self)
{
	self->fNumLoading = self->fNumRequesting = 0;
	self->fCurrentTick = 0;
	self->fStartType = SLIM_SVG_PLAY_START_UNISON;
	self->fAllowStart = slim_false;
}

void
TSVGPlayInfo_NotifyStartLoad(TSVGPlayInfo* self)
{
	self->fNumLoading++;
}

void
TSVGPlayInfo_NotifyEndLoad(TSVGPlayInfo* self)
{
	SLIM_ASSERT(0 < self->fNumLoading);
	self->fNumLoading--;
}

void
TSVGPlayInfo_NotifyPostRequest(TSVGPlayInfo* self)
{
	self->fNumRequesting++;
}

void
TSVGPlayInfo_NotifyRespondRequest(TSVGPlayInfo* self)
{
	SLIM_ASSERT(0 < self->fNumRequesting);
	self->fNumRequesting--;
}

slim_bool
TSVGPlayInfo_CanStart(TSVGPlayInfo* self)
{
	slim_bool all_ready;

	all_ready = TSVGPlayInfo_AllReady(self);

	switch (self->fStartType) {
	case SLIM_SVG_PLAY_START_EXPLICIT:
		return all_ready && self->fAllowStart;
	case SLIM_SVG_PLAY_START_SOLO:
		return slim_true;
	case SLIM_SVG_PLAY_START_UNISON:
		return all_ready;
	default:
		SLIM_ASSERT(slim_false);
		return slim_false;
	}
}

slim_svg_request
RequestURLContext_Handle(TRequestURLContext in_req)
{
	return (slim_svg_request)in_req;
}

TRequestURLContext
RequestURLContext_Entity(slim_svg_request in_handle)
{
	return (TRequestURLContext)in_handle;
}

TRequestURLContext
RequestURLContext_New(slim_svg_document in_caller, slim_pix in_box, slim_int in_type)
{
	slim_int err;
	slim_handle h;
	iTRequestURLContext* iself;

	h = slim_handle_alloc(sizeof(iTRequestURLContext));
	if (!h) {
		SLIM_SVG_TRACE();
		return slim_nil;
	}

	iself = slim_handle_lock(h);
	iself->fRefCount = 1;
	iself->fHref = slim_nil;
	iself->fTarget = slim_nil;
	iself->fType = in_type;
	iself->fStyleSheetEntry = slim_pix_nil;
	TSVGScope_Set(&(iself->fCaller), in_caller, in_box);

	if (in_box) {
		TSVGDocument* doc;
		TSVGBox* box;
		
		doc = SVGDocument_Entity(in_caller);
		box = TSVGDocument_LockBox(doc, in_box);

		err = TSVGDocument_GetCurrentHRefFS(doc, box, &iself->fHref);
		SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

		if (err == SLIM_E_OK){
			err = TSVGDocument_GetCurrentTargetFS(doc, box, &iself->fTarget);
			if (SLIM_E_NOTFOUND == err) {
				iself->fTarget = slim_nil;
				err = SLIM_E_OK;
			}
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				iself->fTarget = slim_nil;
			}
		}

		TSVGDocument_UnlockBox(doc, in_box);
	} else {
		iself->fHref = slim_nil;
		iself->fTarget = slim_nil;
		err = SLIM_E_OK;
	}

	if (SLIM_E_OK != err) {
		if (iself->fHref)
			TFixedString_Delete(iself->fHref);
		if (iself->fTarget)
			TFixedString_Delete(iself->fTarget);
		slim_handle_unlock(h);
		slim_handle_free(h);
		return slim_nil;
	}

	slim_handle_unlock(h);


	return (TRequestURLContext)h;
}

void
TRequestURLContext_AddRef(TRequestURLContext self)
{
	iTRequestURLContext* iself;

	iself = slim_handle_lock((slim_handle)self);
	iself->fRefCount++;
	slim_handle_unlock((slim_handle)self);
}

void
TRequestURLContext_Release(TRequestURLContext self)
{
	iTRequestURLContext* iself;
	slim_int ref;

	iself = slim_handle_lock((slim_handle)self);
	iself->fRefCount--;
	ref = iself->fRefCount;
	slim_handle_unlock((slim_handle)self);

	if (0 == ref) {
		iself = slim_handle_lock((slim_handle)self);
		if (iself->fHref)
			TFixedString_Delete(iself->fHref);
		if (iself->fTarget)
			TFixedString_Delete(iself->fTarget);
		slim_handle_unlock((slim_handle)self);
		slim_handle_free((slim_handle)self);
	}
}

slim_svg_document
TRequestURLContext_CallerDocument(TRequestURLContext self)
{
	TSVGScope caller;
	TRequestURLContext_Caller(self, &caller);
	return caller.fDocument;
}

slim_pix
TRequestURLContext_CallerContext(TRequestURLContext self)
{
	TSVGScope caller;
	slim_pix ret;

	TRequestURLContext_Caller(self, &caller);
	ret = TSVGDocument_Index(SVGDocument_Entity(caller.fDocument));

	return ret;
}

void
TRequestURLContext_Caller(TRequestURLContext self, TSVGScope* out_scope)
{
	iTRequestURLContext* iself;

	iself = slim_handle_lock((slim_handle)self);
	*out_scope = iself->fCaller;
	slim_handle_unlock((slim_handle)self);
}

slim_bool
TRequestURLContext_HasTarget(TRequestURLContext self)
{
	iTRequestURLContext* iself;
	slim_bool ok;

	iself = slim_handle_lock((slim_handle)self);
	ok = (iself->fTarget != slim_nil);
	slim_handle_unlock((slim_handle)self);

	return ok;
}

TFixedString
TRequestURLContext_MakeHref(TRequestURLContext self)
{
	iTRequestURLContext* iself;
	TFixedString ret = slim_nil;

	iself = slim_handle_lock((slim_handle)self);
	if (iself->fHref != slim_nil) {
		ret = FixedString_NewFS(iself->fHref);
	}
	slim_handle_unlock((slim_handle)self);

	return ret;
}

slim_int
TRequestURLContext_CreateHref(TRequestURLContext self, TFixedString in_url)
{
	iTRequestURLContext* iself;
	slim_int ret = SLIM_E_OK;

	iself = slim_handle_lock((slim_handle)self);
	if(in_url != slim_nil) {
		iself->fHref = FixedString_NewFS(in_url);
	}
	if(iself->fHref == slim_nil) {
		ret = SLIM_E_GENERIC;
	}
	slim_handle_unlock((slim_handle)self);

	return ret;
}

TFixedString
TRequestURLContext_MakeTarget(TRequestURLContext self)
{
	iTRequestURLContext* iself;
	TFixedString ret;

	SLIM_ASSERT(TRequestURLContext_HasTarget(self));
	iself = slim_handle_lock((slim_handle)self);
	ret = FixedString_NewFS(iself->fTarget);
	slim_handle_unlock((slim_handle)self);

	return ret;
}

slim_pix
TRequestURLContext_GetBoxPix(TRequestURLContext self)
{
	iTRequestURLContext* iself;
	slim_pix box_pix;

	iself = slim_handle_lock((slim_handle)self);
	box_pix = SVGDocument_ScopeBox(&(iself->fCaller));
	slim_handle_unlock((slim_handle)self);

	return box_pix;
}

slim_int
TRequestURLContext_Type(TRequestURLContext self)
{
	iTRequestURLContext* iself;
	slim_int type;

	iself = slim_handle_lock((slim_handle)self);
	type = iself->fType;
	slim_handle_unlock((slim_handle)self);

	return type;
}

void
TRequestURLContext_SetStyleSheetEntry(TRequestURLContext self, slim_pix in_entry_pix)
{
	iTRequestURLContext* iself;

	iself = slim_handle_lock((slim_handle)self);
	iself->fStyleSheetEntry = in_entry_pix;
	slim_handle_unlock((slim_handle)self);
}

slim_pix
TRequestURLContext_StyleSheetEntry(TRequestURLContext self)
{
	iTRequestURLContext* iself;
	slim_pix entry_pix;

	iself = slim_handle_lock((slim_handle)self);
	entry_pix = iself->fStyleSheetEntry;
	slim_handle_unlock((slim_handle)self);

	return entry_pix;
}

/*
 * TUTParams
 */
static void
TUTParams_Scroll(TUTParams* self, TFXPTuple *in_d)
{
	TFXPTuple_SetAdd(&self->fScroll, &self->fScroll, in_d);
}

static void
TUTParams_Rotate(TUTParams* self, TFXPTuple *in_center, slim_int in_deg)
{
	TFXPTransform tm;
	TFXPTuple tp;
	slim_fxp a;
	/* S = fScroll, C = center
	 * S' = rotate(degree)(S + C) - C
	 */
	TFXPTuple_SetAdd(&self->fScroll, &self->fScroll, in_center);
	SLIM_FXP_SET_INT(a, in_deg);
	TFXPTransform_SetRotate(&tm, a);
	TFXPTransform_MapTuples(&tm, &self->fScroll, &tp, 1);
	self->fScroll = tp;
	TFXPTuple_SetSub(&self->fScroll, &self->fScroll, in_center);
	/* fRotate */
	self->fRotate += in_deg;
	self->fRotate %= 360;
	if (self->fRotate < 0)
		self->fRotate += 360;
}

static void
TUTParams_Scale(TUTParams* self, TFXPTuple *in_center, slim_fxp in_scale)
{
	/* S = fScroll, C = center
	 * S' = scale(S + C) - C
	 */
	TFXPTuple_SetAdd(&self->fScroll, &self->fScroll, in_center);
	TFXPTuple_SetScaled(&self->fScroll, &self->fScroll, in_scale);
	TFXPTuple_SetSub(&self->fScroll, &self->fScroll, in_center);
	/* fScale' = s * fScale */
	SLIM_FXP_MUL(self->fScale, self->fScale, in_scale);
}

static void
TUTParams_Clear(TUTParams* self)
{
	SLIM_FXP_SET(self->fScale, cSlim_fxp_one);
	self->fRotate = 0;
	TFXPTuple_Clear(&self->fScroll);
}

static void
TUTParams_Transform(TUTParams* self, TFXPTransform* out_trans)
{
	slim_fxp r;
	TFXPTransform t;

	SLIM_FXP_SET_INT(r, self->fRotate);
	TFXPTransform_SetRotate(out_trans, r);
	TFXPTransform_SetScale(&t, self->fScale, self->fScale);
	TFXPTransform_SetAccumulate(out_trans, out_trans, &t);
}

void
TUserTransform_Clear(TUserTransform* self)
{
	/* remark to overwrite the type */
	self->fType = SLIM_SVG_USER_TRANS_TYPE_PARAMS;
	TUTParams_Clear(&self->uValue.fParams);
}

static void
TUTParams_Offset(TUTParams* self, slim_int* out_x, slim_int* out_y)
{
	*out_x = SLIM_FXP_INT(self->fScroll.fX);
	*out_y = SLIM_FXP_INT(self->fScroll.fY);
}

void
TUserTransform_Scroll(TUserTransform* self, TFXPTuple *in_d)
{
	SLIM_ASSERT(SLIM_SVG_USER_TRANS_TYPE_PARAMS == self->fType);
	TUTParams_Scroll(&self->uValue.fParams, in_d);
}

void
TUserTransform_Rotate(TUserTransform* self, TFXPTuple *in_center, slim_int in_deg)
{
	SLIM_ASSERT(SLIM_SVG_USER_TRANS_TYPE_PARAMS == self->fType);
	TUTParams_Rotate(&self->uValue.fParams, in_center, in_deg);
}

void
TUserTransform_Scale(TUserTransform* self, TFXPTuple *in_center, slim_fxp in_scale)
{
	SLIM_ASSERT(SLIM_SVG_USER_TRANS_TYPE_PARAMS == self->fType);
	TUTParams_Scale(&self->uValue.fParams, in_center, in_scale);
}

static void
TUserTransform_CurrentScroll(TUserTransform* self, TFXPTuple *out_d)
{
	SLIM_ASSERT(SLIM_SVG_USER_TRANS_TYPE_PARAMS == self->fType);
	*out_d = self->uValue.fParams.fScroll;
}

static void
TUserTransform_CurrentRotate(TUserTransform* self, slim_fxp *out_d)
{
	SLIM_ASSERT(SLIM_SVG_USER_TRANS_TYPE_PARAMS == self->fType);
	SLIM_FXP_SET_INT(*out_d, self->uValue.fParams.fRotate);
}

static void
TUserTransform_CurrentScale(TUserTransform* self, slim_fxp *out_d)
{
	SLIM_ASSERT(SLIM_SVG_USER_TRANS_TYPE_PARAMS == self->fType);
	*out_d = self->uValue.fParams.fScale;
}

void
TUserTransform_SetMatrix(TUserTransform* self, TFXPTransform* in_tm)
{
	self->fType = SLIM_SVG_USER_TRANS_TYPE_MATRIX;
	self->uValue.fMatrix = *in_tm;
}

void
TUserTransform_Transform(TUserTransform* self, TFXPTransform* out_trans)
{
	switch (self->fType) {
	case SLIM_SVG_USER_TRANS_TYPE_PARAMS:
		TUTParams_Transform(&self->uValue.fParams, out_trans);
		break;
	case SLIM_SVG_USER_TRANS_TYPE_MATRIX:
		*out_trans = self->uValue.fMatrix;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TUserTransform_Offset(TUserTransform* self, slim_int* out_x, slim_int* out_y)
{
	switch (self->fType) {
	case SLIM_SVG_USER_TRANS_TYPE_PARAMS:
		TUTParams_Offset(&self->uValue.fParams, out_x, out_y);
		break;
	case SLIM_SVG_USER_TRANS_TYPE_MATRIX:
		*out_x = *out_y = 0;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TUserTransform_OffsetToScreen(TUserTransform* self, TRect* inout_r)
{
	slim_int x, y;

	TUserTransform_Offset(self, &x, &y);
	TRect_Offset(inout_r, -x, -y);
}

void
TUserTransform_OffsetToView(TUserTransform* self, TRect* inout_r)
{
	slim_int x, y;

	TUserTransform_Offset(self, &x, &y);
	TRect_Offset(inout_r, x, y);
}

/* SVGImageMaker */



#ifdef  SLIM_CONFIG_DEBUG

static void
TSVGImageMaker_DebugStatus_Clear(TSVGImageMaker_Status* self)
{
	slim_memset(self, 0, sizeof(TSVGImageMaker_Status));
}

static slim_char*
TSVGImageMaker_DebugStateName(TSVGImageMaker* self)
{
	slim_char* ret;

	switch (self->fState) {
	case SLIM_SVG_IMAGE_MAKER_STATE_IDLING:
		ret = SLIM_T("DISPLAY_IDLING");
		break;
	case SLIM_SVG_IMAGE_MAKER_STATE_READY:
		ret = SLIM_T("DISPLAY_READY");
		break;
	case SLIM_SVG_IMAGE_MAKER_STATE_ANIMATING:
		ret = SLIM_T("DISPLAY_ANIMATING");
		break;
	case SLIM_SVG_IMAGE_MAKER_STATE_DOCPROCESSING:
		ret = SLIM_T("DISPLAY_DOCPROCESSING");
		break;
	case SLIM_SVG_IMAGE_MAKER_STATE_OVER:
		ret = SLIM_T("OVER");
		break;
	default:
		ret = SLIM_T("unknown");
		break;
	}

	return ret;
}

void
TSVGImageMaker_DebugInspect(TSVGImageMaker* self, slim_int in_type, void* in_p0, void* in_p1)
{
	switch (in_type) {
	case SLIM_SVG_IMAGE_MAKER_INSPECT_INIT:
		TSVGImageMaker_DebugStatus_Clear(&(self->fDebugStatus));
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_APPEND_DOCUMENT:
		self->fDebugStatus.fNumDocuments++;
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_APPEND_IMAGE:
		self->fDebugStatus.fNumImages++;
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_INVALID_REQUEST:
		self->fDebugStatus.fNumInvalid++;
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_PROGRESS_BEGIN:
		self->fDebugStatus.fProgressStart = slimGetTickCount();
		if (self->fClass->fDebugVerbose) {
			SLIM_DP(("[SVG Debug] ImageMaker Progress: State: %s, Current: %d", TSVGImageMaker_DebugStateName(self), TSVGImageMaker_GetCurrentTick(self)));
		}
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_PROGRESS_END:
		if (self->fClass->fDebugVerbose) {
			slim_int dur;
			dur = slimGetTickCount() - self->fDebugStatus.fProgressStart;
			SLIM_DP(("[SVG Debug] ImageMaker Progressed: State: %s, return: %d, Current: %d, Time: %d", TSVGImageMaker_DebugStateName(self), in_p0, TSVGImageMaker_GetCurrentTick(self), dur));
		}
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_BEGIN:
		self->fDebugStatus.fDocTravItemCount = 0;
		self->fDebugStatus.fDocTravStart     = slimGetTickCount();
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_END:
		if (self->fClass->fDebugVerbose) {
			slim_int dur;
			dur = slimGetTickCount() - self->fDebugStatus.fDocTravStart;
			SLIM_DP(("[SVG Debug] ImageMaker DocTrav : Ret: %d, Time: %d", in_p0, dur));
		}
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_BEGIN:
		self->fDebugStatus.fAnimateStart = slimGetTickCount();
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_END:
		if (self->fClass->fDebugVerbose) {
			slim_int dur;
			dur = slimGetTickCount() - self->fDebugStatus.fAnimateStart;
			SLIM_DP(("[SVG Debug] ImageMaker Animated : return %d, Time: %d", in_p0, dur));
		}
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_PREPARESTYLE_BEGIN:
	case SLIM_SVG_IMAGE_MAKER_INSPECT_PREPARESTYLE_END:
	case SLIM_SVG_IMAGE_MAKER_INSPECT_PROCESSSTYLE_BEGIN:
	case SLIM_SVG_IMAGE_MAKER_INSPECT_PROCESSSTYLE_END:
	case SLIM_SVG_IMAGE_MAKER_INSPECT_SCRIPT_BEGIN:
	case SLIM_SVG_IMAGE_MAKER_INSPECT_SCRIPT_END:
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_LIST:
		if (self->fClass->fDebugVerbose) {
			SLIM_DP(("[SVG Debug] ImageMaker EachAnimate : return : %d", in_p1));
		}
		break;

	case SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_LIST_START:
		self->fDebugStatus.fDocTravItemCount++;
		self->fDebugStatus.fDocTravBoxCount = 0;
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_LIST_END:
		switch (((TDocTravItem*)in_p0)->fType) {
		case SLIM_DOCTRAVITEM_TYPE_TRANSLATE:
			if (self->fClass->fDebugVerbose) {
				SLIM_DP(("[SVG Debug] ImageMaker End EachTranslate : return: %d, Box : %d", in_p1, self->fDebugStatus.fDocTravBoxCount));
			}
			break;
		case SLIM_DOCTRAVITEM_TYPE_REGISTER:
			if (self->fClass->fDebugVerbose) {
				SLIM_DP(("[SVG Debug] ImageMaker End EachRegister  : return: %d", in_p1));
			}
			break;
		}
		break;
	case SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_ITEM:
		self->fDebugStatus.fDocTravBoxCount++;
		break;
	default:
		break;
	}

	if (self->fClass->fDebugInspectProc) {
		(self->fClass->fDebugInspectProc)(self, in_type, in_p0, in_p1);
	}

}

#endif/*SLIM_CONFIG_DEBUG*/

static void
SVGImageMaker_EmitPref(TSVGImageMakerClass* in_cls)
{
	SVGDisplay_SetCharset(&(in_cls->fDisplayClass), TSVGPrefSet_Charset(in_cls->fPref));
#ifdef SLIM_CONFIG_DEBUG
	in_cls->fDebugVerbose = TSVGPrefSet_DebugVerbose(in_cls->fPref);
	in_cls->fDisplayClass.fDebugVerbose = in_cls->fDebugVerbose;
#endif
}

slim_bool
SVGImageMaker_Initialize(TSVGImageMakerClass* in_cls)
{
	in_cls->fPref = slim_nil;
	SVGDisplay_Initialize(&(in_cls->fDisplayClass));
#ifdef SLIM_CONFIG_DEBUG
	in_cls->fDebugInspectProc = slim_nil;
#endif

	return slim_true;
}

void
SVGImageMaker_Finalize(TSVGImageMakerClass* self)
{
	/* do nothing */
}

void
SVGImageMaker_SetPref(TSVGImageMakerClass* self, TSVGPrefSet* in_pref)
{
	self->fPref = in_pref;
	SVGImageMaker_EmitPref(self);
}

static void
TSVGImageMaker_ClearInvalArea(TSVGImageMaker* self)
{
	TRect_SetXYWH(&(self->fInvalArea), 0,0,0,0);
}

static void
TSVGImageMaker_AddInvalArea(TSVGImageMaker* self, TRect* in_rect)
{
	TRect clip;

	TRect_SetXYWH(&clip, 0,0, self->fWindowWidth, self->fWindowHeight);
	TRect_UnionRect(&(self->fInvalArea), in_rect, &(self->fInvalArea));
	TRect_SVG_IntersectRect(&clip, &(self->fInvalArea), &(self->fInvalArea));
}

static slim_bool
TSVGImageMaker_DisplayInit(TSVGImageMaker* self)
{
	slim_bool ok;

	ok = TSVGDisplay_Initialize(&(self->fClass->fDisplayClass), &(self->fDisplay));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	SLIM_ASSERT(slim_nil != self->fClass->fPref);
	switch (TSVGPrefSet_Smooth(self->fClass->fPref)) {
	case SLIM_SVG_SMOOTH_NONE:
		ok = TSVGDisplay_SetSmooth(&(self->fDisplay), SLIM_SVG_DISPLAY_SMOOTH_NONE);
		break;
	case SLIM_SVG_SMOOTH_MIDDLE:
		ok = TSVGDisplay_SetSmooth(&(self->fDisplay), SLIM_SVG_DISPLAY_SMOOTH_MIDDLE);
		break;
	case SLIM_SVG_SMOOTH_FULL:
		ok = TSVGDisplay_SetSmooth(&(self->fDisplay), SLIM_SVG_DISPLAY_SMOOTH_ECC);
		break;
	default:
		SLIM_ASSERT(slim_false);
	}

	SLIM_SVG_TRACE_IF(!ok);
	return ok;
}


slim_bool
TSVGImageMaker_Initialize(TSVGImageMakerClass* in_cls, TSVGImageMaker* self, TMessageQueue* in_que, TTree* in_allocator)
{
	slim_bool ok;

	self->fClass      = in_cls;
	self->fAllocator  = in_allocator;
	self->fQueue      = in_que;
	self->fWindowWidth  = 0; /* to be reset */
	self->fWindowHeight = 0; /* to be reset */
	self->fWindowSizeSpecified = slim_false;
	TUserTransform_Clear(&self->fUserTransform);
	TSVGImageMaker_ClearInvalArea(self);
	self->fState        = SLIM_SVG_IMAGE_MAKER_STATE_IDLING;
	self->fErrorState   = SLIM_SVG_IMAGE_MAKER_ERR_STATE_OK;
	self->fProcessStyleErrorState = SLIM_E_OK;
	self->fProcessAnimErrorState = SLIM_E_OK;
	self->fProcessTravErrorState = SLIM_E_OK;
	self->fProcessScriptErrorState = SLIM_E_OK;
	TSVGPlayInfo_Clear(&(self->fPlayInfo));

	ok = TSVGImageMaker_DisplayInit(self);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	TSVGDisplay_StateClear(&(self->fDisplay), &(self->fDisplayState));

	ok = TDocTravList_Initialize(&(self->fDocTravList), self->fAllocator);
	if (!ok) {
		SLIM_SVG_TRACE();
		TSVGDisplay_Finalize(&(self->fDisplay));
		return slim_false;
	}

	ok = TDocAnimList_Initialize(&(self->fDocAnimList), self->fAllocator);
	if (!ok) {
		SLIM_SVG_TRACE();
		TDocTravList_Finalize(&(self->fDocTravList));
		TSVGDisplay_Finalize(&(self->fDisplay));
		return slim_false;
	}

	self->fRootScript = slim_nil;

	TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_INIT, slim_nil, slim_nil);

	return slim_true;
}

void
TSVGImageMaker_Finalize(TSVGImageMaker* self)
{

	TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_TIDY, slim_nil, slim_nil);

	TDocAnimList_Finalize(&(self->fDocAnimList));
	TDocTravList_Finalize(&(self->fDocTravList));
	TSVGDisplay_Finalize(&(self->fDisplay));
}

static slim_bool
TSVGImageMaker_IsScriptRunning(TSVGImageMaker* self)
{
	return self->fRootScript && TSVGScript_IsRunning(self->fRootScript);
}

slim_bool
TSVGImageMaker_ShouldAnimationExpired(TSVGImageMaker* self)
{
	return TDocAnimList_ShouldExpire(&(self->fDocAnimList), TSVGImageMaker_GetCurrentTick(self));
}

slim_bool
TSVGImageMaker_IsProgressRequired(TSVGImageMaker* self)
{
	slim_bool script_running, animation_exp;

	script_running = TSVGImageMaker_IsScriptRunning(self);
	animation_exp  = TSVGImageMaker_ShouldAnimationExpired(self);
	return script_running || animation_exp;
}

void
SVGImageMaker_RemoveDisplayChildren(TSVGDisplay* in_disp, TSVGDocument* in_doc, slim_pix in_box, TRect* out_dirty)
{
	slim_pix bind, ditem;
	TSVGBox* box;
	TRect bound;

	box = TSVGDocument_LockBox(in_doc, in_box);
	bind = TSVGBox_EditorElement(box);
	TRect_SetXYWH(out_dirty, 0,0,0,0);

	if (bind) {

		ditem = TSVGDisplay_BindFirstItem(in_disp, bind);
		while (ditem) {
			slim_pix child;
			
			TSVGDisplay_ItemScreenBound(in_disp, ditem, &bound);
			TRect_UnionRect(out_dirty, &bound, out_dirty);

			child = TSVGDisplay_FirstChildItem(in_disp, ditem);
			while (child) {
				TSVGDisplay_ItemRemove(in_disp, child);
				child = TSVGDisplay_FirstChildItem(in_disp, ditem);
			}

			ditem = TSVGDisplay_BindNextItem(in_disp, bind, ditem);
		}

	}

	TSVGDocument_UnlockBox(in_doc, in_box);
}

slim_bool
TSVGImageMaker_AppendRootDocument(TSVGImageMaker* self, TSVGDocument* in_doc)
{
	slim_pix pix;

	if (self->fWindowSizeSpecified) {
		TSVGImageMaker_ApplyWindowSize(self, in_doc);
	}

	pix     = TDocTravList_NewTranslateItem(&(self->fDocTravList), in_doc, TSVGDocument_Root(in_doc), TSVGDisplay_RootItem(&(self->fDisplay)));
	if (!pix) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	if (!TSVGDocument_IsStarted(in_doc)) {
		TSVGPlayInfo_NotifyStartLoad(&(self->fPlayInfo));	
	}

	TDocTravList_ChainItemLast(&(self->fDocTravList), pix);

	if (self->fState == SLIM_SVG_IMAGE_MAKER_STATE_IDLING) {
		self->fState = SLIM_SVG_IMAGE_MAKER_STATE_READY;
	}

	TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_APPEND_DOCUMENT, slim_pix_nil, in_doc);

	return slim_true;
}


#ifdef SLIM_CONFIG_SVG_USE_CSS
static void
SVGImageMaker_AbortProcessingStyle(TRequestURLContext in_req_ctx)
{
	slim_pix entry_pix;
	TSVGStyleEntryList *entry_list;
	TSVGStyleSheetEntry *entry_item;
	TSVGScope caller;
	TSVGDocument *doc;

	TRequestURLContext_Caller(in_req_ctx, &caller);
	doc = SVGDocument_ScopeDocument(&caller);
	SLIM_ASSERT(doc);

	entry_list = &(doc->fStyleEntryList);
	SLIM_ASSERT(TSVGStyleEntryList_Items(entry_list) > 1);	
	entry_pix = TRequestURLContext_StyleSheetEntry(in_req_ctx);
	SLIM_ASSERT(entry_pix);

	entry_item = TSVGStyleEntryList_LockItem(entry_list, entry_pix);
	if ((entry_item->fType == SLIM_SVG_STYLE_TYPE_EXTERNAL)) {
		entry_item->fState = SLIM_SVG_STYLE_STATE_DONE;
	}
	TSVGStyleEntryList_UnlockItem(entry_list, entry_pix);
}
#endif

slim_int
TSVGImageMaker_SetRequestInvalid(TSVGImageMaker* self, TRequestURLContext in_req_context)
{
	TSVGScope scope;

	TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_INVALID_REQUEST, in_req_context, slim_nil);

#ifdef SLIM_CONFIG_SVG_USE_CSS
	if (TRequestURLContext_Type(in_req_context) == SLIM_SVG_REQUEST_TYPE_STYLESHEET) {
		SVGImageMaker_AbortProcessingStyle(in_req_context);
	}
#endif

	TRequestURLContext_Caller(in_req_context, &scope);
	if (TSVGDocument_IsExternalResourcesRequired(SVGDocument_Entity(scope.fDocument), scope.fBox)) {
		return TSVGDocument_PostContentErrorType(SVGDocument_Entity(scope.fDocument), self->fQueue, SLIM_SVG_CONTENT_E_MISSING_REQUIRED);
	}

	return SLIM_E_OK;
}

void
TSVGImageMaker_NotifyRespondRequest(TSVGImageMaker *self)
{
	TSVGPlayInfo_NotifyRespondRequest(&(self->fPlayInfo));
	if (TSVGPlayInfo_CanStart(&(self->fPlayInfo))) {
		TDocAnimList_Wakeup(&(self->fDocAnimList), TSVGImageMaker_GetCurrentTick(self));
	}
}


slim_int
TSVGImageMaker_PostContentError(TSVGImageMaker *self, TSVGDocument *in_doc)
{
	return TSVGDocument_PostContentError(in_doc, self->fQueue);
}

static slim_int
TSVGImageMaker_PostContentErrorInTrav(TSVGImageMaker *self, TDocTravItem *in_trav)
{
	in_trav->fError = slim_true;
	return TSVGImageMaker_PostContentError(self, in_trav->fDocument);
}

static slim_int
TSVGImageMaker_PostDocError(TSVGImageMaker *self, slim_int in_err_type, TSVGDocument *in_doc, slim_pix in_bpix)
{
	slim_int tkid, elem_id;
	slim_bool ok;

	tkid = TSVGDocument_BoxElementID(in_doc, in_bpix);
	elem_id = slim_svg_public_element_id(tkid);
	ok = TSVGMessageQueue_Post_NotifyDocError(self->fQueue, in_err_type, slim_svg_index_content(in_doc->fIndex), elem_id);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

void
TSVGImageMaker_Trav_Down(TSVGImageMaker* self, TDocTravItem* in_trav)
{
	/* push */
	SLIM_ASSERT(in_trav->fDispCurrent);
	in_trav->fDispParent  = in_trav->fDispCurrent;
	in_trav->fDispCurrent = slim_pix_nil;
}

void
TSVGImageMaker_Trav_Up(TSVGImageMaker* self, TDocTravItem* in_trav)
{
	/* pop */
	SLIM_ASSERT(in_trav->fDispParent);
	in_trav->fDispParent  = TSVGDisplay_ParentItem(&(self->fDisplay), in_trav->fDispParent);
	in_trav->fDispCurrent = slim_pix_nil; /* If set in_trav->fDispParent, TSVGDisplay_AppendItem chains before it */
}

static slim_int
TSVGImageMaker_Trav_BindItem(TSVGImageMaker* self, TDocTravItem* in_trav, slim_pix in_ditem)
{
	TSVGBox* box;
	slim_pix cpix;

	box = in_trav->fBox;

	if (!TSVGBox_EditorElement(box)) {
		cpix = TSVGDisplay_NewBind(&(self->fDisplay));
		if (!cpix) {
			return SLIM_E_NOMEM;
		}
		
		TSVGBox_SetEditorElement(box, cpix);
	}

	TSVGDisplay_BindChainItem(&(self->fDisplay), TSVGBox_EditorElement(box), in_ditem);

#ifdef SLIM_CONFIG_DEBUG
	/* if nameid is token-based, we can assume "locked" name is valid even after unlock */
	if  (SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(box)) {
		slim_split_ss name;
		slim_bool ok;

		SLIM_ASSERT(!TOutlineNameID_DoesUseFS(TSVGBox_ElementNameID(box)));
		ok = TOutlineNameID_LockElementName(TSVGBox_ElementNameID(box), &name);
		SLIM_ASSERT(ok);
		TSVGDisplay_SetDebugBoundName(&(self->fDisplay), in_ditem, &name);
		TOutlineNameID_UnlockElementName(TSVGBox_ElementNameID(box));
	}
#endif/*SLIM_CONFIG_DEBUG*/
	in_trav->fDispCurrent = in_ditem;

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_ApplyCoord(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, slim_pix in_ditem)
{
	slim_bool ok;
	TFXPTransform trfm;
	TTransformBuilder builder;
	TFXPCodeIterator iter;
	slim_int err;

	TFXPTransform_SetIdentity(&trfm);
	TSVGDisplay_SetItemTransform(&(self->fDisplay), in_ditem, &trfm);

	if (TFXPCode_IsEmpty(TSVGBox_Transform(in_box))) {
		return SLIM_E_OK;
	}

	TFXPTransform_SetIdentity(&trfm);
	TTransformBuilder_Initialize(&builder, &trfm);
	TFXPCodeIterator_Initialize(&iter, TSVGDocument_CodeClass(in_doc), TSVGBox_Transform(in_box));

	while (TFXPCodeIterator_Next(&iter)) {
		err = TTransformBuilder_Append(&builder, TFXPCodeIterator_ItemType(&iter), TFXPCodeIterator_Param(&iter), TFXPCodeIterator_ParamLength(&iter));
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TFXPCodeIterator_Finalize(&iter);
			TTransformBuilder_Finalize(&builder);
			return err;
		}
	}
	
	/* TODO: consider side-effect */

	TFXPCodeIterator_Finalize(&iter);
	TTransformBuilder_Finalize(&builder);

	TSVGDisplay_SetItemTransform(&(self->fDisplay), in_ditem, &trfm);

	ok = TSVGDisplay_SetItemCoord(&(self->fDisplay), in_ditem, &trfm);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_ApplyInlineStyleAttrs(TSVGImageMaker* self, TSVGApply* in_apply, slim_int in_off, slim_int in_len, slim_pix in_ditem, slim_int in_elem_id, TSVGIgnoreCount *in_ignore);

void
SVGImageMaker_SetAnchorTextColor(TSVGDocument* in_doc, TSVGBox* in_box, slim_pix in_box_pix, TSVGApply* in_apply, TColor in_color)
{
	slim_pix ancester_pix;
	TSVGValue value;
	slim_int err;
	
	ancester_pix = TSVGDocument_FindAncesterElementByTKID(in_doc, in_box_pix, SLIM_TKID_SVGEL_a);
	if (slim_pix_nil == ancester_pix) {
		return;
	}
	value.uPaint.fVal.uColor = in_color;
	value.uPaint.fType =  SLIM_SVG_PAINT_TYPE_COLOR;
	err = TSVGApply_ApplyStyle(in_apply, SLIM_TKID_SVGAT_fill, &value, slim_true, SLIM_SVG_STYLE_APPLY_ORIGIN_ATTR);
	SLIM_ASSERT(SLIM_E_OK == err);
}

#ifdef SLIM_CONFIG_SVG_USE_CSS
static slim_int
TSVGImageMaker_CollectTuples(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_box_pix, TSVGStyleCollector *in_collector)
{
	slim_int err;
	slim_bool ok;
	slim_char *s;
	TSVGBox *box;
	TSVGCSSLookUpInfo info;
	slim_int off, len;

	TSVGCSSLookUpInfo_Tidy(&info);

	s = TSVGDocument_LockContentString(in_doc, 0);
	box = TSVGDocument_LocateBox(in_doc, in_box_pix);
	info.fElementToken = TSVGBox_ElementTK(box);
	ok = TSVGDocument_FindAttributeByTKID(in_doc, box, SLIM_TKID_SVGAT_id, &off, &len);
	if (ok) {
		info.fIDString = s + off;
		info.fIDLength = len;
	} else {
		info.fIDString = slim_nil;
		info.fIDLength = 0;
	}
	ok = TSVGDocument_FindAttributeByTKID(in_doc, box, SLIM_TKID_SVGAT_class, &off, &len);
	if (ok) {
		info.fClassString = s + off;
		info.fClassLength = len;
	} else {
		info.fClassString = slim_nil;
		info.fClassLength = 0;
	}
	TSVGDocument_UnlocateBox(in_doc, in_box_pix);
	err = TSVGStyleCollector_CollectTuples(in_collector, &info);
	TSVGDocument_UnlockContentString(in_doc);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_ApplyStyleSheetStyle(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_box_pix, TSVGApply *in_apply)
{
	slim_int err;
	TSVGStyleCollector collector;
	TSVGStyleCollectorVisit visit;
	TSVGStyleTuple *tuple;
	slim_int i, n;

	TSVGStyleCollector_Initialize(&collector, &(in_doc->fCSSParser.fDict));

	err = TSVGImageMaker_CollectTuples(self, in_doc, in_box_pix, &collector);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		TSVGStyleCollector_Finalize(&collector);
		return err;
	}

	n = TSVGStyleCollector_Length(&collector);
	if (n > 0) {
		TSVGStyleCollector_BeginVisit(&collector, &visit);
		for (i = 0; i < n; i++) {
			tuple = TSVGStyleCollector_VisitTupleAt(&collector, i, &visit);
			err = TSVGApply_ApplyStyle(in_apply, tuple->fName, &(tuple->fValue), slim_true, SLIM_SVG_STYLE_APPLY_ORIGIN_STYLESHEET);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				break;
			}
		}
		TSVGStyleCollector_EndVisit(&collector, &visit);
	}

	TSVGStyleCollector_Finalize(&collector);

	return err;
}
#endif /* SLIM_CONFIG_SVG_USE_CSS */

SLIM_PROTECTED slim_int
TSVGImageMaker_ApplyStyleAttrs(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, slim_pix in_ditem, slim_pix in_bpix, TSVGIgnoreCount *inout_ignore)
{
	slim_int  err, local_err;
	slim_int  elem_id;
	TOutlineAttributes* attrs;
	TSVGApply apply;
	TSVGValue value;
	slim_int off, len;
	slim_bool ok;
	slim_pix lpix, item_pix, temp_pix;
	slim_int attr_id;
	slim_bool given;
	TOutlineAttrItem *item = slim_nil;

	TSVGImageMaker_StartApply(self, &apply, in_doc, in_bpix, in_box);
	TSVGApply_SetBind(&apply, in_ditem);

	err    = SLIM_E_OK;
	elem_id = TSVGBox_ElementID(in_box);

	if (TSVGDocument_IsElemFocusable(in_doc, in_bpix)) {
		TSVGDisplay_StartStyleWrite(apply.fDisplay, apply.fDisplayItem, &apply.fStyleWriter);
		apply.fWritten |= SLIM_DISPLAYITEM_VALID_STYLE;
		TDisplayStyleWriter_SetFocusable(&apply.fStyleWriter, SLIM_SVG_FOCUSABLE_TRUE);
		if (!TSVGListenerBag_SetupFocusItem(TSVGImageMaker_ListenerBag(self), in_doc, in_bpix)) {
			err = TSVGImageMaker_EndApply(self, &apply);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			return SLIM_E_NOMEM;
		}
	}

	/* ToDo: Implement to setup pointer listener for the element itself and it's all descendants */
	if (TSVGDocument_IsGraphicsElement(in_doc, in_bpix) && TSVGDocument_IsDisplayVisible(in_doc, in_bpix)) {
		ok = TSVGListenerBag_SetupPointerItem(TSVGImageMaker_ListenerBag(self), in_doc, in_bpix);
		if (!ok) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}
		lpix = TSVGDocument_BoxListener(in_doc, in_bpix);
		SLIM_ASSERT(slim_pix_nil != lpix);
		TSVGDisplay_ItemSetListener(&(self->fDisplay), in_ditem, lpix);
	}

	if (TSVGPrefSet_Flag(self->fClass->fPref, fAnchorTextColor) && SLIM_TKID_SVGEL_text == elem_id) {
		SVGImageMaker_SetAnchorTextColor(in_doc, in_box, in_bpix, &apply, TSVGPrefSet_Pref(self->fClass->fPref, fAnchorTextColor));
	}

#ifdef SLIM_CONFIG_SVG_USE_CSS
	err = TSVGImageMaker_ApplyStyleSheetStyle(self, in_doc, in_bpix, &apply);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		if (SLIM_E_NOMEM == err) {
			err = TSVGImageMaker_EndApply(self, &apply);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			return SLIM_E_NOMEM;
		}
	}
#endif

	/* overwrite with inline-style */
	if (TSVGDocument_FindAttributeByTKID(apply.fDocument, in_box, SLIM_TKID_SVGAT_style, &off, &len)) {
		/* TODO: handle error */
		err = TSVGImageMaker_ApplyInlineStyleAttrs(self, &apply, off, len, in_ditem, elem_id, inout_ignore); 
	}

	if (TSVGBox_AttrPix(in_box)) {
		attrs  = TSVGDocument_LockAttrs(in_doc, TSVGBox_AttrPix(in_box));
		item_pix = attrs->fItemList;
		while (item_pix != slim_pix_nil) {
			item = TPageOutline_LockItem(TSVGDocument_Outline(in_doc), item_pix);
			attr_id = TOutlineNameID_TKID(&(item->fNameID));
			if (!slim_svg_is_attr_property(TSVGBox_ElementID(in_box), attr_id)) {
				temp_pix = item->fNextItemPix;
				TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
				item_pix = temp_pix;
				continue;
			}
			if (SLIM_TKID_SVGAT_style == attr_id) {
				temp_pix = item->fNextItemPix;
				TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
				item_pix = temp_pix;
				continue;
			}
			if (TSVGDocument_IsInherit(in_doc, in_box, attr_id)) {
				temp_pix = item->fNextItemPix;
				TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
				item_pix = temp_pix;
				continue;
			}
			/* note that overflow value is currently ignored */
			err = TSVGDocument_OriginalValue(in_doc, in_box, attr_id, &value, &given);
			if (SLIM_E_INVAL == err) {
				slim_svg_default_value(TSVGBox_ElementID(in_box), attr_id, &value);
				err = slim_svg_handle_ignore(inout_ignore, err, 0);
			} else if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
				break;
			}
			if (SLIM_TKID_SVGAT_font_weight == attr_id) {
				switch(value.uID) {
				case SLIM_TKID_SVGKW_bolder:
					TSVGDocument_ProcessBolder(in_doc, in_bpix, &value);
					break;
				case SLIM_TKID_SVGKW_lighter:
					TSVGDocument_ProcessLighter(in_doc, in_bpix, &value);
					break;
				default:
					break;
				}
			}

			err = TSVGApply_ApplyStyle(&apply, TOutlineNameID_TKID(&(item->fNameID)), &value, slim_true, SLIM_SVG_STYLE_APPLY_ORIGIN_ATTR);
			switch (err) {
			case SLIM_E_OK:
				break;
			case SLIM_E_NOTFOUND:
				err = SLIM_E_OK;
				break;
			case SLIM_E_INVAL:
				err = slim_svg_handle_ignore(inout_ignore, err, 0);
				break;
			case SLIM_E_NOMEM:
				SLIM_SVG_TRACE();
				TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
				goto finish_item;
			default:
				SLIM_ASSERT(slim_false);
				TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
				goto finish_item;
			}
			temp_pix = item->fNextItemPix;
			TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
			item_pix = temp_pix;
		}

	finish_item:
		TSVGDocument_UnlockAttrs(in_doc, TSVGBox_AttrPix(in_box));
	}

	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
	local_err = TSVGApply_Flush(&apply);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != local_err);
	err = SLIM_E_OK == local_err ? err : local_err;

	local_err = TSVGImageMaker_EndApply(self, &apply);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != local_err);
	err = SLIM_E_OK == local_err ? err : local_err;

	return err;
}

struct TSVGImageMaker_ApplyStyleSS_Arg_ {
	TSVGImageMaker* fMaker;
	TSVGApply*      fApply;
	slim_char*      fContentString;
	slim_int        fElemId;
	TSVGIgnoreCount *fIgnoreCount;
};
typedef struct TSVGImageMaker_ApplyStyleSS_Arg_ TSVGImageMaker_ApplyStyleSS_Arg;

static slim_int
SVGImageMaker_ApplyStyleSS(slim_char* in_n, slim_int in_nlen, slim_char* in_v, slim_int in_vlen, void* in_arg)
{
	slim_int err = SLIM_E_OK;
	TSVGImageMaker_ApplyStyleSS_Arg* arg;
	TSVGAttributeInfo* info;
	TSVGValue value;
	slim_int overflow;

	overflow = 0;
	arg = in_arg;

	info = SVGAttributeInfo_CaseFindSS(in_n, in_nlen);
	if (!info) {
		err = SLIM_E_NOTFOUND;
		goto err_exit;
	}

	/* TODO: read side-effect value */

	err = TSVGDocument_ReadValue(arg->fApply->fDocument, info->fBase.fID, arg->fElemId, in_v - arg->fContentString, in_vlen, &value, &overflow);
	if (SLIM_E_OK != err)
		goto err_exit;


	err = slim_svg_handle_ignore(arg->fIgnoreCount, err, overflow);
	err = TSVGApply_ApplyStyle(arg->fApply, info->fBase.fID, &value, slim_true, SLIM_SVG_STYLE_APPLY_ORIGIN_ATTR);

 err_exit:
	err = slim_svg_handle_ignore(arg->fIgnoreCount, err, overflow);

	return err;
}

static slim_int
TSVGImageMaker_ApplyInlineStyleAttrs(TSVGImageMaker* self, TSVGApply* in_apply, slim_int in_off, slim_int in_len, slim_pix in_ditem, slim_int in_elem_id, TSVGIgnoreCount *in_ignore)
{
	TSVGImageMaker_ApplyStyleSS_Arg arg;
	slim_char* contstr;
	slim_int err;

	contstr = TSVGDocument_LockContentString(in_apply->fDocument, 0);
	arg.fMaker = self;
	arg.fApply = in_apply;		
	arg.fContentString = contstr;
	arg.fElemId = in_elem_id;
	arg.fIgnoreCount = in_ignore;

	err = slim_svg_read_inline_style(contstr + in_off, in_len, &SVGImageMaker_ApplyStyleSS, &arg);
	TSVGDocument_UnlockContentString(in_apply->fDocument);

	return err;
}

static void
TSVGBox_ImageSetInvalid(TSVGBox* self)
{
	TSVGBox_SetImageType(self, SLIM_SVG_BOX_IMAGE_TYPE_INVALID);
	TSVGBox_ToImage(self)->fReference.uObject = slim_nil;
}

void
SVGImageMaker_Image_SetViweportAndPixelMapSize(TWWWImage in_image, TViewportInfo *inout_viewport, TRectInfo *out_rect)
{
	SLIM_FXP_SET_INT(inout_viewport->fViewBox.fX, 0);
	SLIM_FXP_SET_INT(inout_viewport->fViewBox.fY, 0);
	SLIM_FXP_SET_INT(inout_viewport->fViewBox.fWidth, TWWWImage_Width(in_image));
	SLIM_FXP_SET_INT(inout_viewport->fViewBox.fHeight, TWWWImage_Height(in_image));
	TFXPQuantity_SetInt(&(out_rect->fX), 0, SLIM_FXP_Q_UNIT_PX);
	TFXPQuantity_SetInt(&(out_rect->fY), 0, SLIM_FXP_Q_UNIT_PX);
	TFXPQuantity_SetInt(&(out_rect->fWidth), TWWWImage_Width(in_image), SLIM_FXP_Q_UNIT_PX);
	TFXPQuantity_SetInt(&(out_rect->fHeight), TWWWImage_Height(in_image), SLIM_FXP_Q_UNIT_PX);
}

static void
TSVGBox_ImageSetRequesting(TSVGBox* self)
{
	TSVGBox_SetImageType(self, SLIM_SVG_BOX_IMAGE_TYPE_REQUESTING);
}

static void
TSVGBox_ImageSetUncertain(TSVGBox* self)
{
	TSVGBox_SetImageType(self, SLIM_SVG_BOX_IMAGE_TYPE_UNCERTAIN);
	TSVGBox_ToImage(self)->fReference.uObject = slim_nil;

}

static void
TSVGBox_ImageSetDocument(TSVGBox* self, TSVGDocument* in_doc)
{
	TSVGBox_SetImageType(self, SLIM_SVG_BOX_IMAGE_TYPE_DOCUMENT);
	TSVGBox_ToImage(self)->fReference.uDocument = in_doc;

}

static void
TSVGBox_ImageSetPixelMap(TSVGBox* self, TSVGImage* in_pixmap)
{
	TSVGBox_SetImageType(self, SLIM_SVG_BOX_IMAGE_TYPE_PIXELMAP);
	TSVGBox_ToImage(self)->fReference.uImage = in_pixmap;

}

static slim_int
TSVGImageMaker_Image_AppendPixelMap(TSVGImageMaker* self, TSVGBox *in_box, TSVGDocument *in_doc,  slim_pix in_parent_ditem)
{
	slim_pix ditem, gitem;
	slim_int err;
	TViewportInfo viewport;
	TWWWImage image;
	TRectInfo rect;

	SLIM_ASSERT(in_box->uImage.fReference.uImage);
	image = in_box->uImage.fReference.uImage->fWWWImage;

	SLIM_ASSERT(slim_pix_nil == TSVGDisplay_FirstChildItem(&(self->fDisplay), in_parent_ditem));

	TViewportInfo_Clear(&viewport);
	err = TSVGDocument_ReadCurrentViewportInfo(in_doc, in_box, &viewport, slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	ditem = TSVGDisplay_AppendViewportItem(&self->fDisplay, in_parent_ditem, slim_pix_nil);
	if (!ditem) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}
	SVGImageMaker_Image_SetViweportAndPixelMapSize(image,&viewport,&rect);
	TSVGDisplay_SetItemViewport(&self->fDisplay, ditem, &viewport);

	ditem = TSVGDisplay_AppendGraphicsItem(&(self->fDisplay), ditem, slim_pix_nil);
	if (!ditem) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	gitem = TSVGDisplay_AppendImageGraphics(&(self->fDisplay), ditem);
	if (!gitem) {
		TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TSVGDisplay_SetGraphicsImage(&(self->fDisplay), ditem, image, &rect, &(viewport.fPort));
	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);

	return SLIM_E_OK;
}

/* append dummy display items only for caluculation of the bounding box of the image element */
static slim_int
TSVGImageMaker_Image_AppendDummy(TSVGImageMaker* self, TSVGBox *in_box, TSVGDocument *in_doc,  slim_pix in_parent_ditem)
{
	slim_pix ditem, gitem;
	slim_int err;
	TViewportInfo viewport;

	SLIM_ASSERT(slim_pix_nil == TSVGDisplay_FirstChildItem(&(self->fDisplay), in_parent_ditem));

	TViewportInfo_Clear(&viewport);
	err = TSVGDocument_ReadCurrentViewportInfo(in_doc, in_box, &viewport, slim_nil);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	ditem = TSVGDisplay_AppendViewportItem(&self->fDisplay, in_parent_ditem, slim_pix_nil);
	if (!ditem) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TSVGDisplay_SetItemViewport(&self->fDisplay, ditem, &viewport);

	ditem = TSVGDisplay_AppendGraphicsItem(&(self->fDisplay), ditem, slim_pix_nil);
	if (!ditem) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	gitem = TSVGDisplay_AppendImageGraphics(&(self->fDisplay), ditem);
	if (!gitem) {
		TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TSVGDisplay_SetGraphicsImage(&(self->fDisplay), ditem, slim_nil, slim_nil, &(viewport.fPort));
	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);

	return SLIM_E_OK;
}

slim_int
TSVGImageMaker_RequestImage(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, slim_pix in_box_pix)
{
	slim_int  err;
	slim_bool ok;
	TFixedString url;
	TRequestURLContext ctx;

	err = TSVGDocument_GetCurrentHRefFS(in_doc, in_box, &url);
	if (SLIM_E_OK != err) {
		TSVGBox_ImageSetInvalid(in_box);
		SLIM_SVG_TRACE();
		return err;
	}

	/* create context */
	ctx = RequestURLContext_New(SVGDocument_Handle(in_doc), in_box_pix, SLIM_SVG_REQUEST_TYPE_IMAGE); 
	if (!ctx) {
		SLIM_SVG_TRACE();
		TSVGBox_ImageSetInvalid(in_box);
		TFixedString_Delete(url);
		return SLIM_E_NOMEM;
	}

	ok = TSVGMessageQueue_Post_RequestURL(self->fQueue, url, RequestURLContext_Handle(ctx));
	TFixedString_Delete(url);
	TRequestURLContext_Release(ctx);

	if (!ok) {
		TSVGBox_ImageSetInvalid(in_box);
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TSVGPlayInfo_NotifyPostRequest(&(self->fPlayInfo));
	TSVGBox_ImageSetRequesting(in_box);

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_Image_Request(TSVGImageMaker* self, TDocTravItem* in_trav, slim_pix in_parent_ditem)
{
	return TSVGImageMaker_RequestImage(self, in_trav->fDocument, in_trav->fBox, in_trav->fTrav.fPix);
}

static void
TSVGImageMaker_ClearImage(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix)
{
	TSVGBox* box;
	TRect dirty;

	SVGImageMaker_RemoveDisplayChildren(&(self->fDisplay), in_doc, in_box_pix, &dirty);
	TSVGImageMaker_AddInvalArea(self, &dirty);

	box = TSVGDocument_LockBox(in_doc, in_box_pix);

	switch (TSVGBox_ImageType(box)) {
	case SLIM_SVG_BOX_IMAGE_TYPE_PIXELMAP:
		break;
	case SLIM_SVG_BOX_IMAGE_TYPE_DOCUMENT:
		break;
	default:
		break;
	}

	TSVGBox_ImageSetUncertain(box);
	TSVGDocument_UnlockBox(in_doc, in_box_pix);
}


slim_int
TSVGImageMaker_AppendDocument(TSVGImageMaker* self, TRequestURLContext in_req, TSVGDocument* in_doc)
{
	TSVGIgnoreCount ign;
	slim_int err;
	slim_pix box_pix, bind, ditem;
	TRequestURLContext context;
	TSVGBox* box;
	TSVGScope caller;
	TSVGDocument* caller_doc;
	TViewportInfo info;

	context = in_req;
	TRequestURLContext_Caller(context, &caller);
	caller_doc = SVGDocument_ScopeDocument(&caller);
	box_pix    = SVGDocument_ScopeBox(&caller);
	TSVGIgnoreCount_Clear(&ign);

	TSVGImageMaker_ClearImage(self, caller_doc, box_pix);

	box  = TSVGDocument_LockBox(caller_doc, box_pix);

	err = TSVGDocument_ReadCurrentViewportInfo(caller_doc, box, &info, &ign);
	/* TODO: check ign  */
	if (SLIM_E_OK == err) {
		TSVGBox_ImageSetDocument(box, in_doc);
	} else {
		SLIM_SVG_TRACE();
		TSVGBox_ImageSetInvalid(box);
	}
	TSVGDocument_UnlockBox(caller_doc, box_pix);

	if (SLIM_E_OK != err) {
		if (SLIM_E_INVAL == err)
			err = TSVGImageMaker_PostContentError(self, caller_doc);
		return err;
	}

	in_doc->fGivenRect = info.fPort;
	in_doc->fGivenPAR  = info.fPreserveAspectRatio;

	bind = TSVGBox_EditorElement(box);
	if (bind) {
		ditem = TSVGDisplay_BindFirstItem(&(self->fDisplay), bind);
		for (; slim_pix_nil != ditem; ditem = TSVGDisplay_BindNextItem(&(self->fDisplay), bind, ditem)) {
			err  = TSVGImageMaker_Image_AppendDocument(self, in_doc, ditem);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				return err;
			}
		}
	}

	if (self->fState == SLIM_SVG_IMAGE_MAKER_STATE_IDLING) {
		self->fState = SLIM_SVG_IMAGE_MAKER_STATE_READY;
	}

	TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_APPEND_DOCUMENT, slim_pix_nil, in_doc);

	return err;
}


slim_int
TSVGImageMaker_AppendImage(TSVGImageMaker* self, TRequestURLContext in_req, TSVGImage* in_image)
{
	slim_int err;
	slim_pix box_pix, bind, ditem;
	TRequestURLContext context;
	TSVGScope caller;
	TSVGDocument* doc;
	TSVGBox* box;
	TRectInfo rect;
	TSVGIgnoreCount ign;

	context = in_req;
	TRequestURLContext_Caller(context, &caller);
	doc     =  SVGDocument_ScopeDocument(&caller);
	box_pix =  SVGDocument_ScopeBox(&caller);
	TSVGIgnoreCount_Clear(&ign);

	TSVGImageMaker_ClearImage(self, doc, box_pix);

	box  = TSVGDocument_LockBox(doc, box_pix);
	err = TSVGDocument_ReadCurrentRectInfo(doc, (TSVGBox*)box, &rect, &ign);
	if (SLIM_E_OK == err) {
		TSVGBox_ImageSetPixelMap(box, in_image);
	} else {
		TSVGBox_ImageSetInvalid(box);
	}
	TSVGDocument_UnlockBox(doc, box_pix);

	if (SLIM_E_OK != err) {
		if (SLIM_E_INVAL == err)
			err = TSVGImageMaker_PostContentError(self, doc);
		return err;
	}

	bind = TSVGBox_EditorElement(box);
	if (bind) {
		ditem = TSVGDisplay_BindFirstItem(&(self->fDisplay), bind);
		for (; slim_pix_nil != ditem; ditem = TSVGDisplay_BindNextItem(&(self->fDisplay), bind, ditem)) {
			err  = TSVGImageMaker_Image_AppendPixelMap(self, box, doc, ditem);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				return err;
			}
		}		
	}

	if (self->fState == SLIM_SVG_IMAGE_MAKER_STATE_IDLING) {
		self->fState = SLIM_SVG_IMAGE_MAKER_STATE_READY;
	}

	TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_APPEND_IMAGE, slim_pix_nil, in_image);
	return err;
}


static slim_int
TSVGImageMaker_Image_Translate(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	slim_pix ditem;
	TSVGBox* box;
	slim_int err;

	err = SLIM_E_OK;
	box = inout_context->fTravItem->fBox;

	ditem = TSVGDisplay_AppendImageItem(&(self->fDisplay), inout_context->fTravItem->fDispParent, inout_context->fTravItem->fDispCurrent);
	if (!ditem) {
		TSVGBox_ImageSetInvalid(box);
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto err_exit;
	}

	switch (TSVGBox_ImageType(box)) {
	case SLIM_SVG_BOX_IMAGE_TYPE_UNCERTAIN:
		err = TSVGImageMaker_Image_Request(self, inout_context->fTravItem, ditem);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto err_exit_1;
		}

		err = TSVGImageMaker_Image_AppendDummy(self, box, inout_context->fTravItem->fDocument, ditem);
		break;
	case SLIM_SVG_BOX_IMAGE_TYPE_REQUESTING:
		err = SLIM_E_OK;
		break;
	case SLIM_SVG_BOX_IMAGE_TYPE_DOCUMENT:
		err = TSVGImageMaker_Image_AppendDocument(self, TSVGBox_ImageDocument(box), ditem);
		break;
	case SLIM_SVG_BOX_IMAGE_TYPE_PIXELMAP:
		err = TSVGImageMaker_Image_AppendPixelMap(self, box, inout_context->fTravItem->fDocument, ditem);
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		break;
	}

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_Trav_BindItem(self, inout_context->fTravItem, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;		
	}

	err = TSVGImageMaker_ApplyCoord(self, inout_context->fTravItem->fDocument, box, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_ApplyStyleAttrs(self, inout_context->fTravItem->fDocument, box, ditem, inout_context->fTravItem->fTrav.fPix, &inout_context->fIgnoreCount);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
	TSVGImageMaker_Trav_Down(self, inout_context->fTravItem);

	return SLIM_E_OK;

 err_exit_1:
	TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
 err_exit:
	return err;
}


static slim_int
TSVGImageMaker_Viewport_Translate(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	slim_pix ditem;
	TViewportInfo viewport_info;
	slim_int err = SLIM_E_OK;
	TSVGBox* box;
	TSVGDocument* doc;
	
	box = inout_context->fTravItem->fBox;;
	doc = inout_context->fTravItem->fDocument;
	TViewportInfo_Clear(&viewport_info);
	err = TSVGDocument_ReadViewportInfo(doc, box, &viewport_info);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}
	
	ditem = TSVGDisplay_AppendViewportItem(&self->fDisplay, inout_context->fTravItem->fDispParent, inout_context->fTravItem->fDispCurrent);
	if (!ditem) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto err_exit;
	}
	TSVGDisplay_SetItemViewport(&self->fDisplay, ditem, &viewport_info);

	err = TSVGImageMaker_Trav_BindItem(self, inout_context->fTravItem, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;		
	}

	err = TSVGImageMaker_ApplyStyleAttrs(self, doc, box, ditem, inout_context->fTravItem->fTrav.fPix, &inout_context->fIgnoreCount);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	if (TSVGDocument_IsRootElement(doc, inout_context->fTravItem->fTrav.fPix)) {
		err = TSVGImageMaker_ApplyViewportFill(self, doc);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto err_exit_1;		
		}
	}

	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
	TSVGImageMaker_Trav_Down(self, inout_context->fTravItem);

	return SLIM_E_OK;

 err_exit_1:
	TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
 err_exit:
	return err;
}


static slim_bool
slim_svg_skip_fragment_prefix(slim_char** inout_s, slim_int* inout_len)
{
	if (*inout_len < 1) { 
		SLIM_SVG_TRACE();
		return slim_false;
	}

	if (SLIM_C('#') != (*inout_s)[0]) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	SLIM_SS_INC(*inout_s, *inout_len);
	return slim_true;
}

slim_int
TSVGImageMaker_SetAListener(TSVGImageMaker *self, TSVGDocument* in_doc, slim_pix in_box, slim_pix in_disp)
{
	slim_int err;
	TSVGBox* box;
	slim_pix pix_fli;
	TSVGListenerBag *bag;

	err = SLIM_E_OK;
	bag = TSVGImageMaker_ListenerBag(self);
	box = TSVGDocument_LockBox(in_doc, in_box);

	pix_fli = TSVGListenerBag_FindAItem(bag, TSVGBox_Listener(box));
	if (slim_pix_nil == pix_fli) {
		pix_fli = TSVGListenerBag_AppendAItem(bag, in_doc, in_box);
		if (slim_pix_nil == pix_fli) {
			SLIM_SVG_TRACE();
			err = SLIM_E_NOMEM;
			goto finish;
		}
	}

	SLIM_ASSERT(TSVGBox_Listener(box));
	TSVGDisplay_ItemSetListener(&self->fDisplay, in_disp, TSVGBox_Listener(box));

finish:
	TSVGDocument_UnlockBox(in_doc, in_box);

	return err;
}


static slim_int
TSVGImageMaker_A_Translate(TSVGImageMaker *self, TDocTravContext *inout_context)
{
	slim_pix ditem;
	slim_int err = SLIM_E_OK;
	TSVGBox* box = inout_context->fTravItem->fBox;
	
	ditem = TSVGDisplay_AppendGroupItem(&self->fDisplay, inout_context->fTravItem->fDispParent, inout_context->fTravItem->fDispCurrent);
	if (!ditem) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto err_exit;
	}

	err = TSVGImageMaker_Trav_BindItem(self, inout_context->fTravItem, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;		
	}

	err = TSVGImageMaker_ApplyCoord(self, inout_context->fTravItem->fDocument, box, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_ApplyStyleAttrs(self, inout_context->fTravItem->fDocument, box, ditem, inout_context->fTravItem->fTrav.fPix, &inout_context->fIgnoreCount);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_SetAListener(self, inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
	TSVGImageMaker_Trav_Down(self, inout_context->fTravItem);

	return SLIM_E_OK;

 err_exit_1:
	TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
 err_exit:
	return err;
}


static slim_bool
TSVGImageMaker_FindRecursion(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box, slim_pix in_ditem)
{
	/* it is recursion if referencing in_box has an ascent of in_ditem */
	slim_bool found;
	slim_pix  ditem, bind;
	TSVGBox*  box;
	
	found = slim_false;
	box  = TSVGDocument_LockBox(in_doc, in_box);
	bind = TSVGBox_EditorElement(box);
	ditem = TSVGDisplay_BindFirstItem(&(self->fDisplay), bind);
	while (ditem) { /* for each ditem of the target box, */
		slim_pix ascent;

		ascent = in_ditem;
		while (ascent) { /* find ascent of current ditem matches */
			if (ascent == ditem) {
				found = slim_true;
				goto finish;
			}
			ascent = TSVGDisplay_ParentItem(&(self->fDisplay), ascent);
		}

		ditem = TSVGDisplay_BindNextItem(&(self->fDisplay), bind, ditem);
	}

 finish:
	TSVGDocument_UnlockBox(in_doc, in_box);
	return found;
}

static slim_int
TSVGImageMaker_Use_AppendTranslateItem(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_bpix, slim_pix in_ditem)
{
	slim_int  err;
	slim_bool ok;
	slim_pix  ref, pix;
	slim_char* s;
	slim_int len;
	TSVGBox* box;
	TFixedString url;

	box  = TSVGDocument_LockBox(in_doc, in_bpix);
	err = TSVGDocument_GetCurrentHRefFS(in_doc, box, &url);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		if (err == SLIM_E_NOTFOUND)
		err = SLIM_E_OK;
		goto finish;
	}

	s = TFixedString_Lock(url);
	len = TFixedString_Length(url);

	ok = slim_svg_skip_fragment_prefix(&s, &len);
	if (!ok) {
		SLIM_SVG_TRACE();
		TFixedString_Unlock(url);
		TFixedString_Delete(url);
		err = TSVGImageMaker_PostDocError(self, SLIM_SVG_DOC_ERROR_TYPE_URL_NOTSUPPORTED, in_doc, in_bpix);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
		}
		goto finish;
	}

	ref = TSVGDocument_FindElementByID(in_doc, s, len);
	TFixedString_Unlock(url);
	TFixedString_Delete(url);
	if (!ref) {
		SLIM_SVG_TRACE();
		err = TSVGImageMaker_PostDocError(self, SLIM_SVG_DOC_ERROR_TYPE_URL_NOTFOUND, in_doc, in_bpix);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
		}
		goto finish;
	}

	ok = TSVGImageMaker_FindRecursion(self, in_doc, ref, in_ditem);
	if (ok) {
		SLIM_SVG_TRACE();
		err = SLIM_E_INVAL;
		goto finish;
	}

	/* append subtree trav */
	pix = TDocTravList_NewTranslateItem(&(self->fDocTravList), in_doc, ref, in_ditem);
	if (!pix) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto finish;
	}

	TDocTravList_ChainItemFirst(&(self->fDocTravList), pix);
	err = SLIM_E_OK;

 finish:
	TSVGDocument_UnlockBox(in_doc, in_bpix);
	return err;
}

static slim_int
TSVGImageMaker_Use_AppendCloser(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box, slim_pix in_ditem)
{
	slim_int err;
	slim_pix titem;
	slim_pix pix;
	slim_int dir;
	TDocTravItem* trav;

	titem = TDocTravList_NewTranslateItem(&(self->fDocTravList), in_doc, in_box, in_ditem);
	if (!titem) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto finish;
	}

	TDocTravList_ChainItemFirst(&(self->fDocTravList), titem);

	trav = TDocTravList_LocateItem(&(self->fDocTravList), titem);
	TPageOutlineTraverse_Next(&(trav->fTrav), TSVGDocument_Outline(in_doc), &pix, &dir);
	TPageOutlineTraverse_SkipDescendants(&(trav->fTrav));
	TDocTravList_UnlocateItem(&(self->fDocTravList), titem);

	err = SLIM_E_OK;

 finish:
	return err;
}

slim_int
TSVGImageMaker_RequestUse(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box)
{
	slim_int err;
	slim_pix bind, item;
	TSVGBox* box;
	TRect dirty;

	SVGImageMaker_RemoveDisplayChildren(&(self->fDisplay), in_doc, in_box, &dirty);
	TSVGImageMaker_AddInvalArea(self, &dirty);

	box  = TSVGDocument_LockBox(in_doc, in_box);
	bind = TSVGBox_EditorElement(box);
	if (slim_pix_nil == bind) {
		err = SLIM_E_INVAL;
		goto finish;
	}

	item = TSVGDisplay_BindFirstItem(&(self->fDisplay), bind);
	if (slim_pix_nil == item) {
		err = SLIM_E_INVAL;
		goto finish;
	}

	do {
		err = TSVGImageMaker_Use_AppendCloser(self, in_doc, in_box, item);
		if (SLIM_E_OK != err) {
			goto finish;
		}

		err = TSVGImageMaker_Use_AppendTranslateItem(self, in_doc, in_box, item);
		if (SLIM_E_OK != err) {
			goto finish;
		}

		item = TSVGDisplay_BindNextItem(&(self->fDisplay), bind, item);
	} while (slim_pix_nil != item);

 finish:
	TSVGDocument_UnlockBox(in_doc, in_box);
	return err;
}

static slim_int
TSVGImageMaker_Use_TranslateDown(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	slim_pix ditem;
	slim_int err = SLIM_E_OK;
	TSVGBox* box = inout_context->fTravItem->fBox;;

	ditem = TSVGDisplay_AppendTranslateItem(&(self->fDisplay), inout_context->fTravItem->fDispParent, inout_context->fTravItem->fDispCurrent);
	if (!ditem) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto err_exit;
	}

	err = TSVGImageMaker_Trav_BindItem(self, inout_context->fTravItem, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_ApplyCoord(self, inout_context->fTravItem->fDocument, box, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_ApplyStyleAttrs(self, inout_context->fTravItem->fDocument, box, ditem, inout_context->fTravItem->fTrav.fPix, &inout_context->fIgnoreCount);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_Use_AppendTranslateItem(self, inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
	TSVGImageMaker_Trav_Down(self, inout_context->fTravItem);

	return SLIM_SVG_E_YIELD;

 err_exit_1:
	TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
 err_exit:
	return err;
}

static slim_int
TSVGImageMaker_Use_TranslateUp(TSVGImageMaker *self, TDocTravContext *inout_context)
{
	slim_int  err;
	TRectInfo rect;
	TViewportInfo viewport;
	slim_pix ditem, child;

	if (inout_context->fTravItem->fInvisibleDepth)
		return SLIM_E_OK;

	/* "x" and "y" attrs of <use> */

	ditem = inout_context->fTravItem->fDispParent;
	err = TSVGDocument_GetAttrs_RectInfo(inout_context->fTravItem->fDocument, inout_context->fTravItem->fBox, &rect, &inout_context->fIgnoreCount);
	if (SLIM_E_OK != err)
		return err;
	TSVGDisplay_SetItemTranslateXY(&self->fDisplay, ditem, &rect.fX, &rect.fY);

	/*
	 * If the referenced element, first child display item, is <svg>
	 * and <use> has "width" or "height" attr,
	 * overwrite corresponding attr
	 */
	child = TSVGDisplay_FirstChildItem(&self->fDisplay, ditem);
	if (slim_pix_nil == child)
		return SLIM_E_OK;
	if (SLIM_SVG_DISPLAY_ITEM_TYPE_VIEWPORT != TSVGDisplay_ItemType(&self->fDisplay, child))
		return SLIM_E_OK;

	TSVGDisplay_ItemViewport(&self->fDisplay, child, &viewport);

	if (!TFXPQuantity_IsNil(&rect.fWidth))
		viewport.fPort.fWidth = rect.fWidth;
	if (!TFXPQuantity_IsNil(&rect.fHeight))
		viewport.fPort.fHeight = rect.fHeight;

	TSVGDisplay_SetItemViewport(&self->fDisplay, child, &viewport);

	return err;
}

static slim_int
TSVGImageMaker_Switch_TranslateUp(TSVGImageMaker *self, TDocTravContext *inout_context)
{
	slim_pix child;
	TDocTravItem* titem;

	titem   = inout_context->fTravItem;
	child   = TSVGDocument_FirstChild(titem->fDocument, titem->fTrav.fPix);

	while (slim_pix_nil != child) {
		slim_bool cond = slim_false;
		TSVGBox *box;
		box = TSVGDocument_LockBox(titem->fDocument, child);
		if (SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(box))
			cond = TSVGBox_Condition(box);
		TSVGDocument_UnlockBox(titem->fDocument, child);
		if (cond) {
			slim_pix pix = TDocTravList_NewTranslateItem(&self->fDocTravList, titem->fDocument, child, titem->fDispParent);
			if (slim_pix_nil == pix) {
				SLIM_SVG_TRACE();
				return SLIM_E_NOMEM;
			}
			TDocTravList_ChainItemFirst(&self->fDocTravList, pix);
			return SLIM_SVG_E_YIELD;
		}			
		child = TSVGDocument_NextItem(titem->fDocument, child);
	}

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_Text_Translate(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	TSVGDocument* doc;
	TSVGBox* box;
	slim_int id;
	slim_pix ditem;
	TTextPosition pos;
	TSVGIgnoreCount ign;
	slim_int err = SLIM_E_OK;

	err = SLIM_E_OK;
	doc = inout_context->fTravItem->fDocument;
	box = inout_context->fTravItem->fBox;
	id  = TSVGBox_ElementID(box);

	ditem = TSVGDisplay_AppendTextItem(&(self->fDisplay), inout_context->fTravItem->fDispParent, inout_context->fTravItem->fDispCurrent);
	if (!ditem) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto err_exit;
	}

	switch (id) {
	case SLIM_TKID_SVGEL_text:
		TSVGIgnoreCount_Clear(&ign);
		TSVGDocument_ReadCurrentTextPosition(doc, box, &pos, &ign);
		TSVGDisplay_SetItemText(&(self->fDisplay), ditem, &pos);
		break;
	case SLIM_TKID_SVGEL_tspan:
		/*
		 * ignore tspan attrs. 
		 * see http://www.w3.org/TR/SVGMobile12/#sec-text 
		 */
		TTextPosition_Clear(&pos);
		TSVGDisplay_SetItemText(&(self->fDisplay), ditem, &pos);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

	err = TSVGImageMaker_Trav_BindItem(self, inout_context->fTravItem, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;		
	}

	err = TSVGImageMaker_ApplyCoord(self, inout_context->fTravItem->fDocument, box, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_ApplyStyleAttrs(self, inout_context->fTravItem->fDocument, box, ditem, inout_context->fTravItem->fTrav.fPix, &inout_context->fIgnoreCount);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
	TSVGImageMaker_Trav_Down(self, inout_context->fTravItem);

	return SLIM_E_OK;

 err_exit_1:
	TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
 err_exit:
	return err;
}

static slim_int
TSVGImageMaker_Graphics_Translate(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	TSVGBox* box;
	slim_int id;
	slim_pix ditem, gitem;
	slim_int err = SLIM_E_OK;
	TFXPCode path;

	box     = inout_context->fTravItem->fBox;
	id      = TSVGBox_ElementID(box);

	ditem = TSVGDisplay_AppendGraphicsItem(&(self->fDisplay), inout_context->fTravItem->fDispParent, inout_context->fTravItem->fDispCurrent);
	if (!ditem) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto err_exit;
	}
			
	switch (id) {
	case SLIM_TKID_SVGEL_path:
	case SLIM_TKID_SVGEL_polyline:
	case SLIM_TKID_SVGEL_polygon:
	case SLIM_TKID_SVGEL_rect:
	case SLIM_TKID_SVGEL_circle:
	case SLIM_TKID_SVGEL_line:
	case SLIM_TKID_SVGEL_ellipse:
	case SLIM_TKID_SVGEL_star:
		gitem = TSVGDisplay_AppendShapeGraphics(&(self->fDisplay), ditem);
		if (gitem) {
			err = TSVGDocument_ReadCurrentPath(inout_context->fTravItem->fDocument, inout_context->fTravItem->fBox, &path);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				goto err_exit_1;
			}

			TSVGDisplay_SetGraphicsShape(&(self->fDisplay), ditem, &path);
		} else  {
			SLIM_SVG_TRACE();
			err = SLIM_E_NOMEM;
			goto err_exit_1;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		goto err_exit_1;
		break;
	}

	err = TSVGImageMaker_Trav_BindItem(self, inout_context->fTravItem, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;		
	}

	err = TSVGImageMaker_ApplyCoord(self, inout_context->fTravItem->fDocument, box, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_ApplyStyleAttrs(self, inout_context->fTravItem->fDocument, box, ditem, inout_context->fTravItem->fTrav.fPix, &inout_context->fIgnoreCount);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
	TSVGImageMaker_Trav_Down(self, inout_context->fTravItem);

	return SLIM_E_OK;

 err_exit_1:
	TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
 err_exit:
	return err;
}

static slim_int
TSVGImageMaker_G_Translate(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	TSVGBox* box;
	slim_pix ditem;
	slim_int err = SLIM_E_OK;

	box     = inout_context->fTravItem->fBox;

	ditem = TSVGDisplay_AppendGroupItem(&(self->fDisplay), inout_context->fTravItem->fDispParent, inout_context->fTravItem->fDispCurrent);
	if (!ditem) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
		goto err_exit;
	}

	err = TSVGImageMaker_Trav_BindItem(self, inout_context->fTravItem, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;		
	}

	err = TSVGImageMaker_ApplyCoord(self, inout_context->fTravItem->fDocument, box, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	err = TSVGImageMaker_ApplyStyleAttrs(self, inout_context->fTravItem->fDocument, box, ditem, inout_context->fTravItem->fTrav.fPix, &inout_context->fIgnoreCount);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}


	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
	TSVGImageMaker_Trav_Down(self, inout_context->fTravItem);

	return SLIM_E_OK;

 err_exit_1:
	TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
 err_exit:
	return err;
}

enum {
	SLIM_SVG_INVISIBLE_NONE,
	SLIM_SVG_INVISIBLE_PRE,
	SLIM_SVG_INVISIBLE_POST,
	SLIM_SVG_INVISIBLE_SYMBOL,
	SLIM_SVG_INVISIBLES
};

static slim_int
TSVGBox_InvisibleType(TSVGBox* self)
{

	SLIM_ASSERT(TSVGBox_TypeID(self) == SLIM_OUTLINE_TYPEID_ELEMENT);

	if (!TSVGBox_Condition(self)) {
		return SLIM_SVG_INVISIBLE_PRE;
	}

	switch (TSVGBox_ElementID(self)) {
	case SLIM_TKID_SVGEL_a:
	case SLIM_TKID_SVGEL_g:
	case SLIM_TKID_SVGEL_use:
	case SLIM_TKID_SVGEL_svg:
	case SLIM_TKID_SVGEL_text:
	case SLIM_TKID_SVGEL_tspan:
	case SLIM_TKID_SVGEL_glyph: 
	case SLIM_TKID_SVGEL_missing_glyph:
		return SLIM_SVG_INVISIBLE_NONE;
	case SLIM_TKID_SVGEL_symbol:
		return SLIM_SVG_INVISIBLE_SYMBOL;
	case SLIM_TKID_SVGEL_path:
	case SLIM_TKID_SVGEL_polyline:
	case SLIM_TKID_SVGEL_polygon:
	case SLIM_TKID_SVGEL_rect:
	case SLIM_TKID_SVGEL_circle:
	case SLIM_TKID_SVGEL_line:
	case SLIM_TKID_SVGEL_ellipse:
	case SLIM_TKID_SVGEL_star:
	case SLIM_TKID_SVGEL_image:
	case SLIM_TKID_SVGEL_switch:
	case SLIM_TKID_SVGEL_defs:
	case SLIM_TKID_SVGEL_font:
	case SLIM_TKID_SVGEL_stop:
	case SLIM_TKID_SVGEL_linearGradient:
	case SLIM_TKID_SVGEL_radialGradient:
	case SLIM_TKID_SVGEL_marker:
	case SLIM_TKID_SVGEL_mask:
	case SLIM_TKID_SVGEL_pattern:
	case SLIM_TKID_SVGEL_clipPath:
	case SLIM_TKID_SVGEL_filter:
	case SLIM_TKID_SVGEL_solidColor:
		return SLIM_SVG_INVISIBLE_POST;
	default:
		return SLIM_SVG_INVISIBLE_POST;
	}

}

static slim_int
TSVGDocument_BoxInvisibleType(TSVGDocument* self, slim_pix in_bpix)
{
	TSVGBox* box;
	slim_int err;

	box = TSVGDocument_LockBox(self, in_bpix);
	err = TSVGBox_InvisibleType(box);
	TSVGDocument_UnlockBox(self, in_bpix);

	return err;
}

static void
TDocTravItem_DownHandleInvisibleDepth(TDocTravItem* self, slim_bool* out_invisible)
{

	*out_invisible = slim_false;

	if (0 < self->fInvisibleDepth) {
		self->fInvisibleDepth++;
		*out_invisible = slim_true;
		return;
	}

	SLIM_ASSERT(0 == self->fInvisibleDepth);

	switch(TSVGBox_InvisibleType(self->fBox)) {
	case SLIM_SVG_INVISIBLE_PRE:
		self->fInvisibleDepth = 1;
		*out_invisible = slim_true;
		break;
	case SLIM_SVG_INVISIBLE_SYMBOL:
		if (self->fTrav.fPix != self->fRoot) {
			/*
			 * <symbol> is only visible if it is directly referred,
			 * invisible otherwise.
			 */
			self->fInvisibleDepth = 1;
			*out_invisible = slim_true;
		}
		break;
	case SLIM_SVG_INVISIBLE_POST:
		self->fInvisibleDepth = 1;
		break;
	case SLIM_SVG_INVISIBLE_NONE:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

static slim_int
TSVGImageMaker_Element_TranslateDown(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	slim_int  err;
	slim_bool invisible;
	TDocTravItem* titem;
	slim_bool ok;

	err   = SLIM_E_OK;
	titem = inout_context->fTravItem;

	ok = TSVGDocument_IsAttrsSpecified(inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix);
	if (!ok) {
		SLIM_SVG_TRACE();
		err = TSVGImageMaker_PostDocError(self, SLIM_SVG_DOC_ERROR_TYPE_ATTR_NOTSPECIFIED, inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix);
		if (SLIM_E_OK != err) {
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			SLIM_SVG_TRACE();
			return err;
		}
	}

	ok = TSVGDocument_IsAttrsValid(inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix);
	if (!ok) {
		SLIM_SVG_TRACE();
		err = TSVGImageMaker_PostDocError(self, SLIM_SVG_DOC_ERROR_TYPE_ATTR_INVALID, inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix);
		if (SLIM_E_OK != err) {
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			SLIM_SVG_TRACE();
			return err;
		}
	}

	ok = TSVGDocument_IsURLValid(inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix);
	if (!ok) {
		SLIM_SVG_TRACE();
		err = TSVGImageMaker_PostDocError(self, SLIM_SVG_DOC_ERROR_TYPE_URL_INVALID, inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix);
		if (SLIM_E_OK != err) {
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			SLIM_SVG_TRACE();
			return err;
		}
	}

	TDocTravItem_DownHandleInvisibleDepth(titem, &invisible);
	if (invisible) {
		return SLIM_E_OK;
	}

	switch (TSVGBox_ElementID(titem->fBox)) {
	case SLIM_TKID_SVGEL_path:
	case SLIM_TKID_SVGEL_polyline:
	case SLIM_TKID_SVGEL_polygon:
	case SLIM_TKID_SVGEL_rect:
	case SLIM_TKID_SVGEL_circle:
	case SLIM_TKID_SVGEL_line:
	case SLIM_TKID_SVGEL_ellipse:
	case SLIM_TKID_SVGEL_star:
		err = TSVGImageMaker_Graphics_Translate(self, inout_context);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
		break;
	case SLIM_TKID_SVGEL_text:
	case SLIM_TKID_SVGEL_tspan:
		err = TSVGImageMaker_Text_Translate(self, inout_context);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
		break;
	case SLIM_TKID_SVGEL_image:
		err = TSVGImageMaker_Image_Translate(self, inout_context);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
		break;
	case SLIM_TKID_SVGEL_a:
		err = TSVGImageMaker_A_Translate(self, inout_context);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
		break;
	case SLIM_TKID_SVGEL_switch:
		err = TSVGImageMaker_G_Translate(self, inout_context);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
		break;
	case SLIM_TKID_SVGEL_g:
		err = TSVGImageMaker_G_Translate(self, inout_context);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
		break;
	case SLIM_TKID_SVGEL_glyph: 
	case SLIM_TKID_SVGEL_missing_glyph:
		/*
		 * <glyph>s which is visible here behave as <g> for 
		 * root node of glyph shape-set.
		 */
		err = TSVGImageMaker_G_Translate(self, inout_context);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
		break;
	case SLIM_TKID_SVGEL_symbol:
	case SLIM_TKID_SVGEL_svg:
		err = TSVGImageMaker_Viewport_Translate(self, inout_context);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
		break;
	case SLIM_TKID_SVGEL_defs:
		break;
	case SLIM_TKID_SVGEL_use:
		err = TSVGImageMaker_Use_TranslateDown(self, inout_context);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
		break;
	case SLIM_TKID_SVGEL_font:
	case SLIM_TKID_SVGEL_stop:
	case SLIM_TKID_SVGEL_linearGradient:
	case SLIM_TKID_SVGEL_radialGradient:
	case SLIM_TKID_SVGEL_marker:
	case SLIM_TKID_SVGEL_mask:
	case SLIM_TKID_SVGEL_pattern:
	case SLIM_TKID_SVGEL_clipPath:
	case SLIM_TKID_SVGEL_filter:
	case SLIM_TKID_SVGEL_solidColor:
	default:
		break;
	}

	if (SLIM_E_INVAL == err) {
		err = TSVGImageMaker_PostContentErrorInTrav(self, inout_context->fTravItem);
	}

	return err;
}

#ifdef SLIM_CONFIG_SVG_USE_CSS
static slim_int
TSVGImageMaker_ReadStyleSheetStyle_Grad(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_box_pix, slim_bool *out_color_found, TColor *out_color, slim_bool *out_opacity_found, slim_fxp *out_opacity)
{
	slim_int err;
	TSVGStyleCollector collector;
	TSVGStyleCollectorVisit visit;
	TSVGStyleTuple *tuple;
	slim_int i, n;

	*out_color_found = slim_false;
	*out_opacity_found = slim_false;

	TSVGStyleCollector_Initialize(&collector, &(in_doc->fCSSParser.fDict));

	err = TSVGImageMaker_CollectTuples(self, in_doc, in_box_pix, &collector);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		TSVGStyleCollector_Finalize(&collector);
		return err;
	}

	n = TSVGStyleCollector_Length(&collector);
	if (n > 0) {
		TSVGStyleCollector_BeginVisit(&collector, &visit);
		for (i = 0; i < n; i++) {
			tuple = TSVGStyleCollector_VisitTupleAt(&collector, i, &visit);
			switch (tuple->fName) {
			case SLIM_TKID_SVGAT_stop_color:
				*out_color = tuple->fValue.uColor;
				*out_color_found = slim_true;
				break;
			case SLIM_TKID_SVGAT_stop_opacity:
				*out_opacity = tuple->fValue.uNumber;
				*out_opacity_found = slim_true;
				break;
			default:
				/* invalid property for <stop> */
				SLIM_SVG_TRACE();
				break;
			}
		}
		TSVGStyleCollector_EndVisit(&collector, &visit);
	}

	TSVGStyleCollector_Finalize(&collector);

	return SLIM_E_OK;
}
#endif

static slim_int
TSVGImageMaker_Grad_Translate(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	slim_int err;
	slim_pix grad, stop;
	slim_int nstop, i;
	TGradientInfo info;

	if (TSVGBox_EditorElement(inout_context->fTravItem->fBox)) {
		return SLIM_E_OK; /* already set */
	}

	err = TSVGDocument_GetAttrs_Grad(inout_context->fTravItem->fDocument, TSVGBox_ToElement(inout_context->fTravItem->fBox), &info, &inout_context->fIgnoreCount);
	if (SLIM_E_OK != err) {
		return err;
	}

	nstop = TSVGDocument_NumStopElements(inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix);

	grad = TSVGDisplay_AppendGrad(&(self->fDisplay), &info, nstop);
	if (!grad) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	stop = TSVGDocument_FirstChild(inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix);
	i    = 0;
	while (stop) {
		TSVGBox* box;
		TColor     color;
		slim_fxp_h offset;
		slim_fxp   opacity;
#ifdef SLIM_CONFIG_SVG_USE_CSS
		slim_bool color_found, opacity_found;
#endif

		box = TSVGDocument_LockBox(inout_context->fTravItem->fDocument, stop);
		if (SLIM_OUTLINE_TYPEID_ELEMENT != TSVGBox_TypeID(box) ||
			SLIM_TKID_SVGEL_stop        != TSVGBox_ElementID(box)) {
			goto next_item;
		}

		/* default */
		SLIM_FXP_SET_INT(opacity, 1);
		color = SLIM_COLOR_BLACK;

#ifdef SLIM_CONFIG_SVG_USE_CSS
		err = TSVGImageMaker_ReadStyleSheetStyle_Grad(self, inout_context->fTravItem->fDocument, stop, &color_found, &color, &opacity_found, &opacity);
		if (SLIM_E_OK != err) {
			/* ignore error */
			SLIM_SVG_TRACE();
		}
#endif

		err = TSVGDocument_ReadAttrs_Stop(inout_context->fTravItem->fDocument, TSVGBox_ToElement(box), &color, &offset, &opacity, &inout_context->fIgnoreCount);
		if (SLIM_E_OK != err) {
			goto next_item;
		}

		TSVGDisplay_SetGradStop(&(self->fDisplay), grad, i, color, SLIM_FXP_FRAC(opacity), offset);
		i++;

	next_item:
		TSVGDocument_UnlockBox(inout_context->fTravItem->fDocument, stop);

		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TSVGDisplay_RemoveGrad(&(self->fDisplay), grad);
			return err;
		}

		stop = TSVGDocument_NextItem(inout_context->fTravItem->fDocument, stop);
	}

	TSVGBox_SetEditorElement(inout_context->fTravItem->fBox, grad);

	return err;
}

static slim_pix
SVGImageMaker_FindChildFontFace(TSVGDocument* in_doc, slim_pix in_bpix)
{
	slim_pix pix;

	pix = TSVGDocument_FirstChild(in_doc, in_bpix);
	while (pix) {
		if (SLIM_TKID_SVGEL_font_face == TSVGDocument_BoxElementID(in_doc, pix)) {
			return pix;
		}
		
		pix = TSVGDocument_NextItem(in_doc, pix);
	}

	return slim_pix_nil;
}


static slim_pix
SVGImageMaker_Glyph_MakeGlyphRoot(TSVGDisplay* in_disp, TSVGDocument* in_doc, slim_pix* out_view)
{

	slim_pix root, scope, view;
	TViewportInfo viewport;

	TViewportInfo_Clear(&viewport);

	root = TSVGDisplay_AppendRootItem(in_disp);
	if (!root) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	scope = TSVGDisplay_AppendScopeItem(in_disp, root, slim_pix_nil, TSVGDocument_CodeClass(in_doc), TSVGDocument_ContentString(in_doc));
	if (!scope) {
		TSVGDisplay_ItemRemove(in_disp, root);
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}


	view = TSVGDisplay_AppendViewportItem(in_disp, scope, slim_pix_nil);
	if (!view) {
		TSVGDisplay_ItemRemove(in_disp, root);
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	TSVGDisplay_SetItemViewport(in_disp, view, &viewport);
	
	*out_view = view;

	return root;
}


static slim_int
TSVGImageMaker_FontAppendGlyph(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, slim_pix in_box_pix, slim_pix in_dparent, TSVGIgnoreCount* inout_ign)
{
	TSVGFontGlyphInfo info;
	TFXPTransform tm;
	slim_pix dpix, root, view, d, g;
	slim_pix titem;
	slim_int err;

	SLIM_ASSERT(SLIM_TKID_SVGEL_glyph == TSVGBox_ElementID(in_box) ||
				SLIM_TKID_SVGEL_missing_glyph == TSVGBox_ElementID(in_box));
	SLIM_ASSERT(!TSVGBox_EditorElement(in_box));

	err = TSVGDocument_GetAttrs_FontGlyphInfo(in_doc, in_box, &info, inout_ign);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	/*
	 * care @unicode trick .
	 */
	if (SLIM_TKID_SVGEL_missing_glyph == TSVGBox_ElementID(in_box) &&
		0 < info.fString.len) {
		/*
		 * force @unicode for <missing-glyph> empty.
		 * because we assume that glyph with empty fString as missing-glyph.
		 */
		SLIM_SVG_TRACE();
		SLIM_SVG_OFFLEN_SET(info.fString, 0, 0);
		/*
		 * NOTE: 
		 * because other unknown attributes are just skipped,
		 * we do not check ignore-count.
		 */
	}

	if (SLIM_TKID_SVGEL_glyph == TSVGBox_ElementID(in_box) &&
		0 == info.fString.len) {
		/*
		 * there is no "default" value for @unicode.
		 * possible way is just skip it.
		 */
		SLIM_SVG_TRACE();
		return slim_svg_handle_ignore(inout_ign, SLIM_E_INVAL, 0);
	}


	root = SVGImageMaker_Glyph_MakeGlyphRoot(&(self->fDisplay), in_doc, &view);
	if (!root) {
		return SLIM_E_NOMEM;
	}

	TFXPTransform_SetIdentity(&tm);
	TSVGDisplay_SetRootTransform(&(self->fDisplay), root, &tm);

	/* handle @d */
	if (!TFXPCode_IsEmpty(TSVGBox_Path(in_box))) {
		d = TSVGDisplay_AppendGraphicsItem(&(self->fDisplay), view, slim_nil);
		if (!d) {
			SLIM_SVG_TRACE();
			TSVGDisplay_ItemRemove(&(self->fDisplay), root);
			return SLIM_E_NOMEM;
		}

		g = TSVGDisplay_AppendShapeGraphics(&(self->fDisplay), d);
		if (!g) {
			SLIM_SVG_TRACE();
			TSVGDisplay_ItemRemove(&(self->fDisplay), root);
			return SLIM_E_NOMEM;
		}

		TSVGDisplay_SetGraphicsShape(&(self->fDisplay), d, TSVGBox_Path(in_box));
	}

	titem = TDocTravList_NewTranslateItem(&(self->fDocTravList), in_doc, in_box_pix, view);
	if (!titem) {
		SLIM_SVG_TRACE();
		TSVGDisplay_ItemRemove(&(self->fDisplay), root);
		return SLIM_E_NOMEM;
	}

	TDocTravList_ChainItemFirst(&(self->fDocTravList), titem);

	dpix = TSVGDisplay_AppendGlyph(&(self->fDisplay), in_dparent, &info, root);
	if (!dpix) {
		SLIM_SVG_TRACE();
		TDocTravList_Remove(&(self->fDocTravList), titem);
		TSVGDisplay_ItemRemove(&(self->fDisplay), root);
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_FontAppendKern(TSVGImageMaker* self, TSVGDocument* in_doc, TSVGBox* in_box, slim_pix in_box_pix, slim_pix in_dparent, TSVGIgnoreCount* inout_ign)
{
	slim_int err;
	TSVGFontKernInfo info;
	slim_pix dpix;

	err = TSVGDocument_GetAttrs_FontKernInfo(in_doc, in_box, &info, inout_ign);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}
	
	info.fG1GlyphRefList = slim_pix_nil;
	info.fG2GlyphRefList = slim_pix_nil;

	dpix = TSVGDisplay_AppendKern(&(self->fDisplay), in_dparent, &info);
	if (!dpix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_pix
TSVGImageMaker_MakeGlyphRefList(TSVGImageMaker* self, TSVGDocument *in_doc, slim_offlen *in_name, slim_pix in_glyph_list)
{
	TDisplayGlyph *glyph;
	slim_pix list_pix, glyph_pix, item_pix;
	slim_char *cont_str;
	TDisplayGlyphRef *ref;

	SLIM_ASSERT(slim_pix_nil != in_glyph_list);

	list_pix = TDisplayTree_NewItem(&(self->fDisplay.fTree), 1);
	if (!list_pix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	cont_str = TSVGDocument_LockContentString(in_doc, 0);

	glyph_pix = TDisplayTree_FirstChild(&(self->fDisplay.fTree), in_glyph_list);
	while (glyph_pix) {
		glyph = TDisplayTree_LockGlyph(&(self->fDisplay.fTree), glyph_pix);
				
		if (slim_ss_streq_ss(cont_str + in_name->off, in_name->len, cont_str + glyph->fInfo.fName.off, glyph->fInfo.fName.len)) {
			item_pix = TDisplayTree_NewItem(&(self->fDisplay.fTree), sizeof(TDisplayGlyphRef));
			if (!item_pix) {
				TSVGDocument_UnlockContentString(in_doc);
				TDisplayTree_UnlockGlyph(&(self->fDisplay.fTree), glyph_pix);
				TSVGDocument_UnlockContentString(in_doc);
				SLIM_SVG_TRACE();
				return slim_pix_nil;
			}

			ref = TDisplayTree_LocateDisplayGlyphRef(&(self->fDisplay.fTree), item_pix);
			ref->fPix = glyph_pix;
			TDisplayTree_UnlocateDisplayGlyphRef(&(self->fDisplay.fTree), item_pix);
			TDisplayTree_ChainChildLast(&(self->fDisplay.fTree), list_pix, item_pix);
		}

		TDisplayTree_UnlockGlyph(&(self->fDisplay.fTree), glyph_pix);

		glyph_pix = TDisplayTree_Next(&(self->fDisplay.fTree), glyph_pix);
	}

	TSVGDocument_UnlockContentString(in_doc);

	return list_pix;
}

slim_int
TSVGImageMaker_MakeGlyphRefListsForKernList(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_glyph_list, slim_pix in_kern_list)
{
	slim_pix kern_pix, list;
	TDisplayKern *kern;

	SLIM_ASSERT(slim_pix_nil != in_glyph_list);
	SLIM_ASSERT(slim_pix_nil != in_kern_list);

	kern_pix = TDisplayTree_FirstChild(&(self->fDisplay.fTree), in_kern_list);
	while (kern_pix) {
		kern = TDisplayTree_LockKern(&(self->fDisplay.fTree), kern_pix);

		if (kern->fInfo.fG1.len > 0) {
			list = TSVGImageMaker_MakeGlyphRefList(self, in_doc, &(kern->fInfo.fG1), in_glyph_list);
			if (!list) {
				TDisplayTree_UnlockKern(&(self->fDisplay.fTree), kern_pix);
				return SLIM_E_NOMEM;
			} else {
				kern->fInfo.fG1GlyphRefList = list;
			}
		} else {
			kern->fInfo.fG1GlyphRefList = slim_pix_nil;
		}

		if (kern->fInfo.fG2.len > 0) {
			list = TSVGImageMaker_MakeGlyphRefList(self, in_doc, &(kern->fInfo.fG2), in_glyph_list);
			if (!list) {
				TDisplayTree_UnlockKern(&(self->fDisplay.fTree), kern_pix);
				return SLIM_E_NOMEM;
			} else {
				kern->fInfo.fG2GlyphRefList = list;
			}
		} else {
			kern->fInfo.fG2GlyphRefList = slim_pix_nil;
		}

		TDisplayTree_UnlockKern(&(self->fDisplay.fTree), kern_pix);

		kern_pix = TDisplayTree_Next(&(self->fDisplay.fTree), kern_pix);
	}

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_Font_Translate(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	slim_int err;
	slim_pix fbpix, ffbpix, gbpix, dfpix;
	TSVGFontInfo font;
	TSVGFontFaceInfo font_face;
	TSVGIgnoreCount* ign;
	TSVGDocument* doc;
	TSVGBox *fbox, *gbox, *ffbox;
	TDisplayFont* dfont;

	TSVGFontInfo_Clear(&font);
	TSVGFontFaceInfo_Clear(&font_face);

	ign   = &(inout_context->fIgnoreCount);
	doc   = inout_context->fTravItem->fDocument;
	fbpix = inout_context->fTravItem->fTrav.fPix;
	fbox  = inout_context->fTravItem->fBox;
	if (TSVGBox_EditorElement(fbox)) {
		return SLIM_E_OK; /* already instantiated */
	}

	/*
	 * <font>
	 */
	err = TSVGDocument_GetAttrs_FontInfo(doc, fbox, &font, ign);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	/*
	 * <font-face>
	 */
	ffbpix = SVGImageMaker_FindChildFontFace(doc, fbpix);
	if (!ffbpix) {
		SLIM_SVG_TRACE();
		err = slim_svg_handle_ignore(ign, SLIM_E_INVAL, 0);
		/*
		 * font is never found if <font-face> is not given, 
		 * so skip following and just return.
		 */
		return SLIM_E_OK;
	}

	ffbox = TSVGDocument_LockBox(doc, ffbpix);
	err = TSVGDocument_GetAttrs_FontFaceInfo(doc, ffbox, &font_face, ign);
	TSVGDocument_UnlockBox(doc, ffbpix);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	dfpix = TSVGDisplay_AppendFont(&(self->fDisplay), &font, &font_face, TSVGDocument_CodeClass(doc), TSVGDocument_ContentString(doc));
	if (!dfpix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	/*
	 * <glyph>, <missing-glyph>, <hkern>
	 */
	SLIM_ASSERT(inout_context->fTravItem->fDispParent);
	gbpix = TSVGDocument_FirstChild(doc, fbpix);
	while (gbpix) {
		gbox = TSVGDocument_LockBox(doc, gbpix);

		switch (TSVGBox_ElementID(gbox)) {
		case SLIM_TKID_SVGEL_glyph:
		case SLIM_TKID_SVGEL_missing_glyph:
			SLIM_ASSERT(!TSVGBox_EditorElement(gbox));
			err = TSVGImageMaker_FontAppendGlyph(self, doc, gbox, gbpix, dfpix, ign);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

			break;
		case SLIM_TKID_SVGEL_hkern:
			SLIM_ASSERT(!TSVGBox_EditorElement(gbox));
			err = TSVGImageMaker_FontAppendKern(self, doc, gbox, gbpix, dfpix, ign);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		default:
			err = SLIM_E_OK;
			break;
		}

		TSVGDocument_UnlockBox(doc, gbpix);
		gbpix = TSVGDocument_NextItem(doc, gbpix);

		if (SLIM_E_OK != err) {
			TSVGDisplay_ItemRemove(&(self->fDisplay), dfpix);
			SLIM_SVG_TRACE();
			return err;
		}
	}

	dfont = TDisplayTree_LockFont(&(self->fDisplay.fTree), dfpix);

	if ((slim_pix_nil != dfont->fGlyphList) && (slim_pix_nil != dfont->fKernList)) {
		err = TSVGImageMaker_MakeGlyphRefListsForKernList(self, doc, dfont->fGlyphList, dfont->fKernList);
		if (SLIM_E_OK != err) {
			TSVGDisplay_TidyRemoveAllGlyphRefLists(&(self->fDisplay), dfont->fKernList);
			TDisplayTree_UnlockFont(&(self->fDisplay.fTree), dfpix);
			SLIM_SVG_TRACE();
			return err;
		}
	}

	TDisplayTree_UnlockFont(&(self->fDisplay.fTree), dfpix);

	TSVGBox_SetEditorElement(fbox, dfpix);

	return SLIM_SVG_E_YIELD;
}

static void
TDocTravItem_UpHandleInvisibleDepth(TDocTravItem* self, slim_bool* out_invisible)
{
	*out_invisible = slim_false;

	if (1 < self->fInvisibleDepth) {
		self->fInvisibleDepth--;
		*out_invisible = slim_true;
		return;
	}

	switch(TSVGBox_InvisibleType(self->fBox)) {
	case SLIM_SVG_INVISIBLE_PRE:
		SLIM_ASSERT(1 == self->fInvisibleDepth);
		self->fInvisibleDepth = 0;
		*out_invisible = slim_true;
		break;
	case SLIM_SVG_INVISIBLE_SYMBOL:
		if (self->fTrav.fPix != self->fRoot) {
			/*
			 * <symbol> is only visible if it is directly referred,
		     * invisible otherwise.
			 */
		    SLIM_ASSERT(1 == self->fInvisibleDepth);
			self->fInvisibleDepth = 0;
			*out_invisible = slim_true;
		}
		break;
	case SLIM_SVG_INVISIBLE_POST:
		SLIM_ASSERT(1 == self->fInvisibleDepth);
		self->fInvisibleDepth = 0;
		break;
	case SLIM_SVG_INVISIBLE_NONE:
		SLIM_ASSERT(0 == self->fInvisibleDepth);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}

}

static slim_int
TSVGImageMaker_Element_TranslateUp(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	slim_int  err;
	slim_bool invisible;
	TDocTravItem* titem;

	err     = SLIM_E_OK;
	titem   = inout_context->fTravItem;

	TDocTravItem_UpHandleInvisibleDepth(titem, &invisible);

	switch (TSVGBox_ElementID(titem->fBox)) {
	case SLIM_TKID_SVGEL_linearGradient:
	case SLIM_TKID_SVGEL_radialGradient:
		err = TSVGImageMaker_Grad_Translate(self, inout_context);
		if (SLIM_E_INVAL == err) {
			err = TSVGImageMaker_PostContentErrorInTrav(self, titem);
		}
		return err;
		break;
	case SLIM_TKID_SVGEL_font:
		err = TSVGImageMaker_Font_Translate(self, inout_context);
		if (SLIM_E_INVAL == err) {
			err = TSVGImageMaker_PostContentErrorInTrav(self, titem);
		}
		return err;
		break;
	default:
		break;
	}

	if (invisible) {
		return SLIM_E_OK;
	}

	switch (TSVGBox_ElementID(titem->fBox)) {
	case SLIM_TKID_SVGEL_path:
	case SLIM_TKID_SVGEL_polyline:
	case SLIM_TKID_SVGEL_polygon:
	case SLIM_TKID_SVGEL_rect:
	case SLIM_TKID_SVGEL_circle:
	case SLIM_TKID_SVGEL_line:
	case SLIM_TKID_SVGEL_ellipse:
	case SLIM_TKID_SVGEL_star:
	case SLIM_TKID_SVGEL_image:
	case SLIM_TKID_SVGEL_text:
	case SLIM_TKID_SVGEL_tspan:
	case SLIM_TKID_SVGEL_a:
	case SLIM_TKID_SVGEL_g:
	case SLIM_TKID_SVGEL_symbol:
	case SLIM_TKID_SVGEL_svg:
		TSVGImageMaker_Trav_Up(self, titem);
		break;
	case SLIM_TKID_SVGEL_switch:
		err = TSVGImageMaker_Switch_TranslateUp(self, inout_context);
		TSVGImageMaker_Trav_Up(self, titem);
		break;
	case SLIM_TKID_SVGEL_use:
		err = TSVGImageMaker_Use_TranslateUp(self, inout_context);
		TSVGImageMaker_Trav_Up(self, titem);
		break;
	default:
		break;
	}

	if (SLIM_E_INVAL == err)
		err = TSVGImageMaker_PostContentErrorInTrav(self, titem);

	return err;
}

slim_int
TSVGImageMaker_ApplyViewportFill(TSVGImageMaker* self, TSVGDocument* in_doc)
{
	slim_int err;
	TRect r;
	slim_bool fill;
	TColor color;
	slim_bool given;

	err = TSVGDocument_ViewportFill_Attr(in_doc, &fill, &color, &given);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return TSVGImageMaker_PostContentError(self, in_doc);
	}

	if (fill) {
		/* invalida whole screen to apply background fill by app. */
		TRect_SetXYWH(&r, 0,0, self->fWindowWidth, self->fWindowHeight);
		TSVGImageMaker_AddInvalArea(self, &r);
	}

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_Root_Translate(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	slim_int ok;
	slim_int err;
	slim_pix ditem;
	TSVGDocument* doc;
	TSVGBox* box;

	doc = inout_context->fTravItem->fDocument;
	box = inout_context->fTravItem->fBox;
	ditem = TSVGDisplay_AppendScopeItem(&(self->fDisplay), inout_context->fTravItem->fDispParent, inout_context->fTravItem->fDispCurrent, TSVGDocument_CodeClass(doc), TSVGDocument_ContentString(doc));
	if (!ditem) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	err = TSVGImageMaker_ApplyCoord(self, doc, box, ditem);
	if (SLIM_E_OK != err) {
		TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;		
	}

	ok = TSVGDisplay_SetDefaultStyle(&(self->fDisplay), ditem);
	if (!ok) {
		TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;		
	}

	err = TSVGImageMaker_Trav_BindItem(self, inout_context->fTravItem, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto err_exit_1;		
	}

	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
	TSVGImageMaker_Trav_Down(self, inout_context->fTravItem);
	
	return SLIM_E_OK;

 err_exit_1:
	TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
	return err;

}

slim_int
TSVGImageMaker_String_AppendTextGraphics(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_parent, slim_int in_off, slim_int in_len)
{
	slim_pix    ditem, gitem;
	slim_offlen offlen;

	ditem = TSVGDisplay_AppendGraphicsItem(&(self->fDisplay), in_parent, slim_pix_nil);
	if (!ditem) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	gitem = TSVGDisplay_AppendTextGraphics(&(self->fDisplay), ditem);
	if (!gitem) {
		TSVGDisplay_ItemRemove(&(self->fDisplay), ditem);
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	offlen.off = in_off;
	offlen.len = in_len;
	TSVGDisplay_SetGraphicsText(&(self->fDisplay), ditem, &offlen);

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_String_Translate(TSVGImageMaker* self, TDocTravContext *inout_context)
{
	slim_int   err;
	slim_int   id;
	slim_char* contstr;
	slim_pix  parent;
	TSVGBox  *pbox;
	slim_offlen offlen;
	slim_split_ss ss[2];

	if (0 < inout_context->fTravItem->fInvisibleDepth) {
		return SLIM_E_OK;
	}

	parent  = TSVGDocument_ParentItem(inout_context->fTravItem->fDocument, inout_context->fTravItem->fTrav.fPix);
	pbox    = TSVGDocument_LockBox(inout_context->fTravItem->fDocument, parent);
	contstr = TSVGDocument_LockContentString(inout_context->fTravItem->fDocument, 0);
	id      = TSVGBox_ElementID(pbox);

	switch (id) {
	case SLIM_TKID_SVGEL_text:
	case SLIM_TKID_SVGEL_tspan:
		break;
	default:
		err = SLIM_E_OK; /* just ignore */
		goto finish;
	}

	offlen.off = TSVGBox_StringOffset(inout_context->fTravItem->fBox);
	offlen.len = TSVGBox_StringLength(inout_context->fTravItem->fBox);
	ss[0].s   = contstr + offlen.off;
	ss[0].len = offlen.len;

	while (slim_spltoken_delim_ctype(ss, SLIM_CLIB_CTYPE_EOL)) {
		err = TSVGImageMaker_String_AppendTextGraphics(self, inout_context->fTravItem->fDocument, inout_context->fTravItem->fDispParent, ss[1].s - contstr, ss[1].len);
		if (SLIM_E_OK != err) {
			goto finish;
		}
	}

	err = SLIM_E_OK;

 finish:
	TSVGDocument_UnlockContentString(inout_context->fTravItem->fDocument);
	TSVGDocument_UnlockBox(inout_context->fTravItem->fDocument, parent);

	return err;
}


void
TSVGImageMaker_ApplyDocumentViewport(TSVGImageMaker *self, TSVGDocument* in_doc, slim_pix in_dpix)
{
	TSVGDisplay_SetItemPort(&(self->fDisplay), in_dpix, &(in_doc->fGivenRect));
	TSVGDisplay_SetItemPAR(&(self->fDisplay), in_dpix, &(in_doc->fGivenPAR));
}

slim_int
TSVGImageMaker_Translate(TSVGImageMaker* self, TStayCookie* in_stay, TDocTravItem* inout_trav)
{
	TSVGDocument* doc;
	TPageOutline* outline;
	slim_int err;
	slim_bool ok;
	TDocTravContext context;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&context, 0, sizeof(TDocTravContext));
#endif
	err    = SLIM_E_OK;
	doc     = inout_trav->fDocument;
	outline = TSVGDocument_Outline(doc);
	context.fTravItem = inout_trav;
	TSVGIgnoreCount_Clear(&context.fIgnoreCount);

	for (;;) {
		slim_pix pix = inout_trav->fTrav.fPix;
		slim_int dir = inout_trav->fTrav.fDirection;

		if (TDocTravItem_WholeVisited(inout_trav)) {

			if (TSVGDocument_Root(doc) == inout_trav->fRoot) {
				slim_pix vpix;

				vpix = TSVGDisplay_FirstViewportItem(&(self->fDisplay), inout_trav->fDispParent);
				if (vpix) {
					TSVGImageMaker_ApplyDocumentViewport(self, doc, vpix);
				}
			}
			
			goto finish;
		}

		if (TSVGDocument_EndOfReadable(doc, pix, dir)) {
			err = SLIM_E_IOSLEEP;
			goto finish;
		}

		err  = SLIM_E_OK;
		TPageOutlineTraverse_Next(&(inout_trav->fTrav), outline, &pix, &dir);

		TDocTravItem_LockBox(inout_trav);
		
		if (SLIM_DOWN == dir) {

			TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_ITEM, inout_trav, (void*)dir);

			switch (TSVGBox_TypeID(inout_trav->fBox)) {
			case SLIM_OUTLINE_TYPEID_ROOT:
				err = TSVGImageMaker_Root_Translate(self, &context);
				SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
				break;
			case SLIM_OUTLINE_TYPEID_TEXT:
				err = TSVGImageMaker_String_Translate(self, &context);
				err = SLIM_E_OK; /* TODO: */
				break;
			case SLIM_OUTLINE_TYPEID_ELEMENT:
				err = TSVGImageMaker_Element_TranslateDown(self, &context);
				SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
				break;
			default:
				SLIM_ASSERT(slim_false);
				err = SLIM_E_GENERIC;
				break;
			}
		} else {

			TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_ITEM, inout_trav, (void*)dir);

			switch (TSVGBox_TypeID(inout_trav->fBox)) {
			case SLIM_OUTLINE_TYPEID_ROOT:
				TSVGImageMaker_Trav_Up(self, inout_trav);
				break;
			case SLIM_OUTLINE_TYPEID_TEXT:
				break;
			case SLIM_OUTLINE_TYPEID_ELEMENT:
				err = TSVGImageMaker_Element_TranslateUp(self, &context);
				SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
				break;
			}
		}

		TDocTravItem_UnlockBox(inout_trav);
		SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));

		switch (err) {
		case SLIM_E_OK:
			if (inout_trav->fError)
				goto finish;
			break;
		case SLIM_E_INVAL:
			/* INVAL should be recognized and notified already */
			SLIM_ASSERT(slim_false);
			goto finish;
		default:
			goto finish;
		}

		if (!TStayCookie_IsStayable(in_stay)) {
			err = SLIM_E_WOULDBLOCK;
			goto finish;
		}

	}

 finish:
	if (!SLIM_SVG_IS_E_SAFE(err))
		goto err_exit;

	if (context.fIgnoreCount.fInvalid) {
		ok  = TSVGMessageQueue_Post_NotifyContentErrorByType(self->fQueue, slim_svg_index_content(TSVGDocument_Index(doc)), SLIM_SVG_CONTENT_E_INVALID);
		err = ok ? err : SLIM_E_NOMEM; /* overwrite error on nomem */
		if (!ok)
		goto err_exit;
	}

	if (context.fIgnoreCount.fOverflow) {
		ok = TSVGMessageQueue_Post_NotifyContentErrorByType(self->fQueue, slim_svg_index_content(TSVGDocument_Index(doc)), SLIM_SVG_CONTENT_E_OVERFLOW);
		err = ok ? err : SLIM_E_NOMEM; /* overwrite error on nomem */
	}

 err_exit:
	return err;
}


slim_bool
SVGImageMaker_WriteTimingItem(TSMILTimingItem *in_item, TSMILTimingManager *in_mngr, TPageOutline *in_outline, TSVGBox *in_box, slim_char* in_contstr)
{
	slim_pix   apix, item_pix, temp_pix;
	slim_int   num_inval;
	TOutlineAttributes* attrs;
	slim_int    ok;
	slim_char*  s;
	slim_offlen offlen;
	TOutlineAttrItem *a = slim_nil;
	ok = slim_true;

	apix = TSVGBox_AttrPix(in_box);
	if (!apix) {
		return slim_true;
	}

	attrs = TPageOutline_LocateItem(in_outline, apix);
	item_pix = attrs->fItemList;
	TPageOutline_UnlocateItem(in_outline, apix);
	num_inval = 0;
	while (item_pix != slim_pix_nil) {
		a = TPageOutline_LockItem(in_outline, item_pix);
		ok = slim_true;
		offlen = a->fValue;
		s = in_contstr + offlen.off;
		switch (TOutlineNameID_TKID(&(a->fNameID))) {
		case SLIM_TKID_SVGAT_id:
			TSMILTimingItem_SetID(in_item, &offlen);
			break;
		case SLIM_TKID_SVGAT_dur:
			ok = TSMILTimingItem_SetDurSS(in_item, s, offlen.len);
			if (!ok)
				ok = slim_true; /* ignore invalid value */
			break;
		case SLIM_TKID_SVGAT_begin:
			ok = TSMILTimingItem_SetBeginListOfflen(in_item, in_mngr, offlen.off, offlen.len);
			break;
		case SLIM_TKID_SVGAT_end:
			ok = TSMILTimingItem_SetEndListOfflen(in_item, in_mngr, offlen.off, offlen.len);
			break;
		case SLIM_TKID_SVGAT_repeatDur:
			ok = TSMILTimingItem_SetRepeatDurSS(in_item, s, offlen.len);
			if (!ok)
				ok = slim_true; /* ignore invalid value */
			break;
		case SLIM_TKID_SVGAT_repeatCount:
			ok = TSMILTimingItem_SetRepeatCountSS(in_item, s, offlen.len);
			break;
		case SLIM_TKID_SVGAT_fill:
			ok = TSMILTimingItem_SetFillSS(in_item, s, offlen.len);
			break;
		case SLIM_TKID_SVGAT_restart:
			ok = TSMILTimingItem_SetRestartSS(in_item, s, offlen.len);
			break;
		default:
			break;
		}

		if (!ok) {
			SLIM_SVG_TRACE();
			num_inval++;
		}
		temp_pix = a->fNextItemPix;
		TPageOutline_UnlockItem(in_outline, item_pix);
		item_pix = temp_pix;
	}
	return (0 == num_inval);
}


slim_bool
SVGImageMaker_WriteAnimationItem(TSMILAnimationItem *in_item, TPageOutline* in_outline, TSVGBox *in_box, slim_char* in_contstr)
{
	slim_int   ok;
	slim_pix   apix, item_pix, temp_pix;
	slim_int   num_inval;
	TOutlineAttributes* attrs;
	slim_split_ss name;
	slim_char*  s;
	slim_int    len;
	TOutlineAttrItem *a = slim_nil;

	ok = TOutlineNameID_LockElementName(TSVGBox_ElementNameID(in_box), &name);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}
	ok = TSMILAnimationItem_SetTypeSS(in_item, name.s, name.len);
	TOutlineNameID_UnlockElementName(TSVGBox_ElementNameID(in_box));
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	/* set default */
	switch (TSMILAnimationItem_Type(in_item)) {
	case SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION:
		TSMILAnimationItem_SetCalcMode(in_item, SLIM_SMIL_ANIMATION_CALCMODE_PACED);
		break;
	default:
		TSMILAnimationItem_SetCalcMode(in_item, SLIM_SMIL_ANIMATION_CALCMODE_LINEAR);
		break;
	}

	apix = TSVGBox_AttrPix(in_box);
	if (!apix) {
		return slim_true;
	}
	attrs = TPageOutline_LocateItem(in_outline, apix);
	num_inval = 0;
	item_pix = attrs->fItemList;
	TPageOutline_UnlocateItem(in_outline, apix);
	while (item_pix != slim_pix_nil) {
		a = TPageOutline_LockItem(in_outline, item_pix);
		ok = slim_true;
		s = in_contstr + a->fValue.off;
		len    = a->fValue.len;

		slim_ss_zapwhite(&s, &len);
		switch (TOutlineNameID_TKID(&(a->fNameID))) {
		case SLIM_TKID_SVGAT_additive:
			ok = TSMILAnimationItem_SetAdditiveSS(in_item, s, len);
			SLIM_SVG_TRACE_IF(!ok);
			break;
		case SLIM_TKID_SVGAT_accumulate:
			ok = TSMILAnimationItem_SetAccumulateSS(in_item, s, len);
			SLIM_SVG_TRACE_IF(!ok);
			break;
		case SLIM_TKID_SVGAT_calcMode:
			ok = TSMILAnimationItem_SetCalcModeSS(in_item, s, len);
			SLIM_SVG_TRACE_IF(!ok);
			break;
		default:
			break;
		}

		if (!ok) {
			SLIM_SVG_TRACE();
			num_inval++;
		}
		temp_pix = a->fNextItemPix;
		TPageOutline_UnlockItem(in_outline, item_pix);
		item_pix = temp_pix;
	}
	return (0 == num_inval);
}


slim_int
SVGImageMaker_WriteSVGValue(TSideEffectClass *in_cls, TAnimateItem *in_item, slim_char* in_contstr, slim_int in_off, slim_int in_len)
{
	slim_bool ok;
	TSVGValue value;

	value.uOfflen.off = in_off;
	value.uOfflen.len = in_len;

	ok = TAnimateItem_AppendValue(in_cls, in_item, &value);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

#if 0
static slim_int
SVGImageMaker_IsValidValues(slim_char* in_s, slim_int in_len)
{
	slim_split_ss ss[2];
	slim_char* s;
	slim_int len;

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);
	slim_splboth_char(ss, SLIM_C(','));
	slim_ss_atoi(ss[0].s, ss[0].len, &s, &len);
	if (len > 0)
		return slim_false;
	slim_ss_atoi(ss[1].s, ss[1].len, &s, &len);
	if (len > 0)
		return slim_false;

	return slim_true;
}
#endif

slim_int
SVGImageMaker_AppendValuesOfflen(TSideEffectClass *in_cls, TAnimateItem *in_item, slim_char* in_contstr, slim_int in_off, slim_int in_len)
{
	slim_int err;
	slim_split_ss ss[2];
	slim_bool split;

	err      = SLIM_E_OK;
	ss[0].s   = in_contstr + in_off;
	ss[0].len = in_len;

	TAnimateItem_StartAppendFuncValues(in_cls, in_item);

	do {
		slim_bool ok;

		/* code is similar to slim_svg_read_points() ... */

		split = slim_spltoken_delim(ss, SLIM_T(";"));
		if (!split) {
			break;
		}

		if (0 == ss[1].len) {
			TAnimateItem_EndAppendFuncValues(in_cls, in_item);
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

#if 0
		if (!SVGImageMaker_IsValidValues(ss[1].s, ss[1].len)) {
			TAnimateItem_EndAppendFuncValues(in_cls, in_item);
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
#endif

		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		ok = TAnimateItem_AppendFuncValOfflen(in_cls, in_item, (ss[1].s - in_contstr), ss[1].len);
		if (!ok) {
			TAnimateItem_EndAppendFuncValues(in_cls, in_item);
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}
	} while (split);
	TAnimateItem_EndAppendFuncValues(in_cls, in_item);

	return err;
}

static slim_bool
SVGImageMaker_IsValidKeyTimes(TSideEffectClass *in_cls, TAnimateItem *in_item)
{
	slim_int len;
	TSVGValue* vals;
	slim_int i;
	slim_int calcMode;

	SLIM_ASSERT(in_item->fKeyTimes.len > 0);

	calcMode = TSMILAnimationItem_CalcMode(&in_item->fAnimation);

	len = in_item->fKeyTimes.len;
	vals = TAnimateItem_LockValues(in_cls, in_item, in_item->fKeyTimes.off);

	if (!SLIM_FXP_EQL(vals[0].uNumber, cSlim_fxp_zero)) {
		TAnimateItem_UnlockValues(in_cls, in_item);
		return slim_false;
	}

	if (SLIM_SMIL_ANIMATION_CALCMODE_LINEAR == calcMode || SLIM_SMIL_ANIMATION_CALCMODE_SPLINE == calcMode) {
		if (!SLIM_FXP_EQL(vals[len - 1].uNumber, cSlim_fxp_one)) {
			TAnimateItem_UnlockValues(in_cls, in_item);
			return slim_false;
		}
	}

	SLIM_ASSERT(len >= 2);
	for (i = 1; i < len; i++) {
		if (!SLIM_FXP_GE(vals[i].uNumber, vals[i - 1].uNumber)) {
			TAnimateItem_UnlockValues(in_cls, in_item);
			return slim_false;
		}
	}

	TAnimateItem_UnlockValues(in_cls, in_item);
	return slim_true;
}

slim_int
SVGImageMaker_AppendKeyTimesOfflen(TSideEffectClass *in_cls, TAnimateItem *in_item, slim_char* in_contstr, slim_int in_off, slim_int in_len)
{
	slim_int err;
	slim_split_ss ss[2];
	slim_bool split;
	slim_fxp num;
	TSVGValue val;

	err      = SLIM_E_OK;
	ss[0].s   = in_contstr + in_off;
	ss[0].len = in_len;

	in_item->fKeyTimes.off = TLinearArray_Length(&(in_cls->fValues));

	do {
		slim_bool ok;

		split = slim_spltoken_delim(ss, SLIM_T(";"));
		if (!split) {
			break;
		}

		if (0 == ss[1].len) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		err = slim_svg_read_number(ss[1].s, ss[1].len, &num, slim_nil);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

		val.uNumber = num;
		ok = TLinearArray_Append(&(in_cls->fValues), &val);
		if (!ok) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		in_item->fKeyTimes.len++;
	} while (split);

	return err;
}

static slim_bool
SVGImageMaker_IsValidKeyPoints(TSideEffectClass *in_cls, TAnimateItem *in_item)
{
	slim_bool ok;
	slim_int len;
	TSVGValue* vals;
	slim_int i;

	SLIM_ASSERT(in_item->fKeyTimes.len > 0);
	len = in_item->fKeyTimes.len;
	vals = TAnimateItem_LockValues(in_cls, in_item, in_item->fKeyPoints.off);

	ok = slim_false;
	for (i = 0; i < len; i++) {
		ok = SLIM_FXP_GE(vals[i].uNumber, cSlim_fxp_zero);
		ok = ok & SLIM_FXP_LE(vals[i].uNumber, cSlim_fxp_one);
		if (!ok)
			break;
	}

	TAnimateItem_UnlockValues(in_cls, in_item);
	return ok;
}

slim_int
SVGImageMaker_AppendKeyPointsOfflen(TSideEffectClass *in_cls, TAnimateItem *in_item, slim_char* in_contstr, slim_int in_off, slim_int in_len)
{
	slim_int err;
	slim_split_ss ss[2];
	slim_bool split;
	slim_fxp num;
	TSVGValue val;

	err      = SLIM_E_OK;
	ss[0].s   = in_contstr + in_off;
	ss[0].len = in_len;

	in_item->fKeyPoints.off = TLinearArray_Length(&(in_cls->fValues));

	do {
		slim_bool ok;

		split = slim_spltoken_delim(ss, SLIM_T(";"));
		if (!split) {
			break;
		}

		if (0 == ss[1].len) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

		slim_ss_zapwhite(&ss[1].s, &ss[1].len);
		err = slim_svg_read_number(ss[1].s, ss[1].len, &num, slim_nil);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}

		val.uNumber = num;
		ok = TLinearArray_Append(&(in_cls->fValues), &val);
		if (!ok) {
			SLIM_SVG_TRACE();
			return SLIM_E_INVAL;
		}
		in_item->fKeyPoints.len++;
	} while (split);

	return err;
}

static slim_pix
SVGImageMaker_FindTarget(TSVGDocument *in_doc, slim_pix in_box_pix, slim_offlen* in_target)
{
	slim_char* s;
	slim_int   len;
	slim_char* contstr;
	slim_pix target_pix;

	if (0 >= in_target->len) {
		return TSVGDocument_ParentItem(in_doc, in_box_pix);
		/* TODO: check if the target is an element */
	}

	SLIM_ASSERT(0 < in_target->len);
	contstr = TSVGDocument_LockContentString(in_doc, 0);
	s   = contstr + in_target->off;
	len = in_target->len;

	if (SLIM_C('#') == s[0]) {
		SLIM_SS_INC(s, len);
	}
	target_pix = TSVGDocument_FindElementByID(in_doc, s, len);
	TSVGDocument_UnlockContentString(in_doc);

	return target_pix;
}

static slim_int
SVGImageMaker_GetAnimateType(TAnimateItem* in_item, slim_offlen* in_from, slim_offlen *in_to, slim_offlen *in_by, slim_offlen* in_values, slim_offlen* in_path, slim_int* out_valtype, slim_int* out_animtype)
{
	slim_int   err;

	err = SLIM_E_OK;
	if (SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION == in_item->fAnimation.fType) {
		if (0 < in_path->off) {
			*out_valtype = SLIM_SVG_VALUE_TYPE_PATH;
			*out_animtype = SLIM_SMIL_ANIMATION_TYPE_SVG_PATH;
		} else if (0 < in_values->off) {
			*out_valtype = SLIM_SVG_VALUE_TYPE_POINTS;
			*out_animtype = SLIM_SMIL_ANIMATION_TYPE_VALUES;
		} else if (0 < in_from->off && 0 < in_to->off) {
			*out_valtype = SLIM_SVG_VALUE_TYPE_POINTS;
			*out_animtype = SLIM_SMIL_ANIMATION_TYPE_FROM_TO;
		} else if (0 < in_from->off && 0 < in_by->off) {
			*out_valtype = SLIM_SVG_VALUE_TYPE_POINTS;
			*out_animtype = SLIM_SMIL_ANIMATION_TYPE_FROM_BY;
		} else if (0 < in_to->off && 0 > in_from->off) {
			*out_valtype = SLIM_SVG_VALUE_TYPE_POINTS;
			*out_animtype = SLIM_SMIL_ANIMATION_TYPE_TO;
		} else if (0 < in_by->off && 0 > in_from->off) {
			*out_valtype = SLIM_SVG_VALUE_TYPE_POINTS;
			*out_animtype = SLIM_SMIL_ANIMATION_TYPE_BY;
		} else {
			SLIM_SVG_TRACE();
			err = SLIM_E_NOTFOUND;
		}
		return err;
	}

	SLIM_ASSERT(SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION != in_item->fAnimation.fType);
	if (0 < in_values->off) {
		*out_animtype = SLIM_SMIL_ANIMATION_TYPE_VALUES;
	} else {
		if (0 < in_from->off) {
			if (0 < in_to->off) {
				*out_animtype = SLIM_SMIL_ANIMATION_TYPE_FROM_TO;
			} else if (0 < in_by->off) {
				*out_animtype = SLIM_SMIL_ANIMATION_TYPE_FROM_BY;
			} else {
				SLIM_SVG_TRACE();
				err = SLIM_E_NOTFOUND;
			}
		} else {
			if (0 < in_to->off) {
				*out_animtype = SLIM_SMIL_ANIMATION_TYPE_TO;
			} else if (0 < in_by->off) {
				*out_animtype = SLIM_SMIL_ANIMATION_TYPE_BY;
			} else {
				SLIM_SVG_TRACE();
				err = SLIM_E_NOTFOUND;
			}
		}
	}

	return err;
}

static slim_int
TSVGImageMaker_GetMpathTarget(TSVGImageMaker* self, TSVGDocument* in_doc, TAnimateItem *in_item, slim_pix in_box_pix, TSVGBox *in_box, slim_char* in_contstr, slim_offlen* out_path)
{
	slim_pix child_pix;
	TSVGBox* child_box;
	slim_offlen link;

	child_pix = TSVGDocument_FirstChild(in_doc, in_box_pix);
	while (child_pix) {
		child_box = TSVGDocument_LockBox(in_doc, child_pix);
		if (SLIM_OUTLINE_TYPEID_ELEMENT == TSVGBox_TypeID(child_box) && SLIM_TKID_SVGEL_mpath == TSVGBox_ElementID(child_box)) {
			if (TSVGDocument_FindAttributeByTKID(in_doc, child_box, SLIM_TKID_SVGAT_href, &link.off, &link.len)) {
				slim_char *s;
				slim_int slen;
				s = in_contstr + link.off;
				slen = link.len;
				if (slim_svg_skip_fragment_prefix(&s, &slen)) {
					slim_pix ref;
					TSVGBox* ref_box;
					slim_offlen path;

					ref = TSVGDocument_FindElementByID(in_doc, s, slen);
					if (slim_pix_nil != ref) {
						ref_box = TSVGDocument_LockBox(in_doc, ref);
						if (TSVGDocument_FindAttributeByTKID(in_doc, ref_box, SLIM_TKID_SVGAT_d, &path.off, &path.len)) {
							out_path->off = path.off;
							out_path->len = path.len;
							TSVGDocument_UnlockBox(in_doc, ref);
							TSVGDocument_UnlockBox(in_doc, child_pix);
							return SLIM_E_OK;
						}
						TSVGDocument_UnlockBox(in_doc, ref);
					}
				}
			}
		}
		TSVGDocument_UnlockBox(in_doc, child_pix);
		child_pix = TSVGDocument_NextItem(in_doc, child_pix);
	}

	return SLIM_E_NOTFOUND;
}

static slim_int
TSVGImageMaker_BuildMotionPath(TSVGImageMaker* self, TSVGDocument* in_doc, TAnimateItem* in_item, slim_char* in_contstr)
{
	slim_int err;
	TFXPCodeClass *ccls;
	TSVGValue* vals;
	TFXPTuple start, end;
	slim_int len;
	TFXPCodeBuilder builder;
	slim_char* s;
	slim_int slen;
	TFXPCode code;

	SLIM_STRUCT_UNINITIALIZE(start);
	SLIM_STRUCT_UNINITIALIZE(end);

	ccls = TSVGDocument_CodeClass(in_doc);

	vals = TAnimateItem_LockValues(&in_doc->fSEClass, in_item, in_item->fFuncValues.off);
	len  = TAnimateItem_FuncValueLength(in_item);

	switch (in_item->fAnimation.fAnimateType) {
	case SLIM_SMIL_ANIMATION_TYPE_FROM_TO:
		SLIM_ASSERT(2 == len);
		s = vals[0].uOfflen.off + in_contstr;
		slen = vals[0].uOfflen.len;
		err = slim_svg_read_point(s, slen, &start.fX, &start.fY, 0);
		if (SLIM_E_OK == err) {
			s = vals[1].uOfflen.off + in_contstr;
			slen = vals[1].uOfflen.len;
			err = slim_svg_read_point(s, slen, &end.fX, &end.fY, 0);
		}
		break;
	case SLIM_SMIL_ANIMATION_TYPE_FROM_BY:
		SLIM_ASSERT(2 == len);
		s = vals[0].uOfflen.off + in_contstr;
		slen = vals[0].uOfflen.len;
		err = slim_svg_read_point(s, slen, &start.fX, &start.fY, 0);
		if (SLIM_E_OK == err) {
			s = vals[1].uOfflen.off + in_contstr;
			slen = vals[1].uOfflen.len;
			err = slim_svg_read_point(s, slen, &end.fX, &end.fY, 0);
			if (SLIM_E_OK == err) {
				TFXPTuple_SetAdd(&end, &end, &start);
			}
		}
		break;
	case SLIM_SMIL_ANIMATION_TYPE_TO:
	case SLIM_SMIL_ANIMATION_TYPE_BY:
		SLIM_ASSERT(1 == len);
		start.fX = cSlim_fxp_zero;
		start.fY = cSlim_fxp_zero;
		s = vals[0].uOfflen.off + in_contstr;
		slen = vals[0].uOfflen.len;
		err = slim_svg_read_point(s, slen, &end.fX, &end.fY, 0);
		break;
	case SLIM_SMIL_ANIMATION_TYPE_VALUES:
	case SLIM_SMIL_ANIMATION_TYPE_SVG_PATH:
		/* do nothing */
		err = SLIM_E_OK;
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
		break;
	}

	if (SLIM_E_OK != err) {
		TAnimateItem_UnlockValues(&in_doc->fSEClass, in_item);
		SLIM_SVG_TRACE();
		return err;
	}

	switch (in_item->fAnimation.fAnimateType) {
	case SLIM_SMIL_ANIMATION_TYPE_FROM_TO:
	case SLIM_SMIL_ANIMATION_TYPE_FROM_BY:
	case SLIM_SMIL_ANIMATION_TYPE_TO:
	case SLIM_SMIL_ANIMATION_TYPE_BY:
		TFXPCodeBuilder_Initialize(&builder, ccls, &code);
		err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_M, 0);
		if (SLIM_E_OK == err)
			err = TFXPCodeBuilder_AppendParam(&builder, start.fX);
		if (SLIM_E_OK == err)
			err = TFXPCodeBuilder_AppendParam(&builder, start.fY);
		if (SLIM_E_OK == err)
			err = TFXPCodeBuilder_AppendParam(&builder, end.fX);
		if (SLIM_E_OK == err)
			err = TFXPCodeBuilder_AppendParam(&builder, end.fY);
		TFXPCodeBuilder_Finalize(&builder);
		break;
	case SLIM_SMIL_ANIMATION_TYPE_VALUES:
		if (len < 1) {
			err = SLIM_E_INVAL;
			break;
		}
		TFXPCodeBuilder_Initialize(&builder, ccls, &code);
		err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_M, 0);

		if (SLIM_E_OK == err) {
			slim_fxp x, y;
			if (len == 1) {
				s = vals[0].uPoints.fItemRange.off + in_contstr;
				slen = vals[0].uPoints.fItemRange.len;
				err = slim_svg_read_point(s, slen, &x, &y, 0);
				if (SLIM_E_OK == err)
					err = TFXPCodeBuilder_AppendParam(&builder, x);
				if (SLIM_E_OK == err)
					err = TFXPCodeBuilder_AppendParam(&builder, y);
				if (SLIM_E_OK == err)
					err = TFXPCodeBuilder_AppendItem(&builder, SLIM_FXP_CODE_PATH_L, 0);
				if (SLIM_E_OK == err)
					err = TFXPCodeBuilder_AppendParam(&builder, x);
				if (SLIM_E_OK == err)
					err = TFXPCodeBuilder_AppendParam(&builder, y);
			} else {
				slim_int i;
				SLIM_ASSERT(len >= 2);
				for (i = 0; i < len; i++) {
					s = vals[i].uPoints.fItemRange.off + in_contstr;
					slen = vals[i].uPoints.fItemRange.len;
					err = slim_svg_read_point(s, slen, &x, &y, 0);
					if (SLIM_E_OK == err)
						err = TFXPCodeBuilder_AppendParam(&builder, x);
					if (SLIM_E_OK == err)
						err = TFXPCodeBuilder_AppendParam(&builder, y);
					if (SLIM_E_OK != err) {
						break;
					}
				}
			}
		}
		TFXPCodeBuilder_Finalize(&builder);
		break;
	case SLIM_SMIL_ANIMATION_TYPE_SVG_PATH:
		SLIM_ASSERT(1 == len);
		TFXPCodeBuilder_Initialize(&builder, ccls, &code);
		err = slim_svg_read_path(in_contstr + vals[0].uOfflen.off, vals[0].uOfflen.len, &builder, 0);
		TFXPCodeBuilder_Finalize(&builder);
		break;
	default:
		SLIM_ASSERT(slim_false);
		err = SLIM_E_INVAL;
		break;
	}

	TAnimateItem_UnlockValues(&in_doc->fSEClass, in_item);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}


	/* TODO: delete existing values? */
	in_item->fFuncValues.off = TLinearArray_Length(&(in_doc->fSEClass.fValues));
	in_item->fFuncValues.len = 0;
	if (!TAnimateItem_AppendValue(&in_doc->fSEClass, in_item, (TSVGValue*)&code)) {
		return SLIM_E_NOMEM;
	}
	in_item->fFuncValues.len = 1;

	return SLIM_E_OK;
}

slim_int
TSVGImageMaker_WriteAnimateItem(TSVGImageMaker* self, TSVGDocument* in_doc, TAnimateItem *in_item, slim_pix in_box_pix, TSVGBox *in_box, slim_char* in_contstr)
{
	slim_bool  ok;
	slim_int   err;
	slim_pix   apix, spix, item_pix, temp_pix;
	slim_int   i, num_inval;
	TPageOutline*  outline;
	TSideEffectClass* secls;
	TOutlineAttributes* attrs;
	slim_offlen target, from, to, by, values, path, keyTimes, keyPoints;
	TSVGValue* vals;
	TSVGBox* target_box;
	slim_int val_len;
	slim_int elem_id;
	slim_int of;
	slim_char* s;
	slim_int len;
	TSVGAttributeInfo *aname;
	TSVGKeywordInfo* kwinfo;
	TOutlineAttrItem *a = slim_nil;

	target.len = target.off = -1;
	from = to = by = values = path = keyTimes = keyPoints = target;

	outline = TSVGDocument_Outline(in_doc);
	secls   = TSVGDocument_SEClass(in_doc);

	ok = SVGImageMaker_WriteAnimationItem(&(in_item->fAnimation), outline, in_box, in_contstr);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_INVAL;
	}

	/* TODO: read underlying value */

	num_inval = 0;
	apix = TSVGBox_AttrPix(in_box);
	if (!apix) {
		goto no_attrs;
	}
	attrs = TSVGDocument_LockAttrs(in_doc, apix);

	/* default */
	in_item->fType = SLIM_FXP_CODE_TRFM_TRANSLATE;

	err = SLIM_E_OK;
	item_pix = attrs->fItemList;
	while (item_pix != slim_pix_nil) {
		a = TPageOutline_LockItem(TSVGDocument_Outline(in_doc), item_pix);
		ok = slim_true;
		s    = in_contstr + a->fValue.off;
		len  = a->fValue.len;
		switch (TOutlineNameID_TKID(&(a->fNameID))) {
#if 0 /* SVG1.1 DTD and spec does not have "targtElement" attribute... */
		case SLIM_TKID_SVGAT_targetElement:
			if (-1 == target.len) {
				target = a->fValue;
			} else {
				num_inval++;
			}
			break;
#endif
		case SLIM_TKID_SVGAT_href:
			if (-1 == target.len) {
				target = a->fValue;
			} else {
				SLIM_SVG_TRACE();
				num_inval++;
			}
			break;
		case SLIM_TKID_SVGAT_attributeName:
			aname = SVGAttributeInfo_CaseFindSS(s, len);
			if (!aname) {
				aname = (TSVGAttributeInfo *)&cSlim_AttrInfo_Unknown;
				break;
			}
			in_item->fAttr = aname->fBase.fID;
			break;
		case SLIM_TKID_SVGAT_from:
			from   = a->fValue;
			break;
		case SLIM_TKID_SVGAT_to:
			to     = a->fValue;
			break;
		case SLIM_TKID_SVGAT_by:
			by     = a->fValue;
			break;
		case SLIM_TKID_SVGAT_values:
			values = a->fValue;
			break;
		case SLIM_TKID_SVGAT_path:
			path   = a->fValue;
			break;
		case SLIM_TKID_SVGAT_keyTimes:
			keyTimes = a->fValue;
			break;
		case SLIM_TKID_SVGAT_keyPoints:
			keyPoints = a->fValue;
			break;
		case SLIM_TKID_SVGAT_type:
			kwinfo = SVGKeywordInfo_CaseFindSS(s, len);
			if (!kwinfo) {
				SLIM_SVG_TRACE();
				num_inval++;
				break;
			}
			err = slim_svg_code_command_type(kwinfo->fBase.fID, &in_item->fType);
			if (SLIM_E_OK != err) {
				SLIM_ASSERT(SLIM_E_INVAL == err);
				SLIM_SVG_TRACE();
				TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
				goto finish;
			}
			break;
		case SLIM_TKID_SVGAT_rotate:
			kwinfo = SVGKeywordInfo_CaseFindSS(s, len);
			if (!kwinfo || (SLIM_TKID_SVGKW_auto != kwinfo->fBase.fID && SLIM_TKID_SVGKW_auto_reverse != kwinfo->fBase.fID)) {
				slim_fxp val;
				err = slim_svg_read_number(s, len, &val, &of);
				if (SLIM_E_OK != err) {
					SLIM_ASSERT(SLIM_E_INVAL == err);
					SLIM_SVG_TRACE();
					TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
					goto finish;
				}
				in_item->fRotateType = SLIM_SVG_VALUE_TYPE_NUMBER;
				in_item->fRotate.uNumber = val;
			} else if (SLIM_TKID_SVGKW_auto == kwinfo->fBase.fID || SLIM_TKID_SVGKW_auto_reverse == kwinfo->fBase.fID) {
				in_item->fRotateType = SLIM_SVG_VALUE_TYPE_SYMBOL;
				in_item->fRotate.uID = kwinfo->fBase.fID;
			} else {
				SLIM_SVG_TRACE();
				TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
				goto finish;
			}
			break;
		default:
			break;
		}
		temp_pix = a->fNextItemPix;
		TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
		item_pix = temp_pix;
	}

 no_attrs:
	if (SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION == in_item->fAnimation.fType) {
		slim_offlen mpath;
		err = TSVGImageMaker_GetMpathTarget(self, in_doc, in_item, in_box_pix, in_box, in_contstr, &mpath);
		if (SLIM_E_OK == err) {
			path = mpath;
		}
	}

	ok = (0 == num_inval);
	if (!ok) {
		SLIM_SVG_TRACE();
		err = SLIM_E_INVAL;
		goto finish;
	}

	in_item->fAnimateBox = in_box_pix;
	in_item->fTarget = SVGImageMaker_FindTarget(in_doc, in_box_pix, &target);
	if (!in_item->fTarget) {
		err = SLIM_E_INVAL;
		SLIM_SVG_TRACE();
		goto finish;
	}

	SLIM_ASSERT(in_item->fTarget);
	target_box = TSVGDocument_LockBox(in_doc, in_item->fTarget);
	elem_id = TSVGBox_ElementID(target_box);
	TSVGDocument_UnlockBox(in_doc, in_item->fTarget);

	in_item->fValueType = slim_svg_value_type(elem_id, in_item->fAttr);
	if (SLIM_SVG_VALUE_TYPE_NONE == in_item->fValueType) {
		SLIM_SVG_TRACE();
		err = SLIM_E_INVAL;
		goto finish;
	}

	/* according to W3C spec, calcMode is ignored and discrete
	 * interpolation is used for non intepolatable values
	 *   http://www.w3.org/TR/smil-animation/#AnimFuncCalcMode
	 */
	if (!TAnimateItem_IsInterpolatable(in_item)) {
		TSMILAnimationItem_SetCalcMode(&in_item->fAnimation, SLIM_SMIL_ANIMATION_CALCMODE_DISCRETE);
	}

	err = SVGImageMaker_GetAnimateType(in_item, &from, &to, &by, &values, &path, &in_item->fValueType, &in_item->fAnimation.fAnimateType);
	if (SLIM_E_OK != err) {
		SLIM_ASSERT(SLIM_E_NOTFOUND == err);
		SLIM_SVG_TRACE();
		goto finish;
	}

	/* 
	 * append offlens to value-list
	 */
	switch (in_item->fAnimation.fType) {
	case SLIM_SMIL_ANIMATION_TYPE_ANIMATETRANSFORM: {
		slim_char* s;
		TFXPCodeClass* ccls;

		ccls = TSVGDocument_CodeClass(in_doc);
		s = TSVGDocument_LockContentString(in_doc, 0);
		TAnimateItem_StartAppendTRFMCode(secls, in_item);
		switch (in_item->fAnimation.fAnimateType) {
		case SLIM_SMIL_ANIMATION_TYPE_VALUES:
			ok = TAnimateItem_AppendTRFMCode(secls, in_item, ccls, s + values.off, values.len);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_FROM_TO:
			in_item->fFuncValues.off = TLinearArray_Length(&(secls->fValues));
			ok = TAnimateItem_AppendTRFMCode(secls, in_item, ccls, s + from.off, from.len);
			ok = ok & TAnimateItem_AppendTRFMCode(secls, in_item, ccls, s + to.off, to.len);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_FROM_BY:
			ok = TAnimateItem_AppendTRFMCode(secls, in_item, ccls, s + from.off, from.len);
			ok = ok & TAnimateItem_AppendTRFMCode(secls, in_item, ccls, s + by.off, by.len);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_BY:
			ok = TAnimateItem_AppendTRFMCode(secls, in_item, ccls, s + by.off, by.len);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_TO:
			ok = TAnimateItem_AppendTRFMCode(secls, in_item, ccls, s + to.off, to.len);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_SVG_PATH:
			/* TOOD: impl */
			ok = slim_false;
			break;
		default:
			ok = slim_false;
			break;
		}
		TAnimateItem_EndAppendTRFMCode(secls, in_item);
		TSVGDocument_UnlockContentString(in_doc);
		break;
	}
		break;
	default:
		switch (in_item->fAnimation.fAnimateType) {
		case SLIM_SMIL_ANIMATION_TYPE_VALUES:
			err = SVGImageMaker_AppendValuesOfflen(secls, in_item, in_contstr, values.off, values.len);
			ok = (SLIM_E_OK == err);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_FROM_TO:
			TAnimateItem_StartAppendFuncValues(secls, in_item);
			ok = TAnimateItem_AppendFuncValOfflen(secls, in_item, from.off, from.len);
			ok = TAnimateItem_AppendFuncValOfflen(secls, in_item, to.off, to.len);
			TAnimateItem_EndAppendFuncValues(secls, in_item);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_FROM_BY:
			TAnimateItem_StartAppendFuncValues(secls, in_item);
			ok = TAnimateItem_AppendFuncValOfflen(secls, in_item, from.off, from.len);
			ok = TAnimateItem_AppendFuncValOfflen(secls, in_item, by.off, by.len);
			TAnimateItem_EndAppendFuncValues(secls, in_item);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_BY:
			TAnimateItem_StartAppendFuncValues(secls, in_item);
			ok = TAnimateItem_AppendFuncValOfflen(secls, in_item, by.off, by.len);
			TAnimateItem_EndAppendFuncValues(secls, in_item);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_TO:
			TAnimateItem_StartAppendFuncValues(secls, in_item);
			ok = TAnimateItem_AppendFuncValOfflen(secls, in_item, to.off, to.len);
			TAnimateItem_EndAppendFuncValues(secls, in_item);
			break;
		case SLIM_SMIL_ANIMATION_TYPE_SVG_PATH:
			TAnimateItem_StartAppendFuncValues(secls, in_item);
			ok = TAnimateItem_AppendFuncValOfflen(secls, in_item, path.off, path.len);
			TAnimateItem_EndAppendFuncValues(secls, in_item);
			break;
		default:
			ok = slim_false;
			break;
		}
		break;
	}

	if (!ok) {
		SLIM_ASSERT(SLIM_E_INVAL == err || SLIM_E_NOMEM == err);
		SLIM_SVG_TRACE();
		goto finish;
	}

	if (SLIM_E_OK == err && 0 < keyTimes.len) {
		err = SVGImageMaker_AppendKeyTimesOfflen(secls, in_item, in_contstr, keyTimes.off, keyTimes.len);
		if (SLIM_E_OK == err) {
			if (!SVGImageMaker_IsValidKeyTimes(secls, in_item)) {
				in_item->fKeyTimes.len = 0; /* to ignore */
			}
		}
	}

	if (SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION == in_item->fAnimation.fType) {
		err = TSVGImageMaker_BuildMotionPath(self, in_doc, in_item, in_contstr);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto finish;
		}
		if (keyPoints.len > 0) {
			err = SVGImageMaker_AppendKeyPointsOfflen(secls, in_item, in_contstr, keyPoints.off, keyPoints.len);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				goto finish;
			}
			if (!SVGImageMaker_IsValidKeyPoints(secls, in_item)) {
				in_item->fKeyPoints.len = 0; /* to ignore */
				SLIM_SVG_TRACE();
			}
		}
	}

	/*
	 * parse values
	 */
	val_len = TAnimateItem_FuncValueLength(in_item);
	if (0 == val_len) {
		err = SLIM_E_INVAL;
		SLIM_SVG_TRACE();
		goto finish;
	}

	if (SLIM_SMIL_ANIMATION_TYPE_ANIMATEMOTION != in_item->fAnimation.fType &&
		SLIM_SMIL_ANIMATION_TYPE_ANIMATETRANSFORM != in_item->fAnimation.fType) {
		vals = TAnimateItem_LockValues(secls, in_item, in_item->fFuncValues.off);
		for (i=0; i<val_len; ++i) {
			err = TSVGDocument_ReadValue(in_doc, in_item->fAttr, elem_id, vals[i].uOfflen.off, vals[i].uOfflen.len, &vals[i], 0);
			if (SLIM_E_OK != err) {
				TAnimateItem_UnlockValues(secls, in_item);
				SLIM_SVG_TRACE();
				goto finish;
			}
		}
		TAnimateItem_UnlockValues(secls, in_item);
	}
	/*
	 *  set sideeffect
	 */
	err = TSVGDocument_BoxNewSEItemAnimate(in_doc, in_item->fTarget, in_item, &spix);
	if (err != SLIM_E_OK) {
		SLIM_SVG_TRACE();
		goto finish;
	}
	SLIM_ASSERT(spix != slim_pix_nil);
	in_item->fSEItem = spix;

 finish:
	if (apix) {
		TSVGDocument_UnlockAttrs(in_doc, apix);
	}
	return err;

}

#define TSVGBox_AnimateSetTiming(self, timing) (TSVGBox_ToAnimate(self)->fTiming = (timing))
#define TSVGBox_AnimateTiming(self) (TSVGBox_ToAnimate(self)->fTiming)

static slim_int
TSVGImageMaker_Animate_Register(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, TSVGBox* in_box)
{
	slim_int  err;
	slim_bool ok;
	TSMILTimingManager* timing;
	TSideEffectClass* secls;
	slim_pix timing_pix, apix;
	TSMILTimingItem* titem;
	TAnimateItem*    aitem;
	slim_char* contstr;
	TPageOutline* outline;

	outline  = TSVGDocument_Outline(in_doc);
	timing   = TSVGDocument_Timing(in_doc);
	secls    = TSVGDocument_SEClass(in_doc);

	apix = SideEffect_NewAnimateItem(secls);
	if (!apix) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	contstr = TSVGDocument_LockContentString(in_doc, 0);
	aitem = SideEffect_LockItem(secls, apix);

	err = TSVGImageMaker_WriteAnimateItem(self, in_doc, aitem, in_box_pix, in_box, contstr);

	SideEffect_UnlockItem(secls, apix);
	TSVGDocument_UnlockContentString(in_doc);

	if (SLIM_E_OK != err) {
		SideEffect_RemoveAnimateItem(secls, apix);
		SLIM_SVG_TRACE();
		switch (err) {
			case SLIM_E_NOMEM:
				return SLIM_E_NOMEM;
			case SLIM_E_INVAL:
				err = TSVGImageMaker_PostContentError(self, in_doc);
				if (SLIM_E_OK != err) {
					SLIM_ASSERT(SLIM_E_NOMEM == err);
					SLIM_SVG_TRACE();
					return SLIM_E_NOMEM;
				}
				return SLIM_E_OK;
			case SLIM_E_NOTFOUND:
				return SLIM_E_OK;
			default:
				SLIM_ASSERT(slim_false);
				return SLIM_E_GENERIC;
		}
	}


	timing_pix = TSMILTimingManager_NewTimingItem(timing);
	if (!timing_pix) {
		SideEffect_RemoveAnimateItem(secls, apix);
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	titem = TSMILTimingManager_LockItem(timing, timing_pix);
	contstr = TSVGDocument_LockContentString(in_doc, 0);
	ok = SVGImageMaker_WriteTimingItem(titem, timing, outline, in_box, contstr);
	if (ok) {
		TSMILTimingItem_SetUserData(titem, (slim_opaque)apix);
	}
	TSVGDocument_UnlockContentString(in_doc);
	TSMILTimingManager_UnlockItem(timing, timing_pix);

	if (!ok) {
		SideEffect_RemoveAnimateItem(secls, apix);
		SLIM_SVG_TRACE();
		err = TSVGImageMaker_PostContentError(self, in_doc);
		if (SLIM_E_OK != err) {
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}
		return SLIM_E_OK;
	}

	TSMILTimingManager_RegisterTimingItem(timing, timing_pix);
	TSVGBox_AnimateSetTiming(in_box, timing_pix);

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_CheckScriptInstance(TSVGImageMaker *self, TSVGDocument *in_doc)
{
	TSVGScript* script;
	if (!self->fRootScript) {
		if (!in_doc->fScript) {
			script = SVGScript_New(in_doc, self->fQueue, TSVGImageMaker_ListenerBag(self),0, 0, self->fAllocator);
			if (!script) {
				SLIM_SVG_TRACE();
				return SLIM_E_NOMEM;
			}
			self->fRootScript = script;
			in_doc->fScript = SVGScript_Handle(script);
		}
	}
	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_Script_Register(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, TSVGBox* in_box)
{
	slim_bool ok;
	slim_pix pix;
	TSVGBox* child;
	slim_int err;

	/* TODO: enable script only on root document */
	err = TSVGImageMaker_CheckScriptInstance(self, in_doc);
	if (err != SLIM_E_OK){
		SLIM_SVG_TRACE();
		return err;
	}
	if (!in_doc->fScript)
		return SLIM_E_OK;

	pix = TSVGDocument_FirstChild(in_doc, in_box_pix);
	if (!pix) {
		return SLIM_E_OK;
	}

	child = TSVGDocument_LockBox(in_doc, pix);
	if (SLIM_OUTLINE_TYPEID_TEXT == TSVGBox_TypeID(child)) {
		TSVGScript* script;
		script = SVGScript_Entity(in_doc->fScript);
		ok = TSVGScript_AddScript(script, TSVGBox_StringOffset(child), TSVGBox_StringLength(child));
	} else {
		ok = slim_true;
	}
	TSVGDocument_UnlockBox(in_doc, pix);

	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}
	
	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_Handler_Register(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_box_pix, TSVGBox *in_box)
{
	slim_bool ok;
	slim_int err;
	slim_pix child, parent;
	TSVGBox *cbox;
	slim_char *ev_s;
	slim_int   ev_off, ev_len;

	/* TODO: enable script only on root document */
	err = TSVGImageMaker_CheckScriptInstance(self, in_doc);
	if (SLIM_E_OK != err){
		SLIM_SVG_TRACE();
		return err;
	}

	if (!in_doc->fScript) {
		return SLIM_E_OK;
	}

	parent = TSVGDocument_ParentItem(in_doc, in_box_pix);
	if (slim_pix_nil == parent) {
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	}

	ok = TSVGDocument_FindAttributeByTKID(in_doc, in_box, SLIM_TKID_SVGAT_event, &ev_off, &ev_len);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	}

	child = TSVGDocument_FirstChild(in_doc, in_box_pix);
	if (slim_pix_nil == child) {
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	}

	err = SLIM_E_OK; /* for safe */
	cbox  = TSVGDocument_LockBox(in_doc, child);
	if (SLIM_OUTLINE_TYPEID_TEXT == TSVGBox_TypeID(cbox)) {
		TSVGScript *script;
		script = SVGScript_Entity(in_doc->fScript);
		ev_s  = TSVGDocument_LockContentString(in_doc, ev_off);
		err = TSVGScript_AddListenerScript(script, parent, ev_s, ev_len, TSVGBox_StringOffset(cbox), TSVGBox_StringLength(cbox));
		TSVGDocument_UnlockContentString(in_doc);
	}
	TSVGDocument_UnlockBox(in_doc, child);

	switch (err) {
	case SLIM_E_OK:
		return SLIM_E_OK;
	case SLIM_E_NOMEM:
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	case SLIM_E_GENERIC:
		SLIM_SVG_TRACE();
		return TSVGImageMaker_PostContentError(self, in_doc);
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

static slim_int
TSVGImageMaker_Listener_Register(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_box_pix, TSVGBox *in_box)
{
	slim_bool ok;
	slim_int err;
	slim_pix observer_ref, handle_ref, handle_child;
	TSVGBox *cbox;
	slim_char *ev_s, *ref_s;
	slim_int   ev_off, ev_len, ref_len;
	TFixedString ref;

	/* TODO: enable script only on root document */
	err = TSVGImageMaker_CheckScriptInstance(self, in_doc);
	if (SLIM_E_OK != err){
		SLIM_SVG_TRACE();
		return err;
	}

	if (!in_doc->fScript) {
		return SLIM_E_OK;
	}

	err = TSVGDocument_GetOriginalObserverFS(in_doc, in_box, &ref);
	if (SLIM_E_OK == err){
		ref_s = TFixedString_Lock(ref);
		ref_len = TFixedString_Length(ref);
		observer_ref = TSVGDocument_FindElementByID(in_doc, ref_s, ref_len);
		TFixedString_Unlock(ref);
		TFixedString_Delete(ref);
	} else if (SLIM_E_NOTFOUND == err) {
		observer_ref = TSVGDocument_ParentItem(in_doc, in_box_pix);
		err = SLIM_E_OK;
	} else {
		SLIM_SVG_TRACE();
		return err;
	}

	if (slim_pix_nil == observer_ref) {
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	}

	ok = TSVGDocument_FindAttributeByTKID(in_doc, in_box, SLIM_TKID_SVGAT_event, &ev_off, &ev_len);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	}

	err = TSVGDocument_GetOriginalHandlerFS(in_doc, in_box, &ref);
	if (err != SLIM_E_OK){
		SLIM_SVG_TRACE();
		return err;
	}
	ref_s = TFixedString_Lock(ref);
	ref_len = TFixedString_Length(ref);
	ok = slim_svg_skip_fragment_prefix(&ref_s, &ref_len);
	if (!ok) {
		SLIM_SVG_TRACE();
		TFixedString_Unlock(ref);
		TFixedString_Delete(ref);
		return SLIM_E_INVAL;
	}

	handle_ref = TSVGDocument_FindElementByID(in_doc, ref_s, ref_len);
	TFixedString_Unlock(ref);
	TFixedString_Delete(ref);
	if (slim_pix_nil == handle_ref) {
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	}
	handle_child = TSVGDocument_FirstChild(in_doc, handle_ref);
	if (slim_pix_nil == handle_child) {
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	}

	err = SLIM_E_OK; /* for safe */
	cbox  = TSVGDocument_LockBox(in_doc, handle_child);
	if (SLIM_OUTLINE_TYPEID_TEXT == TSVGBox_TypeID(cbox)) {
		TSVGScript *script;
		script = SVGScript_Entity(in_doc->fScript);
		ev_s  = TSVGDocument_LockContentString(in_doc, ev_off);
		err = TSVGScript_AddListenerScript(script, observer_ref, ev_s, ev_len, TSVGBox_StringOffset(cbox), TSVGBox_StringLength(cbox));
		TSVGDocument_UnlockContentString(in_doc);
	}
	TSVGDocument_UnlockBox(in_doc, handle_child);

	switch (err) {
	case SLIM_E_OK:
		return SLIM_E_OK;
	case SLIM_E_NOMEM:
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	case SLIM_E_GENERIC:
		SLIM_SVG_TRACE();
		return TSVGImageMaker_PostContentError(self, in_doc);
	default:
		SLIM_ASSERT(slim_false);
		return SLIM_E_GENERIC;
	}
}

static slim_int
TSVGImageMaker_EventAttrs_RegisterOne(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, slim_char* in_event_name, slim_int in_off, slim_int in_len)
{
	TSVGScript* script;
	slim_int err;

	/* TODO: enable script only on root document */
	err = TSVGImageMaker_CheckScriptInstance(self, in_doc);
	if (err != SLIM_E_OK){
		SLIM_SVG_TRACE();
		return err;
	}

	if (!in_doc->fScript) {
		return SLIM_E_OK;
	}

	script = SVGScript_Entity(in_doc->fScript);
	err = TSVGScript_AddListenerScript(script, in_box_pix, in_event_name, slim_strlen(in_event_name), in_off, in_len);

	return err;
}

static slim_bool
SVGDocument_IsEventAttrID(slim_int in_attr_id, slim_char** out_name)
{
	switch (in_attr_id) {
	case SLIM_TKID_SVGAT_onactivate:
		*out_name = SLIM_T("DOMActivate");
		return slim_true;
	case SLIM_TKID_SVGAT_onfocusin:
		*out_name = SLIM_T("DOMFocusIn");
		return slim_true;
	case SLIM_TKID_SVGAT_onfocusout:
		*out_name = SLIM_T("DOMFocusOut");
		return slim_true;
	case SLIM_TKID_SVGAT_onkeydown:
		*out_name = SLIM_T("keydown");
		return slim_true;
	case SLIM_TKID_SVGAT_onkeyup:
		*out_name = SLIM_T("keyup");
		return slim_true;
	case SLIM_TKID_SVGAT_onbegin:
		*out_name = SLIM_T("beginEvent");
		return slim_true;
	case SLIM_TKID_SVGAT_onend:
		*out_name = SLIM_T("endEvent");
		return slim_true;
	case SLIM_TKID_SVGAT_onrepeat:
		*out_name = SLIM_T("repeatEvent");
		return slim_true;
	case SLIM_TKID_SVGAT_onresize:
		*out_name = SLIM_T("SVGResize");
		return slim_true;
	case SLIM_TKID_SVGAT_onscroll:
		*out_name = SLIM_T("SVGScroll");
		return slim_true;
	case SLIM_TKID_SVGAT_onzoom:
		*out_name = SLIM_T("SVGZoom");
		return slim_true;
	case SLIM_TKID_SVGAT_onload:
		*out_name = SLIM_T("SVGLoad");
		return slim_true;
	case SLIM_TKID_SVGAT_onabort:
		*out_name = SLIM_T("SVGAbort");
		return slim_true;
	case SLIM_TKID_SVGAT_onunload:
		*out_name = SLIM_T("SVGUnload");
		return slim_true;
	case SLIM_TKID_SVGAT_onerror:
		*out_name = SLIM_T("SVGError");
		return slim_true;
	case SLIM_TKID_SVGAT_onclick:
		*out_name = SLIM_T("click");
		return slim_true;
	case SLIM_TKID_SVGAT_onmousedown:
		*out_name = SLIM_T("mousedown");
		return slim_true;
	case SLIM_TKID_SVGAT_onmousemove:
		*out_name = SLIM_T("mousemove");
		return slim_true;
	case SLIM_TKID_SVGAT_onmouseout:
		*out_name = SLIM_T("mouseout");
		return slim_true;
	case SLIM_TKID_SVGAT_onmouseover:
		*out_name = SLIM_T("mouseover");
		return slim_true;
	case SLIM_TKID_SVGAT_onmouseup:
		*out_name = SLIM_T("mouseup");
		return slim_true;
	default:
		*out_name = slim_nil;
		return slim_false;
	}
}

static slim_int
TSVGImageMaker_EventAttrs_Register(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, TSVGBox* in_box)
{
	slim_int err;
	TOutlineAttributes* attrs;
	slim_offlen offlen;
	slim_char* event_name;
	slim_pix item_pix, temp_pix;
	TOutlineAttrItem *item = slim_nil;

	/* return if there is no attribute */ 
	if (!TSVGBox_AttrPix(in_box)) {
		return SLIM_E_OK;
	}

	err   = SLIM_E_OK;
	attrs = TSVGDocument_LockAttrs(in_doc, TSVGBox_AttrPix(in_box));
	item_pix = attrs->fItemList;
	TSVGDocument_UnlockAttrs(in_doc, TSVGBox_AttrPix(in_box));
	while (item_pix != slim_pix_nil) {
		item = TPageOutline_LockItem(TSVGDocument_Outline(in_doc), item_pix);
		offlen = item->fValue;
		if (SVGDocument_IsEventAttrID(TOutlineNameID_TKID(&(item->fNameID)), &event_name)) {
			err = TSVGImageMaker_EventAttrs_RegisterOne(self, in_doc, in_box_pix, event_name, offlen.off, offlen.len);
			if (SLIM_E_OK != err) {
				SLIM_SVG_TRACE();
				switch (err) {
				case SLIM_E_NOMEM:
					break;
				case SLIM_E_GENERIC:
					err = TSVGImageMaker_PostContentError(self, in_doc);
					break;
				default:
					SLIM_ASSERT(slim_false);
					break;
				}
				TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
				break;
			}
		}
		temp_pix = item->fNextItemPix;
		TPageOutline_UnlockItem(TSVGDocument_Outline(in_doc), item_pix);
		item_pix = temp_pix;
	}

	return err;
}


static slim_int
TSVGImageMaker_StartScript(TSVGImageMaker *self, TSVGDocument *in_doc)
{
	slim_int err;
	slim_pix  root_svg;
	TSVGScript* script;

	root_svg = TSVGDocument_RootElement(in_doc);
	if (!root_svg) {
		return SLIM_E_OK;
	}

	err = TSVGImageMaker_CheckScriptInstance(self, in_doc);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		goto finish;
	}

	if (in_doc->fScript) {
		TSVGUIEvent nilevt;

		script = SVGScript_Entity(in_doc->fScript);
		TSVGScript_Begin(script);
		TSVGUIEvent_SetNil(&nilevt);
		err = TSVGScript_PostDOMEvent(SVGScript_Entity(in_doc->fScript), root_svg, SLIM_SVG_DOMEVENT_SVGLOAD, &nilevt);
		if (SLIM_E_NOTFOUND == err) {
			err = SLIM_E_OK;
			goto finish;
		}

		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			goto finish;
		}
	}

finish:
	return err;
}


enum {
	SLIM_SVG_EVENT_FOCUSIN,
	SLIM_SVG_EVENT_FOCUSOUT,
	SLIM_SVG_EVENT_KEYDOWN,
	SLIM_SVG_EVENT_KEYUP,
	SLIM_SVG_EVENT_types
};

static void
TSVGImageaker_ScriptNotifyEvent(TSVGImageMaker *self, slim_int in_dom_type, slim_pix in_dpix, TSVGUIEvent *in_evt)
{
	slim_int err;
	TSVGListenerItem *listener;
	TSVGListenerBag *bag;
	slim_pix fpix, fipix;

	if (self->fRootScript) {
		bag = TSVGImageMaker_ListenerBag(self);
		fpix = TSVGDisplay_ItemListener(&self->fDisplay, in_dpix);
		fipix = TSVGListenerBag_FirstItem(bag, fpix);
		while(fipix){
			listener = TSVGListenerBag_LockItem(bag, fipix);
			err = SLIM_E_OK;
			if (listener->fType == SLIM_SVG_LISTENER_TYPE_DOM)
				err = TSVGScript_PostDOMEvent(self->fRootScript , listener->fOwner.fBox, in_dom_type, in_evt);
			TSVGListenerBag_UnlockItem(bag, fipix);
			if (SLIM_E_OK != err) {
				if (SLIM_E_NOMEM == err) {
					SLIM_SVG_TRACE();
					return;
				}
			}
			fipix = TSVGListenerBag_NextItem(bag, fipix);
		}
	}
}

slim_int
TSVGImageMaker_Register(TSVGImageMaker* self, TStayCookie* in_stay, TDocTravItem* inout_trav)
{
	TSVGDocument* doc;
	TPageOutline* outline;
	slim_int err;

	err    = SLIM_E_OK;
	doc     = inout_trav->fDocument;
	outline = TSVGDocument_Outline(doc);

	for (;;) {
		slim_pix pix, aitem_pix;
		slim_int dir;
		TSVGBox* box;
		slim_int bid, nameid;
		
		err  = SLIM_E_OK;
		TPageOutlineTraverse_Next(&(inout_trav->fTrav), outline, &pix, &dir);
		box = TSVGDocument_LockBox(doc, pix);
		bid = TSVGBox_TypeID(box);
		if (SLIM_DOWN == dir) {
			/* Register animation */
			switch (bid) {
			case SLIM_OUTLINE_TYPEID_ROOT:
			case SLIM_OUTLINE_TYPEID_TEXT:
				break;
			case SLIM_OUTLINE_TYPEID_ELEMENT:
				if (!TSVGBox_Condition(box))
					break;

				nameid = TSVGBox_ElementID(box);
				/* TODO: skip foreign namespace */
				switch (nameid) {
				case SLIM_TKID_SVGEL_animate:
				case SLIM_TKID_SVGEL_animateColor:
				case SLIM_TKID_SVGEL_animateTransform:
				case SLIM_TKID_SVGEL_animateMotion:
				case SLIM_TKID_SVGEL_set:
					err = TSVGImageMaker_Animate_Register(self, doc, pix, box);
					if (SLIM_E_OK == err) {
						inout_trav->fNumAnimate++;
					}
					break;
				case SLIM_TKID_SVGEL_script:
					err = TSVGImageMaker_Script_Register(self, doc, pix, box);
					break;
				case SLIM_TKID_SVGEL_handler:
					err = TSVGImageMaker_Handler_Register(self, doc, pix, box);
					break;
				case SLIM_TKID_SVGEL_listener:
					err = TSVGImageMaker_Listener_Register(self, doc, pix, box);
					break;
				default:
					err = SLIM_E_OK;
					break;
				}

				if (SLIM_E_OK != err) {
					SLIM_SVG_TRACE();
					break;
				}

				err = TSVGImageMaker_EventAttrs_Register(self, doc, pix, box);
				SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));

				break;
			default:
				SLIM_ASSERT(slim_false);
				err = SLIM_E_GENERIC;
				break;
			}
		}

		TSVGDocument_UnlockBox(doc, pix);

		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}

		if (TDocTravItem_WholeVisited(inout_trav)) {

			/* 
			 * start animation
			 * TODO: consider fNumAnimate 
			 */
			TDocAnimList_Wakeup(&(self->fDocAnimList), TSVGImageMaker_GetCurrentTick(self));
			aitem_pix = TDocAnimList_Add(&(self->fDocAnimList), doc, TSVGImageMaker_GetCurrentTick(self));
			if (!aitem_pix) {
				SLIM_SVG_TRACE();
				err = SLIM_E_NOMEM;
				goto finish;
			}

			goto finish;
		}

		if (TSVGDocument_EndOfReadable(doc, pix, dir)) {
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			goto finish;
		}

		if (!TStayCookie_IsStayable(in_stay)) {
			err = SLIM_E_WOULDBLOCK;
			goto finish;
		}

	}

 finish:
	return err;
}

slim_int
TSVGImageMaker_ProcessTravList(TSVGImageMaker* self, TStayCookie* in_stay)
{
	slim_pix sentinel = slim_pix_nil;
	slim_int err;
	/*
	 * round robin style: unfinished item are moved last
	 */

	SLIM_ASSERT(!TSVGImageMaker_IsInLockedState(self));

	do {
		slim_pix pix;
		TDocTravItem* item;
		slim_int type;
		TSVGDocument *doc;
		slim_pix root;
		
		pix = TDocTravList_FirstChild(&(self->fDocTravList));
		if (!pix) {
			return  SLIM_E_OK;
		}
		if (pix == sentinel) {
			return SLIM_E_IOSLEEP;
		}


		item = TDocTravList_LockItem(&(self->fDocTravList), pix);
		type = item->fType;
		doc  = item->fDocument;
		root = item->fRoot;

		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_LIST_START, item, (void*)slim_nil);

		switch (type) {
		case SLIM_DOCTRAVITEM_TYPE_TRANSLATE:
			err = TSVGImageMaker_Translate(self, in_stay, item);
			SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
			break;
		case SLIM_DOCTRAVITEM_TYPE_REGISTER:
			err = TSVGImageMaker_Register(self, in_stay, item);
			SLIM_SVG_TRACE_IF(!SLIM_SVG_IS_E_SAFE(err));
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			break;
		}

		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_LIST_END, item, (void*)err);
		TDocTravList_UnlockItem(&(self->fDocTravList), pix);


		switch (err) {
		case SLIM_SVG_E_YIELD:
			/* note that item is NOT removed */
			err = SLIM_E_WOULDBLOCK;
			break;
		case SLIM_E_OK:
			err = SLIM_E_WOULDBLOCK;
			TDocTravList_Remove(&(self->fDocTravList), pix);

			if (SLIM_DOCTRAVITEM_TYPE_TRANSLATE == type) {

				if (TSVGDocument_Root(doc) == root) {
					TSVGPlayInfo_NotifyEndLoad(&(self->fPlayInfo));
				}

				if(!TSVGDocument_IsStarted(doc) &&
				   slim_pix_nil == TDocTravList_SameDocItem(&self->fDocTravList, doc, SLIM_DOCTRAVITEM_TYPE_TRANSLATE)) {
					pix = TDocTravList_NewRegisterItem(&self->fDocTravList, doc, root);
					if (!pix) {
						SLIM_SVG_TRACE();
						err = SLIM_E_NOMEM;
						break;
					}

					TDocTravList_ChainItemFirst(&(self->fDocTravList), pix);
				}
			}
			break;
		case SLIM_E_WOULDBLOCK:
			break;
		case SLIM_E_IOSLEEP:
			err = SLIM_E_WOULDBLOCK;
			if (slim_pix_nil == sentinel)
				sentinel = pix;
			TDocTravList_Defer(&(self->fDocTravList), pix);
			break;
		default:
			SLIM_SVG_TRACE();
			break;
		}

	} while (SLIM_E_WOULDBLOCK == err && TStayCookie_IsStayable(in_stay));

	return err;
}

static slim_int
TSVGImageMaker_RequestStyleSheet(TSVGImageMaker *self, TSVGDocument *in_doc, TFixedString in_url, slim_pix in_entry_pix)
{
	slim_bool ok;
	TRequestURLContext ctx;

	/* create context */
	ctx = RequestURLContext_New(SVGDocument_Handle(in_doc), slim_pix_nil, SLIM_SVG_REQUEST_TYPE_STYLESHEET); 
	if (!ctx) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}
	TRequestURLContext_SetStyleSheetEntry(ctx, in_entry_pix);
	TRequestURLContext_CreateHref(ctx, in_url);
	ok = TSVGMessageQueue_Post_RequestURL(self->fQueue, in_url, RequestURLContext_Handle(ctx));
	TRequestURLContext_Release(ctx);
	if (!ok) {
		SLIM_SVG_TRACE();
		return SLIM_E_NOMEM;
	}

	TSVGPlayInfo_NotifyPostRequest(&(self->fPlayInfo));
	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_PrepareStyleEntryList(TSVGImageMaker* self, TStayCookie* in_stay)
{
	slim_pix trav_pix, entry_pix;
	TDocTravItem *trav_item;
	TSVGDocument *doc;
	TSVGStyleEntryList *entry_list;
	TSVGStyleSheetEntry *entry_item;
	slim_int err, i;

	trav_pix = TDocTravList_FirstChild(&(self->fDocTravList));
	if (!trav_pix) {
		return SLIM_E_OK;
	}

	trav_item = TDocTravList_LockItem(&(self->fDocTravList), trav_pix);
	doc = trav_item->fDocument;
	entry_list = &(doc->fStyleEntryList);

	if (TSVGStyleEntryList_Items(entry_list) <= 1) {
		goto finish;
	}

	entry_pix = TSVGStyleEntryList_FirstItem(entry_list);
	if (!entry_pix) {
		goto finish;
	}

	err = SLIM_E_OK;
	for (i = 0; i < TSVGStyleEntryList_Items(entry_list) - 1; i++) {
		if (slim_pix_nil == entry_pix) {
			SLIM_ASSERT(slim_false);
			TDocTravList_UnlockItem(&(self->fDocTravList), trav_pix);
			return SLIM_E_GENERIC;
		}
		entry_item = TSVGStyleEntryList_LockItem(entry_list, entry_pix);
		if (entry_item->fType == SLIM_SVG_STYLE_TYPE_EXTERNAL) {
			err = TSVGImageMaker_RequestStyleSheet(self, doc, entry_item->fEntity.uExternal.fURL, entry_pix);
			entry_item->fState = SLIM_SVG_STYLE_STATE_REQUESTED;
		}
		TSVGStyleEntryList_UnlockItem(entry_list, entry_pix);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			TDocTravList_UnlockItem(&(self->fDocTravList), trav_pix);
			return err;
		}
		entry_pix = TSVGStyleEntryList_NextItem(entry_list, entry_pix);
	}

finish:
	TDocTravList_UnlockItem(&(self->fDocTravList), trav_pix);
	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_SVG_USE_CSS
static slim_int
TSVGImageMaker_ProcessStyleEntryList(TSVGImageMaker* self, TStayCookie* in_stay)
{
	slim_pix trav_pix, entry_pix;
	TDocTravItem *trav_item;
	TSVGDocument *doc;
	slim_int err, state, i;
	TSVGStyleEntryList *entry_list;

	err = SLIM_E_OK;

	trav_pix = TDocTravList_FirstChild(&(self->fDocTravList));
	if (!trav_pix) {
		return SLIM_E_OK;
	}
	trav_item = TDocTravList_LockItem(&(self->fDocTravList), trav_pix);
	doc = trav_item->fDocument;
	
	entry_list = &(doc->fStyleEntryList);

	if (TSVGStyleEntryList_Items(entry_list) <= 1) {
		goto finish;
	}

	entry_pix = TSVGStyleEntryList_FirstItem(entry_list);
	if (!entry_pix) {
		goto finish;
	}

	
	for (i = 0; i < TSVGStyleEntryList_Items(entry_list) - 1; i++) {
		if (!TStayCookie_IsStayable(in_stay)) {
			err = SLIM_E_WOULDBLOCK;
			goto finish;
		}
		state = TSVGDocument_StyleSheetEntryState(doc, entry_pix);
		switch (state) {
		case SLIM_SVG_STYLE_STATE_CREATED:
		case SLIM_SVG_STYLE_STATE_REQUESTED:
			err = SLIM_E_IOSLEEP;
			goto finish;
		case SLIM_SVG_STYLE_STATE_READY:
			TSVGDocument_LockStyleSheetSource(doc, entry_pix, &(doc->fCSSParser.fStyleSheet), &(doc->fCSSParser.fStyleSheetLength));
			doc->fCSSParser.fStyleSheetCharset = TSVGDocument_StyleSheetSourceCharset(doc, entry_pix);
			err = TSVGCSSParser_Parse(&(doc->fCSSParser));
			TSVGDocument_UnlockStyleSheetSource(doc, entry_pix);
			if (!SLIM_SVG_IS_E_SAFE(err)) {
				SLIM_SVG_TRACE();
				goto finish;
			}
			TSVGDocument_SetStyleSheetEntryState(doc, entry_pix, SLIM_SVG_STYLE_STATE_DONE);
			entry_pix = TSVGStyleEntryList_NextItem(entry_list, entry_pix);
			break;
		case SLIM_SVG_STYLE_STATE_DONE:
			entry_pix = TSVGStyleEntryList_NextItem(entry_list, entry_pix);
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_GENERIC;
			break;
		}
	}
	err = SLIM_E_OK;

finish:
	TDocTravList_UnlockItem(&(self->fDocTravList), trav_pix);
	return err;
}
#endif /* SLIM_CONFIG_SVG_USE_CSS */

static slim_int
TSVGImageMaker_DocumentStart(TSVGImageMaker *self, TSVGDocument *in_doc)
{
	TSVGDocument_SetStart(in_doc, self->fPlayInfo.fCurrentTick);
	return TSVGImageMaker_StartScript(self, in_doc);
}

static slim_int
TSVGImageMaker_ProcessAnimItem(TSVGImageMaker* self, TStayCookie* in_stay, slim_pix in_item, slim_bool* out_expired)
{
	slim_int  curr;
	slim_int  err;
	slim_int  nexp, sleep;
	TDocAnimItem* item;
	TSVGDocument* doc;

	*out_expired = slim_false;

	err  = SLIM_E_OK;
	curr = TSVGImageMaker_GetCurrentTick(self);
	item = TDocAnimList_LockItem(&(self->fDocAnimList), in_item);
	doc  = item->fDocument;

	if (TSVGDocument_HasError(doc)) {
		TDocAnimItem_Deactivate(item);
		goto finish_item;
	}

	if ((!TDocAnimItem_ShouldExpire(item, curr))) {
		goto finish_item;
	}

	if (!TSVGDocument_IsStarted(doc)) {
		if(TSVGPlayInfo_CanStart(&(self->fPlayInfo))) {
			err = TSVGImageMaker_DocumentStart(self, doc);
			if (err != SLIM_E_OK) {
				TDocAnimItem_Deactivate(item);
				SLIM_SVG_TRACE();
				goto finish_item;
			}
		} else {
			TDocAnimItem_Deactivate(item);
			goto finish_item;
		}
	}

	TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_LIST, item, (void*)err);

	*out_expired = slim_true;
	err = TSVGImageMaker_Animate(self, in_stay, doc, &sleep);
	if (SLIM_E_OK == err) {
		TDocAnimItem_SetVisited(item);

		if (SLIM_INT_MAX == sleep) {
			TDocAnimItem_Deactivate(item);
		} else {
			nexp = sleep + TSVGImageMaker_GetCurrentTick(self);
			if (!TDocAnimItem_IsActive(item) ||
				nexp != TDocAnimItem_NextExpire(item)) {
				TDocAnimItem_Activate(item, nexp);
			}
		}
	} else {
		TDocAnimItem_Deactivate(item);
	}

 finish_item:
	TDocAnimList_UnlockItem(&(self->fDocAnimList), in_item);
	SLIM_SVG_TRACE_IF(SLIM_E_OK != err);

	return err;
}

slim_int
TSVGImageMaker_ProcessAnimList(TSVGImageMaker* self, TStayCookie* in_stay)
{
	SLIM_ASSERT(!TSVGImageMaker_IsInLockedState(self));

	do {
		slim_pix  pix;
		slim_int  err;
		slim_bool expired;

		pix = TDocAnimList_FirstItem(&(self->fDocAnimList));
		if (!pix) {
			return SLIM_E_OK;
		}
		
		err = TSVGImageMaker_ProcessAnimItem(self, in_stay, pix, &expired);
		TDocAnimList_Unchain(&(self->fDocAnimList), pix);
		TDocAnimList_Insert(&(self->fDocAnimList), pix, slim_pix_nil);

		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}

		if (!expired) {
			return SLIM_E_OK;
		}

	} while (TStayCookie_IsStayable(in_stay));

	return SLIM_E_WOULDBLOCK;
}

static slim_int
TSVGImageMaker_UpdateScriptTargetList(TSVGImageMaker* self, TSVGDocument* in_doc, TLinearArray* in_list, slim_bool *out_done)
{
	slim_int  err;
	slim_pix* list;
	slim_pix root;
	slim_int  len, i, apply;

	err = SLIM_E_OK;
	apply = 0;
	/*
	 * update modified boxes
	 */
	len  = TLinearArray_Length(in_list);
	list = TLinearArray_LockBuffer(in_list);
	root = TSVGDocument_Root(in_doc);
	for (i=0; i<len; ++i) {
		if (!TSVGDocument_IsAncestor(in_doc, list[i], root)) {
			continue;
		}
		err = TSVGImageMaker_ApplySideEffect(self, in_doc, list[i]);
		if (SLIM_E_OK != err) {
			/* TODO: handle error */
		}
		apply++;
	}
	TLinearArray_UnlockBuffer(in_list);

	*out_done = (len == apply);
	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_ScriptApplySideEffect(TSVGImageMaker* self, TSVGScript *in_script)
{
	TSideEffectUpdate *update;
	slim_bool apply;

	slim_int err = SLIM_E_OK;
	if (TSVGScript_IssuedSideEffect(in_script)){
		update = TSVGScript_SideEffectUpdate(in_script);
		err = TSVGImageMaker_UpdateScriptTargetList(self, TSVGScript_Document(in_script), &update->fBoxList, &apply);

		if (apply) {
			TSideEffectUpdate_MakeEmpty(update);
		}
	}
	return err;
}

static slim_pix
TSVGImageMaker_BoxFirstDItem(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix)
{
	slim_pix ditem, dbound;
	TSVGBox* box;

	dbound = slim_pix_nil;
	box = TSVGDocument_LockBox(in_doc, in_bpix);
	ditem = TSVGBox_EditorElement(box);
	if(slim_pix_nil != ditem)
		dbound = TSVGDisplay_BindFirstItem(&self->fDisplay, ditem);
	TSVGDocument_UnlockBox(in_doc, in_bpix);
	return dbound;
}


SLIM_PROTECTED slim_int
TSVGImageMaker_BoxGetBBox(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix, TSVGBBoxRect *out_bbox)
{
	slim_int err;

	err = TSVGDisplay_ValidatePartial(&self->fDisplay, TSVGImageMaker_BoxFirstDItem(self, in_doc, in_bpix), self->fWindowWidth, self->fWindowHeight);
	if (err != SLIM_E_OK) {
		SLIM_SVG_TRACE();
		TSVGBBoxRect_SetNull(out_bbox);
		return err;
	}

	TSVGDisplay_ItemBBox(&self->fDisplay, TSVGImageMaker_BoxFirstDItem(self, in_doc, in_bpix), out_bbox);

	return SLIM_E_OK;
}

SLIM_PROTECTED slim_int
TSVGImageMaker_BoxGetScreenBBox(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix, TFXPRect *out_rect)
{
	slim_int err;
	TRect r;

	err = TSVGDisplay_ValidatePartial(&self->fDisplay, TSVGImageMaker_BoxFirstDItem(self, in_doc, in_bpix), self->fWindowWidth, self->fWindowHeight);
	if (err != SLIM_E_OK) {
		SLIM_SVG_TRACE();
		TFXPRect_SetXYWHInt(out_rect, 0, 0, 0, 0);
		return err;
	}
	TSVGImageMaker_FocusBound(self, TSVGImageMaker_BoxFirstDItem(self, in_doc, in_bpix), &r);
	TFXPRect_SetXYWHInt(out_rect, r.fX, r.fY, r.fWidth, r.fHeight);
	return SLIM_E_OK;
}

slim_int
TSVGImageMaker_BoxGetScreenCTM(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix, TFXPTransform* out_trfm)
{
	slim_int err;
	slim_pix ditem_pix;
	TFXPTransform offset, tm;
	slim_int x, y;

	ditem_pix = TSVGImageMaker_BoxFirstDItem(self, in_doc, in_bpix);

	err = TSVGDisplay_ValidatePartial(&self->fDisplay, ditem_pix, self->fWindowWidth, self->fWindowHeight);
	if (err != SLIM_E_OK) {
		SLIM_SVG_TRACE();
		return err;
	}

	TSVGDisplay_ItemViewTransform(&self->fDisplay, ditem_pix, &tm);

	TUserTransform_Offset(&(self->fUserTransform), &x, &y);
	TFXPTransform_SetTranslateInt(&offset, -x, -y);

	TFXPTransform_SetAccumulate(out_trfm, &offset, &tm);

	return SLIM_E_OK;
}

slim_pix
TSVGImageMaker_RenderedElement(TSVGImageMaker *self, slim_int in_x, slim_int in_y)
{
	slim_pix svg_elem, dpix, child, bpix, lpix;
	TRect rect;
	slim_int dir;
	TDisplayTreeTraverse trav;
	TSVGListenerBag *bag;
	TSVGListenerItem *listener;
	slim_bool ok;

	dpix = TSVGDisplay_RootItem(&(self->fDisplay));
	if (slim_pix_nil == dpix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	svg_elem = TSVGDisplay_FirstViewportItem(&(self->fDisplay), dpix);
	if (slim_pix_nil == svg_elem) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	child = TSVGDisplay_LastChildItem(&(self->fDisplay), svg_elem);
	if (slim_pix_nil == child) {
		return slim_pix_nil;
	}
 
	while (slim_pix_nil != child) {
		dpix = child;
		child = TSVGDisplay_LastChildItem(&(self->fDisplay), child);
	}

	bag = TSVGImageMaker_ListenerBag(self);
	TDisplayTreeTraverse_Initialize(&trav, dpix, SLIM_UP);
	while (!TDisplayTreeTraverse_Visited(&trav, svg_elem, SLIM_UP)) {
		TDisplayTreeTraverse_Prev(&trav, &(self->fDisplay.fTree), &dpix, &dir);

		if (SLIM_DOWN == dir) {
			continue;
		}

		lpix = TSVGDisplay_ItemListener(&(self->fDisplay), dpix);
		if (slim_pix_nil == lpix) {
			continue;
		}

		lpix = TSVGListenerBag_FindPointerItem(bag, lpix);
		if (slim_pix_nil == lpix) {
			continue;
		}

		ok = TSVGDisplay_HasAncestorTranslateItem(&(self->fDisplay), dpix);
		if (ok) {
			continue;
		}

		ok = TSVGDisplay_HasAncestorImageItem(&(self->fDisplay), dpix);
		if (ok) {
			continue;
		}

		listener = TSVGListenerBag_LocateItem(bag, lpix);
		bpix = listener->fOwner.fBox;
		TSVGListenerBag_UnlocateItem(bag, lpix);
		SLIM_ASSERT(SLIM_OUTLINE_TYPEID_ELEMENT == TSVGDocument_BoxTypeID((TSVGDocument *)listener->fOwner.fDocument, bpix));
		SLIM_ASSERT(TSVGDocument_IsGraphicsElement((TSVGDocument *)listener->fOwner.fDocument, bpix));
		SLIM_ASSERT(TSVGDocument_IsDisplayVisible((TSVGDocument *)listener->fOwner.fDocument, bpix));

		TSVGImageMaker_FocusBound(self, dpix, &rect);
		ok = TRect_IsPointIn(&rect, in_x, in_y);
		if(ok) {
			return bpix;
		}
	}

	return slim_pix_nil;
}

slim_int
TSVGImageMaker_GetCurrentDocTime(TSVGImageMaker* self, TSVGDocument* in_doc)
{
	return TSVGImageMaker_GetCurrentTick(self) - TSVGDocument_Start(in_doc) + TSVGDocument_DiffTime(in_doc);
}

static void
TSVGImageMaker_UpdateListener(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix)
{
	slim_pix bind, item;
	TSVGBox *box;

	box = TSVGDocument_LockBox(in_doc, in_bpix);
	bind = TSVGBox_EditorElement(box);
	item = TSVGDisplay_BindFirstItem(&self->fDisplay, bind);
	while (item) {
		TSVGDisplay_ItemSetListener(&self->fDisplay, item, TSVGBox_Listener(box));
		item = TSVGDisplay_BindNextItem(&self->fDisplay, bind, item);
	}
	TSVGDocument_UnlockBox(in_doc, in_bpix);
}

static void
TSVGImageMaker_DetachTimingManager(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix, TSVGBox *in_box)
{
	TSMILTimingItem* titem;
	TSMILTimingManager* timing;
	slim_pix animpix;

	timing   = TSVGDocument_Timing(in_doc);
	titem = TSMILTimingManager_LockItem(timing, TSVGBox_AnimateTiming(in_box));
	animpix = (slim_pix)TSMILTimingItem_UserData(titem);
	SLIM_ASSERT(animpix);
	SideEffect_RemoveAnimateItem(TSVGDocument_SEClass(in_doc) , animpix);
	TSMILTimingItem_SetUserData(titem, (slim_opaque)slim_nil);
	TSMILTimingManager_UnlockItem(timing, TSVGBox_AnimateTiming(in_box));
}

struct TSVGImageMakerBeforeUnchainArg {
	TSVGImageMaker *fMaker;
	TSVGDocument *fDoc;
};

static slim_int
SVGImageMaker_Foreach_BeforeUnchain(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *ol_item = (TOutlineItem *)in_item;
	TSVGBox *box = (TSVGBox*)in_item;
	TSVGImageMaker *maker = ((struct TSVGImageMakerBeforeUnchainArg*)in_arg)->fMaker;
	TSVGDocument *doc = ((struct TSVGImageMakerBeforeUnchainArg*)in_arg)->fDoc;
	TRect dirty;

	if (ol_item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT)
		return SLIM_TREE_FOREACH_CONTINUE;

	if (slim_pix_nil != TSVGBox_EditorElement(box)) {
		TSVGDisplay_BindRemoveItems(&maker->fDisplay, TSVGBox_EditorElement(box), &dirty);
		TSVGImageMaker_AddInvalArea(maker, &dirty);
		TSVGDisplay_BindRemove(&maker->fDisplay, TSVGBox_EditorElement(box));
		TSVGBox_SetEditorElement(box, slim_pix_nil);
	}

	if (TSVGBox_BoxType(box) == SLIM_SVG_BOX_TYPE_ANIMATE) {
		TSVGImageMaker_DetachTimingManager(maker, doc, in_pix, box);
	}

	return SLIM_TREE_FOREACH_CONTINUE;

}

static void
TSVGImageMaker_BoxBeforeUnchain(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix)
{
	struct TSVGImageMakerBeforeUnchainArg arg;
	arg.fMaker = self;
	arg.fDoc = in_doc;
	TPageOutline_Foreach1(TSVGDocument_Outline(in_doc), in_bpix, SVGImageMaker_Foreach_BeforeUnchain, (slim_opaque)&arg, slim_nil);
}

static slim_int
SVGImageMaker_Foreach_RemoveChain(slim_pix in_pix, slim_int in_dir, void *in_item, slim_opaque in_arg)
{
	TOutlineItem *ol_item = (TOutlineItem *)in_item;
	TSVGBox *box = (TSVGBox*)in_item;
	TSVGImageMaker *maker = (TSVGImageMaker*)in_arg;
	TRect dirty;

	if (ol_item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_ELEMENT)
		return SLIM_TREE_FOREACH_CONTINUE;

	if (slim_pix_nil != TSVGBox_EditorElement(box)) {
		TSVGDisplay_BindRemoveItems(&maker->fDisplay, TSVGBox_EditorElement(box), &dirty);
		TSVGImageMaker_AddInvalArea(maker, &dirty);
		TSVGDisplay_BindRemove(&maker->fDisplay, TSVGBox_EditorElement(box));
		TSVGBox_SetEditorElement(box, slim_pix_nil);
	}

	return SLIM_TREE_FOREACH_CONTINUE;

}


static void
TSVGImageMaker_BoxRemoveBinds(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix)
{
	TPageOutline_Foreach1(TSVGDocument_Outline(in_doc), in_bpix, SVGImageMaker_Foreach_RemoveChain, (slim_opaque)self, slim_nil);
}



static void
TSVGImageMaker_BoxUnchain(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix)
{
	TSVGImageMaker_BoxBeforeUnchain(self, in_doc, in_bpix);
	TSVGDocument_UnchainItem(in_doc, in_bpix);
}

static slim_int
TSVGImageMaker_BoxNewTranslateAll(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bchild, slim_pix in_droot)
{
	slim_pix pix, ditem;

	ditem = TSVGDisplay_BindFirstItem(&self->fDisplay, in_droot);
	while (ditem) {
		pix = TDocTravList_NewTranslateItem(&(self->fDocTravList), in_doc, in_bchild, ditem);
		if (slim_pix_nil == pix) {
			SLIM_SVG_TRACE();
			return SLIM_E_NOMEM;
		}

		TDocTravList_ChainItemFirst(&(self->fDocTravList), pix);
		ditem = TSVGDisplay_BindNextItem(&self->fDisplay, in_droot, ditem);
	}

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_BoxAppend(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix, slim_pix in_child)
{
	slim_int err;

	SLIM_ASSERT(TSVGDocument_BoxIsRemovable(in_doc, in_child));
	TSVGDocument_ChainChildLast(in_doc, in_bpix, in_child);

	if (SLIM_SVG_INVISIBLE_NONE != TSVGDocument_BoxInvisibleType(in_doc, in_bpix)) {
		return SLIM_E_OK;
	}

	err = TSVGImageMaker_BoxNewTranslateAll(self, in_doc, in_child, TSVGDocument_BoxEditorElement(in_doc, in_bpix));
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		SLIM_ASSERT(SLIM_E_NOMEM == err);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_BoxInsertBefore(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix, slim_pix in_child, slim_pix in_ref_child)
{
	slim_pix pix;
	slim_int err;

	SLIM_ASSERT(TSVGDocument_BoxIsRemovable(in_doc, in_child));
	TSVGDocument_ChainChildBefore(in_doc, in_bpix, in_ref_child, in_child);

	pix = TSVGDocument_LastChild(in_doc, in_bpix);
	while (pix) {
		TSVGImageMaker_BoxRemoveBinds(self, in_doc, pix);
		err = TSVGImageMaker_BoxNewTranslateAll(self, in_doc, pix, TSVGDocument_BoxEditorElement(in_doc, in_bpix));
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			return SLIM_E_NOMEM;
		}

		pix = TSVGDocument_PrevItem(in_doc, pix);
	}

	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_BoxSetFocus(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_pix)
{
	slim_pix pix, bind;

	pix = TSVGDocument_BoxEditorElement(in_doc, in_pix);
	if (pix == slim_pix_nil){
		return SLIM_E_NOTFOUND;
	}
	bind = TSVGDisplay_BindFirstItem(&(self->fDisplay), pix);
	if (bind == slim_pix_nil){
		return SLIM_E_NOTFOUND;
	}
	/* set the focus to the first element */
	TSVGImageMaker_SetCurrentFocus(self, bind);
	return SLIM_E_OK;
}

static void
TSVGImageMaker_BoxViewport(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_pix, TFXPRect* out_rect)
{
	TFXPRect_SetXYWHInt(out_rect, 0, 0, self->fWindowWidth, self->fWindowHeight);
}

static slim_int
TSVGImageMaker_BoxSetTrait_String(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix)
{
	slim_int err;
	slim_pix ditem;
	TSVGBox *box;
	slim_int   id;
	slim_pix  child, child_ditem;
	TSVGBox  *cbox;
	slim_offlen offlen;

	ditem = TSVGDisplay_BindFirstItem(&self->fDisplay, TSVGDocument_BoxEditorElement(in_doc, in_bpix));
	if (slim_pix_nil == ditem) {
		return SLIM_E_OK;
	}

	box    = TSVGDocument_LocateBox(in_doc, in_bpix);
	id     = TSVGBox_ElementID(box);
	TSVGDocument_UnlocateBox(in_doc, in_bpix);

	switch (id) {
	case SLIM_TKID_SVGEL_text:
	case SLIM_TKID_SVGEL_tspan:
		break;
	default:
		return SLIM_E_OK;
	}

	child = TSVGDocument_FirstChild(in_doc, in_bpix);
	cbox = TSVGDocument_LocateBox(in_doc, child);
	offlen.off = TSVGBox_StringOffset(cbox);
	offlen.len = TSVGBox_StringLength(cbox);
	TSVGDocument_UnlocateBox(in_doc, child);

	child_ditem = TSVGDisplay_FirstChildItem(&self->fDisplay, ditem);
	while (slim_pix_nil != child_ditem) {
		if (SLIM_SVG_DISPLAY_ITEM_TYPE_GRAPHICS == TSVGDisplay_ItemType(&self->fDisplay, child_ditem)) {
			TSVGDisplay_SetGraphicsText(&self->fDisplay, child_ditem, &offlen);
			TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
			return SLIM_E_OK;
		}
		ditem = TSVGDisplay_NextItem(&self->fDisplay, ditem);
#ifdef CONFIG_USE_COVERITY_OPTIMIZE_NULL_RETURNS
		if (!ditem)
			break;
#endif
	}

	err = TSVGImageMaker_String_AppendTextGraphics(self, in_doc, ditem, offlen.off, offlen.len);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
	return SLIM_E_OK;
}

static slim_int
TSVGImageMaker_BoxSetTrait(TSVGImageMaker *self, TSVGDocument *in_doc, slim_pix in_bpix)
{
	slim_int err;
	slim_pix ditem;
	TSVGIgnoreCount ignore;
	TSVGBox *box;
	TTextPosition pos;
	TFXPCode path;
	TViewportInfo viewport_info;

	ditem = TSVGDisplay_BindFirstItem(&self->fDisplay, TSVGDocument_BoxEditorElement(in_doc, in_bpix));
	if (slim_pix_nil == ditem) {
		return SLIM_E_OK;
	}

	switch (TSVGDocument_BoxElementID(in_doc, in_bpix)) {
	case SLIM_TKID_SVGEL_path:
	case SLIM_TKID_SVGEL_polyline:
	case SLIM_TKID_SVGEL_polygon:
	case SLIM_TKID_SVGEL_rect:
	case SLIM_TKID_SVGEL_circle:
	case SLIM_TKID_SVGEL_line:
	case SLIM_TKID_SVGEL_ellipse:
	case SLIM_TKID_SVGEL_star:
		box = TSVGDocument_LockBox(in_doc, in_bpix);
		err = TSVGDocument_ReadCurrentPath(in_doc, box, &path);
		TSVGDocument_UnlockBox(in_doc, in_bpix);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
		TSVGDisplay_SetGraphicsShape(&(self->fDisplay), ditem, &path);
		break;
	case SLIM_TKID_SVGEL_text:
		TSVGIgnoreCount_Clear(&ignore);
		box = TSVGDocument_LockBox(in_doc, in_bpix);
		TSVGDocument_ReadCurrentTextPosition(in_doc, box, &pos, &ignore);
		TSVGDocument_UnlockBox(in_doc, in_bpix);
		TSVGDisplay_SetItemText(&(self->fDisplay), ditem, &pos);
		break;
	case SLIM_TKID_SVGEL_tspan:
		TTextPosition_Clear(&pos);
		TSVGDisplay_SetItemText(&(self->fDisplay), ditem, &pos);
		break;
	case SLIM_TKID_SVGEL_svg:
		box = TSVGDocument_LockBox(in_doc, in_bpix);
		err = TSVGDocument_ReadViewportInfo(in_doc, box, &viewport_info);
		TSVGDocument_UnlockBox(in_doc, in_bpix);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
		TSVGDisplay_SetItemViewport(&self->fDisplay, ditem, &viewport_info);
		break;
	case SLIM_TKID_SVGEL_use:
		err = TSVGImageMaker_RequestUse(self, in_doc, in_bpix);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
		break;
	case SLIM_TKID_SVGEL_image:
		box = TSVGDocument_LockBox(in_doc, in_bpix);
		err = TSVGImageMaker_RequestImage(self, in_doc, box, in_bpix);
		TSVGDocument_UnlockBox(in_doc, in_bpix);
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
			return err;
		}
		break;
	default:
		break;
	}

	TSVGDisplay_ClearItem(&(self->fDisplay), ditem, TSVGDisplay_ParentItem(&(self->fDisplay), ditem));

	box = TSVGDocument_LockBox(in_doc, in_bpix);
	err = TSVGImageMaker_ApplyCoord(self, in_doc, box, ditem);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		TSVGDocument_UnlockBox(in_doc, in_bpix);
		return err;
	}

	err = TSVGImageMaker_ApplyStyleAttrs(self, in_doc, box, ditem, in_bpix, &ignore);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		TSVGDocument_UnlockBox(in_doc, in_bpix);
		return err;
	}

	TSVGDocument_UnlockBox(in_doc, in_bpix);
	TSVGDisplay_PropagateChange(&(self->fDisplay), ditem);
		
	return SLIM_E_OK;
}

slim_int
TSVGImageMaker_SetCurrentDocTime(TSVGImageMaker *self, TSVGDocument *in_doc, slim_int in_time)
{
	slim_int diff;

	diff = (in_time - TSVGImageMaker_GetCurrentDocTime(self, in_doc));
	if (diff < 0) {
		/* to avoid back to the past */
		SLIM_SVG_TRACE();
		return SLIM_E_GENERIC;
	}

	diff += TSVGDocument_DiffTime(in_doc);
	TSVGDocument_SetDiffTime(in_doc, diff);

	/* TODO: reset timing and side effect items to back to the past */
	TDocAnimList_Wakeup(&(self->fDocAnimList), TSVGImageMaker_GetCurrentTick(self));
	return SLIM_E_OK;
}

static slim_fxp
TSVGImageMaker_CurrentRotate(TSVGImageMaker *self)
{
	slim_fxp rotate;

	TUserTransform_CurrentRotate(&(self->fUserTransform), &rotate);

	return rotate;
}

static slim_int
TSVGImageMaker_ScriptApplyMethod(TSVGImageMaker* self, TSVGScript *in_script)
{
	TSVGBoundMsg msg;
	TMessageQueue *queue;
	TSVGDocument* doc;
	slim_int err;
	TFXPRect rect;
	TSVGBBoxRect bbox;
	slim_int curr_time, curr_scale, curr_rotate;
	slim_fxp fxp;
	TFXPTuple tuple;
	TFXPTransform trfm;
	slim_bool ok;
	slim_char *s;
	slim_int len;
	slim_pix pix;

#ifdef CONFIG_USE_COVERITY_OPTIMIZE_UNINIT
	slim_memset(&msg, 0, sizeof(TSVGBoundMsg));
#endif
	queue = TSVGScript_MsgQueue(in_script);
	if(!queue)
		return SLIM_E_OK;

	doc = TSVGScript_Document(in_script);
	err = SLIM_E_OK;
	while (SLIM_SVG_IS_E_SAFE(err) && TMessageQueue_HasMessage(queue)) {

		TMessageQueue_Peek(queue, &msg.fBase);

		switch(msg.fBase.fType){
		case SLIM_SVG_BOUND_MSG_BEGINELEMAT:
			err = TSVGImageMaker_BeginElement(self, doc, msg.fArg.uBegin.fItem, msg.fArg.uBegin.fOffset);
			break;
		case SLIM_SVG_BOUND_MSG_ENDELEMAT:
			err = TSVGImageMaker_EndElement(self, doc, msg.fArg.uBegin.fItem, msg.fArg.uBegin.fOffset);
			break;
		case SLIM_SVG_BOUND_MSG_GETSCREENBBOX:
			err = TSVGImageMaker_BoxGetScreenBBox(self, doc, msg.fItem, &rect);
			if (err == SLIM_E_OK) {
				TSVGScript_SetMsgResultRect(in_script, &rect);
			} else {
				SLIM_SVG_TRACE();
				TFXPRect_SetXYWHInt(&rect, 0, 0, 0, 0);
				TSVGScript_SetMsgResultRect(in_script, &rect);
			}
			break;
		case SLIM_SVG_BOUND_MSG_GETBBOX:
			err = TSVGImageMaker_BoxGetBBox(self, doc, msg.fItem, &bbox);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			TSVGScript_SetMsgResultBBox(in_script, &bbox);
			break;
		case SLIM_SVG_BOUND_MSG_GETCURRENTTIME:
			curr_time = TSVGImageMaker_GetCurrentDocTime(self, doc);
			SLIM_FXP_SET_FRAC(fxp, curr_time, 1000);
			TSVGScript_SetMsgResultFxp(in_script, fxp);
			break;
		case SLIM_SVG_BOUND_MSG_UPDATELISTENER:
			TSVGImageMaker_UpdateListener(self, doc, msg.fItem);
			break;
		case SLIM_SVG_BOUND_MSG_REMOVECHILD:
			if ( 0 < TDocTravList_Length(&self->fDocTravList) )
				return SLIM_E_OK;
			TSVGImageMaker_BoxUnchain(self, doc, msg.fItem);
			TSVGScript_SetMsgResultPix(in_script, msg.fItem);
			break;
		case SLIM_SVG_BOUND_MSG_APPENDCHILD:
			err = TSVGImageMaker_BoxAppend(self, doc, msg.fItem, msg.fArg.uAppend.fChild);
			if (SLIM_E_OK == err) {
				TSVGScript_SetMsgResultPix(in_script, msg.fArg.uAppend.fChild);
			} else {
				SLIM_ASSERT(SLIM_E_NOMEM == err);
				TSVGScript_SetMsgResultPix(in_script, slim_pix_nil); /* for safe */
			}
			break;
		case SLIM_SVG_BOUND_MSG_INSERTBEFORE:
			err = TSVGImageMaker_BoxInsertBefore(self, doc, msg.fItem, msg.fArg.uInsert.fChild, msg.fArg.uInsert.fRefChild);
			if (SLIM_E_OK == err) {
				TSVGScript_SetMsgResultPix(in_script, msg.fArg.uAppend.fChild);
			} else {
				SLIM_ASSERT(SLIM_E_NOMEM == err);
				TSVGScript_SetMsgResultPix(in_script, slim_pix_nil); /* for safe */
			}
			break;
		case SLIM_SVG_BOUND_MSG_SETCURRENTTIME:
			SLIM_FXP_IMULDIV_SAFE(fxp, msg.fArg.uSetCurrentTime.fTime, 1000, 1);
			curr_time = SLIM_FXP_INT(fxp);
			err = TSVGImageMaker_SetCurrentDocTime(self, doc, curr_time);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_SVG_BOUND_MSG_GETSCREENCTM:
			err = TSVGImageMaker_BoxGetScreenCTM(self, doc, msg.fItem, &trfm);
			if (SLIM_E_OK == err) {
				TSVGScript_SetMsgResultTransform(in_script, &trfm);
			} else {
				SLIM_SVG_TRACE();
				TFXPTransform_SetIdentity(&trfm);
				TSVGScript_SetMsgResultTransform(in_script, &trfm);
			}
			break;
		case SLIM_SVG_BOUND_MSG_SETFOCUS:
			TSVGImageMaker_BoxSetFocus(self, doc, msg.fItem);
			break;
		case SLIM_SVG_BOUND_MSG_ANIMATIONSPAUSED:
			ok = TSVGMessageQueue_Post_QueryAnimationsPaused(self->fQueue);
			if (ok){
				err = SLIM_E_OK;
			} else {
				SLIM_SVG_TRACE();
				err = SLIM_E_NOMEM;
			}
			break;
		case SLIM_SVG_BOUND_MSG_PAUSEANIMATIONS:
			ok = TSVGMessageQueue_Post_PauseAnimations(self->fQueue);
			if (ok){
				err = SLIM_E_OK;
			} else {
				SLIM_SVG_TRACE();
				err = SLIM_E_NOMEM;
			}
			break;
		case SLIM_SVG_BOUND_MSG_UNPAUSEANIMATIONS:
			ok = TSVGMessageQueue_Post_UnpauseAnimations(self->fQueue);
			if (ok){
				err = SLIM_E_OK;
			} else {
				SLIM_SVG_TRACE();
				err = SLIM_E_NOMEM;
			}
			break;
		case SLIM_SVG_BOUND_MSG_VIEWPORT:
			TSVGImageMaker_BoxViewport(self, doc, msg.fItem, &rect);
			TSVGScript_SetMsgResultRect(in_script, &rect);
			break;
		case SLIM_SVG_BOUND_MSG_CURRENTSCALE:
			TUserTransform_CurrentScale(&(self->fUserTransform), &fxp);
			TSVGScript_SetMsgResultFxp(in_script, fxp);
			break;
		case SLIM_SVG_BOUND_MSG_CURRENTROTATE:
			TUserTransform_CurrentRotate(&(self->fUserTransform), &fxp);
			TSVGScript_SetMsgResultFxp(in_script, fxp);
			break;
		case SLIM_SVG_BOUND_MSG_CURRENTTRANSLATE:
			TUserTransform_CurrentScroll(&(self->fUserTransform), &tuple);
			TSVGScript_SetMsgResultTuple(in_script, &tuple);
			break;
		case SLIM_SVG_BOUND_MSG_SETCURRENTSCALE:
			SLIM_FXP_IMULDIV_SAFE(fxp, msg.fArg.uSetCurrentScale.fScale, 100, 1);
			SLIM_FXP_DIV_SAFE(fxp, fxp, TSVGImageMaker_CurrentScale(self));
			curr_scale = SLIM_FXP_INT(fxp);
			err = TSVGImageMaker_Scale(self, curr_scale, 0, 0);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_SVG_BOUND_MSG_SETCURRENTROTATE:
			SLIM_FXP_SUB(fxp, msg.fArg.uSetCurrentRotate.fRotate, TSVGImageMaker_CurrentRotate(self));
			curr_rotate = SLIM_FXP_INT(fxp);
			TSVGImageMaker_Rotate(self, curr_rotate, 0, 0);
			break;
		case SLIM_SVG_BOUND_MSG_RENDEREDELEMENT:
			pix = TSVGImageMaker_RenderedElement(self, msg.fArg.uRenderedElement.fX, msg.fArg.uRenderedElement.fY);
			TSVGScript_SetMsgResultPix(in_script, pix);
			break;
		case SLIM_SVG_BOUND_MSG_SETTRAIT:
			err = TSVGImageMaker_BoxSetTrait(self, doc, msg.fItem);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_SVG_BOUND_MSG_SETTRAITTEXT:
			err = TSVGImageMaker_BoxSetTrait_String(self, doc, msg.fItem);
			SLIM_SVG_TRACE_IF(SLIM_E_OK != err);
			break;
		case SLIM_SVG_BOUND_MSG_ALERT:
			s = TString_Lock(msg.fArg.uAlert.fMessage);
			len = TString_Length(msg.fArg.uAlert.fMessage);
			ok = TSVGMessageQueue_Post_Alert(self->fQueue, s, len);
			TString_Unlock(msg.fArg.uAlert.fMessage);
			if (ok){
				err = SLIM_E_OK;
			} else {
				SLIM_SVG_TRACE();
				err = SLIM_E_NOMEM;
			}
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_OK;
			break;
		}

		TMessageQueue_Get(queue, &msg.fBase);
		TMessageQueue_TidyItem(queue, &(msg.fBase));
	}
	return err;
}

static slim_int
TSVGImageMaker_ProcessScriptOne(TSVGImageMaker* self, TSVGScript* in_script, TStayCookie* in_stay)
{
	slim_int err, local_err;
	SLIM_ASSERT(TSVGImageMaker_IsInSafeState(self));

	err = TSVGScript_Progress(in_script, in_stay);
	if ( err != SLIM_E_OK ) {
		SLIM_SVG_TRACE();
		return err;
	}

	local_err = TSVGImageMaker_ScriptApplySideEffect(self, in_script);
	SLIM_SVG_TRACE_IF(local_err != SLIM_E_OK);
	err = slim_svg_compute_ret(err, local_err);
	local_err = TSVGImageMaker_ScriptApplyMethod(self, in_script);
	SLIM_SVG_TRACE_IF(local_err != SLIM_E_OK);
	err = slim_svg_compute_ret(err, local_err);

	return err;
}

static slim_int
TSVGImageMaker_ProcessRootScript(TSVGImageMaker* self, TStayCookie* in_stay)
{
	TSVGScript* script = self->fRootScript;
	slim_int err;
	SLIM_ASSERT(TSVGImageMaker_IsInSafeState(self));

	if (!script)
		return SLIM_E_OK;

	err = TSVGImageMaker_ProcessScriptOne(self, script, in_stay);

	return err;
}

static slim_bool
TSVGImageMaker_ShouldReady(TSVGImageMaker* self)
{
	if (0 < TDocTravList_Length(&(self->fDocTravList))) {
		/* need doc-process */
		return slim_true;
	} else if (TDocAnimList_IsActive(&(self->fDocAnimList))) {
		/* need animate */
		return slim_true;
	} else if (!TSVGDisplay_IsValidated(&(self->fDisplay))) {
		/* need validate */
		return slim_true;
	} else if (TSVGImageMaker_HasInvalArea(self)) {
		/* need render */
		return slim_true;
	} else {
		return slim_false;
	}
}

slim_bool
TSVGImageMaker_UpdateCurrentFocus(TSVGImageMaker* self)
{
	slim_pix curr;

	curr = TSVGDisplay_CurrentFocus(&(self->fDisplay));
	if (!curr) {
		return slim_true; /* has no focus: do nothing */
	}

	if (TSVGDisplay_IsFocusable(&(self->fDisplay), curr)) {
		return slim_true; /* no change: do nothing. */
	}

	curr = TSVGDisplay_AscentFocus(&(self->fDisplay), curr);
	TSVGDisplay_SetCurrentFocus(&(self->fDisplay), curr);

	return slim_true;
}

void
TSVGImageMaker_AbortDisplay(TSVGImageMaker *self)
{

	TSVGDisplay* disp;
	TDisplayState* state;

	disp = &(self->fDisplay);
	state = &(self->fDisplayState);

	if(TSVGDisplay_StateValidating(disp, state)) {
		TSVGDisplay_EndValidate(disp, state);
	} else if (TSVGDisplay_StateRendering(disp, state)) {
		TSVGDisplay_EndRender(disp, state);
	}
}

slim_int
TSVGImageMaker_Validate(TSVGImageMaker *self)
{
	slim_int err = SLIM_E_OK;
	slim_bool ok;
	TSVGDisplay* disp;
	TDisplayState* state;
	TStayCookie stay;
	TRect d_inval;

	disp = &(self->fDisplay);
	state = &(self->fDisplayState);

	SLIM_ASSERT(TSVGDisplay_StateNone(disp, state) ||
				TSVGDisplay_StateValidating(disp, state));

	if (TSVGDisplay_StateNone(disp, state)) {
		/* first-time setup */
		TSVGDisplay_StartValidate(disp, state, self->fWindowWidth, self->fWindowHeight);
	}

	SLIM_ASSERT(slim_nil != self->fClass->fPref);
	TStayCookie_Set(&stay, TSVGPrefSet_MaxStayMake(self->fClass->fPref));
	err = TSVGDisplay_Validate(disp, state, &stay);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE_IF(SLIM_E_WOULDBLOCK != err);
		return err;
	}

	/* teardown */
	TSVGDisplay_StateInvalidArea(disp, state, &d_inval);
	TUserTransform_OffsetToScreen(&self->fUserTransform, &d_inval);
	TSVGImageMaker_AddInvalArea(self, &d_inval);
	TSVGDisplay_EndValidate(disp, state);

	ok = TSVGImageMaker_UpdateCurrentFocus(self);
	if (!ok) {
		SLIM_SVG_TRACE();
		err = SLIM_E_NOMEM;
	}

	return SLIM_E_OK;
}

slim_int
TSVGImageMaker_Progress(TSVGImageMaker* self)
{
	slim_int err, local_err;
	TStayCookie stay;

	err = SLIM_E_OK;
	SLIM_ASSERT(slim_nil != self->fClass->fPref);
	TStayCookie_Set(&stay, TSVGPrefSet_MaxStayMake(self->fClass->fPref));

	TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_PROGRESS_BEGIN, slim_nil, slim_nil);

	if (SLIM_SVG_IMAGE_MAKER_STATE_ERROR == self->fState) {
		SLIM_ASSERT(slim_false);
		err = SLIM_E_GENERIC;
		goto finish;
	}

	if (SLIM_SVG_IMAGE_MAKER_STATE_IDLING == self->fState) {
		err = slim_svg_compute_ret(err, SLIM_E_OK);
		goto finish;
	}

	if (SLIM_SVG_IMAGE_MAKER_STATE_READY == self->fState) {
		/* go next state */
		self->fState = SLIM_SVG_IMAGE_MAKER_STATE_STYLEPREPARING;
	}

	if (SLIM_SVG_IMAGE_MAKER_STATE_STYLEPREPARING == self->fState) {
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_PREPARESTYLE_BEGIN, slim_nil, slim_nil);
		local_err = TSVGImageMaker_PrepareStyleEntryList(self, &stay);
		self->fProcessStyleErrorState = local_err;
		err = slim_svg_compute_ret(err, self->fProcessStyleErrorState);
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_PREPARESTYLE_END, slim_nil, slim_nil);
		switch (local_err) {
		case SLIM_E_OK:
		case SLIM_E_IOSLEEP:
			/* go next state */
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_STYLEPROCESSING;
			break;
		case SLIM_E_WOULDBLOCK:
			goto finish;
		default:
			SLIM_SVG_TRACE();
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_ERROR;
			goto finish;
		}
	} else {
		err = slim_svg_compute_ret(err, self->fProcessStyleErrorState);
	}

	if (SLIM_SVG_IMAGE_MAKER_STATE_STYLEPROCESSING == self->fState) {
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_PROCESSSTYLE_BEGIN, slim_nil, slim_nil);
#ifdef SLIM_CONFIG_SVG_USE_CSS
		local_err = TSVGImageMaker_ProcessStyleEntryList(self, &stay);
#else
		local_err = SLIM_E_OK;
#endif
		self->fProcessStyleErrorState = local_err;
		err = slim_svg_compute_ret(err, self->fProcessStyleErrorState);
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_PROCESSSTYLE_END, slim_nil, slim_nil);
		switch (local_err) {
		case SLIM_E_OK:
			/* go next state */
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_ANIMATING;
			break;
		case SLIM_E_IOSLEEP:
		case SLIM_E_WOULDBLOCK:
			goto finish;
		default:
			SLIM_SVG_TRACE();
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_ERROR;
			goto finish;
		}
	} else {
		err = slim_svg_compute_ret(err, self->fProcessStyleErrorState);
	}

	if (SLIM_SVG_IMAGE_MAKER_STATE_ANIMATING == self->fState) {
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_BEGIN, slim_nil, slim_nil);
		local_err = TSVGImageMaker_ProcessAnimList(self, &stay);
		self->fProcessAnimErrorState = local_err;
		err = slim_svg_compute_ret(err, self->fProcessAnimErrorState);
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_ANIM_END, (void*)local_err, slim_nil);
		switch (local_err) {
		case SLIM_E_OK:
		case SLIM_E_IOSLEEP:
			/* go next state */
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_SCRIPTING;
			break;
		case SLIM_E_WOULDBLOCK:
			goto finish;
		default:
			SLIM_SVG_TRACE();
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_ERROR;
			goto finish;
		}
	} else {
		err = slim_svg_compute_ret(err, self->fProcessAnimErrorState);
	}

	if (SLIM_SVG_IMAGE_MAKER_STATE_SCRIPTING == self->fState) {
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_SCRIPT_BEGIN, slim_nil, slim_nil);
		local_err = TSVGImageMaker_ProcessRootScript(self, &stay);
		self->fProcessScriptErrorState = local_err;
		err = slim_svg_compute_ret(err, self->fProcessScriptErrorState);
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_SCRIPT_END, slim_nil, slim_nil);
		switch (local_err) {
		case SLIM_E_OK:
		case SLIM_E_IOSLEEP:
			/* go next state */
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_DOCPROCESSING;
			break;
		case SLIM_E_WOULDBLOCK:
			goto finish;
		default:
			SLIM_SVG_TRACE();
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_ERROR;
			goto finish;
		}
	} else {
		err = slim_svg_compute_ret(err, self->fProcessScriptErrorState);
	}

	if (SLIM_SVG_IMAGE_MAKER_STATE_DOCPROCESSING == self->fState) {
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_BEGIN, slim_nil, slim_nil);
		local_err = TSVGImageMaker_ProcessTravList(self, &stay);
		self->fProcessTravErrorState = local_err;
		err = slim_svg_compute_ret(err, self->fProcessTravErrorState);
		TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_TRAV_END, (void*)local_err, slim_nil);
		switch (local_err) {
		case SLIM_E_OK:
		case SLIM_E_IOSLEEP:
			/* go next state */
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_READY;
			break;
		case SLIM_E_WOULDBLOCK:
			goto finish;
		default:
			SLIM_SVG_TRACE();
			self->fState = SLIM_SVG_IMAGE_MAKER_STATE_ERROR;
			goto finish;
		}
	} else {
		err = slim_svg_compute_ret(err, self->fProcessTravErrorState);
	}


 finish:
	TSVGImageMaker_DebugInspect(self, SLIM_SVG_IMAGE_MAKER_INSPECT_PROGRESS_END, (void*)err, slim_nil);

	return err;
}

slim_int
TSVGImageMaker_SleepTime(TSVGImageMaker* self)
{

	if (TSVGImageMaker_IsProgressRequired(self)) {
		return 0;
	}

	return TDocAnimList_SleepTime(&(self->fDocAnimList), TSVGImageMaker_GetCurrentTick(self));
}

void
TSVGImageMaker_SetCurrentTick(TSVGImageMaker* self, slim_int in_curr)
{
	self->fPlayInfo.fCurrentTick = in_curr;
}

slim_int
TSVGImageMaker_GetCurrentTick(TSVGImageMaker* self)
{
	return self->fPlayInfo.fCurrentTick;
}

slim_bool
TSVGImageMaker_IsTimeProcessing(TSVGImageMaker *self)
{
	return TDocAnimList_IsTimeProcessing(&(self->fDocAnimList));
}

void
TSVGImageMaker_SetAnimationsPaused(TSVGImageMaker* self, slim_bool in_paused)
{
	TSVGScript_SetMsgResultBool(self->fRootScript, in_paused);
}

void
TSVGImageMaker_NotifyAlertDone(TSVGImageMaker *self)
{
	TSVGScript_SetMsgResultUndefined(self->fRootScript);
}

slim_bool
TSVGImageMaker_IsInLockedState(TSVGImageMaker* self)
{
	return (!TSVGDisplay_StateNone(&(self->fDisplay), &(self->fDisplayState)));
}

void
TSVGImageMaker_MarkAreaInvalid(TSVGImageMaker* self, TRect* in_rect)
{
	TSVGImageMaker_AddInvalArea(self, in_rect);

	if (SLIM_SVG_IMAGE_MAKER_STATE_IDLING == self->fState &&
		TSVGImageMaker_ShouldReady(self)) {
		self->fState = SLIM_SVG_IMAGE_MAKER_STATE_READY;
	}
}

void
TSVGImageMaker_MarkWholeAreaInvalid(TSVGImageMaker* self)
{
	TRect rect;
	TRect_SetXYWH(&rect, 0, 0, self->fWindowWidth, self->fWindowHeight);
	TSVGImageMaker_MarkAreaInvalid(self, &rect);
}

slim_int
TSVGImageMaker_Render(TSVGImageMaker* self, TWWWPixelMap* in_screen, TRect* in_clip, TRect* out_dirty)
{
	slim_int  err = SLIM_E_OK;
	TStayCookie stay;
	TPixelMapView  view;
	TSVGDisplay* disp;
	TDisplayState* state;
	TRect pixmap_rect, view_rect;
	void* pixels;

	disp = &(self->fDisplay);
	state = &(self->fDisplayState);

	SLIM_ASSERT(TSVGDisplay_StateNone(disp, state) ||
				TSVGDisplay_StateRendering(disp, state));
	SLIM_ASSERT(0 <= in_clip->fX);
	SLIM_ASSERT(0 <= in_clip->fY);
	SLIM_ASSERT(in_clip->fWidth  <= in_screen->fWidth);
	SLIM_ASSERT(in_clip->fHeight <= in_screen->fHeight);

	if (TSVGDisplay_StateNone(disp, state)) {
		TSVGDisplay_StartRender(disp, state, self->fWindowWidth, self->fWindowHeight);
	}

	
	TRect_SetXYWH(&pixmap_rect, 0, 0, in_screen->fWidth, in_screen->fHeight);
	TUserTransform_OffsetToScreen(&(self->fUserTransform), &pixmap_rect);
	view_rect   = *in_clip;
	TUserTransform_OffsetToView(&(self->fUserTransform), &view_rect);

	pixels = TWWWPixelMap_LockPixel(in_screen, 0, 0);
	TPixelMapView_Set(&view, in_screen->fPixelMapType, in_screen->fWidth, in_screen->fHeight, in_screen->fRowBytes, pixels, &pixmap_rect, &view_rect);
	TSVGDisplay_StateInvalidateArea(disp, state, &view_rect);

	SLIM_ASSERT(slim_nil != self->fClass->fPref);
	TStayCookie_Set(&stay, TSVGPrefSet_MaxStayRender(self->fClass->fPref));
	err = TSVGDisplay_Render(disp, state, &view, 1, &stay);
	TWWWPixelMap_UnlockPixel(in_screen);

	TSVGDisplay_StateInvalidArea(disp, state, out_dirty);
	TUserTransform_OffsetToScreen(&(self->fUserTransform), out_dirty);

	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE_IF(SLIM_E_WOULDBLOCK != err);
		return err;
	}

	TSVGDisplay_EndRender(disp, state);
	TSVGImageMaker_ClearInvalArea(self);

	return SLIM_E_OK;
}


/* user operation */
static void
TSVGImageMaker_TouchDisplay(TSVGImageMaker* self)
{
	TSVGDisplay_PropagateChange(&(self->fDisplay), TSVGDisplay_RootItem(&(self->fDisplay)));
	if (self->fState == SLIM_SVG_IMAGE_MAKER_STATE_IDLING &&
		TSVGImageMaker_ShouldReady(self)) {
		self->fState = SLIM_SVG_IMAGE_MAKER_STATE_READY;
	}
}

void
TSVGImageMaker_ApplyWindowSize(TSVGImageMaker* self, TSVGDocument* in_root_doc)
{
	TRectInfo rect;
	slim_pix viewport;

	TFXPQuantity_SetInt(&(rect.fX), 0, SLIM_FXP_Q_UNIT_NONE);
	TFXPQuantity_SetInt(&(rect.fY), 0, SLIM_FXP_Q_UNIT_NONE);
	TFXPQuantity_SetInt(&(rect.fWidth), self->fWindowWidth, SLIM_FXP_Q_UNIT_NONE);
	TFXPQuantity_SetInt(&(rect.fHeight), self->fWindowHeight, SLIM_FXP_Q_UNIT_NONE);

	in_root_doc->fGivenRect = rect;

	viewport = TSVGDisplay_FirstViewportItem(&(self->fDisplay), TSVGDisplay_RootItem(&(self->fDisplay)));
	if (viewport) {
		TSVGImageMaker_ApplyDocumentViewport(self, in_root_doc, viewport);
	}
}

slim_int
TSVGImageMaker_SetWindowSize(TSVGImageMaker* self, slim_int in_width, slim_int in_height, slim_bool in_specified)
{
	TFXPTransform t;
	slim_int err;

	SLIM_ASSERT(!TSVGImageMaker_IsInLockedState(self));
	self->fWindowWidth = in_width;
	self->fWindowHeight = in_height;
	self->fWindowSizeSpecified = in_specified;
	TUserTransform_Transform(&self->fUserTransform, &t);
	TSVGDisplay_SetUserTransform(&self->fDisplay, &t);
	TSVGImageMaker_TouchDisplay(self);

	err = SLIM_E_OK;

	if (self->fRootScript) {
		err = TSVGScript_PostDOMEventToSelf(SVGScript_Entity(self->fRootScript), SLIM_SVG_DOMEVENT_SVGRESIZE);
		if (SLIM_E_NOTFOUND == err) {
			err = SLIM_E_OK;
		}
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
		}
	}

	return err;
}

slim_int
TSVGImageMaker_Scroll(TSVGImageMaker* self, slim_int in_dx, slim_int in_dy)
{
	TFXPTuple d;
	slim_int err;

	SLIM_ASSERT(!TSVGImageMaker_IsInLockedState(self));

	TFXPTuple_SetInt(&d, in_dx, in_dy);
	TUserTransform_Scroll(&self->fUserTransform, &d);
	/* TODO:
	 *  Consider sub-area
	 *  Scroll old inval rect ?	  */
	TSVGImageMaker_MarkWholeAreaInvalid(self);

	err = SLIM_E_OK;

	if (self->fRootScript) {
		err = TSVGScript_PostDOMEventToSelf(SVGScript_Entity(self->fRootScript), SLIM_SVG_DOMEVENT_SVGSCROLL);
		if (SLIM_E_NOTFOUND == err) {
			err = SLIM_E_OK;
		}
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
		}
	}

	return err;
}

void
TSVGImageMaker_Rotate(TSVGImageMaker* self, slim_int in_deg, slim_int in_x, slim_int in_y)
{
	TFXPTuple c;
	TFXPTransform t;

	SLIM_ASSERT(!TSVGImageMaker_IsInLockedState(self));

	TFXPTuple_SetInt(&c, in_x, in_y);
	TUserTransform_Rotate(&self->fUserTransform, &c, in_deg);
	TUserTransform_Transform(&self->fUserTransform, &t);
	TSVGDisplay_SetUserTransform(&self->fDisplay, &t);
	TSVGImageMaker_TouchDisplay(self);
}

slim_int
TSVGImageMaker_Scale(TSVGImageMaker* self, slim_int in_scale, slim_int in_x, slim_int in_y)
{
	TFXPTuple c;
	slim_fxp s;
	TFXPTransform t;
	slim_int err;

	SLIM_ASSERT(!TSVGImageMaker_IsInLockedState(self));

	TFXPTuple_SetInt(&c, in_x, in_y);
	SLIM_FXP_SET_FRAC(s, in_scale, 100);
	TUserTransform_Scale(&self->fUserTransform, &c, s);
	TUserTransform_Transform(&self->fUserTransform, &t);
	TSVGDisplay_SetUserTransform(&self->fDisplay, &t);
	TSVGImageMaker_TouchDisplay(self);

	err = SLIM_E_OK;

	if (self->fRootScript) {
		err = TSVGScript_PostDOMEventToSelf(SVGScript_Entity(self->fRootScript), SLIM_SVG_DOMEVENT_SVGZOOM);
		if (SLIM_E_NOTFOUND == err) {
			err = SLIM_E_OK;
		}
		if (SLIM_E_OK != err) {
			SLIM_SVG_TRACE();
		}
	}

	return err;
}

void
TSVGImageMaker_SetUserTransform(TSVGImageMaker* self, TFXPTransform* in_tm)
{
	TFXPTransform t;

	SLIM_ASSERT(!TSVGImageMaker_IsInLockedState(self));

	TUserTransform_SetMatrix(&self->fUserTransform, in_tm);
	TUserTransform_Transform(&self->fUserTransform, &t);
	TSVGDisplay_SetUserTransform(&self->fDisplay, &t);
	TSVGImageMaker_TouchDisplay(self);
}

void
TSVGImageMaker_ResetView(TSVGImageMaker* self)
{
	TFXPTransform t;

	SLIM_ASSERT(!TSVGImageMaker_IsInLockedState(self));
	TUserTransform_Clear(&self->fUserTransform);
	TUserTransform_Transform(&self->fUserTransform, &t);
	TSVGDisplay_SetUserTransform(&self->fDisplay, &t);
	TSVGImageMaker_TouchDisplay(self);
}

void
TSVGImageMaker_ViewportTransform(TSVGImageMaker* self, TFXPTransform* out_tm)
{
	TViewportInfo info;
	TFXPTuple size;
	slim_int err;

	err = TSVGDisplay_RootViewport(&(self->fDisplay), &info);
	if (SLIM_E_OK != err) {
		TFXPTransform_SetIdentity(out_tm);
		return;
	}

	TFXPTuple_SetInt(&size, self->fWindowWidth, self->fWindowHeight);
	TViewportInfo_ComputeTransform(&info, &size, out_tm);

	return;
}

static slim_int
TSVGImageMaker_OffsetToViewBox(TSVGImageMaker *self, slim_int in_vb_width, slim_int in_vb_height, slim_int *out_x, slim_int *out_y)
{
	slim_int err;
	TViewportInfo info;

	*out_x = 0;
	*out_y = 0;
	err = TSVGDisplay_RootViewport(&(self->fDisplay), &info);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	switch (info.fPreserveAspectRatio.fAlign) {
	case SLIM_SVG_PAR_ALIGN_xMinYMin:
	case SLIM_SVG_PAR_ALIGN_xMinYMid:
	case SLIM_SVG_PAR_ALIGN_xMinYMax:
		*out_x = 0;
		break;
	case SLIM_SVG_PAR_ALIGN_xMidYMin:
	case SLIM_SVG_PAR_ALIGN_xMidYMid:
	case SLIM_SVG_PAR_ALIGN_xMidYMax:
		*out_x = (self->fWindowWidth - in_vb_width) / 2;
		if (*out_x < 0)
			*out_x = 0;
		break;
	case SLIM_SVG_PAR_ALIGN_xMaxYMin:
	case SLIM_SVG_PAR_ALIGN_xMaxYMid:
	case SLIM_SVG_PAR_ALIGN_xMaxYMax:
		*out_x = self->fWindowWidth - in_vb_width;
		if (*out_x < 0)
			*out_x = 0;
		break;
	default:
		SLIM_SVG_TRACE();
		*out_x = 0;
		break;
	}

	switch (info.fPreserveAspectRatio.fAlign) {
	case SLIM_SVG_PAR_ALIGN_xMinYMin:
	case SLIM_SVG_PAR_ALIGN_xMidYMin:
	case SLIM_SVG_PAR_ALIGN_xMaxYMin:
		*out_y = 0;
		break;
	case SLIM_SVG_PAR_ALIGN_xMinYMid:
	case SLIM_SVG_PAR_ALIGN_xMidYMid:
	case SLIM_SVG_PAR_ALIGN_xMaxYMid:
		*out_y = (self->fWindowHeight - in_vb_height) / 2;
		if (*out_y < 0)
			*out_y = 0;
		break;
	case SLIM_SVG_PAR_ALIGN_xMinYMax:
	case SLIM_SVG_PAR_ALIGN_xMidYMax:
	case SLIM_SVG_PAR_ALIGN_xMaxYMax:
		*out_y = (self->fWindowHeight - in_vb_height);
		if (*out_y < 0)
			*out_y = 0;
		break;
	default:
		SLIM_SVG_TRACE();
		*out_y = 0;
		break;
	}

	return SLIM_E_OK;
}

/**
 *	return acutual pixel size of svg@viewBox
 *  restriction:svg@width & svg@hight must be 100%
 *	@param[out] *out_width width size of viewBox
 *  @param[out] *out_height hight size of viewBox
 */
slim_int
TSVGImageMaker_CurrentViewBox(TSVGImageMaker *self, slim_int *out_x, slim_int *out_y, slim_int *out_width, slim_int *out_height)
{
	TViewportInfo info;
	slim_int err;
	TFXPTuple size;
	TFXPRect resolved, actual;
	slim_fxp tmp;
	slim_int x, y, width, height;

	err = TSVGDisplay_RootViewport(&(self->fDisplay), &info);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	TFXPTuple_SetInt(&size, self->fWindowWidth, self->fWindowHeight);
	TViewportInfo_Compute(&info, &size, &resolved, &actual);

	if (SLIM_FXP_EQL(info.fViewBox.fWidth, actual.fWidth)) {
		/*
		 * content::height = viewBox::height * window::width / viewBox::width
		 * content::width  = window::width
		 */
		SLIM_FXP_SET_INT(tmp, self->fWindowWidth);
		SLIM_FXP_DIV(tmp, tmp, info.fViewBox.fWidth);
		SLIM_FXP_MUL(tmp, info.fViewBox.fHeight, tmp); 
		height = SLIM_FXP_INT(tmp);
		width = self->fWindowWidth;
	} else if (SLIM_FXP_EQL(info.fViewBox.fHeight, actual.fHeight)) {
		/*
		 * content::height = window::height
		 * content::width = viewBox::width * window::height / viewBox::height
		 */
		SLIM_FXP_SET_INT(tmp, self->fWindowHeight);
		SLIM_FXP_DIV(tmp, tmp, info.fViewBox.fHeight);
		SLIM_FXP_MUL(tmp, info.fViewBox.fWidth, tmp);
		width = SLIM_FXP_INT(tmp);
		height = self->fWindowHeight;
	} else {
		SLIM_ASSERT(slim_false);
		width = 0;
		height = 0;
	}

	err = TSVGImageMaker_OffsetToViewBox(self, width, height, &x, &y);
	if (SLIM_E_OK != err) {
		SLIM_SVG_TRACE();
		return err;
	}

	*out_x = x;
	*out_y = y;
	*out_width = width;
	*out_height = height;

	return SLIM_E_OK;
}


/**
 *	@param[in] in_width acutual width size of viewbox
 *  @param[in] in_height actual height of viewbox
 *  @param[out] *out_rect viewBox applied User Transform
 */
void
TSVGImageMaker_TransformViewBox(TSVGImageMaker *self, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height, TRect *out_rect)
{
	TFXPTransform tm;
	TFXPTuple orig_vb_size, orig_vb_left_top, trfm_vb_size, trfm_vb_lert_top;
	
	/* apply Transform of content size (width, height) */
	TUserTransform_Transform(&(self->fUserTransform), &tm);
	TFXPTuple_SetInt(&orig_vb_size, in_width, in_height);
	TFXPTransform_MapTuples(&tm, &orig_vb_size, &trfm_vb_size, 1);
	TFXPTuple_SetInt(&orig_vb_left_top, in_x, in_y);
	TFXPTransform_MapTuples(&tm, &orig_vb_left_top, &trfm_vb_lert_top, 1);

	/* position to shift from origin. */
	TRect_SetXYWH(out_rect, SLIM_FXP_INT(trfm_vb_lert_top.fX), SLIM_FXP_INT(trfm_vb_lert_top.fY), SLIM_FXP_INT(trfm_vb_size.fX), SLIM_FXP_INT(trfm_vb_size.fY));
	TUserTransform_OffsetToScreen(&(self->fUserTransform), out_rect);
}

slim_fxp
TSVGImageMaker_CurrentScale(TSVGImageMaker *self)
{
	slim_fxp scale;

	TUserTransform_CurrentScale(&(self->fUserTransform), &scale);

	return scale;
}

/* anchor related operations */

void
TSVGImageMaker_FocusBound(TSVGImageMaker *self, slim_pix in_focus, TRect *out_rect)
{
	TSVGDisplay_ItemScreenBound(&self->fDisplay, in_focus, out_rect);
	TUserTransform_OffsetToScreen(&(self->fUserTransform), out_rect);
}

void
TSVGImageMaker_ContentBound(TSVGImageMaker *self, TRect *out_rect)
{
	slim_pix root;

	root = TSVGDisplay_RootItem(&(self->fDisplay));
	TSVGImageMaker_FocusBound(self, root, out_rect);
}

static slim_bool
TSVGImageMaker_NotifyEventToTimingByBox(TSVGImageMaker *self, slim_int in_ref_type, TSVGDocument *in_doc, slim_pix in_bpix)
{
	slim_bool ok = slim_false;
	TSVGBox *box;
	slim_offlen id;

	SLIM_ASSERT(in_doc);
	SLIM_ASSERT(slim_pix_nil != in_bpix);

	box = TSVGDocument_LockBox(in_doc, in_bpix);
	if (TSVGDocument_FindAttributeByTKID(in_doc, box, SLIM_TKID_SVGAT_id, &id.off, &id.len)) {
		slim_char *s = TSVGDocument_LockContentString(in_doc, id.off);
		ok = TSMILTimingManager_NotifyEventBySS(TSVGDocument_Timing(in_doc), s, id.len, in_ref_type, TSVGImageMaker_GetCurrentDocTime(self, in_doc));
		TSVGDocument_UnlockContentString(in_doc);

		if (ok) {
			TDocAnimList_WakeupDocument(&self->fDocAnimList, in_doc, TSVGImageMaker_GetCurrentTick(self));
			if (TSVGImageMaker_ShouldReady(self)) {
				self->fState = SLIM_SVG_IMAGE_MAKER_STATE_READY;
			}
		}
	}
	TSVGDocument_UnlockBox(in_doc, in_bpix);
	return ok;
}

static slim_bool
TSVGImageMaker_NotifyEventToTimingByFocusLinstener(TSVGImageMaker *self, slim_int in_ref_type, slim_pix in_focus)
{
	slim_pix pix_fl, pix_fli;
	TSVGListenerItem *listener;
	TSVGListenerBag *bag = TSVGImageMaker_ListenerBag(self);

	pix_fl = TSVGDisplay_ItemListener(&self->fDisplay, in_focus);
	SLIM_ASSERT(slim_pix_nil != pix_fl);

	pix_fli = TSVGListenerBag_FirstItem(bag, pix_fl);
	for (; slim_pix_nil != pix_fli; pix_fli = TSVGListenerBag_NextItem(bag, pix_fli)) {
		listener = TSVGListenerBag_LockItem(bag, pix_fli);
		if (SLIM_SVG_LISTENER_TYPE_FOCUS == listener->fType) {
			slim_bool ok = TSVGImageMaker_NotifyEventToTimingByBox(self, in_ref_type, (TSVGDocument *) listener->fOwner.fDocument, listener->fOwner.fBox);
			TSVGListenerBag_UnlockItem(bag, pix_fli);
			return ok;
		}
		TSVGListenerBag_UnlockItem(bag, pix_fli);
	}

	return slim_false;
}

static void
TSVGImageMaker_NotifyEvent(TSVGImageMaker *self, slim_int in_type, slim_pix in_dpix, TSVGUIEvent *in_evt)
{
	switch(in_type){
	case SLIM_SVG_EVENT_FOCUSIN:
		TSVGImageMaker_NotifyEventToTimingByFocusLinstener(self, SLIM_SMIL_TIMING_REF_TYPE_FOCUSINEVENT, in_dpix);
		TSVGImageaker_ScriptNotifyEvent(self, SLIM_SVG_DOMEVENT_DOMFOCUSIN, in_dpix, in_evt);
		break;
	case SLIM_SVG_EVENT_FOCUSOUT:
		TSVGImageMaker_NotifyEventToTimingByFocusLinstener(self, SLIM_SMIL_TIMING_REF_TYPE_FOCUSOUTEVENT, in_dpix);
		TSVGImageaker_ScriptNotifyEvent(self, SLIM_SVG_DOMEVENT_DOMFOCUSOUT, in_dpix, in_evt);
		break;
	case SLIM_SVG_EVENT_KEYDOWN:
		TSVGImageMaker_NotifyEventToTimingByFocusLinstener(self, SLIM_SMIL_TIMING_REF_TYPE_KEYDOWNEVENT, in_dpix);
		TSVGImageaker_ScriptNotifyEvent(self, SLIM_SVG_DOMEVENT_KEYDOWN, in_dpix, in_evt);
		break;
	case SLIM_SVG_EVENT_KEYUP:
		TSVGImageMaker_NotifyEventToTimingByFocusLinstener(self, SLIM_SMIL_TIMING_REF_TYPE_KEYUPEVENT, in_dpix);
		TSVGImageaker_ScriptNotifyEvent(self, SLIM_SVG_DOMEVENT_KEYUP, in_dpix, in_evt);
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

void
TSVGImageMaker_SetCurrentFocus(TSVGImageMaker *self, slim_pix in_focus)
{
	slim_pix prev;
	TSVGUIEvent nilevt;
	prev = TSVGDisplay_CurrentFocus(&self->fDisplay);
	if (prev == in_focus)
		return;
	TSVGUIEvent_SetNil(&nilevt);
	if (slim_pix_nil != prev)
		TSVGImageMaker_NotifyEvent(self, SLIM_SVG_EVENT_FOCUSOUT, prev, &nilevt);
	TSVGDisplay_SetCurrentFocus(&self->fDisplay, in_focus);
	if (slim_pix_nil != in_focus)
		TSVGImageMaker_NotifyEvent(self, SLIM_SVG_EVENT_FOCUSIN, in_focus, &nilevt);
}

static slim_int
TSVGImageMaker_ScriptPostUIEvent(TSVGImageMaker *self, TSVGScript* in_script, TSVGUIEvent *in_evt)
{
	slim_pix disp_pix, target_pix;
	slim_int err;

	disp_pix = TSVGImageMaker_CurrentFocus(self);
	if (slim_pix_nil == disp_pix) {
		err = SLIM_E_NOTFOUND;
	} else {
		if (TSVGUIEvent_Type(in_evt) == SLIM_EVENT_KEYPRESS) {
			TSVGImageMaker_NotifyEvent(self, SLIM_SVG_EVENT_KEYDOWN, disp_pix, in_evt);
		} else if (TSVGUIEvent_Type(in_evt) == SLIM_EVENT_KEYRELEASE) {
			TSVGImageMaker_NotifyEvent(self, SLIM_SVG_EVENT_KEYUP, disp_pix, in_evt);
		}
		target_pix = TSVGImageMaker_FindEventTarget(self, disp_pix);
		err = TSVGScript_PostUIEvent(in_script, target_pix, in_evt);
	}
	
	return err;
}

slim_int
TSVGImageMaker_PostUIEvent(TSVGImageMaker *self, TSVGUIEvent *in_evt)
{
	TSVGScript *script = self->fRootScript;
	slim_int  err;
	slim_bool ok;

	/* try to pass event to script at first */
	if (script) {
		err = TSVGImageMaker_ScriptPostUIEvent(self, script, in_evt);
	} else {
		err = SLIM_E_NOTFOUND;
	}

	if (SLIM_E_NOTFOUND == err) {
		ok = TSVGMessageQueue_Post_NotifyUIEvent(self->fQueue, in_evt);
		err = ok ? SLIM_E_OK : SLIM_E_NOMEM;
	}

	return err;
}

static slim_pix
TSVGImageMaker_FirstListenerItem(TSVGImageMaker *self, slim_pix in_disp)
{
	slim_pix pix_fl;
	TSVGListenerBag *bag;

	pix_fl = TSVGDisplay_ItemListener(&self->fDisplay, in_disp);
	if (slim_pix_nil == pix_fl) {
		return slim_pix_nil;
	}

	bag = TSVGImageMaker_ListenerBag(self);
	return TSVGListenerBag_FirstItem(bag, pix_fl);
}

static slim_pix
TSVGImageMaker_FindFocusableDisplayItem(TSVGImageMaker *self,TSVGDocument *in_doc, slim_pix in_box_pix)
{
	slim_pix bind;

	bind = TSVGDocument_BoxEditorElement(in_doc, in_box_pix);
	if (slim_pix_nil != bind) {
		slim_pix ditem, prev_ditem;
		/* 
		 * When <a> as which two or more <use> is the same is indicated, focused first described <use>.
		 * Display Item from TSVGDisplay_BindFirstItem(),  indicated last described <use>.
		 * To get Display Item of first described <use> that the following processing.  
		 */
		ditem = TSVGDisplay_BindFirstItem(&(self->fDisplay), bind);
		if (slim_pix_nil == ditem) {
			return slim_pix_nil;
		}

		do {
			prev_ditem = ditem;
			ditem = TSVGDisplay_BindNextItem(&(self->fDisplay), bind, ditem);
		} while (slim_pix_nil != ditem);

		ditem = prev_ditem;

		if (TSVGDisplay_IsFocusable(&(self->fDisplay), ditem)) {
			return ditem;
		}
	}
	return slim_pix_nil;
}

slim_pix
TSVGImageMaker_FindFocusTargetByID(TSVGImageMaker *self, TSVGDocument *in_doc, slim_char *in_id, slim_int in_len)
{
	slim_pix bpix;

	bpix = TSVGDocument_FindElementByID(in_doc, in_id, in_len);
	if (slim_pix_nil == bpix) {
		SLIM_SVG_TRACE();
		return slim_pix_nil;
	}

	if (!TSVGDocument_IsElemFocusable(in_doc, bpix)) {
		return slim_pix_nil;
	}
	
	return TSVGImageMaker_FindFocusableDisplayItem(self, in_doc, bpix);
}

slim_pix
TSVGImageMaker_FindNextFocus(TSVGImageMaker *self, slim_pix in_focus)
{
	slim_pix pix_cur, pix_fli, dpix;
	TSVGListenerBag *bag;
	TSVGListenerItem *listener;
	TSVGDocument *doc;
	slim_offlen offlen;
	slim_char *s;
	slim_bool ok;
	TSVGKeywordInfo* info;

	pix_cur = in_focus;
	if (slim_pix_nil == in_focus) {
		dpix = TSVGDisplay_RootItem(&(self->fDisplay));
		if (!dpix) {
			SLIM_SVG_TRACE();
			return slim_pix_nil;
		}

		dpix = TSVGDisplay_FirstViewportItem(&(self->fDisplay), dpix);
		if (!dpix) {
			SLIM_SVG_TRACE();
			return slim_pix_nil;
		}

		if (TSVGDisplay_IsFocusable(&(self->fDisplay), dpix)) {
			return dpix;
		} else {
			pix_cur = dpix;
		}
	}

	pix_fli = TSVGImageMaker_FirstListenerItem(self, pix_cur); 
	if (slim_pix_nil == pix_fli) {
		return TSVGDisplay_NextFocus(&(self)->fDisplay, pix_cur);
	}
	
	bag = TSVGImageMaker_ListenerBag(self);
	listener = TSVGListenerBag_LockItem(bag, pix_fli);
	doc = (TSVGDocument *)listener->fOwner.fDocument;
	ok = TSVGDocument_BoxFindAttributeByTKID(doc, listener->fOwner.fBox, SLIM_TKID_SVGAT_nav_next, &offlen.off, &offlen.len);
	TSVGListenerBag_UnlockItem(bag, pix_fli);
	if (!ok) {
		return TSVGDisplay_NextFocus(&(self)->fDisplay, pix_cur);
	}

	s = TSVGDocument_LockContentString(doc, offlen.off);

	info = SVGKeywordInfo_CaseFindSS(s, offlen.len);
	if (info) {
		switch (info->fBase.fID) {
		case SLIM_TKID_SVGKW_auto:
			TSVGDocument_UnlockContentString(doc);
			return TSVGDisplay_NextFocus(&(self)->fDisplay, pix_cur);
		case SLIM_TKID_SVGKW_self:
			TSVGDocument_UnlockContentString(doc);
			return pix_cur;
		default:
			break;
		}
	}
	
	dpix = TSVGImageMaker_FindFocusTargetByID(self, doc, s, offlen.len);
	TSVGDocument_UnlockContentString(doc);
	if (slim_pix_nil == dpix) {
		return TSVGDisplay_NextFocus(&(self)->fDisplay, pix_cur);
	}
	return dpix;
}

slim_pix
TSVGImageMaker_FindPrevFocus(TSVGImageMaker *self, slim_pix in_focus)
{
	slim_pix pix_fli, dpix;
	TSVGListenerBag *bag;
	TSVGListenerItem *listener;
	TSVGDocument *doc;
	slim_offlen offlen;
	slim_char *s;
	slim_bool ok;
	TSVGKeywordInfo* info;

	if (slim_pix_nil == in_focus) {
		return TSVGDisplay_PrevFocus(&(self)->fDisplay, in_focus);
	}

	pix_fli = TSVGImageMaker_FirstListenerItem(self, in_focus); 
	if (slim_pix_nil == pix_fli) {
		return TSVGDisplay_PrevFocus(&(self)->fDisplay, in_focus);
	}
	
	bag = TSVGImageMaker_ListenerBag(self);
	listener = TSVGListenerBag_LockItem(bag, pix_fli);
	doc = (TSVGDocument *)listener->fOwner.fDocument;
	ok = TSVGDocument_BoxFindAttributeByTKID(doc, listener->fOwner.fBox, SLIM_TKID_SVGAT_nav_prev, &offlen.off, &offlen.len);
	TSVGListenerBag_UnlockItem(bag, pix_fli);
	if (!ok) {
		return TSVGDisplay_PrevFocus(&(self)->fDisplay, in_focus);
	}

	s = TSVGDocument_LockContentString(doc, offlen.off);

	info = SVGKeywordInfo_CaseFindSS(s, offlen.len);
	if (info) {
		switch (info->fBase.fID) {
		case SLIM_TKID_SVGKW_auto:
			TSVGDocument_UnlockContentString(doc);
			return TSVGDisplay_PrevFocus(&(self)->fDisplay, in_focus);
		case SLIM_TKID_SVGKW_self:
			TSVGDocument_UnlockContentString(doc);
			return in_focus;
		default:
			break;
		}
	}
	
	dpix = TSVGImageMaker_FindFocusTargetByID(self, doc, s, offlen.len);
	TSVGDocument_UnlockContentString(doc);
	if (slim_pix_nil == dpix) {
		return TSVGDisplay_PrevFocus(&(self)->fDisplay, in_focus);
	}
	return dpix;
}

slim_pix
TSVGImageMaker_Find8DirFocus(TSVGImageMaker *self, slim_pix in_focus, slim_int in_attr_id)
{
	slim_pix pix_fli, dpix;
	TSVGListenerBag *bag;
	TSVGListenerItem *listener;
	TSVGDocument *doc;
	slim_offlen offlen;
	slim_char *s;
	slim_bool ok;
	TSVGKeywordInfo* info;

	SLIM_ASSERT((SLIM_TKID_SVGAT_nav_up == in_attr_id)
		|| (SLIM_TKID_SVGAT_focusNorth == in_attr_id)
		|| (SLIM_TKID_SVGAT_nav_up_right == in_attr_id) 
		|| (SLIM_TKID_SVGAT_nav_right == in_attr_id) 
		|| (SLIM_TKID_SVGAT_focusEast == in_attr_id) 
		|| (SLIM_TKID_SVGAT_nav_down_right == in_attr_id) 
		|| (SLIM_TKID_SVGAT_nav_down == in_attr_id) 
		|| (SLIM_TKID_SVGAT_focusSouth == in_attr_id) 
		|| (SLIM_TKID_SVGAT_nav_down_left == in_attr_id) 
		|| (SLIM_TKID_SVGAT_nav_left == in_attr_id) 
		|| (SLIM_TKID_SVGAT_focusWest == in_attr_id) 
		|| (SLIM_TKID_SVGAT_nav_up_left == in_attr_id));

	if (slim_pix_nil == in_focus) {
		return slim_pix_nil;
	}

	pix_fli = TSVGImageMaker_FirstListenerItem(self, in_focus);
	if (slim_pix_nil == pix_fli) {
		return in_focus;
	}
	
	bag = TSVGImageMaker_ListenerBag(self);
	listener = TSVGListenerBag_LockItem(bag, pix_fli);
	doc = (TSVGDocument *)listener->fOwner.fDocument;
	ok = TSVGDocument_BoxFindAttributeByTKID(doc, listener->fOwner.fBox, in_attr_id, &offlen.off, &offlen.len);
	if (!ok) {
		switch (in_attr_id) {
		case SLIM_TKID_SVGAT_nav_up:
			ok = TSVGDocument_BoxFindAttributeByTKID(doc, listener->fOwner.fBox, SLIM_TKID_SVGAT_focusNorth, &offlen.off, &offlen.len);
			break;
		case SLIM_TKID_SVGAT_nav_right:
			ok = TSVGDocument_BoxFindAttributeByTKID(doc, listener->fOwner.fBox, SLIM_TKID_SVGAT_focusEast, &offlen.off, &offlen.len);
			break;
		case SLIM_TKID_SVGAT_nav_down:
			ok = TSVGDocument_BoxFindAttributeByTKID(doc, listener->fOwner.fBox, SLIM_TKID_SVGAT_focusSouth, &offlen.off, &offlen.len);
			break;
		case SLIM_TKID_SVGAT_nav_left:
			ok = TSVGDocument_BoxFindAttributeByTKID(doc, listener->fOwner.fBox, SLIM_TKID_SVGAT_focusWest, &offlen.off, &offlen.len);
			break;
		case SLIM_TKID_SVGAT_nav_up_right:
		case SLIM_TKID_SVGAT_nav_down_right:
		case SLIM_TKID_SVGAT_nav_down_left:
		case SLIM_TKID_SVGAT_nav_up_left:
			ok = slim_false;
			break;
		default:
			SLIM_ASSERT(slim_false);
			ok = slim_false;
			break;
		}
	}
	TSVGListenerBag_UnlockItem(bag, pix_fli);
	if (!ok) {
		return in_focus;
	}
	
	s = TSVGDocument_LockContentString(doc, offlen.off);

	info = SVGKeywordInfo_CaseFindSS(s, offlen.len);
	if (info) {
		switch (info->fBase.fID) {
		case SLIM_TKID_SVGKW_auto:
		case SLIM_TKID_SVGKW_self:
			TSVGDocument_UnlockContentString(doc);
			return in_focus;
		default:
			break;
		}
	}

	dpix = TSVGImageMaker_FindFocusTargetByID(self, doc, s, offlen.len);
	TSVGDocument_UnlockContentString(doc);
	if (slim_pix_nil == dpix) {
		return in_focus;
	}
	return dpix;
}

slim_int
TSVGImageMaker_ActivateFocus(TSVGImageMaker *self, slim_pix in_focus)
{
	slim_pix pix_fl, pix_fli;
	TSVGListenerItem *listener;
	slim_int err = SLIM_E_OK;
	TSVGListenerBag *bag = TSVGImageMaker_ListenerBag(self);

	pix_fl = TSVGDisplay_ItemListener(&self->fDisplay, in_focus);
	if (slim_pix_nil == pix_fl) {
		err = SLIM_E_NOTFOUND;
		goto err_exit;
	}
	pix_fli = TSVGListenerBag_FirstItem(bag, pix_fl);
	for (; slim_pix_nil != pix_fli; pix_fli = TSVGListenerBag_NextItem(bag, pix_fli)) {
		listener = TSVGListenerBag_LockItem(bag, pix_fli);
		switch (listener->fType) {
		case SLIM_SVG_LISTENER_TYPE_A: {
			slim_bool ok;
			TRequestURLContext ctx;
			slim_offlen offlen;
			TSVGDocument *doc = (TSVGDocument *) listener->fOwner.fDocument;

			err = TSVGDocument_BoxCurrentHRef(doc, listener->fOwner.fBox, &offlen);
			if (SLIM_E_OK != err) {
				err = SLIM_E_OK;
				goto a_err_exit;
			}

			ctx = RequestURLContext_New(listener->fOwner.fDocument, listener->fOwner.fBox, SLIM_SVG_REQUEST_TYPE_ANCHOR);
			if (!ctx) {
				err = SLIM_E_NOMEM;
				goto a_err_exit;
			}

			ok = TSVGMessageQueue_Post_NotifyAnchorActivated(self->fQueue, RequestURLContext_Handle(ctx));
			TRequestURLContext_Release(ctx);

			if (!ok) {
				err = SLIM_E_NOMEM;
				goto a_err_exit;
			}

			err = SLIM_E_OK;
			break;

		a_err_exit:
			break;

		}
		case SLIM_SVG_LISTENER_TYPE_FOCUS:
			TSVGImageMaker_NotifyEventToTimingByBox(self, SLIM_SMIL_TIMING_REF_TYPE_ACTIVATEEVENT, (TSVGDocument *) listener->fOwner.fDocument, listener->fOwner.fBox);
			break;
		case SLIM_SVG_LISTENER_TYPE_DOM:
		case SLIM_SVG_LISTENER_TYPE_POINTER:
			err = SLIM_E_OK;
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_OK;
			break;
		}
		TSVGListenerBag_UnlockItem(bag, pix_fli);
	}

 err_exit:
	return err;
}

slim_pix
TSVGImageMaker_FindEventTarget(TSVGImageMaker *self, slim_pix in_disp_pix)
{
	TSVGDisplay *disp;
	slim_pix ret, item_pix, lis_pix;
	TSVGListenerBag *bag;
	TSVGListenerItem *item;

	disp = &self->fDisplay;
	bag = TSVGImageMaker_ListenerBag(self);
	lis_pix = TSVGDisplay_ItemListener(disp, in_disp_pix);
	SLIM_ASSERT_MSG(lis_pix, "this function only valid for the display item that has focus listener");
	item_pix = TSVGListenerBag_FirstItem(bag, lis_pix);
	SLIM_ASSERT(item_pix);
	item = TSVGListenerBag_LockItem(bag, item_pix);
	ret  = SVGDocument_ScopeBox(&(item->fOwner));
	TSVGListenerBag_UnlockItem(bag, item_pix);

	return ret;
}

static slim_bool
TSVGImageMaker_SanitizeDocAnimList(TSVGImageMaker *self)
{
	slim_bool ok;
	TDocAnimList list;

	/* sanitize : sort items by copying */
	ok = TDocAnimList_InitCopy(&list, self->fDocAnimList.fAllocator, &(self->fDocAnimList));
	if (!ok) {
		return slim_false;
	}

	TDocAnimList_Finalize(&(self->fDocAnimList));
	self->fDocAnimList = list;

	return slim_true;
}

static slim_int
TSVGImageMaker_ImmediateTime(TSVGImageMaker* self)
{
	if (TDocAnimList_IsActive(&(self->fDocAnimList))) {
		return SLIM_SVG_TICK_MIN(TDocAnimList_NextExpire(&(self->fDocAnimList)), TSVGImageMaker_GetCurrentTick(self));
	} else {
		return TSVGImageMaker_GetCurrentTick(self);
	}
}

slim_int
TSVGImageMaker_NotifyAccessKey(TSVGImageMaker* self, slim_char in_char)
{
	slim_bool found, ok;
	slim_pix  pix;
	slim_int  nexp;

	found = slim_false;
	nexp = TSVGImageMaker_ImmediateTime(self);
	pix = TDocAnimList_FirstItem(&self->fDocAnimList);
	while (pix) {
		slim_int err;
		TDocAnimItem *item;

		item = TDocAnimList_LockItem(&self->fDocAnimList, pix);
		err  = TSMILTimingManager_NotifyAccesskey(TSVGDocument_Timing(item->fDocument), in_char, TSVGImageMaker_GetCurrentDocTime(self, item->fDocument));
		if (SLIM_E_OK == err) {
			TDocAnimItem_Activate(item, nexp);
			found = slim_true;
		}
		TDocAnimList_UnlockItem(&self->fDocAnimList, pix);

		pix = TDocAnimList_Next(&self->fDocAnimList, pix);
	}

	if (!found) {
		return SLIM_E_NOTFOUND;
	}

	ok = TSVGImageMaker_SanitizeDocAnimList(self);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	if (TSVGImageMaker_ShouldReady(self)) {
		self->fState = SLIM_SVG_IMAGE_MAKER_STATE_READY;
	}

	return SLIM_E_OK;

}

enum {
	SLIM_SVG_ELEMENT_TOUCH_TYPE_BEGIN,
	SLIM_SVG_ELEMENT_TOUCH_TYPE_END,
	SLIM_SVG_ELEMENT_TOUCH_TYPES
};

static slim_int
TSVGImageMaker_TouchElement(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_pix, slim_int in_time, slim_int in_type)
{
	slim_pix pix;
	slim_int err;
	slim_bool ok;

	pix = TDocAnimList_FindByDocument(&(self->fDocAnimList), in_doc);
	if (pix) {
		slim_int doctime;
		TDocAnimItem *item;

		doctime = TSVGImageMaker_GetCurrentDocTime(self, in_doc);
		item = TDocAnimList_LockItem(&self->fDocAnimList, pix);		
		SLIM_ASSERT(in_doc == item->fDocument);

		switch (in_type) {
		case SLIM_SVG_ELEMENT_TOUCH_TYPE_BEGIN:
			err = TSMILTimingManager_ActivateItemByPix(TSVGDocument_Timing(in_doc), in_pix, doctime + in_time);
			break;
		case SLIM_SVG_ELEMENT_TOUCH_TYPE_END:
			err = TSMILTimingManager_DeactivateItemByPix(TSVGDocument_Timing(in_doc), in_pix, doctime + in_time);
			break;
		default:
			SLIM_ASSERT(slim_false);
			err = SLIM_E_INVAL;
			break;
		}

		if (SLIM_E_OK == err) {
			slim_int nexp;
			nexp = TSVGImageMaker_ImmediateTime(self);
			TDocAnimItem_Activate(item, nexp);
		}

		TDocAnimList_UnlockItem(&(self->fDocAnimList), pix);
	} else {
		SLIM_SVG_TRACE();
		err = SLIM_E_INVAL;
	}

	if (SLIM_E_OK != err) {
		return err;
	}

	ok = TSVGImageMaker_SanitizeDocAnimList(self);
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	if (TSVGImageMaker_ShouldReady(self)) {
		self->fState = SLIM_SVG_IMAGE_MAKER_STATE_READY;
	}

	return SLIM_E_OK;

}

static slim_int
TSVGImageMaker_TouchElementById(TSVGImageMaker* self, TSVGDocument* in_doc, slim_char* in_s, slim_int in_len, slim_int in_time, slim_int in_type)
{
	slim_pix t_pix;

	t_pix = TSMILTimingManager_FindItemByID(TSVGDocument_Timing(in_doc), in_s, in_len);
	if(slim_pix_nil == t_pix)
		return SLIM_E_NOTFOUND;
	return TSVGImageMaker_TouchElement(self, in_doc, t_pix, in_time, in_type);
}

static slim_int
TSVGImageMaker_TouchElementByBoxPix(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, slim_int in_time, slim_int in_type)
{
	TSVGBox *box;
	slim_int iret;
	box = TSVGDocument_LockBox(in_doc, in_box_pix);
	iret = TSVGImageMaker_TouchElement(self, in_doc, TSVGBox_AnimateTiming(box), in_time, in_type);
	TSVGDocument_UnlockBox(in_doc, in_box_pix);
	return iret;
}

slim_int
TSVGImageMaker_BeginElement(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, slim_int in_time)
{
	return TSVGImageMaker_TouchElementByBoxPix(self, in_doc, in_box_pix, in_time, SLIM_SVG_ELEMENT_TOUCH_TYPE_BEGIN);
}

slim_int
TSVGImageMaker_EndElement(TSVGImageMaker* self, TSVGDocument* in_doc, slim_pix in_box_pix, slim_int in_time)
{
	return TSVGImageMaker_TouchElementByBoxPix(self, in_doc, in_box_pix, in_time, SLIM_SVG_ELEMENT_TOUCH_TYPE_END);
}


slim_int
TSVGImageMaker_BeginElementById(TSVGImageMaker* self, TSVGDocument* in_doc, slim_char* in_s, slim_int in_len, slim_int in_time)
{
	return TSVGImageMaker_TouchElementById(self, in_doc, in_s, in_len, in_time, SLIM_SVG_ELEMENT_TOUCH_TYPE_BEGIN);
}

slim_int
TSVGImageMaker_EndElementById(TSVGImageMaker* self, TSVGDocument* in_doc, slim_char* in_s, slim_int in_len, slim_int in_time)
{
	return TSVGImageMaker_TouchElementById(self, in_doc, in_s, in_len, in_time, SLIM_SVG_ELEMENT_TOUCH_TYPE_END);
}

slim_int
TSVGImageMaker_SetURLFragment(TSVGImageMaker *self, TSVGDocument* in_doc, slim_char *in_s, slim_int in_len)
{
	/* TODO: check the element is animate or not */
	slim_int err;

	err = TSVGImageMaker_TouchElementById(self, in_doc, in_s, in_len, 0, SLIM_SVG_ELEMENT_TOUCH_TYPE_BEGIN);
	switch (err) {
	case SLIM_E_OK:
		return SLIM_E_OK;
	case SLIM_E_NOTFOUND:
		/* no associated id, but that has no problem... */
		SLIM_SVG_TRACE();
		return SLIM_E_OK;
	default:
		SLIM_SVG_TRACE();
		return err;
	}

}

#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */
