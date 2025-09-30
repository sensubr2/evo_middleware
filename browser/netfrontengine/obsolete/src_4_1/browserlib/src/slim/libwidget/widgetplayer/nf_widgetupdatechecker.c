/*
	nf_widgetupdatechecker.c
	Copyright(c) 2008-2010 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/**
 * @file  nf_widgetupdatechecker.c
 */

#include <slim/slim.h>

#ifdef SLIM_CONFIG_USE_WIDGET_UPDATE
#include <slim/private/widget/widgetplayer/widget/widgetupdatechecker.h>
#include <slim/private/widget/widgetplayer/widget/widget.h>

/* TWidgetUpdateChecker */

static void
TWidgetUpdateChecker_AbortOne(TWidgetUpdateChecker *self, TWidgetUpdateProcessor *in_processor)
{
	TWidgetUpdateCheckContext *context;
	slim_pix cur, nxt;
	TWidgetUpdateProcessor *p;
	TWidgetUpdateRetriever *r;

	context = &self->fContext;

	cur = TWidgetUpdateProcessorList_First(&context->fPreProcessors);
	while (cur != slim_pix_nil) {
		nxt = TWidgetUpdateProcessorList_Next(&context->fPreProcessors, cur);
		p = TWidgetUpdateProcessorList_GetItem(&context->fPreProcessors, cur);
		if (p == in_processor) {
			TWidgetUpdateProcessor_AbortPreProgress(p);
			TWidgetUpdateProcessorList_Remove(&context->fPreProcessors, cur);
			break;
		}
		cur = nxt;
	}

	cur = TWidgetUpdateRetrieverList_First(&context->fRetrievers);
	while (cur != slim_pix_nil) {
		nxt = TWidgetUpdateRetrieverList_Next(&context->fRetrievers, cur);
		r = TWidgetUpdateRetrieverList_GetItem(&context->fRetrievers, cur);
		if (TWidgetUpdateRetriever_Abort(r, in_processor)) {
			TWidgetUpdateRetrieverList_Remove(&context->fRetrievers, cur);
			TWidgetUpdateRetriever_Delete(r);
		}
		cur = nxt;
	}
	
	cur = TWidgetUpdateProcessorList_First(&context->fPostProcessors);
	while (cur != slim_pix_nil) {
		nxt = TWidgetUpdateProcessorList_Next(&context->fPostProcessors, cur);
		p = TWidgetUpdateProcessorList_GetItem(&context->fPostProcessors, cur);
		if (p == in_processor) {
			TWidgetUpdateProcessor_AbortPostProgress(p);
			TWidgetUpdateProcessorList_Remove(&context->fPostProcessors, cur);
			break;
		}
		cur = nxt;
	}
}

static void
TWidgetUpdateChecker_AbortRetrieversFor(TWidgetUpdateChecker *self, TWidgetUpdateProcessor *in_processor)
{
	TWidgetUpdateCheckContext *context;
	slim_pix cur, nxt;
	TWidgetUpdateRetriever *r;

	context = &self->fContext;

	cur = TWidgetUpdateRetrieverList_First(&context->fRetrievers);
	while (cur != slim_pix_nil) {
		nxt = TWidgetUpdateRetrieverList_Next(&context->fRetrievers, cur);
		r = TWidgetUpdateRetrieverList_GetItem(&context->fRetrievers, cur);
		if (TWidgetUpdateRetriever_Abort(r, in_processor)) {
			TWidgetUpdateRetrieverList_Remove(&context->fRetrievers, cur);
			TWidgetUpdateRetriever_Delete(r);
		}
		cur = nxt;
	}
}

TWidgetUpdateChecker *
WidgetUpdateChecker_New(TBrowser *in_browser, slim_opaque in_storage, slim_opaque in_user_data)
{
	TWidgetUpdateChecker *checker;
	slim_bool ok;

	checker = slim_memory_alloc(sizeof(TWidgetUpdateChecker));
	if (!checker) {
		return slim_nil;
	}

	checker->fContentProcessor = slim_nil;
	checker->fPlayerProcessor = slim_nil;

	ok = TWidgetUpdateCheckContext_Initialize(&checker->fContext, in_browser, in_storage, in_user_data);
	if (!ok) {
		slim_memory_free(checker);
		checker = slim_nil;
	}

	return checker;
}

void
TWidgetUpdateChecker_Delete(TWidgetUpdateChecker *self)
{
	if (self->fContentProcessor) {
		TWidgetContentUpdateProcessor_Delete(self->fContentProcessor);
	}
	if (self->fPlayerProcessor) {
		TWidgetPlayerUpdateProcessor_Delete(self->fPlayerProcessor);
	}
	TWidgetUpdateCheckContext_Finalize(&self->fContext);
	slim_memory_free(self);
}

slim_int
TWidgetUpdateChecker_Progress(TWidgetUpdateChecker *self)
{
	TWidgetUpdateCheckContext *context;
	slim_pix cur, nxt;
	TWidgetUpdateProcessor *p;
	TWidgetUpdateRetriever *r;
	slim_int sleep = SLIM_INT_MAX;
	slim_int cur_sleep;

	context = &self->fContext;

	cur = TWidgetUpdateProcessorList_First(&context->fPreProcessors);
	while (cur != slim_pix_nil) {
		nxt = TWidgetUpdateProcessorList_Next(&context->fPreProcessors, cur);

		p = TWidgetUpdateProcessorList_GetItem(&context->fPreProcessors, cur);
		switch (TWidgetUpdateProcessor_PreProgress(p, &cur_sleep)) {
		case SLIM_POLL_CONTINUE:
			sleep = SLIM_MIN(sleep, cur_sleep);
			break;
		case SLIM_POLL_DONE:
			TWidgetUpdateProcessorList_Remove(&context->fPreProcessors, cur);
			break;
		case SLIM_POLL_ERROR:
			TWidgetUpdateProcessorList_Remove(&context->fPreProcessors, cur);
			TWidgetUpdateChecker_AbortRetrieversFor(self, p);
			break;
		default:
			SLIM_ASSERT(slim_false);
			break;
		}

		cur = nxt;
	}

	cur = TWidgetUpdateRetrieverList_First(&context->fRetrievers);
	while (cur != slim_pix_nil) {
		nxt = TWidgetUpdateRetrieverList_Next(&context->fRetrievers, cur);

		r = TWidgetUpdateRetrieverList_GetItem(&context->fRetrievers, cur);
		switch (TWidgetUpdateRetriever_Progress(r, &cur_sleep)) {
		case SLIM_POLL_CONTINUE:
			sleep = SLIM_MIN(sleep, cur_sleep);
			break;
		case SLIM_POLL_DONE:
			TWidgetUpdateRetrieverList_Remove(&context->fRetrievers, cur);
			TWidgetUpdateRetriever_Delete(r);
			break;
		case SLIM_POLL_ERROR:
			TWidgetUpdateRetrieverList_Remove(&context->fRetrievers, cur);
			p = TWidgetUpdateRetriever_GetProcessor(r);
			TWidgetUpdateRetriever_Delete(r);
			TWidgetUpdateChecker_AbortRetrieversFor(self, p);
			break;
		default:
			SLIM_ASSERT(slim_false);
		}

		cur = nxt;
	}
	
	cur = TWidgetUpdateProcessorList_First(&context->fPostProcessors);
	while (cur != slim_pix_nil) {
		nxt = TWidgetUpdateProcessorList_Next(&context->fPostProcessors, cur);

		p = TWidgetUpdateProcessorList_GetItem(&context->fPostProcessors, cur);
		switch (TWidgetUpdateProcessor_PostProgress(p, &cur_sleep)) {
		case SLIM_POLL_CONTINUE:
			sleep = SLIM_MIN(sleep, cur_sleep);
			break;
		case SLIM_POLL_DONE:
		case SLIM_POLL_ERROR:
			TWidgetUpdateProcessorList_Remove(&context->fPostProcessors, cur);
			TWidgetUpdateChecker_AbortRetrieversFor(self, p);
			break;
		default:
			SLIM_ASSERT(slim_false);
		}

		cur = nxt;
	}

	return sleep;
}

slim_bool
TWidgetUpdateChecker_IsUpdateRequestURL(TWidgetUpdateChecker *self, TURLString in_url)
{
	TWidgetUpdateCheckContext *context;
	slim_pix p;
	TWidgetUpdateRetriever *r;

	if (!in_url) {
		return slim_false;
	}

	context = &self->fContext;

	for (p = TWidgetUpdateRetrieverList_First(&context->fRetrievers);
		 p != slim_pix_nil;
		 p = TWidgetUpdateRetrieverList_Next(&context->fRetrievers, p)) {
		r = TWidgetUpdateRetrieverList_GetItem(&context->fRetrievers, p);
		if (TURLString_EqualUS(TContent_URL(r->fContent), in_url)) {
			return slim_true;
		}
	}

	return slim_false;
}

slim_int
TWidgetUpdateChecker_AddWidget(TWidgetUpdateChecker *self, slim_opaque in_node_id, TWidgetContentInfo *in_info, slim_int in_method)
{
	if (!self->fContentProcessor) {
		self->fContentProcessor = WidgetContentUpdateProcessor_New(&self->fContext);
		if (!self->fContentProcessor) {
			return SLIM_E_NOMEM;
		}
	}

	return TWidgetContentUpdateProcessor_AddWidget(self->fContentProcessor, in_node_id, in_info, in_method);
}

void
TWidgetUpdateChecker_RemoveWidget(TWidgetUpdateChecker *self, slim_opaque in_node_id)
{
	if (self->fContentProcessor) {
		TWidgetContentUpdateProcessor_RemoveWidget(self->fContentProcessor, in_node_id);
		if (TWidgetContentUpdateProcessor_GetNumWidgets(self->fContentProcessor) == 0) {
			TWidgetContentUpdateProcessor_Delete(self->fContentProcessor);
			self->fContentProcessor = slim_nil;
		}
	}
}

slim_int
TWidgetUpdateChecker_WidgetStartChecking(TWidgetUpdateChecker *self)
{
	slim_pix pix;

	if (!self->fContentProcessor) {
		return SLIM_E_GENERIC;
	}

	SLIM_ASSERT(TWidgetContentUpdateProcessor_GetNumWidgets(self->fContentProcessor) > 0);
	pix = TWidgetUpdateProcessorList_Append(&self->fContext.fPreProcessors, TWidgetContentUpdateProcessor_GetIF(self->fContentProcessor));
	if (pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	} else {
		return SLIM_E_OK;
	}
}

void
TWidgetUpdateChecker_WidgetAbort(TWidgetUpdateChecker *self)
{
	if (self->fContentProcessor) {
		TWidgetUpdateChecker_AbortOne(self, TWidgetContentUpdateProcessor_GetIF(self->fContentProcessor));
	}
}

slim_int
TWidgetUpdateChecker_GetWidgetUpdateCheckState(TWidgetUpdateChecker *self)
{
	if (!self->fContentProcessor) {
		return SLIM_WIDGETCONTENT_UPDATECHECK_STATE_NONE;
	}

	return TWidgetContentUpdateProcessor_GetUpdateCheckState(self->fContentProcessor);
}

slim_int
TWidgetUpdateChecker_GetWidgetUpdateErrorCode(TWidgetUpdateChecker *self)
{
	if (!self->fContentProcessor) {
		return SLIM_E_OK;
	}

	return TWidgetContentUpdateProcessor_GetErrorCode(self->fContentProcessor);
}

slim_bool
TWidgetUpdateChecker_GetWidgetUpdateInfo(TWidgetUpdateChecker *self, slim_opaque in_node_id, TWidgetContentUpdateInfo *out_info)
{
	if (!self->fContentProcessor) {
		return slim_false;
	}

	return TWidgetContentUpdateProcessor_GetUpdateInfo(self->fContentProcessor, in_node_id, out_info);
}

void
TWidgetUpdateChecker_DeleteWidgetUpdateInfo(TWidgetUpdateChecker *self)
{
	if (self->fContentProcessor) {
		TWidgetContentUpdateProcessor_Delete(self->fContentProcessor);
		self->fContentProcessor = slim_nil;
	}
}

slim_int
TWidgetUpdateChecker_PlayerStartChecking(TWidgetUpdateChecker *self, TWidgetPlayerInfo *in_info)
{
	slim_int result;
	slim_pix pix;

	if (self->fPlayerProcessor) {
		return SLIM_E_GENERIC;
	}

	self->fPlayerProcessor = WidgetPlayerUpdateProcessor_New(&self->fContext);
	if (!self->fPlayerProcessor) {
		return SLIM_E_NOMEM;
	}

	result = TWidgetPlayerUpdateProcessor_AddPlayer(self->fPlayerProcessor, in_info);
	if (result != SLIM_E_OK) {
		TWidgetPlayerUpdateProcessor_Delete(self->fPlayerProcessor);
		self->fPlayerProcessor = slim_nil;
		return result;
	}

	pix = TWidgetUpdateProcessorList_Append(&self->fContext.fPreProcessors, TWidgetPlayerUpdateProcessor_GetIF(self->fPlayerProcessor));
	if (pix == slim_pix_nil) {
		TWidgetPlayerUpdateProcessor_Delete(self->fPlayerProcessor);
		self->fPlayerProcessor = slim_nil;
		return SLIM_E_NOMEM;
	} else {
		return SLIM_E_OK;
	}
}

void
TWidgetUpdateChecker_PlayerAbort(TWidgetUpdateChecker *self)
{
	if (self->fPlayerProcessor) {
		TWidgetUpdateChecker_AbortOne(self, TWidgetPlayerUpdateProcessor_GetIF(self->fPlayerProcessor));
	}
}

slim_int
TWidgetUpdateChecker_GetPlayerUpdateCheckState(TWidgetUpdateChecker *self)
{
	if (!self->fPlayerProcessor) {
		return SLIM_WIDGETPLAYER_UPDATECHECK_STATE_NONE;
	}

	return TWidgetPlayerUpdateProcessor_GetUpdateCheckState(self->fPlayerProcessor);
}

slim_int
TWidgetUpdateChecker_GetPlayerUpdateErrorCode(TWidgetUpdateChecker *self)
{
	if (!self->fPlayerProcessor) {
		return SLIM_E_OK;
	}

	return TWidgetPlayerUpdateProcessor_GetErrorCode(self->fPlayerProcessor);
}

slim_bool
TWidgetUpdateChecker_GetPlayerUpdateInfo(TWidgetUpdateChecker *self, TWidgetPlayerUpdateInfo *out_info)
{
	if (!self->fPlayerProcessor) {
		return slim_false;
	}

	return TWidgetPlayerUpdateProcessor_GetUpdateInfo(self->fPlayerProcessor, out_info);
}

void
TWidgetUpdateChecker_DeletePlayerUpdateInfo(TWidgetUpdateChecker *self)
{
	if (self->fPlayerProcessor) {
		TWidgetPlayerUpdateProcessor_Delete(self->fPlayerProcessor);
		self->fPlayerProcessor = slim_nil;
	}
}
#endif /* SLIM_CONFIG_USE_WIDGET_UPDATE */
