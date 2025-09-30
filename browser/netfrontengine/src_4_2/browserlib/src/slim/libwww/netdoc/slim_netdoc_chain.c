/*
	slim_netdoc_chain.c
	Copyright(c) 1996-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>

/* API */

void
NetDocChain_Initialize(TNetDocChainClass *in_class, TNetDocClass *in_netdoc_class)
{
	in_class->fNetDocClass = in_netdoc_class;
}

void
NetDocChain_Finalize(TNetDocChainClass *in_class)
{
}


void
TNetDocChain_Initialize(TNetDocChain *in_obj, TNetDocChainClass *in_class)
{
	in_obj->fClass = in_class;
	in_obj->fLastNetDoc = slim_nil;
	in_obj->fPane = slim_nil;
}

void
TNetDocChain_Finalize(TNetDocChain *self)
{
}

slim_bool
TNetDocChain_Start(TNetDocChain *self, TContent in_content, TNetDocEvaluator *in_evaluator)
{
	TNetDoc *doc, *last;

	if (self->fLastNetDoc == slim_nil){
		self->fFirstNetDoc.fFlag = SLIM_NETDOC_USED;
		TNetDoc_Initialize(&self->fFirstNetDoc, self->fClass->fNetDocClass, slim_nil);
		doc = &self->fFirstNetDoc;
	}else{
		doc = NetDoc_New(self->fClass->fNetDocClass, self->fLastNetDoc);
		if (doc == slim_nil)
			return slim_false;
	}
	doc->fNetDocChain = self;
	last = self->fLastNetDoc;
	self->fLastNetDoc = doc;
	if (!TNetDoc_Start(doc, in_content, in_evaluator)) {
		self->fLastNetDoc = last;
		return slim_false;
	}
	return slim_true;
}

slim_bool
TNetDocChain_RestartProcessor(TNetDocChain *self, slim_bool in_reset_i18_conv_param)
{
	TNetDoc *doc;
	
	doc = &self->fFirstNetDoc;
	if (!TNetDoc_RestartProcessor(doc, in_reset_i18_conv_param))
		return slim_false;
	return slim_true;
}

void
TNetDocChain_SetI18NConvParam(TNetDocChain *self, TI18NConverter *in_conv)
{
	TNetDoc *doc;
	
	doc = &self->fFirstNetDoc;
	TNetDoc_SetI18NConvParam(doc, in_conv);
}

void
TNetDocChain_Tidy(TNetDocChain *self)
{
	TNetDoc *doc, *next;
	
	if (self->fPane) {
		self->fPane->fPaneFlag |= SLIM_PANE_NETDOCCHAIN_DONE;
	}
	if (self->fLastNetDoc){
		doc = &self->fFirstNetDoc;
		do {
			next = doc->fNext;
			TNetDoc_Tidy(doc);
			if (doc == &self->fFirstNetDoc){
				TNetDoc_Finalize(doc);
			}else{
				TNetDoc_Delete(doc);
			}
			doc = next;
		} while (doc);
		self->fLastNetDoc = slim_nil;
	}
}

void
TNetDocChain_TidyForRestart(TNetDocChain *self)
{
	TNetDoc *doc, *next;
	
	if (self->fPane) {
		self->fPane->fPaneFlag |= SLIM_PANE_NETDOCCHAIN_DONE;
	}
	if (self->fLastNetDoc){
		doc = self->fFirstNetDoc.fNext;
		while (doc) {
			next = doc->fNext;
			TNetDoc_Tidy(doc);
			TNetDoc_Delete(doc);
			doc = next;
		}
		self->fFirstNetDoc.fNext = slim_nil;
		self->fLastNetDoc = &self->fFirstNetDoc;
		TNetDoc_TidyForRestart(&self->fFirstNetDoc);
	}
}

slim_int
TNetDocChain_Progress(TNetDocChain *self, slim_int *inout_sleep)
{
	TNetDoc *doc;
	slim_int flag = SLIM_POLL_DONE;
	slim_int poll;
	
	if (self->fLastNetDoc){
		doc = &self->fFirstNetDoc;
		do {
			SLIM_LOG_FUNCENTER(TNetDoc, Progress, doc, (""));
			poll = TNetDoc_Progress(doc, inout_sleep);
			SLIM_LOG_FUNCEXIT(("ret=%s sleep=%d", slimGetPollName(SLIM_POLL_FLAG(poll)), *inout_sleep));
            flag &= SLIM_POLL_FLAG(poll);
			TNetDoc_DeleteUnusedNodes(doc);
			doc = doc->fNext;
		} while (doc);
	}
	return flag;
}

void
TNetDocChain_Abort(TNetDocChain *self)
{
	TNetDoc *doc;
	
	if (self->fPane) {
		self->fPane->fPaneFlag |= SLIM_PANE_NETDOCCHAIN_DONE;
	}
	if (self->fLastNetDoc){
		doc = &self->fFirstNetDoc;
		do {
			TNetDoc_Abort(doc);
			doc = doc->fNext;
		} while (doc);
	}
}
