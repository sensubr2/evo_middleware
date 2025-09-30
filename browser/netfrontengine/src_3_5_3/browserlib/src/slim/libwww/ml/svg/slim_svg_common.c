/*
	slim_svg_common.c
	Copyright(c) 1996-2007 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/
#include <slim/www/ml/svg/svgplyr.h>
#include <slim/private/www/ml/svg/svg.h>
#include <slim/private/www/ml/svg/svgbase.h>

#ifdef SLIM_CONFIG_USE_SVG

/*
 * TContentSource
 */
SLIM_API TContentSourceClass*
TContentSource_Class(TContentSource self)
{
	return (TContentSourceClass*)slim_handle_peek_ptr(self, SLIM_OFFSETOF(iTContentSource, fClass));
}

SLIM_API TFixedString
TContentSource_MakeURL(TContentSource self)
{
	TFixedString ret;
	TContentSourceInfo info;
	
	TContentSource_StartRead(self, &info);
	ret = FixedString_NewFS(info.fURL);
	TContentSource_EndRead(self, &info);
	
	return ret;
}

SLIM_API slim_int
TContentSource_Charset(TContentSource self)

{
	slim_int ret;
	TContentSourceInfo info;
	
	TContentSource_StartRead(self, &info);
	ret = info.fCharset;
	TContentSource_EndRead(self, &info);
	
	return ret;
}

SLIM_API slim_int
TContentSource_MimeType(TContentSource self)
{
	slim_int ret;
	TContentSourceInfo info;
	
	TContentSource_StartRead(self, &info);
	ret = info.fMimeType;
	TContentSource_EndRead(self, &info);
	
	return ret;
}

SLIM_API slim_int
TContentSource_State(TContentSource self)
{
	slim_int ret;
	TContentSourceInfo info;
	
	TContentSource_StartRead(self, &info);
	ret = info.fState;
	TContentSource_EndRead(self, &info);
	
	return ret;
}


/*
 * THandleContentSource
 */
THandleContentSource
HandleContentSource_New(THandleContentSourceClass *in_cls)
{
	THandleContentSource self;
	iTHandleContentSource* iself;

	self = (THandleContentSource) slim_handle_alloc(sizeof(iTHandleContentSource));
	if (!self) {
		SLIM_SVG_TRACE();
		goto err_exit;
	}

	iself = THandleContentSource_Lock(self);

	iself->fContent = slim_vhandle_alloc(1);
	if (!iself->fContent) {
		SLIM_SVG_TRACE();
		goto err_exit_1;
	}

	iself->fBase.fClass = (TContentSourceClass *) in_cls;
	iself->fURL = slim_nil;
	iself->fLen = 0;
	iself->fMimeType = SLIM_MIME_UNCERTAIN;
	iself->fCharset = SLIM_CHARSET_UNCERTAIN;
	iself->fState = SLIM_CONTSRC_STATE_OPENED;
	THandleContentSource_Unlock(self);

	in_cls->fNumInstances ++;
	return self;

 err_exit_1:
	slim_handle_free((slim_handle) self);
 err_exit:
	return slim_nil;
}

static void
THandleContentSource_Delete(TContentSource base)
{
	THandleContentSource self = (THandleContentSource) base;
	iTHandleContentSource* iself;

	iself = THandleContentSource_Locate(self);
	if (iself->fURL)
		TFixedString_Delete(iself->fURL);
	if (iself->fContent)
		slim_vhandle_free(iself->fContent);
	((THandleContentSourceClass *)iself->fBase.fClass)->fNumInstances --;
	THandleContentSource_Unlocate(self);
	slim_handle_free((slim_handle) self);
}

static void
THandleContentSource_StartRead(TContentSource base, TContentSourceInfo* out_info)
{
	THandleContentSource self = (THandleContentSource) base;
	iTHandleContentSource *iself;

	iself = THandleContentSource_Locate(self);

	out_info->fURL = iself->fURL;
	out_info->fHead = iself->fContent ? slim_vhandle_lock(iself->fContent) : slim_nil;
	out_info->fLen = iself->fLen;
	out_info->fMimeType = iself->fMimeType;
	out_info->fCharset = iself->fCharset;
	out_info->fState = iself->fState;

	THandleContentSource_Unlocate(self);
}

static void
THandleContentSource_EndRead(TContentSource base, TContentSourceInfo* out_info)
{
	THandleContentSource self = (THandleContentSource) base;
	iTHandleContentSource *iself;
	iself = THandleContentSource_Locate(self);
	if (iself->fContent)
		slim_vhandle_unlock(iself->fContent);
	THandleContentSource_Unlocate(self);
}

static slim_int
THandleContentSource_Progress(TContentSource base)
{
	return SLIM_E_OK;
}

slim_int
HandleContentSource_Initialize(THandleContentSourceClass *in_cls)
{
	in_cls->fBase.fDeleteProc    = THandleContentSource_Delete;
	in_cls->fBase.fStartReadProc = THandleContentSource_StartRead;
	in_cls->fBase.fEndReadProc   = THandleContentSource_EndRead;
	in_cls->fBase.fProgressProc  = THandleContentSource_Progress;
	in_cls->fNumInstances = 0;
	return SLIM_E_OK;
}

void
HandleContentSource_Finalize(THandleContentSourceClass *in_cls)
{
	SLIM_ASSERT(0 == in_cls->fNumInstances);
}


/*
 * TImageDecoderClassPool 
 */
slim_int
ImageDecoder_PoolInitialize(TImageDecoderClassPool *self)
{
	self->fCount = 0;
	return SLIM_E_OK;
}

void
ImageDecoder_PoolFinalize(TImageDecoderClassPool *self)
{
}

slim_int
ImageDecoder_PoolRegisterClass(TImageDecoderClassPool *self, slim_int in_mime_type, TImageDecoderClass *in_decoder_class)
{
	SLIM_ASSERT(self->fCount <= SLIM_SVG_MAX_IMAGE_DECODERS);
	if (self->fCount == SLIM_SVG_MAX_IMAGE_DECODERS)
		return SLIM_E_NOMEM;
	self->fMimeType[self->fCount] = in_mime_type;
self->fClass[self->fCount] = in_decoder_class;
	self->fCount++;
	return SLIM_E_OK;
	
}

TImageDecoderClass *
ImageDecoder_PoolFindClass(TImageDecoderClassPool *self, slim_int in_mime_type)
{
	slim_int i;
	for (i = 0; i < self->fCount; i++)
		if (self->fMimeType[i] == in_mime_type)
			return self->fClass[i];

	SLIM_SVG_TRACE();
	return slim_nil;
}


/*
 * TMessageQueue
 */
slim_bool
TMessageQueue_Initialize(TMessageQueueClass* in_cls, TMessageQueue* self, TTree* in_allocator)
{
	self->fClass = in_cls;
	self->fAllocator = in_allocator;

	self->fRoot = TTree_NewItem(self->fAllocator, 1);
	if (!self->fRoot) {
		return slim_false;
	}

	return slim_true;
}

void
TMessageQueue_Finalize(TMessageQueue* self)
{
	slim_pix pix;

	pix = TTree_FirstChild(self->fAllocator,self->fRoot);
	while(pix) {
		TMessageItem* item;

		item = TTree_LockItem(self->fAllocator, pix);
		TMessageQueue_TidyItem(self, item);
		TTree_UnlockItem(self->fAllocator, pix);
		pix  = TTree_Next(self->fAllocator, pix);
	}

	TTree_Remove(self->fAllocator, self->fRoot);
	self->fRoot = slim_pix_nil; /* for safe */
}

slim_int
TTree_ListLength(TTree* self, slim_pix in_root)
{
	slim_int len;
	slim_pix pix;
	
	len = 0;
	pix = TTree_FirstChild(self, in_root);
	while (pix) {
		len++;
		pix = TTree_Next(self, pix);
	}

	return len;
}

slim_int
TMessageQueue_Length(TMessageQueue* self)
{
	return TTree_ListLength(self->fAllocator, self->fRoot);
}

static slim_pix
TMessageQueue_NewItem(TMessageQueue* self, TMessageItem* in_item)
{
	slim_pix pix;
	slim_int size;
	TMessageItem* item;

	size = self->fClass->fItemSize;
	pix  = TTree_NewItem(self->fAllocator, size);
	if (!pix) {	return slim_pix_nil; }

	item = TTree_LocateItem(self->fAllocator, pix);
	slim_memcpy(item, in_item, size);
	TTree_UnlocateItem(self->fAllocator, pix);	

	return pix;
}

slim_bool
TMessageQueue_Post(TMessageQueue* self, TMessageItem* in_item)
{
	slim_pix pix;

	pix  = TMessageQueue_NewItem(self, in_item);
	if (!pix) {	return slim_false; }

	TTree_ChainChildLast(self->fAllocator, self->fRoot, pix);

	return slim_true;
}

slim_bool
TMessageQueue_PostNoMem(TMessageQueue* self, TMessageItem* in_item)
{
	/* TODO: impl */
	SLIM_DP( ("TMessageQueue_PostNoMem: This Method Is Not Implemented!") );
	return TMessageQueue_Post(self, in_item);
}

void
TMessageQueue_Peek(TMessageQueue* self, TMessageItem* out_item)
{
	slim_pix pix;
	slim_int size;
	TMessageItem* item;

	size = self->fClass->fItemSize;
	pix  = TTree_FirstChild(self->fAllocator, self->fRoot);
	item = TTree_LocateItem(self->fAllocator, pix);
	slim_memcpy(out_item, item, size);
	TTree_UnlocateItem(self->fAllocator, pix);	

}

void
TMessageQueue_Get(TMessageQueue* self,  TMessageItem* out_item)
{
	TMessageQueue_Peek(self, out_item);
	TTree_Remove(self->fAllocator, TTree_FirstChild(self->fAllocator, self->fRoot));
}

slim_bool
TMessageQueue_Remand(TMessageQueue* self, TMessageItem* in_item)
{
	slim_pix pix;

	pix  = TMessageQueue_NewItem(self, in_item);
	if (!pix) {	return slim_false; }

	TTree_ChainChildFirst(self->fAllocator, self->fRoot, pix);

	return slim_true;
}

void
TMessageQueue_RemoveIf(TMessageQueue* self, MessageQueue_RemoveConditionProc in_proc, void* in_arg)
{
	slim_pix pix;
	slim_bool remove;
	TMessageItem* item;
	
	pix = TTree_FirstChild(self->fAllocator, self->fRoot);
	while (pix) {
		slim_pix next;

		next = TTree_Next(self->fAllocator, pix);
		item = TTree_LockItem(self->fAllocator, pix);
		remove = in_proc(self, item, in_arg);
		TTree_UnlockItem(self->fAllocator, pix);

		if(remove) {
			TTree_Remove(self->fAllocator, pix);
		}

		pix = next;
	}

}

/*
 * TMessageSlot
 */
void
TMessageSlot_Clear(TMessageSlot* self)
{
	self->fEnv = slim_nil;
	self->fSignalProc = slim_nil;
}

void
TMessageSlot_Set(TMessageSlot* self, MessageSlot_SignalProc in_proc, slim_opaque in_env)
{
	self->fSignalProc = in_proc;
	self->fEnv = in_env;
}

slim_bool
TMessageSlot_IsSet(TMessageSlot* self)
{
	return (slim_nil != (self)->fSignalProc);
}

void
TMessageSlot_Signal(TMessageSlot* self, TMessageItem* in_item)
{
	if (TMessageSlot_IsSet(self)) {
		(*(self->fSignalProc))(self->fEnv, in_item);
	}
}

/*
 * TSVGUIEvent
 */
SLIM_API void
TSVGUIEvent_SetKeyPress(TSVGUIEvent* self, slim_int in_code)
{
	self->fType = SLIM_EVENT_KEYPRESS;
	self->fValue.uKey.fKeyCode = in_code;
}

SLIM_API void
TSVGUIEvent_SetKeyRelease(TSVGUIEvent* self, slim_int in_code)
{
	self->fType = SLIM_EVENT_KEYRELEASE;
	self->fValue.uKey.fKeyCode = in_code;
}


/*
 * TSVGContentError
 */
SLIM_API void
TSVGContentError_Init(TSVGContentError *self)
{
	slim_memset(self, 0, sizeof(TSVGContentError));
	self->fType = SLIM_SVG_CONTENT_E_OK;
}

SLIM_API slim_bool
TSVGContentError_InitCopy(TSVGContentError *self, TSVGContentError* in_other)
{
	slim_bool ok;

	TSVGContentError_Init(self);

	switch (in_other->fType) {
	case SLIM_SVG_CONTENT_E_SAX:
		if (in_other->fParameter.uSAX.fID) {
			ok = TSVGContentError_SetSAXError(self, in_other->fParameter.uSAX.fID, in_other->fParameter.uSAX.fLine, in_other->fParameter.uSAX.fColumn);
			SLIM_SVG_TRACE_IF(!ok);
		} else {
			TSVGContentError_SetError(self, in_other->fType);
			ok = slim_true;
		}
		break;
	default:
		TSVGContentError_SetError(self, in_other->fType);
		ok = slim_true;
		break;
	}

	return ok;
}

SLIM_API void
TSVGContentError_SetError(TSVGContentError *self, slim_int in_type)
{
	SLIM_ASSERT(TSVGContentError_IsOK(self));
	self->fType = in_type;
}

SLIM_API slim_bool
TSVGContentError_SetSAXError(TSVGContentError *self, TString in_id, slim_int in_line, slim_int in_col)
{
	SLIM_ASSERT(TSVGContentError_IsOK(self));
	
	TSVGContentError_SetError(self, SLIM_SVG_CONTENT_E_SAX);

	self->fParameter.uSAX.fLine = in_line;
	self->fParameter.uSAX.fColumn = in_col;
	self->fParameter.uSAX.fID = String_NewTS(in_id);

	if (!self->fParameter.uSAX.fID) {
		SLIM_SVG_TRACE();
		return slim_false;;
	}

	return slim_true;
}


SLIM_API void
TSVGContentError_Tidy(TSVGContentError *self)
{
	switch (self->fType) {
	case SLIM_SVG_CONTENT_E_SAX:
		if (self->fParameter.uSAX.fID) {
			TString_Delete(self->fParameter.uSAX.fID);
			self->fParameter.uSAX.fID = slim_nil; /* for safe */
		}
		break;
	default:
		break;
	}
}

/*
 * SVGMessageQueue (TSVGMessageQueue subclass)
 */
static void
SVGMessageQueue_TidyItem(TMessageQueue* self, TMessageItem* in_item)
{
	TSVGMessageItem* item;
	
	item = (TSVGMessageItem*)in_item;

	switch(in_item->fType) {
	case SLIM_SVG_MESSAGE_TYPE_REQUEST_URL:
		TFixedString_Delete(item->uRequestURL.fURL);
		item->uRequestURL.fURL = slim_nil;
		if (item->uRequestURL.fRequest) {
			TRequestURLContext_Release(RequestURLContext_Entity(item->uRequestURL.fRequest));
			item->uRequestURL.fRequest = slim_nil; /* for safe */
		}
		break;
	case SLIM_SVG_MESSAGE_TYPE_NOTIFY_ANCHOR_ACTIVATED:
		TRequestURLContext_Release(RequestURLContext_Entity(item->uNotifyAnchorActivated.fRequest));
		item->uNotifyAnchorActivated.fRequest = slim_nil; /* for safe */
		break;
	case SLIM_SVG_MESSAGE_TYPE_NOTIFY_CONTENT_ERROR:
		TSVGContentError_Tidy(&item->uNotifyContentError.fError);
		break;
	case SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_ERROR:
		break;
	case SLIM_SVG_MESSAGE_TYPE_NOTIFY_UI_EVENT:
		break;
	case SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_PARSED:
		if (item->uNotifyDocParsed.fRequest) {
			TRequestURLContext_Release(RequestURLContext_Entity(item->uNotifyDocParsed.fRequest));
			item->uNotifyDocParsed.fRequest = slim_nil; /* for safe */
		}
		break;
	case SLIM_SVG_MESSAGE_TYPE_ALERT:
		TString_Delete(item->uAlert.fMessage);
		break;
	case SLIM_SVG_MESSAGE_TYPE_QUERY_ANIMATIONS_PAUSED:
	case SLIM_SVG_MESSAGE_TYPE_PAUSE_ANIMATIONS:
	case SLIM_SVG_MESSAGE_TYPE_UNPAUSE_ANIMATIONS:
		break;
	default:
		SLIM_ASSERT(slim_false);
		break;
	}
}

slim_bool 
TSVGMessageQueue_Post_RequestURL(TMessageQueue* self, TFixedString in_url, slim_svg_request in_req)
{
	slim_bool ok;
	TRequestURLContext req;
	TSVGMessageItem_RequestURL msg;

	req = RequestURLContext_Entity(in_req);
	if (req) {
		TRequestURLContext_AddRef(req);
	}

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_REQUEST_URL;
	msg.fRequest = in_req;
	msg.fURL     = FixedString_NewFS(in_url);
	if (!msg.fURL) {
		if (req) {
			TRequestURLContext_Release(req);
		}
		return slim_false;
	}


	ok = TMessageQueue_Post(self, &(msg.fBase));
	if (!ok) {
		SVGMessageQueue_TidyItem(self, &(msg.fBase));
	}

	return ok;
}

slim_bool
TSVGMessageQueue_Post_NotifyAnchorActivated(TMessageQueue* self, slim_svg_request in_req)
{
	slim_bool ok;
	TSVGMessageItem_NotifyAnchorActivated msg;
	TRequestURLContext req;

	req = RequestURLContext_Entity(in_req);
	if (req) {
		TRequestURLContext_AddRef(req);
	}

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_NOTIFY_ANCHOR_ACTIVATED;
	msg.fRequest = in_req;

	ok = TMessageQueue_Post(self, &(msg.fBase));
	if (!ok) {
		SVGMessageQueue_TidyItem(self, &(msg.fBase));
	}

	return ok;
}

slim_bool
TSVGMessageQueue_Post_NotifyContentError(TMessageQueue *self, slim_svg_content in_src, TSVGContentError *in_err)
{
	slim_bool ok;
	TSVGMessageItem_NotifyContentError msg;

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_NOTIFY_CONTENT_ERROR;
	msg.fContent = in_src;
	ok = TSVGContentError_InitCopy(&(msg.fError), in_err);
	if (!ok) {
		SLIM_SVG_TRACE();
		return slim_false;

	}

	return TMessageQueue_Post(self, &msg.fBase);
}

slim_bool
TSVGMessageQueue_Post_NotifyContentErrorByType(TMessageQueue *self, slim_svg_content in_src, slim_int in_type)
{
	TSVGContentError error;
	slim_bool ok;
	
	TSVGContentError_Init(&error);
	TSVGContentError_SetError(&error, in_type);
	ok = TSVGMessageQueue_Post_NotifyContentError(self, in_src, &error);
	TSVGContentError_Tidy(&error);
	SLIM_SVG_TRACE_IF(!ok);

	return ok;
}

slim_bool
TSVGMessageQueue_Post_NotifyDocError(TMessageQueue *self, slim_int in_type, slim_svg_content in_doc, slim_int in_elem_id)
{
	TSVGMessageItem_NotifyDocError msg;

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_ERROR;
	msg.fErrorType = in_type;
	msg.fDocument = in_doc;
	msg.fElementID = in_elem_id;

	return TMessageQueue_Post(self, &msg.fBase);
}

slim_bool
TSVGMessageQueue_Post_NotifyUIEvent(TMessageQueue *self, TSVGUIEvent* in_evt)
{
	TSVGMessageItem_NotifyUIEvent msg;

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_NOTIFY_UI_EVENT;
	msg.fEvent      = *in_evt;

	return TMessageQueue_Post(self, &msg.fBase);
}

slim_bool
TSVGMessageQueue_Post_NotifyDocParsed(TMessageQueue *self, slim_svg_request in_req)
{
	slim_bool ok;
	TRequestURLContext req;
	TSVGMessageItem_NotifyDocParsed msg;

	req = RequestURLContext_Entity(in_req);
	if (req) {
		TRequestURLContext_AddRef(req);
	}

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_NOTIFY_DOC_PARSED;
	msg.fRequest    = in_req;

	ok = TMessageQueue_Post(self, &msg.fBase);
	if (!ok) {
		SVGMessageQueue_TidyItem(self, &(msg.fBase));
	}

	return ok;
}

slim_bool
TSVGMessageQueue_Post_QueryAnimationsPaused(TMessageQueue *self)
{
	TSVGMessageItem_QueryAnimationsPaused msg;

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_QUERY_ANIMATIONS_PAUSED;

	return TMessageQueue_Post(self, &msg.fBase);
}

slim_bool
TSVGMessageQueue_Post_PauseAnimations(TMessageQueue *self)
{
	TSVGMessageItem_PauseAnimations msg;

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_PAUSE_ANIMATIONS;

	return TMessageQueue_Post(self, &msg.fBase);
}

slim_bool
TSVGMessageQueue_Post_UnpauseAnimations(TMessageQueue *self)
{
	TSVGMessageItem_UnpauseAnimations msg;

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_UNPAUSE_ANIMATIONS;

	return TMessageQueue_Post(self, &msg.fBase);
}

slim_bool
TSVGMessageQueue_Post_Alert(TMessageQueue *self, slim_char *in_s, slim_int in_len)
{
	TSVGMessageItem_Alert msg;

	msg.fBase.fType = SLIM_SVG_MESSAGE_TYPE_ALERT;
	msg.fMessage = String_NewSS(in_s, in_len);
	if (slim_nil == msg.fMessage) {
		SLIM_SVG_TRACE();
		return slim_false;
	}

	return TMessageQueue_Post(self, &msg.fBase);
}

void
TSVGMessageResponse_SetRequestURL(TSVGMessageResponse* self, slim_svg_request in_req, TContentSource in_source)
{
	self->uRequestURL.fBase.fType = SLIM_SVG_MESSAGE_TYPE_REQUEST_URL;
	self->uRequestURL.fRequest = in_req;
	self->uRequestURL.fSource  = in_source;
}

void
TSVGMessageResponse_SetQueryAnimationPaused(TSVGMessageResponse* self, slim_bool in_paused)
{
	self->uQueryAnimationsPaused.fBase.fType = SLIM_SVG_MESSAGE_TYPE_QUERY_ANIMATIONS_PAUSED;
	self->uQueryAnimationsPaused.fPaused = in_paused;
}

void
TSVGMessageResponse_SetAlert(TSVGMessageResponse* self)
{
	self->uAlert.fBase.fType = SLIM_SVG_MESSAGE_TYPE_ALERT;
}

SLIM_ROM TMessageQueueClass cSlim_SVGMessageQueueClass
= { sizeof(TSVGMessageItem), SVGMessageQueue_TidyItem };

SLIM_ROM TSVGPref cSlim_SVGPref_Default 
= { SLIM_I18N_LANGSET_UNIVERSAL,  /* fLangSet */
	SLIM_CHARSET_SHIFT_JIS,       /* fCharset */
	60,                           /* fMaxStayTotal  */
	25,                           /* fMaxStayDepot  */
	25,                           /* fMaxStayMake   */
	25,                           /* fMaxStayReader */
	SLIM_SVG_SMOOTH_FULL,         /* fSmooth        */
	16,                           /* fPlayerLimit   */
	64,                           /* fDocLimit      */
	128,                          /* fImageLimit    */
	slim_false,                   /* fDebugVerbose  */
	SLIM_COLOR_BLACK,			  /* fAchorTextColor */
	slim_false,					  /* fReplaceResource */	
	slim_nil,                     /* fSystemLanguage */
};

void
TSVGPrefSet_Initialize(TSVGPrefSet *self)
{
	slim_memcpy(&(self->fPref), (TSVGPref*)&cSlim_SVGPref_Default,sizeof(TSVGPref));
	slim_memset(&self->fFlag, slim_false, sizeof(TSVGPrefFlag));
}

void
TSVGPrefSet_Finalize(TSVGPrefSet *self)
{
}

slim_int
TSVGPrefSet_Langset(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fLangset)) {
		return TSVGPrefSet_Pref(self, fLangset);
	} else {
		return cSlim_SVGPref_Default.fLangset;
	}
}

slim_int
TSVGPrefSet_Charset(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fCharset)) {
		return TSVGPrefSet_Pref(self, fCharset);
	} else {
		return cSlim_SVGPref_Default.fCharset;
	}
}

slim_int
TSVGPrefSet_MaxStayTotal(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fMaxStayTotal)) {
		return TSVGPrefSet_Pref(self, fMaxStayTotal);
	} else {
		return cSlim_SVGPref_Default.fMaxStayTotal;
	}
}

slim_int
TSVGPrefSet_MaxStayDepot(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fMaxStayDepot)) {
		return TSVGPrefSet_Pref(self, fMaxStayDepot);
	} else {
		return cSlim_SVGPref_Default.fMaxStayDepot;
	}
}

slim_int
TSVGPrefSet_MaxStayMake(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fMaxStayMake)) {
		return TSVGPrefSet_Pref(self, fMaxStayMake);
	} else {
		return cSlim_SVGPref_Default.fMaxStayMake;
	}
}

slim_int
TSVGPrefSet_MaxStayRender(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fMaxStayRender)) {
		return TSVGPrefSet_Pref(self, fMaxStayRender);
	} else {
		return cSlim_SVGPref_Default.fMaxStayRender;
	}
}

slim_int
TSVGPrefSet_Smooth(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fSmooth)) {
		return TSVGPrefSet_Pref(self, fSmooth);
	} else {
		return cSlim_SVGPref_Default.fSmooth;
	}
}

slim_int
TSVGPrefSet_PlayerLimit(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fPlayerLimit)) {
		return TSVGPrefSet_Pref(self, fPlayerLimit);
	} else {
		return cSlim_SVGPref_Default.fPlayerLimit;
	}
}

slim_int
TSVGPrefSet_DocumentLimit(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fDocumentLimit)) {
		return TSVGPrefSet_Pref(self, fDocumentLimit);
	} else {
		return cSlim_SVGPref_Default.fDocumentLimit;
	}
}

slim_int
TSVGPrefSet_ImageLimit(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fImageLimit)) {
		return TSVGPrefSet_Pref(self, fImageLimit);
	} else {
		return cSlim_SVGPref_Default.fImageLimit;
	}
}

slim_bool
TSVGPrefSet_DebugVerbose(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fDebugVerbose)) {
		return TSVGPrefSet_Pref(self, fDebugVerbose);
	} else {
		return cSlim_SVGPref_Default.fDebugVerbose;
	}
}

/**
 *	@return slim_true  value of TColor already been assigned to Pref.
 *  @return slim_false value of TColor not been assigned to Pref. be not assign out_color.
 */
slim_bool
TSVGPrefSet_AnchorTextColor(TSVGPrefSet *self, TColor *out_color)
{
	if (TSVGPrefSet_Flag(self, fAnchorTextColor)) {
		*out_color = TSVGPrefSet_Pref(self, fAnchorTextColor);
		return slim_true;
	} else {
		return slim_false;
	}
}

slim_bool
TSVGPrefSet_ReplaceResource(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fReplaceResource)) {
		return TSVGPrefSet_Pref(self, fReplaceResource);
	} else {
		return cSlim_SVGPref_Default.fReplaceResource;
	}
}

TString
TSVGPrefSet_SystemLanguage(TSVGPrefSet *self)
{
	if (TSVGPrefSet_Flag(self, fSystemLanguage)) {
		return TSVGPrefSet_Pref(self, fSystemLanguage);
	} else {
		return cSlim_SVGPref_Default.fSystemLanguage;
	}
}

/* 
 * type encapsulation
 */

slim_svg_content
slim_svg_index_content(slim_pix in_item)
{
	return (slim_svg_content)in_item;
}

slim_pix
slim_svg_content_index(slim_svg_content in_content)
{
	return (slim_pix)in_content;
}

/*
 * Guess charset
 *  cf. TGuessTextTokenHandler_HandleToken
 */
static slim_int
slim_svg_xml_decl_encoding(slim_char *in_s, slim_int in_len)
{
	slim_split_ss encoding;
	TCharSetInfo *chset_info;

	encoding.len = 0;
	/* Set the 4th argument to slim_true for strict mode. */
	if (!XMLTokenizer_ParseXMLDecl(in_s, in_len, SLIM_CHARSET_UTF_8 /* Ugh! */,
								   slim_true, slim_nil, &encoding, slim_nil))
		return SLIM_CHARSET_UNKNOWN;

	chset_info = CharSetInfo_Find(encoding.s, encoding.len);
	if(!chset_info || chset_info->fBase.fID == SLIM_CHARSET_UNKNOWN)
		return SLIM_CHARSET_UNKNOWN;

	return chset_info->fBase.fID;
}

SLIM_API slim_int
slim_svg_guess_charset(slim_char *in_s, slim_int in_len)
{
	slim_split_ss ss[2];

	SLIM_SPLIT_SS_SET(ss[0], in_s, in_len);

	if (!slim_splafter_str(ss, SLIM_T("<?xml")))
		return SLIM_CHARSET_UNCERTAIN;
	if (!slim_splbefore_str(ss, SLIM_T("?>")))
		return SLIM_CHARSET_UNCERTAIN;
	ss[0] = ss[1];
	slim_ss_skipwhite(&ss[0].s, &ss[0].len);
	return slim_svg_xml_decl_encoding(ss[0].s, ss[0].len);
}

SLIM_API void
I18NConverter_SVGInitialize(TI18NConverterClass *in_class, slim_int in_arch_langset)
{
	I18NConverter_Initialize(in_class, in_arch_langset);
}

SLIM_API void
I18NConverter_SVGFinalize(TI18NConverterClass *in_class)
{
	I18NConverter_Finalize(in_class);
}


#else
typedef slim_opaque slim_this_is_just_a_trick;
#endif /* SLIM_CONFIG_USE_SVG */


