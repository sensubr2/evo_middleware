/*
	nf_meta_object.c
	Copyright(c) 1996-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/nf/metapack/metapack.h>

/*
 * MetaObject
 */

static void
iTMetaObject_TidyRequest(iTMetaObject *iself)
{
	if (iself->fRequest) {
		TContentRequest_Finalize(iself->fRequest);
		slim_memory_free(iself->fRequest);
		iself->fRequest = slim_nil;
	}
}

slim_bool
TMetaObject_CheckX(TMetaObject self, iTMetaObject *iself, slim_int in_which)
{
	slim_bool ok = slim_true;

	switch (in_which) {
	case SLIM_METAOBJ_CHECK_REQUESTED:
		if (iself->fState == SLIM_METAOBJ_STATE_WAITREQ)
			ok = slim_false;
		break;
	case SLIM_METAOBJ_CHECK_TYPEAVAIL:
		if (iself->fState == SLIM_METAOBJ_STATE_WAITREQ ||
			iself->fState == SLIM_METAOBJ_STATE_WAITTYPE)
			ok = slim_false;
		break;
	case SLIM_METAOBJ_CHECK_DONE:
		if (iself->fState == SLIM_METAOBJ_STATE_WAITREQ ||
			iself->fState == SLIM_METAOBJ_STATE_WAITTYPE ||
			iself->fState == SLIM_METAOBJ_STATE_WAITDONE)
			ok = slim_false;
		break;
	case SLIM_METAOBJ_CHECK_COMPLETE:
		if (iself->fState != SLIM_METAOBJ_STATE_COMPLETE)
			ok = slim_false;
		break;
	case SLIM_METAOBJ_CHECK_ABORTED:
		if (iself->fState != SLIM_METAOBJ_STATE_ABORTED)
			ok = slim_false;
		break;
	case SLIM_METAOBJ_CHECK_ERROR:
		if (iself->fState != SLIM_METAOBJ_STATE_ERROR)
			ok = slim_false;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	return ok;
}

SLIM_API slim_int
MetaObject_NewWithRequest(TMetaObjectClass *in_class, slim_char *in_url, slim_int in_url_len,
						  slim_int in_url_charset, slim_int in_req_flag, TURLString in_referer,
						  slim_opaque in_userdata, TMetaObject *out_obj)
{
	TMetaObject obj;
	iTMetaObject *iobj;
	TContentRequest *req;
	slim_int err;
	slim_bool ok;
	TURLString url;

	*out_obj = slim_nil;
	req = slim_memory_alloc(sizeof(TContentRequest));
	if (req == slim_nil) {
		return SLIM_E_NOMEM;
	}

	if(CharSetInfo_GetLangSet(in_url_charset) == SLIM_I18N_LANGSET_UNIVERSAL){
		in_url_charset = SLIM_CHARSET_UTF_8;
	}

	url = URLString_NewSS(in_url, in_url_len);
	if (url == slim_nil) {
		slim_memory_free(req);
		return SLIM_E_NOMEM;
	}

	err = TContentRequest_I18NInitializeUS(req, in_class->fContentClass, in_req_flag,
		SLIM_CONTENT_METHOD_GET, in_referer, url, in_url_charset, slim_nil);
	TURLString_Delete(url);
	if (err != SLIM_E_OK) {
		slim_memory_free(req);
		return err;
	}

	obj = MetaObject_New0(in_class->fInstanceSize);
	if (obj) {
		iobj = TMetaObject_Lock(obj);
		iobj->fClass = in_class;
		iobj->fFlag = SLIM_FLAG_NONE;
		iobj->fState = SLIM_METAOBJ_STATE_WAITREQ;
		iobj->fRequest = req;
		iobj->fUserData = in_userdata;
		ok = (*iobj->fClass->fInitProc)(obj, iobj, slim_nil);
		TMetaObject_Unlock(obj);
		if (!ok) {
			TMetaObject_Delete0(obj);
			obj = slim_nil;
		}
	}
	if (obj == slim_nil) {
		TContentRequest_Finalize(req);
		slim_memory_free(req);
		return SLIM_E_NOMEM;
	}
	*out_obj = obj;
	return SLIM_E_OK;
}

SLIM_API slim_int
MetaObject_NewWithContent(TMetaObjectClass *in_class, TContent in_content, slim_opaque in_userdata,
						  TMetaObject *out_obj)
{
	TMetaObject obj;
	iTMetaObject *iobj;
	slim_bool ok;

	*out_obj = slim_nil;
	obj = MetaObject_New0(in_class->fInstanceSize);
	if (obj == slim_nil)
		return SLIM_E_NOMEM;
	iobj = TMetaObject_Lock(obj);
	iobj->fClass = in_class;
	iobj->fFlag = SLIM_FLAG_NONE;
	iobj->fState = SLIM_METAOBJ_STATE_WAITTYPE;
	iobj->fRequest = slim_nil;
	iobj->fUserData = in_userdata;
	ok = (*iobj->fClass->fInitProc)(obj, iobj, in_content);
	TMetaObject_Unlock(obj);
	if (!ok) {
		TMetaObject_Delete0(obj);
		return SLIM_E_NOMEM;
	}
	*out_obj = obj;
	return SLIM_E_OK;
}

SLIM_API slim_int
TMetaObject_AddHTTPHeader(TMetaObject self, slim_char *in_name, slim_int in_name_len,
						  slim_char *in_value, slim_int in_value_len)
{
	iTMetaObject *iself;
	slim_int err;

	iself = TMetaObject_Lock(self);
	if (iself->fRequest == slim_nil) {
		err = SLIM_E_GENERIC;
	} else if (TContentRequest_AddHTTPHeader(iself->fRequest,
		in_name, in_name_len, in_value, in_value_len)) {
		err = SLIM_E_OK;
	} else {
		err = SLIM_E_NOMEM;
	}
	TMetaObject_Unlock(self);
	return err;
}

SLIM_API slim_int
TMetaObject_Progress(TMetaObject self, slim_int *out_sleep)
{
	iTMetaObject *iself;
	slim_int poll;

	iself = TMetaObject_Lock(self);
	poll = (*iself->fClass->fProgressProc)(self, iself, out_sleep);
	TMetaObject_Unlock(self);
	return poll;
}

SLIM_API void
TMetaObject_Abort(TMetaObject self)
{
	iTMetaObject *iself;

	iself = TMetaObject_Lock(self);
	(*iself->fClass->fAbortProc)(self, iself);
	TMetaObject_Unlock(self);
}

SLIM_API slim_bool
TMetaObject_CheckClass(TMetaObject self, slim_int in_classname)
{
	iTMetaObject *iself;
	slim_bool ok;

	iself = TMetaObject_Locate(self);
	if (iself->fClass->fCheckClassProc)
		ok = (*iself->fClass->fCheckClassProc)(in_classname);
	else
		ok = (in_classname == SLIM_METAOBJ_TYPE_OBJECT);
	TMetaObject_Unlocate(self);
	return ok;
}

SLIM_API slim_bool
TMetaObject_Check(TMetaObject self, slim_int in_which)
{
	iTMetaObject *iself;
	slim_bool ok;

	iself = TMetaObject_Locate(self);
	if (iself->fClass->fCheckProc)
		ok = (*iself->fClass->fCheckProc)(self, iself, in_which);
	else
		ok = TMetaObject_CheckX(self, iself, in_which);
	TMetaObject_Unlocate(self);
	return ok;
}

SLIM_API void
TMetaObject_Delete(TMetaObject self)
{
	iTMetaObject *iself;

	iself = TMetaObject_Lock(self);
	(*iself->fClass->fTidyProc)(self, iself);
	TMetaObject_Unlock(self);
	TMetaObject_Delete0(self);
}

SLIM_API slim_opaque
TMetaObject_UserData(TMetaObject self)
{
	iTMetaObject *iself;
	slim_opaque userdata;

	iself = TMetaObject_Locate(self);
	userdata = iself->fUserData;
	TMetaObject_Unlocate(self);
	return userdata;
}

/*
 * MetaObjectPool
 */

SLIM_API TMetaObject
TMetaObjectPool_GetMetaObject(TMetaObjectPool *self, slim_pix in_object_pix, slim_opaque *out_userdata)
{
	TMetaObjectPoolItem *item;
	TMetaObject obj;

	item = TMetaObjectPool_LocateItem(self, in_object_pix);
	obj = item->fMetaObject;
	if (out_userdata)
		*out_userdata = item->fUserData;
	TMetaObjectPool_UnlocateItem(self, in_object_pix);
	return obj;
}

SLIM_API void
TMetaObjectPool_RemoveMetaObject(TMetaObjectPool *self, slim_pix in_object_pix)
{
	TMetaObject obj;

	obj = TMetaObjectPool_GetMetaObject(self, in_object_pix, slim_nil);
	TMetaObject_Delete(obj);
	TMetaObjectPool_RemoveItem(self, in_object_pix);
	self->fMetaObjects--;
}

SLIM_API slim_bool
TMetaObjectPool_Initialize(TMetaObjectPool *self, TBrowser *in_browser)
{
	self->fContentClass = &in_browser->fContentClass;
	self->fArena = &in_browser->fDataArena;
	self->fMetaObjects = 0;
	self->fMetaObjectList = TMetaObjectPool_NewItem(self, 1);
	if (self->fMetaObjectList == slim_pix_nil)
		return slim_false;
	return slim_true;
}

SLIM_API void
TMetaObjectPool_Finalize(TMetaObjectPool *self)
{
	slim_pix pix, next_pix;

	pix = TMetaObjectPool_FirstObjectPix(self);
	while (pix) {
		next_pix = TMetaObjectPool_NextObjectPix(self, pix);
		TMetaObjectPool_RemoveMetaObject(self, pix);
		pix = next_pix;
	}
	SLIM_ASSERT(TMetaObjectPool_MetaObjects(self) == 0);
	TMetaObjectPool_RemoveItem(self, self->fMetaObjectList);
}

SLIM_API slim_pix
TMetaObjectPool_FirstObjectPix(TMetaObjectPool *self)
{
	return TDataArena_FirstChild(TMetaObjectPool_Arena(self), self->fMetaObjectList);
}

SLIM_API slim_pix
TMetaObjectPool_LastObjectPix(TMetaObjectPool *self)
{
	return TDataArena_LastChild(TMetaObjectPool_Arena(self), self->fMetaObjectList);
}

SLIM_API slim_pix
TMetaObjectPool_NextObjectPix(TMetaObjectPool *self, slim_pix in_object_pix)
{
	return TDataArena_NextItem(TMetaObjectPool_Arena(self), in_object_pix);
}

SLIM_API slim_pix
TMetaObjectPool_PrevObjectPix(TMetaObjectPool *self, slim_pix in_object_pix)
{
	return TDataArena_PrevItem(TMetaObjectPool_Arena(self), in_object_pix);
}

slim_pix
TMetaObjectPool_NthObjectPix(TMetaObjectPool *self, slim_int in_nth)
{
	slim_pix pix;

	pix = TMetaObjectPool_FirstObjectPix(self);
	while (pix && in_nth > 0) {
		pix = TMetaObjectPool_NextObjectPix(self, pix);
		in_nth--;
	}
	return pix;
}

SLIM_API slim_int
TMetaObjectPool_RequestMetaObject(TMetaObjectPool *self, TMetaObjectClass *in_class,
								  slim_char *in_url, slim_int in_url_len, slim_int in_url_charset,
								  slim_int in_req_flag, TURLString in_referer,
								  slim_opaque in_userdata, slim_pix *out_object_pix)
{
	TMetaObjectPoolItem *item;
	TMetaObject obj;
	slim_int err;
	slim_pix pix;

	*out_object_pix = slim_pix_nil;

	pix = TMetaObjectPool_NewItem(self, sizeof(TMetaObjectPoolItem));
	if (pix == slim_pix_nil)
		return SLIM_E_NOMEM;

	err = MetaObject_NewWithRequest(in_class, in_url, in_url_len, in_url_charset,
		in_req_flag, in_referer, (slim_opaque)pix, &obj);
	if (err != SLIM_E_OK) {
		TMetaObjectPool_RemoveItem(self, pix);
		return err;
	}
	item = TMetaObjectPool_LocateItem(self, pix);
	item->fMetaObject = obj;
	item->fUserData = in_userdata;
	TMetaObjectPool_UnlocateItem(self, pix);
	TMetaObjectPool_ChainLast(self, pix);

	*out_object_pix = pix;
	self->fMetaObjects++;
	return SLIM_E_OK;
}

SLIM_API slim_int
TMetaObjectPool_AppendMetaObject(TMetaObjectPool *self, TMetaObjectClass *in_class,
								 TContent in_content, slim_opaque in_userdata, slim_pix *out_object_pix)
{
	TMetaObjectPoolItem *item;
	TMetaObject obj;
	slim_int err;
	slim_pix pix;

	*out_object_pix = slim_pix_nil;

	pix = TMetaObjectPool_NewItem(self, sizeof(TMetaObjectPoolItem));
	if (pix == slim_pix_nil)
		return SLIM_E_NOMEM;

	err = MetaObject_NewWithContent(in_class, in_content, (slim_opaque)pix, &obj);
	if (err != SLIM_E_OK) {
		TMetaObjectPool_RemoveItem(self, pix);
		return err;
	}
	item = TMetaObjectPool_LocateItem(self, pix);
	item->fMetaObject = obj;
	item->fUserData = in_userdata;
	TMetaObjectPool_UnlocateItem(self, pix);
	TMetaObjectPool_ChainLast(self, pix);

	*out_object_pix = pix;
	self->fMetaObjects++;
	return SLIM_E_OK;
}

SLIM_API slim_int
TMetaObjectPool_RedirectMetaObject(TMetaObjectPool *self, slim_pix in_object_pix,
								   TMetaObjectClass *in_class, slim_char *in_url, slim_int in_url_len,
								   slim_int in_url_charset, slim_int in_req_flag, TURLString in_referer)
{
	TMetaObjectPoolItem *item;
	TMetaObject obj;
	slim_int err;

	err = MetaObject_NewWithRequest(in_class, in_url, in_url_len, in_url_charset,
		in_req_flag, in_referer, (slim_opaque)in_object_pix, &obj);
	if (err != SLIM_E_OK)
		return err;

	item = TMetaObjectPool_LockItem(self, in_object_pix);
	TMetaObject_Delete(item->fMetaObject);
	item->fMetaObject = obj;
	TMetaObjectPool_UnlockItem(self, in_object_pix);

	return SLIM_E_OK;
}

SLIM_API slim_int
TMetaObjectPool_ReplaceMetaObject(TMetaObjectPool *self, slim_pix in_object_pix,
								  TMetaObjectClass *in_class, TContent in_content)
{
	TMetaObjectPoolItem *item;
	TMetaObject obj;
	slim_int err;

	err = MetaObject_NewWithContent(in_class, in_content, (slim_opaque)in_object_pix, &obj);
	if (err != SLIM_E_OK)
		return err;

	item = TMetaObjectPool_LockItem(self, in_object_pix);
	TMetaObject_Delete(item->fMetaObject);
	item->fMetaObject = obj;
	TMetaObjectPool_UnlockItem(self, in_object_pix);

	return SLIM_E_OK;
}

SLIM_API void
TMetaObjectPool_ReplaceUserData(TMetaObjectPool *self, slim_pix in_object_pix, slim_opaque in_userdata)
{
	TMetaObjectPoolItem *item;

	item = TMetaObjectPool_LocateItem(self, in_object_pix);
	item->fUserData = in_userdata;
	TMetaObjectPool_UnlocateItem(self, in_object_pix);
}

/*
 * MetaContent
 */

slim_bool
TMetaContent_Init(TMetaObject in_self, iTMetaObject *in_iself, TContent in_content)
{
	iTMetaContent *iself = (iTMetaContent *)in_iself;

	iself->fContent = in_content;
	return slim_true;
}

void
TMetaContent_Tidy(TMetaObject in_self, iTMetaObject *in_iself)
{
	iTMetaContent *iself = (iTMetaContent *)in_iself;

	iTMetaObject_TidyRequest(in_iself);
	if (iself->fContent) {
		TContent_Close(iself->fContent);
		iself->fContent = slim_nil;
	}
}

slim_int
TMetaContent_ProgressX(TMetaObject in_self, iTMetaObject *in_iself, slim_int *out_sleep)
{
	iTMetaContent *iself = (iTMetaContent *)in_iself;
	slim_int err, poll;
	slim_bool requested = slim_false;

	*out_sleep = SLIM_INT_MAX;
	switch (iself->fState) {
	case SLIM_METAOBJ_STATE_WAITREQ:
		err = Content_Open(iself->fClass->fContentClass, iself->fRequest, &iself->fContent);
		iTMetaObject_TidyRequest(in_iself);
		if (err != SLIM_E_OK) {
			iself->fState = SLIM_METAOBJ_STATE_ERROR;
			poll = SLIM_POLL_ERROR;
			break;
		}
		requested = slim_true;
		iself->fState = SLIM_METAOBJ_STATE_WAITTYPE;
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITTYPE:
		if (TContent_CheckDone(iself->fContent) ||
			(TContent_SpecFlag(iself->fContent) & SLIM_CONTENT_AVAILMASK) == SLIM_CONTENT_AVAILMASK) {
			iself->fState = SLIM_METAOBJ_STATE_WAITDONE;
			/* fall through */
		} else {
			if (requested)
				*out_sleep = 0;
			poll = SLIM_POLL_CONTINUE;
			break;
		}
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITDONE:
		if (requested)
			*out_sleep = 0;
		if (!TContent_CheckDone(iself->fContent)) {
			poll = SLIM_POLL_CONTINUE;
		} else {
			poll = SLIM_POLL_DONE;
			if (TContent_IsError(iself->fContent)) {
				iself->fState = SLIM_METAOBJ_STATE_ERROR;
			} else if (TContent_IsAbort(iself->fContent)) {
				iself->fState = SLIM_METAOBJ_STATE_ABORTED;
			} else {
				iself->fState = SLIM_METAOBJ_STATE_COMPLETE;
			}
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_METAOBJ_STATE_COMPLETE:
	case SLIM_METAOBJ_STATE_ABORTED:
	case SLIM_METAOBJ_STATE_ERROR:
		poll = SLIM_POLL_DONE;
		break;
	}
	return poll;
}

void
TMetaContent_AbortX(TMetaObject in_self, iTMetaObject *in_iself)
{
	iTMetaContent *iself = (iTMetaContent *)in_iself;

	switch (iself->fState) {
	case SLIM_METAOBJ_STATE_WAITDONE:
	case SLIM_METAOBJ_STATE_WAITTYPE:
		TContent_Abort(iself->fContent);
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITREQ:
		iTMetaObject_TidyRequest(in_iself);
		iself->fState = SLIM_METAOBJ_STATE_ABORTED;
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_METAOBJ_STATE_COMPLETE:
	case SLIM_METAOBJ_STATE_ABORTED:
	case SLIM_METAOBJ_STATE_ERROR:
		break;
	}
}

static slim_bool
MetaContent_CheckClassX(slim_int in_classname)
{
	switch (in_classname) {
	case SLIM_METAOBJ_TYPE_OBJECT:
	case SLIM_METAOBJ_TYPE_CONTENT:
		return slim_true;
	default:
		return slim_false;
	}
}

SLIM_API slim_bool
MetaContent_Initialize(TMetaContentClass *in_class, TBrowser *in_browser)
{
	in_class->fInstanceSize = sizeof(iTMetaContent);
	in_class->fType = SLIM_METAOBJ_TYPE_CONTENT;
	in_class->fContentClass = &in_browser->fContentClass;
	in_class->fArena = &in_browser->fDataArena;
	in_class->fInitProc = TMetaContent_Init;
	in_class->fTidyProc = TMetaContent_Tidy;
	in_class->fProgressProc = TMetaContent_ProgressX;
	in_class->fAbortProc = TMetaContent_AbortX;
	in_class->fCheckClassProc = MetaContent_CheckClassX;
	in_class->fCheckProc = slim_nil;
	in_class->fProcessorRoot = TDataArena_NewItem(in_class->fArena, 1);
	if (in_class->fProcessorRoot == slim_pix_nil)
		return slim_false;
	return slim_true;
}

SLIM_API void
MetaContent_Finalize(TMetaContentClass *in_class)
{
	TDataArena_RemoveItem(in_class->fArena, in_class->fProcessorRoot);
}

SLIM_API TContent
TMetaContent_Content(TMetaContent self)
{
	iTMetaContent *iself;
	TContent cont;

	iself = TMetaContent_Locate(self);
	cont = iself->fContent;
	TMetaContent_Unlocate(self);
	return cont;
}

SLIM_API slim_int
TMetaContent_ContentType(TMetaContent self)
{
	TContent content;

	content = TMetaContent_Content(self);
	if (content == slim_nil)
		return SLIM_MIME_UNCERTAIN;
	return TContent_ContentType(content);
}

SLIM_API slim_int
TMetaContent_HeaderMIMEType(TMetaContent self)
{
	TContent content;

	content = TMetaContent_Content(self);
	if (content == slim_nil)
		return SLIM_MIME_UNCERTAIN;
	return TContent_HeaderMIMEType(content);
}

SLIM_API TString
TMetaContent_ContentDate(TMetaContent self)
{
	TContent content;

	content = TMetaContent_Content(self);
	if (content == slim_nil)
		return slim_nil;
	return TContentSpec_ValidatorDate(TContent_ContentSpec(content));
}

SLIM_API TString
TMetaContent_ContentETag(TMetaContent self)
{
	TContent content;

	content = TMetaContent_Content(self);
	if (content == slim_nil)
		return slim_nil;
	return TContentSpec_ValidatorETag(TContent_ContentSpec(content));
}

/*
 * MetaDocument
 */

#ifdef SLIM_CONFIG_USE_FEED
static slim_bool
NullPageMaker_NotifyStart(TNetDoc *in_netdoc)
{
	return slim_true;
}
#endif

#ifdef SLIM_CONFIG_USE_RSS
static slim_bool
RSSTransformer_NotifyStart_NF(TNetDoc *in_netdoc)
{
	slim_bool ok;

	if (in_netdoc->fNext == slim_nil) {
		ok = TNetDocChain_Start(in_netdoc->fNetDocChain, in_netdoc->fContent,
			&((TFeedDocEvaluator *)in_netdoc->fEvaluator)->fTransformationEvaluator.fBase);
		if (!ok)
			return slim_false;
	}

	return slim_true;
}

static slim_bool
TMetaDocument_DeteremineUseRSSEvaluator(TMetaDocument self, iTMetaDocument *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_APPLICATION_RSS);
}

#ifdef SLIM_CONFIG_USE_RDF
static slim_bool
TMetaDocument_DeteremineUseRDFEvaluator(TMetaDocument self, iTMetaDocument *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_APPLICATION_RDF);
}
#endif
#endif

#ifdef SLIM_CONFIG_USE_ATOM
static slim_bool
AtomTransformer_NotifyStart_NF(TNetDoc *in_netdoc)
{
	slim_bool ok;

	if (in_netdoc->fNext == slim_nil) {
		ok = TNetDocChain_Start(in_netdoc->fNetDocChain, in_netdoc->fContent,
			&((TFeedDocEvaluator *)in_netdoc->fEvaluator)->fTransformationEvaluator.fBase);
		if (!ok)
			return slim_false;
	}

	return slim_true;
}

static slim_bool
TMetaDocument_DeteremineUseAtomEvaluator(TMetaDocument self, iTMetaDocument *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_APPLICATION_ATOM);
}
#endif

slim_bool
TMetaDocument_Init(TMetaObject in_self, iTMetaObject *in_iself, TContent in_content)
{
	iTMetaDocument *iself = (iTMetaDocument *)in_iself;

	TMetaContent_Init(in_self, in_iself, in_content);
	TNetDocChain_Initialize(&iself->fNetDocChain, &iself->fClass->fNetDocChainClass);
	return slim_true;
}

void
TMetaDocument_Tidy(TMetaObject in_self, iTMetaObject *in_iself)
{
	iTMetaDocument *iself = (iTMetaDocument *)in_iself;

	TMetaContent_Tidy(in_self, in_iself);
	TNetDocChain_Tidy(&iself->fNetDocChain);
	TNetDocChain_Finalize(&iself->fNetDocChain);
}

slim_int
TMetaDocument_ProgressX(TMetaObject in_self, iTMetaObject *in_iself, slim_int *out_sleep)
{
	TMetaDocument self = (TMetaDocument)in_self;
	iTMetaDocument *iself = (iTMetaDocument *)in_iself;
	TNetDocEvaluator *evaluator;
	slim_int err, poll;
	slim_bool requested = slim_false;

	*out_sleep = SLIM_INT_MAX;
	switch (iself->fState) {
	case SLIM_METAOBJ_STATE_WAITREQ:
		err = Content_Open(iself->fClass->fContentClass, iself->fRequest, &iself->fContent);
		iTMetaObject_TidyRequest(in_iself);
		if (err != SLIM_E_OK) {
			iself->fState = SLIM_METAOBJ_STATE_ERROR;
			poll = SLIM_POLL_ERROR;
			break;
		}
		requested = slim_true;
		iself->fState = SLIM_METAOBJ_STATE_WAITTYPE;
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITTYPE:
		if (TContent_CheckDone(iself->fContent) ||
			(TContent_SpecFlag(iself->fContent) & SLIM_CONTENT_AVAILMASK) == SLIM_CONTENT_AVAILMASK) {
			evaluator = TMetaDocument_FindEvaluator(self, iself);
			if (evaluator == slim_nil) {
				TContent_Abort(iself->fContent);
				iself->fState = SLIM_METAOBJ_STATE_ABORTED;
				poll = SLIM_POLL_DONE;
				break;
			} else if (TNetDocChain_Start(&iself->fNetDocChain, iself->fContent, evaluator)) {
				iself->fState = SLIM_METAOBJ_STATE_WAITDONE;
				/* fall through */
			} else {
				TContent_Abort(iself->fContent);
				iself->fState = SLIM_METAOBJ_STATE_ERROR;
				poll = SLIM_POLL_ERROR;
				break;
			}
		} else {
			if (requested)
				*out_sleep = 0;
			poll = SLIM_POLL_CONTINUE;
			break;
		}			
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITDONE:
		if (requested)
			*out_sleep = 0;
		poll = TNetDocChain_Progress(&iself->fNetDocChain, out_sleep);
		if (poll == SLIM_POLL_DONE) {
			if (TContent_IsError(iself->fContent))
				iself->fState = SLIM_METAOBJ_STATE_ERROR;
			else if (TContent_IsAbort(iself->fContent))
				iself->fState = SLIM_METAOBJ_STATE_ABORTED;
			else
				iself->fState = SLIM_METAOBJ_STATE_COMPLETE;
		} else if (poll == SLIM_POLL_ERROR) {
			TContent_Abort(iself->fContent);
			iself->fState = SLIM_METAOBJ_STATE_ERROR;
		} else {
			*out_sleep = 0;
		}
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_METAOBJ_STATE_COMPLETE:
	case SLIM_METAOBJ_STATE_ABORTED:
	case SLIM_METAOBJ_STATE_ERROR:
		poll = SLIM_POLL_DONE;
		break;
	}
	return poll;
}

void
TMetaDocument_AbortX(TMetaObject in_self, iTMetaObject *in_iself)
{
	iTMetaDocument *iself = (iTMetaDocument *)in_iself;

	switch (iself->fState) {
	case SLIM_METAOBJ_STATE_WAITDONE:
		TNetDocChain_Abort(&iself->fNetDocChain);
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITTYPE:
		TContent_Abort(iself->fContent);
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITREQ:
		iTMetaObject_TidyRequest(in_iself);
		iself->fState = SLIM_METAOBJ_STATE_ABORTED;
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_METAOBJ_STATE_COMPLETE:
	case SLIM_METAOBJ_STATE_ABORTED:
	case SLIM_METAOBJ_STATE_ERROR:
		break;
	}
}

static slim_bool
MetaDocument_CheckClassX(slim_int in_classname)
{
	switch (in_classname) {
	case SLIM_METAOBJ_TYPE_OBJECT:
	case SLIM_METAOBJ_TYPE_CONTENT:
	case SLIM_METAOBJ_TYPE_DOCUMENT:
		return slim_true;
	default:
		return slim_false;
	}
}

TNetDocEvaluator *
TMetaDocument_FindEvaluator(TMetaDocument self, iTMetaDocument *iself)
{
	TNetDocEvaluator *evaluator = slim_nil;
	TMetaDocEvaluatorSpec *meta_evaluator_spec;
	slim_pix pix;

	pix = TDataArena_FirstChild(iself->fClass->fArena, iself->fClass->fProcessorRoot);
	while (pix) {
		meta_evaluator_spec = TDataArena_LocateItem(iself->fClass->fArena, pix);
		if ((*meta_evaluator_spec->fDetermineProc)(self, iself))	/* should be locate-safe */
			evaluator = &meta_evaluator_spec->fEvaluator->fBase;
		TDataArena_UnlocateItem(iself->fClass->fArena, pix);
		if (evaluator != slim_nil)
			return evaluator;
		pix = TDataArena_NextItem(iself->fClass->fArena, pix);
	}
	return slim_nil;
}

SLIM_API slim_bool
MetaDocument_Initialize(TMetaDocumentClass *in_class, TBrowser *in_browser)
{
	in_class->fInstanceSize = sizeof(iTMetaDocument);
	in_class->fType = SLIM_METAOBJ_TYPE_DOCUMENT;
	in_class->fContentClass = &in_browser->fContentClass;
	in_class->fArena = &in_browser->fDataArena;
	in_class->fInitProc = TMetaDocument_Init;
	in_class->fTidyProc = TMetaDocument_Tidy;
	in_class->fProgressProc = TMetaDocument_ProgressX;
	in_class->fAbortProc = TMetaDocument_AbortX;
	in_class->fCheckClassProc = MetaDocument_CheckClassX;
	in_class->fCheckProc = slim_nil;

	NetDoc_Initialize(&in_class->fNetDocClass, slim_nil, 0, in_browser,
		&in_browser->fPageOutlineClass, &in_browser->fContentClass, &in_browser->fContentDeterminerClass);
	NetDocChain_Initialize(&in_class->fNetDocChainClass, &in_class->fNetDocClass);

	in_class->fProcessorRoot = TDataArena_NewItem(in_class->fArena, 1);
	if (in_class->fProcessorRoot == slim_pix_nil)
		return slim_false;
	return slim_true;
}

SLIM_API void
MetaDocument_Finalize(TMetaDocumentClass *in_class)
{
	TMetaDocEvaluatorSpec *meta_evaluator_spec;
	slim_pix pix, next_pix;

	NetDocChain_Finalize(&in_class->fNetDocChainClass);
	NetDoc_Finalize(&in_class->fNetDocClass);

	pix = TDataArena_FirstChild(in_class->fArena, in_class->fProcessorRoot);
	while (pix) {
		next_pix = TDataArena_NextItem(in_class->fArena, pix);
		meta_evaluator_spec = TDataArena_LocateItem(in_class->fArena, pix);
		if (meta_evaluator_spec->fTidyProc)
			(*meta_evaluator_spec->fTidyProc)(meta_evaluator_spec);	/* should be locate-safe */
		TDataArena_UnlocateItem(in_class->fArena, pix);
		TDataArena_RemoveItem(in_class->fArena, pix);
		pix = next_pix;
	}
	TDataArena_RemoveItem(in_class->fArena, in_class->fProcessorRoot);
}

void
TMetaDocEvaluatorSpec_Tidy(TMetaDocEvaluatorSpec *self)
{
	if (self->fEvaluator) {
		slim_memory_free(self->fEvaluator);
		self->fEvaluator = slim_nil;
	}
}

slim_pix
MetaDocument_RegisterEvaluatorX(TMetaDocumentClass *in_class,
								slim_int in_spec_size, slim_int in_evaluator_size,
								TContentParserClass *in_parser_class,
								TNetDocProcessorClass *in_processor_class,
								TMetaDocument_DetermineUseEvaluatorProc in_determine_proc,
								TMetaDocEvaluatorSpec_TidyProc in_tidy_proc)
{
	TMetaDocEvaluator *meta_evaluator;
	TMetaDocEvaluatorSpec *meta_evaluator_spec;
	slim_pix pix;

	meta_evaluator = slim_memory_alloc(in_evaluator_size);
	if (meta_evaluator == slim_nil)
		return slim_pix_nil;

	meta_evaluator->fBase.fContentParserClass = in_parser_class;
	meta_evaluator->fBase.fNetDocProcessorClass = &meta_evaluator->fProcessorClass;
	meta_evaluator->fProcessorClass.fStartProc = in_processor_class->fStartProc;
	meta_evaluator->fProcessorClass.fItemSizeProc = in_processor_class->fItemSizeProc;

	pix = TDataArena_NewItem(in_class->fArena, in_spec_size);
	if (pix == slim_pix_nil) {
		slim_memory_free(meta_evaluator);
		return slim_pix_nil;
	}

	meta_evaluator_spec = TDataArena_LocateItem(in_class->fArena, pix);
	meta_evaluator_spec->fEvaluator = meta_evaluator;
	meta_evaluator_spec->fDetermineProc = in_determine_proc;
	if (in_tidy_proc) {
		meta_evaluator_spec->fTidyProc = in_tidy_proc;
	} else {
		meta_evaluator_spec->fTidyProc = TMetaDocEvaluatorSpec_Tidy;
	}
	TDataArena_UnlocateItem(in_class->fArena, pix);
	TDataArena_ChainChildFirst(in_class->fArena, in_class->fProcessorRoot, pix);
	return pix;
}

#ifdef SLIM_CONFIG_USE_FEED
slim_pix
MetaDocument_RegisterFeedEvaluatorX(TMetaDocumentClass *in_class,
									slim_int in_spec_size, slim_int in_evaluator_size,
									TContentParserClass *in_parser_class,
									TContentParserClass *in_transformer_class,
									TNetDocProcessorClass *in_transformer_processor_class,
									TNetDocProcessorClass *in_final_processor_class,
									TMetaDocument_DetermineUseEvaluatorProc in_determine_proc,
									TMetaDocEvaluatorSpec_TidyProc in_tidy_proc)
{
	TMetaDocEvaluatorSpec *meta_evaluator_spec;
	TMetaDocEvaluator *trans_evaluator;
	slim_pix pix;

	pix = MetaDocument_RegisterEvaluatorX(in_class, in_spec_size, in_evaluator_size,
		in_parser_class, in_transformer_processor_class, in_determine_proc, in_tidy_proc);
	if (pix == slim_pix_nil)
		return slim_pix_nil;

	meta_evaluator_spec = TDataArena_LocateItem(in_class->fArena, pix);
	trans_evaluator = &((TFeedDocEvaluator *)(meta_evaluator_spec->fEvaluator))->fTransformationEvaluator;

	trans_evaluator->fBase.fContentParserClass = in_transformer_class;
	trans_evaluator->fBase.fNetDocProcessorClass = &trans_evaluator->fProcessorClass;
	if (in_final_processor_class) {
		trans_evaluator->fProcessorClass.fStartProc = in_final_processor_class->fStartProc;
		trans_evaluator->fProcessorClass.fItemSizeProc = in_final_processor_class->fItemSizeProc;
	} else {
		MetaPageMaker_InitNetDocProcessor(&trans_evaluator->fProcessorClass);
		trans_evaluator->fProcessorClass.fStartProc = NullPageMaker_NotifyStart;
	}
	TDataArena_UnlocateItem(in_class->fArena, pix);
	TDataArena_ChainChildFirst(in_class->fArena, in_class->fProcessorRoot, pix);
	return pix;
}

SLIM_API slim_bool
MetaDocument_RegisterStandardFeeds(TMetaDocumentClass *in_class, TBrowser *in_browser)
{
	TNetDocProcessorClass dummy_processor_class;
	slim_pix pix;
	slim_bool ok = slim_true;

#ifdef SLIM_CONFIG_USE_ATOM
	AtomTransformer_InitNetDocProcessor(&dummy_processor_class);
	dummy_processor_class.fStartProc = AtomTransformer_NotifyStart_NF;
	if (ok) {
		pix = MetaDocument_RegisterFeedEvaluator(in_class,
			&in_browser->fAtomParserClass, &in_browser->fAtomTransformerClass,
			&dummy_processor_class, TMetaDocument_DeteremineUseAtomEvaluator);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_RSS
	RSSTransformer_InitNetDocProcessor(&dummy_processor_class);
	dummy_processor_class.fStartProc = RSSTransformer_NotifyStart_NF;
#ifdef SLIM_CONFIG_USE_RDF
	if (ok) {
		pix = MetaDocument_RegisterFeedEvaluator(in_class,
			&in_browser->fRDFParserClass, &in_browser->fRSSTransformerClass,
			&dummy_processor_class, TMetaDocument_DeteremineUseRDFEvaluator);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
	if (ok) {
		pix = MetaDocument_RegisterFeedEvaluator(in_class,
			&in_browser->fRSSParserClass, &in_browser->fRSSTransformerClass,
			&dummy_processor_class, TMetaDocument_DeteremineUseRSSEvaluator);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
	return ok;
}
#endif

SLIM_API slim_int
TMetaDocument_Charset(TMetaDocument self)
{
	iTMetaDocument *iself;
	slim_int chset;

	iself = TMetaDocument_Locate(self);
	if (iself->fNetDocChain.fLastNetDoc)
		chset = TPageOutline_ContentStringCharSet(&iself->fNetDocChain.fLastNetDoc->fPageOutline);
	else
		chset = SLIM_CHARSET_UNCERTAIN;
	TMetaDocument_Unlocate(self);
	return chset;
}

SLIM_API slim_int
TMetaDocument_OriginalCharset(TMetaDocument self)
{
	iTMetaDocument *iself;
	slim_int chset;

	iself = TMetaDocument_Locate(self);
	if (iself->fNetDocChain.fLastNetDoc)
		chset = TPageOutline_OriginalCharSet(&iself->fNetDocChain.fLastNetDoc->fPageOutline);
	else
		chset = SLIM_CHARSET_UNCERTAIN;
	TMetaDocument_Unlocate(self);
	return chset;
}

#ifdef SLIM_CONFIG_USE_FEED
static slim_pix
TMetaDocument_SearchItemPix(TMetaDocument self, slim_pix in_parent_item_pix, slim_pix in_prev_item_pix,
							slim_int in_incl_flag, slim_int in_excl_flag)
{
	iTMetaDocument *iself;
	TPageOutline *outline;
	TPageOutlineTraverse trav;
	TOutlineItem *item;
	TOutlineItem_Element *element;
	TMetaBox_ItemElement *item_elem;
	TxxMLElementInfo *info;
	slim_split_ss ss;
	slim_int dir;
	slim_pix root_pix, pix, found_pix = slim_pix_nil;

	iself = TMetaDocument_Locate(self);
	if (iself->fNetDocChain.fLastNetDoc) {
		outline = &iself->fNetDocChain.fLastNetDoc->fPageOutline;
		root_pix = TPageOutline_Root(outline);
		TPageOutlineTraverse_Initialize(&trav, in_prev_item_pix ? in_prev_item_pix : root_pix, SLIM_DOWN);
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		while (found_pix == slim_pix_nil) {
			if (TPageOutlineTraverse_Visited(&trav, root_pix, SLIM_UP))
				break;
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
			if (dir == SLIM_UP)
				continue;
			item = TPageOutline_LocateItem(outline, pix);
			if (TOutlineItem_IsMetaElement(item)) {
				info = TOutlineItem_GetMetaElementInfoX(item, &ss);
				element = (TOutlineItem_Element *)item;
				switch (info->fBase.fID) {
				case SLIM_TKID_METAEL_ITEM:
					item_elem = (TMetaBox_ItemElement *)element;
					if (item_elem->fParentItemPix == in_parent_item_pix &&
						(item_elem->fFlag & in_incl_flag) == in_incl_flag &&
						(item_elem->fFlag & in_excl_flag) == SLIM_FLAG_NONE)
						found_pix = pix;
					break;
				default:
					break;
				}
			}
			TPageOutline_UnlocateItem(outline, pix);
		}
	}
	TMetaDocument_Unlocate(self);
	return found_pix;
}

static slim_pix
TMetaDocument_SearchNextElement(TMetaDocument self, slim_pix in_item_pix,
								slim_int in_id, slim_int in_type,
								slim_pix in_prev_elem_pix,
								TPageOutline **out_outline)
{
	iTMetaDocument *iself;
	TPageOutline *outline;
	TPageOutlineTraverse trav;
	TOutlineItem *item;
	TOutlineItem_Element *element;
	TxxMLElementInfo *info;
	slim_split_ss ss;
	slim_int dir;
	slim_pix pix, found_pix = slim_pix_nil;

	iself = TMetaDocument_Lock(self);
	if (iself->fNetDocChain.fLastNetDoc) {
		outline = &iself->fNetDocChain.fLastNetDoc->fPageOutline;
		*out_outline = outline;
		if (in_prev_elem_pix) {
			TPageOutlineTraverse_Initialize(&trav, in_prev_elem_pix, SLIM_DOWN);
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		} else {
			TPageOutlineTraverse_Initialize(&trav, in_item_pix, SLIM_DOWN);
		}
		while (found_pix == slim_pix_nil) {
			if (TPageOutlineTraverse_Visited(&trav, in_item_pix, SLIM_UP))
				break;
			TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
			if (dir == SLIM_UP)
				continue;
			item = TPageOutline_LocateItem(outline, pix);
			if (TOutlineItem_IsMetaElement(item)) {
				info = TOutlineItem_GetMetaElementInfoX(item, &ss);
				if (info->fBase.fID == in_id) {
					element = (TOutlineItem_Element *)item;
					switch (info->fBase.fID) {
					case SLIM_TKID_METAEL_TEXT:
					case SLIM_TKID_METAEL_LINK:
					case SLIM_TKID_METAEL_CONTENT:
					case SLIM_TKID_METAEL_PERSON:
					case SLIM_TKID_METAEL_DATE:
					case SLIM_TKID_METAEL_INTEGER:
						if (((TMetaBox_TextElement *)element)->fType == in_type)
							found_pix = pix;
						break;
					case SLIM_TKID_METAEL_CATEGORY:
						found_pix = pix;
						break;
					default:
						break;
					}
				}
			}
			TPageOutline_UnlocateItem(outline, pix);
		}
	}
	TMetaDocument_Unlock(self);
	return found_pix;
}

SLIM_API slim_pix
TMetaDocument_DocumentPix(TMetaDocument self)
{
	return TMetaDocument_SearchItemPix(self, slim_pix_nil, slim_pix_nil,
		SLIM_METABOX_ITEM_FLAG_DOCUMENT, SLIM_FLAG_NONE);
}

SLIM_API slim_pix
TMetaDocument_FirstItemPix(TMetaDocument self, slim_pix in_parent_item_pix)
{
	return TMetaDocument_SearchItemPix(self, in_parent_item_pix, slim_pix_nil,
		SLIM_FLAG_NONE, SLIM_METABOX_ITEM_FLAG_INVISIBLE);
}

SLIM_API slim_pix
TMetaDocument_NextItemPix(TMetaDocument self, slim_pix in_parent_item_pix, slim_pix in_prev_item_pix)
{
	return TMetaDocument_SearchItemPix(self, in_parent_item_pix, in_prev_item_pix,
		SLIM_FLAG_NONE, SLIM_METABOX_ITEM_FLAG_INVISIBLE);
}

typedef union TMetaBox_ TMetaBox;

static slim_int
TMetaDocument_MakeText(TMetaDocument self, slim_pix in_item_pix,
					   slim_int in_elem_id, slim_int in_type,
					   slim_opaque *out_string, slim_int *out_mimetype,
					   slim_pix *inout_elem_pix)
{
	TPageOutline *outline;
	TMetaBox *elem;
	slim_pix prev_elem_pix, elem_pix, str_pix;
	slim_byte *p;
	slim_int len, mimetype;

	*out_string = slim_nil;
	if (out_mimetype)
		*out_mimetype = SLIM_MIME_UNCERTAIN;
	if (inout_elem_pix) {
		prev_elem_pix = *inout_elem_pix;
		*inout_elem_pix = slim_pix_nil;
	} else {
		prev_elem_pix = slim_pix_nil;
	}
	elem_pix = TMetaDocument_SearchNextElement(self, in_item_pix,
		in_elem_id, in_type, prev_elem_pix, &outline);
	if (elem_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;
	mimetype = SLIM_MIME_TEXT_PLAIN;
	elem = TPageOutline_LocateItem(outline, elem_pix);
	switch (in_elem_id) {
	case SLIM_TKID_METAEL_TEXT:
		str_pix = elem->uTextElement.fStringPix;
		break;
	case SLIM_TKID_METAEL_LINK:
		str_pix = elem->uLinkElement.fURLStringPix;
		break;
	case SLIM_TKID_METAEL_CONTENT:
		str_pix = elem->uContentElement.fContentDataPix;
		mimetype = elem->uContentElement.fMIMEType;
		break;
	case SLIM_TKID_METAEL_DATE:
		str_pix = elem->uDateElement.fStringPix;
		break;
	default:
		SLIM_ASSERT(slim_false);
		str_pix = slim_pix_nil;
		break;
	}
	TPageOutline_UnlocateItem(outline, elem_pix);
	if (str_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;

	len = TPageOutline_GetDataPoolItemSize(outline, str_pix);
	p = TPageOutline_LockDataPoolItem(outline, str_pix);
	if (in_elem_id == SLIM_TKID_METAEL_LINK)
		*out_string = (slim_opaque)URLString_NewSS(p, len);
	else
		*out_string = (slim_opaque)String_NewSS(p, len);
	TPageOutline_UnlockDataPoolItem(outline, str_pix);
	if (*out_string == slim_nil)
		return SLIM_E_NOMEM;
	if (out_mimetype)
		*out_mimetype = mimetype;
	if (inout_elem_pix)
		*inout_elem_pix = elem_pix;
	return SLIM_E_OK;
}

static slim_int
TMetaDocument_MakeLinkText(TMetaDocument self, slim_pix in_item_pix,
						   slim_int in_type, slim_int in_media, TURLString *out_url)
{
	TPageOutline *outline;
	TMetaBox_LinkElement *elem;
	slim_pix prev_elem_pix, elem_pix, str_pix;
	slim_byte *p;
	slim_int len, media;

	*out_url = slim_nil;
	prev_elem_pix = slim_pix_nil;

again:
	elem_pix = TMetaDocument_SearchNextElement(self, in_item_pix,
		SLIM_TKID_METAEL_LINK, in_type, prev_elem_pix, &outline);
	if (elem_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;

	elem = TPageOutline_LocateItem(outline, elem_pix);
	media = elem->fMedia;
	str_pix = elem->fURLStringPix;
	TPageOutline_UnlocateItem(outline, elem_pix);

	prev_elem_pix = elem_pix;
	if (in_media == SLIM_CSS_MT_ALL) {
		if (media != SLIM_CSS_MT_ALL)
			goto again;
	} else {
		if (!(media & in_media))
			goto again;
	}

	if (str_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;

	len = TPageOutline_GetDataPoolItemSize(outline, str_pix);
	p = TPageOutline_LockDataPoolItem(outline, str_pix);
	*out_url = URLString_NewSS(p, len);
	TPageOutline_UnlockDataPoolItem(outline, str_pix);
	if (*out_url == slim_nil)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

SLIM_API slim_int
TMetaDocument_MakeItemId(TMetaDocument self, slim_pix in_item_pix, TString *out_id)
{
	return TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_TEXT, SLIM_METABOX_TEXT_TYPE_ID,
		(slim_opaque *)out_id, slim_nil, slim_nil);
}

SLIM_API slim_int
TMetaDocument_MakeItemPlainTitle(TMetaDocument self, slim_pix in_item_pix, TString *out_title)
{
	return TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_TEXT, SLIM_METABOX_TEXT_TYPE_TITLE,
		(slim_opaque *)out_title, slim_nil, slim_nil);
}

SLIM_API slim_int
TMetaDocument_MakeItemLinkURL(TMetaDocument self, slim_pix in_item_pix, TURLString *out_url)
{
	return TMetaDocument_MakeLinkText(self, in_item_pix,
		SLIM_METABOX_LINK_TYPE_HYPERLINK, SLIM_CSS_MT_ALL, out_url);
}

SLIM_API slim_int
TMetaDocument_MakeItemMobileLinkURL(TMetaDocument self, slim_pix in_item_pix, TURLString *out_url)
{
	return TMetaDocument_MakeLinkText(self, in_item_pix,
		SLIM_METABOX_LINK_TYPE_HYPERLINK, SLIM_CSS_MT_HANDHELD, out_url);
}

SLIM_API slim_int
TMetaDocument_MakeItemPlainDesc(TMetaDocument self, slim_pix in_item_pix, TString *out_desc)
{
	return TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_TEXT, SLIM_METABOX_TEXT_TYPE_DESCRIPTION,
		(slim_opaque *)out_desc, slim_nil, slim_nil);
}

SLIM_API slim_int
TMetaDocument_MakeItemMarkedUpDesc(TMetaDocument self, slim_pix in_item_pix,
								   TString *out_desc, slim_int *out_mimetype)
{
	return TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_CONTENT, SLIM_METABOX_CONTENT_TYPE_DESCRIPTION,
		(slim_opaque *)out_desc, out_mimetype, slim_nil);
}

SLIM_API slim_int
TMetaDocument_MakeItemPublishedTime(TMetaDocument self, slim_pix in_item_pix, TString *out_time)
{
	return TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_DATE, SLIM_METABOX_DATE_TYPE_PUBLISHED,
		(slim_opaque *)out_time, slim_nil, slim_nil);
}

SLIM_API slim_int
TMetaDocument_MakeItemModifiedTime(TMetaDocument self, slim_pix in_item_pix, TString *out_time)
{
	return TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_DATE, SLIM_METABOX_DATE_TYPE_MODIFIED,
		(slim_opaque *)out_time, slim_nil, slim_nil);
}

SLIM_API slim_int
TMetaDocument_MakeItemPlainCopyright(TMetaDocument self, slim_pix in_item_pix, TString *out_copyright)
{
	return TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_TEXT, SLIM_METABOX_TEXT_TYPE_COPYRIGHT,
		(slim_opaque *)out_copyright, slim_nil, slim_nil);
}

SLIM_API slim_int
TMetaDocument_MakeItemLanguage(TMetaDocument self, slim_pix in_item_pix, TString *out_language)
{
	return TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_TEXT, SLIM_METABOX_TEXT_TYPE_LANGUAGE,
		(slim_opaque *)out_language, slim_nil, slim_nil);
}

SLIM_API slim_int
TMetaDocument_MakeItemContent(TMetaDocument self, slim_pix in_item_pix,
							  slim_byte **out_content, slim_int *out_len, slim_int *out_mimetype)
{
	TPageOutline *outline;
	TMetaBox_ContentElement *elem;
	slim_pix elem_pix, str_pix;
	slim_byte *p;
	slim_int len;

	*out_content = slim_nil;
	*out_mimetype = SLIM_MIME_UNCERTAIN;
	elem_pix = TMetaDocument_SearchNextElement(self, in_item_pix,
		SLIM_TKID_METAEL_CONTENT, SLIM_METABOX_CONTENT_TYPE_CONTENT, slim_pix_nil, &outline);
	if (elem_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;
	elem = TPageOutline_LocateItem(outline, elem_pix);
	str_pix = elem->fContentDataPix;
	*out_mimetype = elem->fMIMEType;
	TPageOutline_UnlocateItem(outline, elem_pix);
	if (str_pix == slim_pix_nil)
		return SLIM_E_NOTFOUND;

	len = TPageOutline_GetDataPoolItemSize(outline, str_pix);
	p = TPageOutline_LockDataPoolItem(outline, str_pix);
	*out_content = slim_memory_alloc(len + 1);
	if (*out_content) {
		slim_memcpy(*out_content, p, len);
		(*out_content)[len] = 0;
		*out_len = len;
	}
	TPageOutline_UnlockDataPoolItem(outline, str_pix);
	if (*out_content == slim_nil)
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_pix
TMetaDocument_ItemSrcItemPix(TMetaDocument self, slim_pix in_item_pix, TPageOutline **out_outline)
{
	iTMetaDocument *iself;
	TPageOutline *outline;
	TOutlineItem *item;
	slim_pix src_pix = slim_pix_nil;
	TxxMLElementInfo *info;

	iself = TMetaDocument_Locate(self);
	SLIM_ASSERT(iself->fNetDocChain.fLastNetDoc);
	outline = &iself->fNetDocChain.fLastNetDoc->fPageOutline;
	SLIM_ASSERT(iself->fNetDocChain.fLastNetDoc->fPrev);
	*out_outline = &iself->fNetDocChain.fLastNetDoc->fPrev->fPageOutline;
	TMetaDocument_Unlocate(self);

	item = TPageOutline_LocateItem(outline, in_item_pix);
	SLIM_ASSERT(TOutlineItem_IsMetaElement(item));
	info = TOutlineItem_GetMetaElementInfo(item);
	switch (info->fBase.fID) {
	case SLIM_TKID_METAEL_ITEM:
		src_pix = ((TMetaBox_ItemElement *)item)->fSrcItemPix;
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
	TPageOutline_UnlocateItem(outline, in_item_pix);
	return src_pix;
}

SLIM_API slim_int
TMetaDocument_MakeImageURL(TMetaDocument self, slim_pix in_item_pix, slim_pix *out_incl_pix, TURLString *out_url)
{
	slim_int err;
	slim_pix item_pix, elem_pix;

	*out_incl_pix = slim_pix_nil;
	*out_url = slim_nil;
	/* search image of item itself */
	elem_pix = slim_pix_nil;
	err = TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_LINK, SLIM_METABOX_LINK_TYPE_IMAGE,
		(slim_opaque *)out_url, slim_nil, &elem_pix);
	if (err != SLIM_E_NOTFOUND) {
		if (err == SLIM_E_OK)
			*out_incl_pix = elem_pix;
		return err;
	}

	/* search child image item */
	item_pix = slim_pix_nil;
	for (;;) {
		item_pix = TMetaDocument_SearchItemPix(self, in_item_pix, item_pix, SLIM_METABOX_ITEM_FLAG_INVISIBLE, SLIM_FLAG_NONE);
		if (item_pix == slim_pix_nil)
			break;
		elem_pix = slim_pix_nil;
		err = TMetaDocument_MakeText(self, item_pix,
			SLIM_TKID_METAEL_LINK, SLIM_METABOX_LINK_TYPE_IMAGE,
			(slim_opaque *)out_url, slim_nil, &elem_pix);
		if (err != SLIM_E_NOTFOUND) {
			if (err == SLIM_E_OK)
				*out_incl_pix = item_pix;
			return err;
		}
	}
	return SLIM_E_NOTFOUND;
}

SLIM_API slim_int
TMetaDocument_MakeEnclosureURL(TMetaDocument self, slim_pix in_item_pix, slim_pix in_prev_incl_pix, slim_pix *out_incl_pix, TURLString *out_url)
{
	slim_int err;
	slim_pix elem_pix;

	*out_incl_pix = slim_pix_nil;
	*out_url = slim_nil;
	/* search image of item itself */
	elem_pix = in_prev_incl_pix;
	err = TMetaDocument_MakeText(self, in_item_pix,
		SLIM_TKID_METAEL_LINK, SLIM_METABOX_LINK_TYPE_OBJECT,
		(slim_opaque *)out_url, slim_nil, &elem_pix);
	if (err == SLIM_E_OK)
		*out_incl_pix = elem_pix;
	return err;
}

SLIM_API slim_int
TMetaDocument_InclusionSize(TMetaDocument self, slim_pix in_incl_pix, slim_int *out_size)
{
	TPageOutline *outline;
	TMetaBox_IntegerElement *elem;
	slim_pix elem_pix;

	elem_pix = TMetaDocument_SearchNextElement(self, in_incl_pix,
		SLIM_TKID_METAEL_INTEGER, SLIM_METABOX_INT_TYPE_SIZE, slim_pix_nil, &outline);
	if (elem_pix == slim_pix_nil) {
		*out_size = -1;
		return SLIM_E_NOTFOUND;
	}
	elem = TPageOutline_LocateItem(outline, elem_pix);
	*out_size = elem->fInteger;
	TPageOutline_UnlocateItem(outline, elem_pix);
	return SLIM_E_OK;
}

SLIM_API slim_int
TMetaDocument_InclusionMIMEType(TMetaDocument self, slim_pix in_incl_pix, slim_int *out_type)
{
	TPageOutline *outline;
	TMetaBox_IntegerElement *elem;
	slim_pix elem_pix;

	elem_pix = TMetaDocument_SearchNextElement(self, in_incl_pix,
		SLIM_TKID_METAEL_INTEGER, SLIM_METABOX_INT_TYPE_MIMETYPE, slim_pix_nil, &outline);
	if (elem_pix == slim_pix_nil) {
		*out_type = SLIM_MIME_UNCERTAIN;
		return SLIM_E_NOTFOUND;
	}
	elem = TPageOutline_LocateItem(outline, elem_pix);
	*out_type = elem->fInteger;
	TPageOutline_UnlocateItem(outline, elem_pix);
	return SLIM_E_OK;
}
#endif

/* MetaImage */

#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
static slim_bool
TMetaImage_DetermineUseGFXGIFDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_GIF);
}
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
static slim_bool
TMetaImage_DetermineUseGFXJPEGDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_JPEG);
}
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
static slim_bool
TMetaImage_DetermineUseGFXPNGDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_PNG);
}
#endif

#ifdef SLIM_CONFIG_USE_EXT_IMAGE_JPEG_DECODER
static slim_bool
TMetaImage_DetermineUseEXTJPEGDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_JPEG);
}
#endif
#ifdef SLIM_CONFIG_USE_EXT_IMAGE_PNG_DECODER
static slim_bool
TMetaImage_DetermineUseEXTPNGDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_PNG);
}
#endif

#ifdef SLIM_CONFIG_USE_GIF
static slim_bool
TMetaImage_DetermineUseGIFDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_GIF);
}
#endif
#ifdef SLIM_CONFIG_USE_JPEG
static slim_bool
TMetaImage_DetermineUseIJGJPEGDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_JPEG);
}
#endif
#ifdef SLIM_CONFIG_USE_PNG
static slim_bool
TMetaImage_DetermineUseLIBPNGDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_PNG);
}
#endif
#ifdef SLIM_CONFIG_USE_MPG
static slim_bool
TMetaImage_DetermineUseEXTMPGDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_MPG);
}
#endif
#ifdef SLIM_CONFIG_USE_MNG
static slim_bool
TMetaImage_DetermineUseMNGDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_VIDEO_X_MNG);
}
#endif
#ifdef SLIM_CONFIG_USE_WBMP
static slim_bool
TMetaImage_DetermineUseWBMPDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_WBMP);
}
#endif
#ifdef SLIM_CONFIG_USE_BMP
static slim_bool
TMetaImage_DetermineUseBMPDecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_BMP);
}
#endif
#ifdef SLIM_CONFIG_USE_ICO
static slim_bool
TMetaImage_DetermineUseICODecoder(TMetaImage self, iTMetaImage *iself)
{
	return (TContent_ContentType(iself->fContent) == SLIM_MIME_IMAGE_X_ICON);
}
#endif

static slim_int
TMetaImage_DecodeProgress(TMetaImage self, iTMetaImage *iself)
{
	TImageDecoderClass *decoder_class;
	slim_int poll, cur_len, whole_len, w, h;
	void *p;

	cur_len = TContent_CurrentLength(iself->fContent);
	whole_len = TContent_ContentLength(iself->fContent);
	SLIM_ASSERT(whole_len == -1 || cur_len <= whole_len);
	p = slim_vhandle_lock(TContent_Content(iself->fContent));

retry:
	if (iself->fDecoder) {
		poll = TImageDecoder_Progress(iself->fDecoder, iself->fImage,
			p, cur_len, whole_len, iself->fWidth, iself->fHeight);
		if (poll & SLIM_POLL_DONEBIT) {
			if ((poll & SLIM_POLL_ERROR) == SLIM_POLL_ERROR ||
				TWWWImage_DecodedFrames(iself->fImage) <= 0 ||
				!TWWWImage_Optimize(iself->fImage) ||
				TContent_IsError(iself->fContent)) {
				poll = SLIM_POLL_ERROR;
			} else {
				poll = SLIM_POLL_DONE;
			}
			TImageDecoder_Delete(iself->fDecoder);
			iself->fDecoder = slim_nil;
		} else {
			poll = SLIM_POLL_CONTINUE;
		}
	} else {
		decoder_class = TMetaImage_FindDecoderClass(self, iself);
		SLIM_ASSERT(decoder_class != slim_nil);
		SLIM_ASSERT(iself->fWidth < 0 && iself->fHeight < 0);
		poll = ImageDecoder_GetSize(decoder_class, p, cur_len, whole_len,
			iself->fRequestedWidth, iself->fRequestedHeight, &w, &h);
		if (poll == SLIM_POLL_DONE && (w <= 0 || w > SLIM_SHORT_MAX || h <= 0 || h > SLIM_SHORT_MAX))
			poll = SLIM_POLL_ERROR;
		if (poll == SLIM_POLL_DONE) {
			iself->fDecoder = ImageDecoder_New(decoder_class);
			if (iself->fDecoder == slim_nil)
				poll = SLIM_POLL_ERROR;
		}	
		if (poll == SLIM_POLL_DONE) {
			iself->fWidth = w;
			iself->fHeight = h;
			goto retry;
		}
	}

	slim_vhandle_unlock(TContent_Content(iself->fContent));
	if (poll == SLIM_POLL_DONE) {
		if (TContent_IsAbort(iself->fContent))
			iself->fState = SLIM_METAOBJ_STATE_ABORTED;
		else
			iself->fState = SLIM_METAOBJ_STATE_COMPLETE;
	} else if (poll == SLIM_POLL_ERROR) {
		TContent_Abort(iself->fContent);
		iself->fState = SLIM_METAOBJ_STATE_ERROR;
	}

	return poll;
}

slim_bool
TMetaImage_Init(TMetaObject in_self, iTMetaObject *in_iself, TContent in_content)
{
	iTMetaImage *iself = (iTMetaImage *)in_iself;
	TWWWImage image;

	image = WWWImage_New(iself->fClass->fWWWImageClass);
	if (image == slim_nil)
		return slim_false;

	TMetaContent_Init(in_self, in_iself, in_content);
	iself->fRequestedWidth = iself->fRequestedHeight = -1;
	iself->fDecoder = slim_nil;
	iself->fWidth = iself->fHeight = -1;
	iself->fImage = image;
	return slim_true;
}

void
TMetaImage_Tidy(TMetaObject in_self, iTMetaObject *in_iself)
{
	iTMetaImage *iself = (iTMetaImage *)in_iself;

	TMetaContent_Tidy(in_self, in_iself);
	if (iself->fDecoder) {
		TImageDecoder_Delete(iself->fDecoder);
		iself->fDecoder = slim_nil;
	}
	if (iself->fImage) {
		TWWWImage_Delete(iself->fImage);
		iself->fImage = slim_nil;
	}
}

slim_int
TMetaImage_ProgressX(TMetaObject in_self, iTMetaObject *in_iself, slim_int *out_sleep)
{
	TMetaImage self = (TMetaImage)in_self;
	iTMetaImage *iself = (iTMetaImage *)in_iself;
	TImageDecoderClass *decoder_class;
	slim_int err, poll;
	slim_bool requested = slim_false;

	*out_sleep = SLIM_INT_MAX;
	switch (iself->fState) {
	case SLIM_METAOBJ_STATE_WAITREQ:
		err = Content_Open(iself->fClass->fContentClass, iself->fRequest, &iself->fContent);
		iTMetaObject_TidyRequest(in_iself);
		if (err != SLIM_E_OK) {
			iself->fState = SLIM_METAOBJ_STATE_ERROR;
			poll = SLIM_POLL_ERROR;
			break;
		}
		requested = slim_true;
		iself->fState = SLIM_METAOBJ_STATE_WAITTYPE;
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITTYPE:
		if (TContent_CheckDone(iself->fContent) ||
			(TContent_SpecFlag(iself->fContent) & SLIM_CONTENT_AVAILMASK) == SLIM_CONTENT_AVAILMASK) {
			decoder_class = TMetaImage_FindDecoderClass(self, iself);
			if (decoder_class == slim_nil) {
				TContent_Abort(iself->fContent);
				iself->fState = SLIM_METAOBJ_STATE_ABORTED;
				poll = SLIM_POLL_DONE;
				break;
			} else {
				iself->fState = SLIM_METAOBJ_STATE_WAITDONE;
				/* fall through */
			}
		} else {
			if (requested)
				*out_sleep = 0;
			poll = SLIM_POLL_CONTINUE;
			break;
		}			
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITDONE:
		poll = TMetaImage_DecodeProgress(self, iself);
		if (requested)
			*out_sleep = 0;
		else if (poll == SLIM_POLL_CONTINUE)
			*out_sleep = 0;	/* Ugh!: */
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_METAOBJ_STATE_COMPLETE:
	case SLIM_METAOBJ_STATE_ABORTED:
	case SLIM_METAOBJ_STATE_ERROR:
		poll = SLIM_POLL_DONE;
		break;
	}
	return poll;
}

void
TMetaImage_AbortX(TMetaObject in_self, iTMetaObject *in_iself)
{
	iTMetaImage *iself = (iTMetaImage *)in_iself;

	switch (iself->fState) {
	case SLIM_METAOBJ_STATE_WAITDONE:
		if (iself->fDecoder) {
			TImageDecoder_Delete(iself->fDecoder);
			iself->fDecoder = slim_nil;
		}
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITTYPE:
		TContent_Abort(iself->fContent);
		/* fall through */
	case SLIM_METAOBJ_STATE_WAITREQ:
		iTMetaObject_TidyRequest(in_iself);
		iself->fState = SLIM_METAOBJ_STATE_ABORTED;
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* fall through */
	case SLIM_METAOBJ_STATE_COMPLETE:
	case SLIM_METAOBJ_STATE_ABORTED:
	case SLIM_METAOBJ_STATE_ERROR:
		break;
	}
}

static slim_bool
MetaImage_CheckClassX(slim_int in_classname)
{
	switch (in_classname) {
	case SLIM_METAOBJ_TYPE_OBJECT:
	case SLIM_METAOBJ_TYPE_CONTENT:
	case SLIM_METAOBJ_TYPE_IMAGE:
		return slim_true;
	default:
		return slim_false;
	}
}

TImageDecoderClass *
TMetaImage_FindDecoderClass(TMetaImage self, iTMetaImage *iself)
{
	TImageDecoderClass *decoder_class = slim_nil;
	TMetaImageDecoderClass *meta_decoder_class;
	slim_pix pix;

	pix = TDataArena_FirstChild(iself->fClass->fArena, iself->fClass->fProcessorRoot);
	while (pix) {
		meta_decoder_class = TDataArena_LocateItem(iself->fClass->fArena, pix);
		if ((*meta_decoder_class->fDetermineProc)(self, iself))	/* should be locate-safe */
			decoder_class = meta_decoder_class->fImageDecoderClass;
		TDataArena_UnlocateItem(iself->fClass->fArena, pix);
		if (decoder_class != slim_nil)
			return decoder_class;
		pix = TDataArena_NextItem(iself->fClass->fArena, pix);
	}
	return slim_nil;
}

SLIM_API slim_bool
MetaImage_Initialize(TMetaImageClass *in_class, TBrowser *in_browser)
{
	in_class->fInstanceSize = sizeof(iTMetaImage);
	in_class->fType = SLIM_METAOBJ_TYPE_IMAGE;
	in_class->fContentClass = &in_browser->fContentClass;
	in_class->fArena = &in_browser->fDataArena;
	in_class->fInitProc = TMetaImage_Init;
	in_class->fTidyProc = TMetaImage_Tidy;
	in_class->fProgressProc = TMetaImage_ProgressX;
	in_class->fAbortProc = TMetaImage_AbortX;
	in_class->fCheckClassProc = MetaImage_CheckClassX;
	in_class->fCheckProc = slim_nil;

	in_class->fWWWImageClass = &in_browser->fPageDepotClass.fWWWImageClass;

	in_class->fProcessorRoot = TDataArena_NewItem(in_class->fArena, 1);
	if (in_class->fProcessorRoot == slim_pix_nil)
		return slim_false;
	return slim_true;
}

SLIM_API void
MetaImage_Finalize(TMetaImageClass *in_class)
{
	TMetaImageDecoderClass *meta_decoder_class;
	slim_pix pix, next_pix;

	pix = TDataArena_FirstChild(in_class->fArena, in_class->fProcessorRoot);
	while (pix) {
		next_pix = TDataArena_NextItem(in_class->fArena, pix);
		meta_decoder_class = TDataArena_LocateItem(in_class->fArena, pix);
		if (meta_decoder_class->fTidyProc)
			(*meta_decoder_class->fTidyProc)(meta_decoder_class);	/* should be locate-safe */
		TDataArena_UnlocateItem(in_class->fArena, pix);
		TDataArena_RemoveItem(in_class->fArena, pix);
		pix = next_pix;
	}
	TDataArena_RemoveItem(in_class->fArena, in_class->fProcessorRoot);
}

slim_pix
MetaImage_RegisterDecoderX(TMetaImageClass *in_class, slim_int in_class_size,
						   TImageDecoderClass *in_decoder_class,
						   TMetaImage_DetermineUseDecoderProc in_determine_proc,
						   TMetaImageDecoderClass_TidyProc in_tidy_proc)
{
	TMetaImageDecoderClass *meta_decoder_class;
	slim_pix pix;

	pix = TDataArena_NewItem(in_class->fArena, in_class_size);
	if (pix == slim_pix_nil)
		return slim_pix_nil;
	meta_decoder_class = TDataArena_LocateItem(in_class->fArena, pix);
	meta_decoder_class->fImageDecoderClass = in_decoder_class;
	meta_decoder_class->fDetermineProc = in_determine_proc;
	meta_decoder_class->fTidyProc = in_tidy_proc;
	TDataArena_UnlocateItem(in_class->fArena, pix);
	TDataArena_ChainChildFirst(in_class->fArena, in_class->fProcessorRoot, pix);
	return pix;
}

SLIM_API slim_bool
MetaImage_RegisterStandardDecoders(TMetaImageClass *in_class, TBrowser *in_browser)
{
	slim_pix pix;
	slim_bool ok = slim_true;

#ifdef SLIM_CONFIG_USE_WBMP
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fWBMPDecoderClass, TMetaImage_DetermineUseWBMPDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_MNG
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fMNGDecoderClass, TMetaImage_DetermineUseMNGDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_BMP
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fBMPDecoderClass, TMetaImage_DetermineUseBMPDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_PNG
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fLIBPNGDecoderClass, TMetaImage_DetermineUseLIBPNGDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_MPG
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fEXTMPGDecoderClass, TMetaImage_DetermineUseEXTMPGDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_JPEG
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fIJGJPEGDecoderClass, TMetaImage_DetermineUseIJGJPEGDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_GIF
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fGIFDecoderClass, TMetaImage_DetermineUseGIFDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_JPEG_DECODER
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fGFXJPEGDecoderClass, TMetaImage_DetermineUseGFXJPEGDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_GIF_DECODER
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fGFXGIFDecoderClass, TMetaImage_DetermineUseGFXGIFDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_GFX_IMAGE_PNG_DECODER
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fGFXPNGDecoderClass, TMetaImage_DetermineUseGFXPNGDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_EXT_IMAGE_JPEG_DECODER
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fEXTJPEGDecoderClass, TMetaImage_DetermineUseEXTJPEGDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_EXT_IMAGE_PNG_DECODER
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fEXTPNGDecoderClass, TMetaImage_DetermineUseEXTPNGDecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
#ifdef SLIM_CONFIG_USE_ICO
	if (ok) {
		pix = MetaImage_RegisterDecoder(in_class, &in_browser->fICODecoderClass, TMetaImage_DetermineUseICODecoder);
		if (pix == slim_pix_nil)
			ok = slim_false;
	}
#endif
	return ok;
}

SLIM_API slim_int
TMetaImage_SetRequestedWidth(TMetaImage self, slim_int in_width)
{
	iTMetaImage *iself;
	slim_int err;

	iself = TMetaImage_Locate(self);
	if (iself->fState == SLIM_METAOBJ_STATE_WAITREQ ||
		iself->fState == SLIM_METAOBJ_STATE_WAITTYPE) {
		iself->fRequestedWidth = in_width;
		err = SLIM_E_OK;
	} else {
		err = SLIM_E_GENERIC;
	}
	TMetaImage_Unlocate(self);
	return err;
}

SLIM_API slim_int
TMetaImage_SetRequestedHeight(TMetaImage self, slim_int in_height)
{
	iTMetaImage *iself;
	slim_int err;

	iself = TMetaImage_Locate(self);
	if (iself->fState == SLIM_METAOBJ_STATE_WAITREQ ||
		iself->fState == SLIM_METAOBJ_STATE_WAITTYPE) {
		iself->fRequestedHeight = in_height;
		err = SLIM_E_OK;
	} else {
		err = SLIM_E_GENERIC;
	}
	TMetaImage_Unlocate(self);
	return err;
}

SLIM_API void
TMetaImage_DecodedSize(TMetaImage self, slim_int *out_width, slim_int *out_height)
{
	iTMetaImage *iself;

	iself = TMetaImage_Locate(self);
	if (out_width)
		*out_width = iself->fWidth;
	if (out_height)
		*out_height = iself->fHeight;
	TMetaImage_Unlocate(self);
}

SLIM_API TWWWImage
TMetaImage_WWWImage(TMetaImage self)
{
	iTMetaImage *iself;
	TWWWImage image;

	iself = TMetaImage_Locate(self);
	image = iself->fImage;
	TMetaImage_Unlocate(self);
	return image;
}


/*
 * TMetaObjectHandler
 */

slim_int
MetaObjectHandler_HandleContent(TContentHandler_Callback *self, TContent in_content, TBrowserPane *in_pane)
{
	TMetaObjectHandler *handler = (TMetaObjectHandler *)self->fUserData;
	TContent content;
	slim_int err;
	slim_pix object_pix;

	content = TContent_Duplicate(in_content);
	if (content == slim_nil)
		return SLIM_E_NOMEM;

	if (handler->fHandleProc) {
		err = (*handler->fHandleProc)(handler, content, in_pane);
	} else {
		err = TMetaObjectPool_AppendMetaObject(
			handler->fMetaObjectPool, handler->fMetaObjectClass,
			content, (slim_opaque)in_pane, &object_pix);
	}
	if (err != SLIM_E_WOULDBLOCK) {
		if (in_pane && in_content == in_pane->fNextContent) {
			TBrowserPane_RobNextContent(in_pane);
		} else {
			TContent_Close(in_content);
		}
	}
	if (err != SLIM_E_OK)
		TContent_Close(content);
	return err;
}

SLIM_API slim_bool
TMetaObjectHandler_Initialize(TMetaObjectHandler *self, TBrowser *in_browser,
							  TMetaObjectPool *in_meta_obj_pool,
							  TMetaObjectClass *in_meta_obj_class)
{
	self->fContentHandlerClass = &in_browser->fContentHandlerClass;
	self->fMetaObjectPool = in_meta_obj_pool;
	self->fMetaObjectClass = in_meta_obj_class;
	self->fBrowser = in_browser;
	self->fHandleProc = slim_nil;
	return slim_true;
}

SLIM_API void
TMetaObjectHandler_Finalize(TMetaObjectHandler *self)
{
	;
}

#ifdef SLIM_CONFIG_USE_FEED
SLIM_API slim_bool
TMetaDocumentHandler_SetFeedsHandler(TMetaDocumentHandler *self, TBrowser *in_browser, slim_bool in_enable)
{
	slim_pix pix;

	SLIM_PIX_UNINITIALIZE(pix);

	if (in_enable) {
		pix = ContentHandler_FindOrNewCallbackHandler(self->fContentHandlerClass,
			MetaObjectHandler_HandleContent, slim_nil, (slim_opaque)self);
		if (pix == slim_pix_nil)
			return slim_false;
	}
#ifdef SLIM_CONFIG_USE_RSS
	if (!in_enable) {
		pix = ContentHandler_FindInternalHandler(self->fContentHandlerClass,
			(TContentParserClass *)&in_browser->fRSSParserClass, &in_browser->fRSSProcessorClass);
	}
	if (pix != slim_pix_nil &&
		!ContentHandler_SetHandler(self->fContentHandlerClass, SLIM_MIME_APPLICATION_RSS, pix, slim_nil))
		return slim_false;
#ifdef SLIM_CONFIG_USE_RDF
	if (!in_enable) {
		pix = ContentHandler_FindInternalHandler(self->fContentHandlerClass,
			(TContentParserClass *)&in_browser->fRDFParserClass, &in_browser->fRSSProcessorClass);
	}
	if (pix != slim_pix_nil &&
		!ContentHandler_SetHandler(self->fContentHandlerClass, SLIM_MIME_APPLICATION_RDF, pix, slim_nil))
		return slim_false;
#endif
#endif
#ifdef SLIM_CONFIG_USE_ATOM
	if (!in_enable) {
		pix = ContentHandler_FindInternalHandler(self->fContentHandlerClass,
			(TContentParserClass *)&in_browser->fAtomParserClass, &in_browser->fAtomProcessorClass);
	}
	if (pix != slim_pix_nil &&
		!ContentHandler_SetHandler(self->fContentHandlerClass, SLIM_MIME_APPLICATION_ATOM, pix, slim_nil))
		return slim_false;
#endif
	return slim_true;
}
#endif
