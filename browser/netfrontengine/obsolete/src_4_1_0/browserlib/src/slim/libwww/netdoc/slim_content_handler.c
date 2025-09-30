/*
	slim_content_handler.c
	Copyright(c) 1996-2008 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>


static slim_pix
ContentHandler_NewHolder(TContentHandlerClass *myclass, slim_int in_mime, slim_pix in_handler)
{
	slim_pix pix, parent_pix;
	TContentHandlerHolder *holder;

	pix = TDataArena_NewItem(myclass->fDataArena, sizeof(TContentHandlerHolder));
	if(!pix)
		return slim_pix_nil;
	holder = TDataArena_LocateItem(myclass->fDataArena, pix);
	holder->fMIMEType = in_mime;
	holder->fHandlerPix = in_handler;
	TDataArena_UnlocateItem(myclass->fDataArena, pix);

	if(in_mime == SLIM_MIME_UNKNOWN)
		return pix;

	if(MIMEInfo_IDIsText(myclass->fMIMEInfoClass, in_mime))
		parent_pix = myclass->fTextRoot;
	else
		parent_pix = myclass->fBinRoot;
	TDataArena_ChainChildLast(myclass->fDataArena, parent_pix, pix);

	return pix;
}

static slim_pix
ContentHandler_NewHandler(TContentHandlerClass *myclass, slim_int in_type)
{
	slim_pix pix;
	slim_int size;
	TContentHandler *handler;

	switch(in_type){
	case SLIM_CONTHNDL_TYPE_INTERNAL:
		size = sizeof(TContentHandler_Internal);
		break;
	case SLIM_CONTHNDL_TYPE_EXTERNAL:
		size = sizeof(TContentHandler_External);
		break;
	case SLIM_CONTHNDL_TYPE_CALLBACK:
		size = sizeof(TContentHandler_Callback);
		break;
	default:
		return slim_pix_nil;
	}

	pix = TDataArena_NewItem(myclass->fDataArena, size);
	if(!pix)
		return slim_pix_nil;
	handler = TDataArena_LocateItem(myclass->fDataArena, pix);
	handler->uCommon.fClass = myclass;
	handler->uCommon.fType = in_type;
	TDataArena_UnlocateItem(myclass->fDataArena, pix);

	TDataArena_ChainChildLast(myclass->fDataArena, myclass->fHandlerRoot, pix);
	return pix;
	
}

slim_pix
ContentHandler_NewExternalHandler(TContentHandlerClass *myclass)
{
	return ContentHandler_NewHandler(myclass, SLIM_CONTHNDL_TYPE_EXTERNAL);
}

slim_pix
ContentHandler_FindOrNewExternalHandler(TContentHandlerClass *myclass)
{
	slim_pix pix;
	pix = ContentHandler_FindExternalHandler(myclass);
	if(pix)
		return pix;
	return ContentHandler_NewExternalHandler(myclass);
}

slim_pix
ContentHandler_NewInternalHandler(TContentHandlerClass *myclass, TContentParserClass *in_parser, TNetDocProcessorClass *in_processor)
{
	slim_pix pix;
	TContentHandler_Internal *handler;
	TNetDocEvaluator *evaluator = slim_nil;

	evaluator = slim_memory_zeroalloc(sizeof(TNetDocEvaluator));
	if (evaluator == slim_nil) {
		return slim_pix_nil;
	}

	pix = ContentHandler_NewHandler(myclass, SLIM_CONTHNDL_TYPE_INTERNAL);
	if (pix == slim_pix_nil) {
		slim_memory_free(evaluator);
		return slim_pix_nil;
	}
	handler = TDataArena_LocateItem(myclass->fDataArena, pix);
	handler->fEvaluator = evaluator;
	handler->fEvaluator->fContentParserClass = in_parser;
	handler->fEvaluator->fNetDocProcessorClass = in_processor;
	TDataArena_UnlocateItem(myclass->fDataArena, pix);
	return pix;
}

slim_pix
ContentHandler_FindOrNewInternalHandler(TContentHandlerClass *myclass, TContentParserClass *in_parser, TNetDocProcessorClass *in_processor)
{
	slim_pix pix;
	pix = ContentHandler_FindInternalHandler(myclass, in_parser, in_processor);
	if(pix)
		return pix;
	return ContentHandler_NewInternalHandler(myclass, in_parser, in_processor);

}

slim_pix
ContentHandler_NewCallbackHandler(TContentHandlerClass *myclass, ContentHandler_Callback_HandleProc in_handle, ContentHandler_Callback_TidyProc in_tidy, slim_opaque in_arg)
{
	slim_pix pix;
	TContentHandler_Callback *handler;

	pix = ContentHandler_NewHandler(myclass, SLIM_CONTHNDL_TYPE_CALLBACK);
	if(!pix)
		return slim_pix_nil;

	handler = TDataArena_LocateItem(myclass->fDataArena, pix);
	handler->fHandleProc = in_handle;
	handler->fTidyProc = in_tidy;
	handler->fUserData = in_arg;
	TDataArena_UnlocateItem(myclass->fDataArena, pix);
	return pix;

}

slim_pix
ContentHandler_FindOrNewCallbackHandler(TContentHandlerClass *myclass, ContentHandler_Callback_HandleProc in_handle, ContentHandler_Callback_TidyProc in_tidy, slim_opaque in_arg)
{
	slim_pix pix;
	pix = ContentHandler_FindCallbackHandler(myclass, in_handle, in_tidy, in_arg);
	if(pix)
		return pix;
	return ContentHandler_NewCallbackHandler(myclass, in_handle, in_tidy, in_arg);
}

static slim_pix
ContentHandler_FindHolder(TContentHandlerClass *myclass, slim_int in_mime_type)
{
	slim_pix cur, pix;
	TContentHandlerHolder *holder;

	if(in_mime_type == SLIM_MIME_UNKNOWN)
		return myclass->fUnknownHolder;

	if(MIMEInfo_IDIsText(myclass->fMIMEInfoClass, in_mime_type))
		pix = myclass->fTextRoot;
	else
		pix = myclass->fBinRoot;
	if(!pix)
		return slim_pix_nil;

	cur = TDataArena_FirstChild(myclass->fDataArena, pix);
	pix = slim_pix_nil;
	while(cur){
		holder = TDataArena_LocateItem(myclass->fDataArena, cur);
		if(holder->fMIMEType == in_mime_type)
			pix = cur;
		TDataArena_UnlocateItem(myclass->fDataArena, cur);
		if(pix)
			break;
		cur = TDataArena_NextItem(myclass->fDataArena, cur);
	}
	return pix;
}

static slim_pix
ContentHandler_FindOrNewHolder(TContentHandlerClass *myclass, slim_int in_mime_type)
{
	slim_pix holder_pix;

	holder_pix = ContentHandler_FindHolder(myclass, in_mime_type);
	if(holder_pix)
		return holder_pix;

	return ContentHandler_NewHolder(myclass, in_mime_type, slim_pix_nil);
}

static slim_pix
ContentHandler_FindHandlerByHandler(TContentHandlerClass *myclass, TContentHandler *in_cmp)
{
	slim_pix cur;
	TContentHandler *handler;
	slim_bool found;

	cur = TDataArena_FirstChild(myclass->fDataArena, myclass->fHandlerRoot);
	if(!cur)
		return slim_pix_nil;
	while(cur){
		found = slim_false;
		handler = TDataArena_LocateItem(myclass->fDataArena, cur);
		if (in_cmp->uCommon.fType != handler->uCommon.fType) {
			TDataArena_UnlocateItem(myclass->fDataArena, cur);
			cur = TDataArena_NextItem(myclass->fDataArena, cur);
			continue;
		}
		switch(in_cmp->uCommon.fType){
		case SLIM_CONTHNDL_TYPE_INTERNAL:
			found = (handler->uInternal.fEvaluator->fContentParserClass == in_cmp->uInternal.fEvaluator->fContentParserClass);
			found = found && (handler->uInternal.fEvaluator->fNetDocProcessorClass == in_cmp->uInternal.fEvaluator->fNetDocProcessorClass);
			break;
		case SLIM_CONTHNDL_TYPE_EXTERNAL:
			found = slim_true;
			break;
		case SLIM_CONTHNDL_TYPE_CALLBACK:
			found = (handler->uCallback.fHandleProc == in_cmp->uCallback.fHandleProc
				 && handler->uCallback.fTidyProc == in_cmp->uCallback.fTidyProc);
			found = found && (handler->uCallback.fUserData == in_cmp->uCallback.fUserData);
			break;
		default:
			found = slim_false;
			break;
		}
		TDataArena_UnlocateItem(myclass->fDataArena, cur);
		if(found)
			return cur;
		cur = TDataArena_NextItem(myclass->fDataArena, cur);
	}
	return slim_pix_nil;
}

slim_pix
ContentHandler_FindExternalHandler(TContentHandlerClass *myclass)
{
	TContentHandler handler;
	handler.uCommon.fType = SLIM_CONTHNDL_TYPE_EXTERNAL;
	return ContentHandler_FindHandlerByHandler(myclass, &handler);
}

slim_pix
ContentHandler_FindInternalHandler(TContentHandlerClass *myclass, TContentParserClass *in_parser, TNetDocProcessorClass *in_processor)
{
	TContentHandler handler;
	TNetDocEvaluator evaluator;

	handler.uCommon.fType = SLIM_CONTHNDL_TYPE_INTERNAL;
	evaluator.fContentParserClass = in_parser;
	evaluator.fNetDocProcessorClass = in_processor;
	handler.uInternal.fEvaluator = &evaluator;
	return ContentHandler_FindHandlerByHandler(myclass, &handler);
}

slim_pix
ContentHandler_FindCallbackHandler(TContentHandlerClass *myclass, ContentHandler_Callback_HandleProc in_handle, ContentHandler_Callback_TidyProc in_tidy, slim_opaque in_data)
{
	TContentHandler handler;
	handler.uCommon.fType = SLIM_CONTHNDL_TYPE_CALLBACK;
	handler.uCallback.fHandleProc = in_handle;
	handler.uCallback.fTidyProc = in_tidy;
	handler.uCallback.fUserData = in_data;
	return ContentHandler_FindHandlerByHandler(myclass, &handler);
}

slim_pix
ContentHandler_FindHandler(TContentHandlerClass *myclass, slim_int in_mime_type)
{
	slim_pix pix, handler_pix;
	TContentHandlerHolder *holder;

	pix = ContentHandler_FindHolder(myclass, in_mime_type);
	if(!pix)
		return slim_pix_nil;
	holder = TDataArena_LocateItem(myclass->fDataArena, pix);
	handler_pix = holder->fHandlerPix;
	TDataArena_UnlocateItem(myclass->fDataArena, pix);
	return handler_pix;
}

slim_pix
ContentHandler_GetHandler(TContentHandlerClass *self, slim_int in_mime_type)
{
	slim_pix holder_pix, handler_pix;
	TContentHandlerHolder *holder;

	holder_pix = ContentHandler_FindOrNewHolder(self, in_mime_type);
	if(!holder_pix)
		return slim_pix_nil;

	holder = TDataArena_LocateItem(self->fDataArena, holder_pix);
	handler_pix = holder->fHandlerPix;
	TDataArena_UnlocateItem(self->fDataArena, holder_pix);
	return handler_pix;
}

slim_bool
ContentHandler_SetHandler(TContentHandlerClass *self, slim_int in_mime_type, slim_pix in_handler, slim_pix *out_prev_pix)
{
	slim_pix holder_pix;
	TContentHandlerHolder *holder;

	holder_pix = ContentHandler_FindOrNewHolder(self, in_mime_type);
	if(!holder_pix)
		return slim_false;

	holder = TDataArena_LocateItem(self->fDataArena, holder_pix);
	if(out_prev_pix) *out_prev_pix = holder->fHandlerPix;
	holder->fHandlerPix = in_handler;
	TDataArena_UnlocateItem(self->fDataArena, holder_pix);
	return slim_true;
}

void
ContentHandler_RemoveHandler(TContentHandlerClass *myclass, slim_pix in_pix)
{
	slim_pix cur;
	TContentHandler *handler;
	TContentHandlerHolder *holder;
	cur = TDataArena_FirstChild(myclass->fDataArena, myclass->fTextRoot);
	while(cur){
		holder = TDataArena_LocateItem(myclass->fDataArena, cur);
		if(holder->fHandlerPix == in_pix)
			holder->fHandlerPix = slim_pix_nil;
		TDataArena_UnlocateItem(myclass->fDataArena, cur);
		cur = TDataArena_NextItem(myclass->fDataArena, cur);
	}
	cur = TDataArena_FirstChild(myclass->fDataArena, myclass->fBinRoot);
	while(cur){
		holder = TDataArena_LocateItem(myclass->fDataArena, cur);
		if(holder->fHandlerPix == in_pix)
			holder->fHandlerPix = slim_pix_nil;
		TDataArena_UnlocateItem(myclass->fDataArena, cur);
		cur = TDataArena_NextItem(myclass->fDataArena, cur);
	}
	handler = TDataArena_LockItem(myclass->fDataArena, in_pix);
	TContentHandler_Tidy(handler);
	TDataArena_UnlockItem(myclass->fDataArena, in_pix);
	TDataArena_RemoveItem(myclass->fDataArena, in_pix);
}

slim_bool
ContentHandler_Initialize(TContentHandlerClass *myclass, TDataArena *in_arena, TMIMEInfoClass *in_mimeclass, TBrowser *in_browser)
{
	slim_pix unknown_handler_pix;
	myclass->fMIMEInfoClass = in_mimeclass;
	myclass->fDataArena = in_arena;
	myclass->fTextRoot = TDataArena_NewItem(myclass->fDataArena, 1);
	if(!myclass->fTextRoot)
		return slim_false;
	myclass->fBinRoot = TDataArena_NewItem(myclass->fDataArena, 1);
	if(!myclass->fBinRoot)
		return slim_false;
	myclass->fHandlerRoot = TDataArena_NewItem(myclass->fDataArena, 1);
	if(!myclass->fHandlerRoot)
		return slim_false;
	myclass->fUnknownHolder = ContentHandler_NewHolder(myclass, SLIM_MIME_UNKNOWN, slim_pix_nil);
	if(!myclass->fUnknownHolder)
		return slim_false;

	unknown_handler_pix = ContentHandler_NewExternalHandler(myclass);
	if(!unknown_handler_pix)
		return slim_false;
	if (!ContentHandler_SetHandler(myclass, SLIM_MIME_UNKNOWN, unknown_handler_pix, slim_nil)) {
		return slim_false;
	}

	myclass->fBrowser = in_browser;
	return slim_true;
}

static void
ContentHandler_RemoveAll(TContentHandlerClass *myclass, slim_pix in_root)
{
	slim_pix cur, next;
	TContentHandler *handler;
	cur = TDataArena_FirstChild(myclass->fDataArena, in_root);
	while(cur){
		next = TDataArena_NextItem(myclass->fDataArena, cur);
		handler = TDataArena_LockItem(myclass->fDataArena, cur);
		TContentHandler_Tidy(handler);
		TDataArena_UnlockItem(myclass->fDataArena, cur);
		TDataArena_RemoveItem(myclass->fDataArena, cur);
		cur = next;
	}
	TDataArena_RemoveItem(myclass->fDataArena, in_root);
}

static void
ContentHandler_RemoveAllHolder(TContentHandlerClass *myclass, slim_pix in_root)
{
	slim_pix cur, next;
	cur = TDataArena_FirstChild(myclass->fDataArena, in_root);
	while (cur != slim_pix_nil) {
		next = TDataArena_NextItem(myclass->fDataArena, cur);
		TDataArena_RemoveItem(myclass->fDataArena, cur);
		cur = next;
	}
	TDataArena_RemoveItem(myclass->fDataArena, in_root);
}

void
ContentHandler_Finalize(TContentHandlerClass *myclass)
{
	ContentHandler_RemoveAllHolder(myclass, myclass->fTextRoot);
	ContentHandler_RemoveAllHolder(myclass, myclass->fBinRoot);
	ContentHandler_RemoveAll(myclass, myclass->fHandlerRoot);
	TDataArena_RemoveItem(myclass->fDataArena, myclass->fUnknownHolder);
}

static slim_int
TContentHandler_Internal_HandleContent(TContentHandler_Internal *self, TContent in_content, TBrowserPane *in_pane)
{
	slim_int result;

	if(!in_pane || in_content != in_pane->fNextContent){
		if(in_content){
			TContent_Abort(in_content);
			TContent_Close(in_content);
		}
		return SLIM_E_INVAL;
	}
	result = TBrowserPane_ChangeContent(in_pane, self->fEvaluator);
	if(result != SLIM_E_OK)
		return result;
	return SLIM_E_OK;
}

static slim_int
TContentHandler_External_HandleContent(TContentHandler_External *self, TContent in_content, TBrowserPane *in_pane)
{
	slim_int result;
	TBrowser *browser = self->fCommon.fClass->fBrowser;
	
	result = THelperApp_FindAndNewStream(&browser->fHelperApp, in_content);
	if (result != SLIM_E_OK){
		return SLIM_E_NOTFOUND;
	}

	/* NOTE: HELPER_TYPEAVAIL must be posted before posting CONTENTSTATE(TRANSFERED) */
	SLIM_LOG_FUNCENTER(THelperApp, Progress, &browser->fHelperApp, (""));
	THelperApp_Progress(&browser->fHelperApp);
	SLIM_LOG_FUNCEXIT((""));

	if(in_pane && in_content == in_pane->fNextContent){
		TBrowserPane_RobNextContent(in_pane);
		if(in_pane->fPaneFlag & SLIM_PANE_NEWFRAME){
			if(!TBrowserPane_OpenBlankPage(in_pane, slim_nil, SLIM_CONTENT_BY_FRAME)){
				return SLIM_E_NOMEM;
			}
			in_pane->fNextFlag |= SLIM_PANE_WINDOW_OPENED;
		}
	}else{
		TContent_Close(in_content);
	}
	return SLIM_E_OK;
}

static void
ContentHandler_HandleUnknownContent(TContentHandlerClass *in_class, TContent in_content, TBrowserPane *in_pane)
{
	TBrowser *browser = in_class->fBrowser;
	
	if(in_pane && in_content == in_pane->fNextContent){
		TBrowser_PostError(browser, SLIM_BROWSER_ERROR_TYPE_PANE, in_pane, SLIM_BROWSER_ERROR_BADMIMETYPE, TContent_URL(in_content), 0);
		TBrowser_PostContentError(browser, in_pane, SLIM_CONTENT_E_BADMIMETYPE, -1, TContent_URL(in_content), TContent_By(in_content), slim_false, slim_true);
		TBrowserPane_CloseNextContent(in_pane, SLIM_PANE_CLOSENEXT_UNKNOWN_CONT);
	}else{
		TContent_Abort(in_content);
		TContent_Close(in_content);
	}
}

slim_int
TContentHandler_HandleContent(TContentHandler *self, TContent in_content, TBrowserPane *in_pane)
{
	slim_int result;

	switch(self->uCommon.fType){
	case SLIM_CONTHNDL_TYPE_INTERNAL:
		result = TContentHandler_Internal_HandleContent(&self->uInternal, in_content, in_pane);
		break;
	case SLIM_CONTHNDL_TYPE_EXTERNAL:
		result = TContentHandler_External_HandleContent(&self->uExternal, in_content, in_pane);
		break;
	case SLIM_CONTHNDL_TYPE_CALLBACK:
		if(!self->uCallback.fHandleProc){
			result = SLIM_E_NOTFOUND;
			break;
		}
		result = self->uCallback.fHandleProc(&self->uCallback, in_content, in_pane);
		break;
	default:
		result = SLIM_E_NOTFOUND;
		break;
	}
	return result;
}

slim_int
ContentHandler_HandleContent(TContentHandlerClass *in_class, slim_pix in_handler_pix, TContent in_content, TBrowserPane *in_pane)
{
	TContentHandler *self;
	slim_int result;
	if(!in_handler_pix)
		return SLIM_E_GENERIC;
	self = ContentHandler_LockItem(in_class, in_handler_pix);
	result = TContentHandler_HandleContent(self, in_content, in_pane);
	ContentHandler_UnlockItem(in_class, in_handler_pix);
	return result;
}

slim_int
ContentHandler_FindHandlerAndHandleContent(TContentHandlerClass *in_class, slim_int in_mime_type, TContent in_content, TBrowserPane *in_pane)
{
	slim_int result;
	slim_pix handler_pix;

	handler_pix = ContentHandler_FindHandler(in_class, in_mime_type);
	if (handler_pix == slim_pix_nil) {
		handler_pix = ContentHandler_FindHandler(in_class, SLIM_MIME_UNKNOWN);
	}

	if (handler_pix != slim_pix_nil) {
		result = ContentHandler_HandleContent(in_class, handler_pix, in_content, in_pane);
	} else {
		result = SLIM_E_NOTFOUND;
	}

	if (result == SLIM_E_NOTFOUND) {
		ContentHandler_HandleUnknownContent(in_class, in_content, in_pane);
	}

	return result;
}

slim_int
ContentHandler_OpenContentAndHandleIt(TContentHandlerClass *in_class, TContentRequest *in_req, slim_int in_mime_type)
{
	TContent cont;
	slim_int err;
	err = Content_Open(&in_class->fBrowser->fContentClass, in_req, &cont);
	if(err != SLIM_E_OK)
		return err;
	TContent_SetContentType(cont, in_mime_type);
	return ContentHandler_FindHandlerAndHandleContent(in_class, in_mime_type, cont, slim_nil);
}

void
TContentHandler_Tidy(TContentHandler *self)
{
	switch(self->uCommon.fType){
	case SLIM_CONTHNDL_TYPE_INTERNAL:
		if (self->uInternal.fEvaluator != slim_nil) {
			slim_memory_free(self->uInternal.fEvaluator);
			self->uInternal.fEvaluator = slim_nil;
		}
		return;
	case SLIM_CONTHNDL_TYPE_EXTERNAL:
		return;
	case SLIM_CONTHNDL_TYPE_CALLBACK:
		if(!self->uCallback.fTidyProc)
			return;
		self->uCallback.fTidyProc(&self->uCallback);
		return;
	default:
		break;
	}
}

