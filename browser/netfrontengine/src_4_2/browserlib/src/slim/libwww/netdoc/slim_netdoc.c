/*
	slim_netdoc.c
	Copyright(c) 1996-2011 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

#include <slim/libwww.h>
#include <slim/private/token/xmlat.h>

/* declare */
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
static slim_bool TNetDoc_InitVirusChecker(TNetDoc *self);
static void TNetDoc_TidyVirusChecker(TNetDoc *self);
static slim_int TNetDoc_CheckVirus(TNetDoc *self);
static slim_bool TNetDoc_PostCheckLog(TNetDoc *self);
#endif
static slim_bool TNetDoc_NotifyNodeMutation(TNetDoc *self, slim_pix in_pix, slim_int in_ntfy_type);

/* function */

static TNetDoc *
NetDoc_Alloc(TNetDocClass *in_class)
{
	slim_int i;
	TNetDoc *obj;

	obj = &in_class->fNetDoc[0];
	for (i = 0; i < in_class->fMaxNetDocs; i++){
		if (!(obj->fFlag & SLIM_NETDOC_USED)){
			obj->fFlag = SLIM_NETDOC_USED;
			return obj;
		}
		obj++;
	}
	if (in_class->fAltAllocProc)
		obj = (*in_class->fAltAllocProc)(sizeof(TNetDoc));
	else
		obj = slim_memory_alloc(sizeof(TNetDoc));
	if (obj)
		obj->fFlag = SLIM_NETDOC_USED|SLIM_NETDOC_ALTALLOC;
	return obj;
}

static void
TNetDoc_Free(TNetDoc *self)
{
	SLIM_ASSERT(self->fFlag & SLIM_NETDOC_USED);
	if (self->fFlag & SLIM_NETDOC_ALTALLOC) {
		if (self->fClass->fAltFreeProc)
			(*self->fClass->fAltFreeProc)(self);
		else
			slim_memory_free(self);
	} else {
		self->fFlag = SLIM_FLAG_NONE;
	}
}

#ifndef SLIM_CONFIG_USE_HBBTV
static 
#endif
slim_int
TNetDoc_ParseWrittenText2(TNetDoc *self, slim_int in_index, slim_bool in_eod)
{
	slim_char *s;
	slim_int parsed_len, len, err;
	TString written_text;

	/* check top thread */
	if (in_index + 1 != self->fScriptDepth)
		return SLIM_E_WOULDBLOCK;
	written_text = self->fScriptStack[in_index].fWrittenText;
	if (!written_text)
		return SLIM_E_OK;
	SLIM_ASSERT(self->fContentParserStore.uContentParser.fExternalParsingContents == 0);
	self->fContentParserStore.uContentParser.fExternalParsingContents = self->fScriptDepth;
	s = TString_Lock(written_text);
	len = self->fScriptStack[in_index].fWrittenTextLen;

	SLIM_LOG_FUNCENTER(TContentParser, Parse, &self->fContentParserStore.uContentParser, ("len=%d eod=%d", len, in_eod));
	err = TContentParser_Parse(&self->fContentParserStore.uContentParser,
		s, len, slim_nil, self->fWrittenTextCharSet, in_eod, &parsed_len);
	SLIM_LOG_FUNCEXIT(("ret=%d, parsed_len=%d", err, parsed_len));

	TString_Unlock(written_text);
	self->fContentParserStore.uContentParser.fExternalParsingContents = 0;
	if (parsed_len == len || parsed_len < 0){
		TString_Delete(written_text);
		self->fScriptStack[in_index].fWrittenText = slim_nil;
		self->fScriptStack[in_index].fWrittenTextLen = 0;
	} else if (parsed_len > 0) {
		/* parser proceeds but text remains */
		TString_SpliceX(written_text, 0, parsed_len, &self->fScriptStack[in_index].fWrittenTextLen);
	}
	/* found script tag */
	if (in_index + 1 != self->fScriptDepth)
		return SLIM_E_WOULDBLOCK;
	/* Ugh!: Parser may wait for the inclusion of <script src => */
	if (err == SLIM_E_EOF || err == SLIM_E_IOSLEEP)
		return SLIM_E_OK;
	SLIM_ASSERT(err == SLIM_E_WOULDBLOCK || err == SLIM_E_GENERIC || err == SLIM_E_NOMEM);
	return err;
}

/* API */

void
NetDoc_Initialize(TNetDocClass *in_class, TNetDoc *in_netdoc_storage, slim_int in_max_netdocs,
				  TBrowser *in_browser, TPageOutlineClass *in_outline_class,
				  TContentClass *in_content_class, TContentDeterminerClass *in_determiner_class)
{
	slim_int i;
	
	in_class->fMaxNetDocs = in_max_netdocs;
	in_class->fNetDoc = in_netdoc_storage;
	in_class->fBrowser = in_browser;
	in_class->fPageOutlineClass = in_outline_class;
	in_class->fContentClass = in_content_class;
	in_class->fDeterminerClass = in_determiner_class;
	in_class->fAltAllocProc = slim_nil;
	in_class->fAltFreeProc = slim_nil;
	for (i = 0; i < in_max_netdocs; i++)
		in_class->fNetDoc[i].fFlag = SLIM_FLAG_NONE;

}

void
NetDoc_Finalize(TNetDocClass *in_class)
{
}

void
TNetDoc_Initialize(TNetDoc *in_obj, TNetDocClass *in_class, TNetDoc *in_parent)
{
	in_obj->fClass = in_class;
	in_obj->fNetDocChain = slim_nil;
	in_obj->fFlag &= (SLIM_NETDOC_USED|SLIM_NETDOC_ALTALLOC);
	in_obj->fContent = slim_nil;
	in_obj->fBaseURL = slim_nil;
	in_obj->fBaseTarget = slim_nil;
	in_obj->fScriptDepth = 0;
	in_obj->fScriptType = SLIM_FLAG_NONE;
	in_obj->fAppendScriptElement = slim_pix_nil;
	in_obj->fCurrentEventScript = slim_pix_nil;
	in_obj->fWrittenText = slim_nil;
	in_obj->fWrittenTextLen = 0;
	in_obj->fWrittenTextURL = slim_nil;
	in_obj->fWrittenTextMIMEType = SLIM_MIME_TEXT_HTML;
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	in_obj->fVirusFlag = SLIM_FLAG_NONE;
	in_obj->fVirusChecker = slim_nil;
#endif
	in_obj->fReplaceText = slim_nil;
	in_obj->fReplaceTextLen = 0;
	in_obj->fReplaceElement = slim_pix_nil;
	in_obj->fReplaceRequester = slim_nil;
	in_obj->fMetainfoPool = slim_nil;
	in_obj->fNotifyMetainfoPoolProc = slim_nil;
	TInvokerInfo_Initialize(&in_obj->fInvokerInfo);

	/* add self to the tail of the chain */
	if (in_parent)
		in_parent->fNext = in_obj;
	in_obj->fNext = slim_nil;
	in_obj->fPrev = in_parent;

	TPageOutline_Initialize(&in_obj->fPageOutline, in_class->fPageOutlineClass );
	TContentParser_Initialize(&in_obj->fContentParserStore.uContentParser);
}

TNetDoc *
NetDoc_New(TNetDocClass *in_class, TNetDoc *in_parent)
{
	TNetDoc *obj;

	obj = NetDoc_Alloc(in_class);
	if (obj == slim_nil)
		return slim_nil;
	TNetDoc_Initialize(obj, in_class, in_parent);
	return obj;
}

static void
TNetDoc_FinalizeX(TNetDoc *self)
{
	TContentParser_Finalize(&self->fContentParserStore.uContentParser);
	TPageOutline_Finalize(&self->fPageOutline);
#ifdef STB_PATCHES_199
	if ((self->fContent) && TContent_URL(self->fContent))
	{
		TURLString_Delete(TContent_URL(self->fContent));
	}
#endif
}

void
TNetDoc_Finalize(TNetDoc *self)
{
	TNetDoc_FinalizeX(self);
	self->fFlag = SLIM_FLAG_NONE;
}

void
TNetDoc_Delete(TNetDoc *self)
{
	TNetDoc_FinalizeX(self);
	TNetDoc_Free(self);
}

slim_bool
TNetDoc_Start(TNetDoc *self, TContent in_content, TNetDocEvaluator *in_evaluator)
{
	TContentParserClass *parser_class;
	TContentParser *parser;
	TNetDocProcessorClass *processor_class;
	TURLString base;

	SLIM_ASSERT((self->fFlag &SLIM_NETDOC_WAIT_RESTART) == SLIM_FLAG_NONE);

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(TContent_URL(in_content) != slim_nil);
#endif
	base = URLString_NewUS(TContent_URL(in_content));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (base == slim_nil)
		return slim_false;
#endif

	self->fFlag &= ~SLIM_NETDOC_WAIT_RESTART;

	self->fEvaluator = in_evaluator;
	if (self->fEvaluator == slim_nil)
		goto error_exit1;

	self->fContent = in_content;

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	if(!TNetDoc_InitVirusChecker(self)){
		goto error_exit1;
	}
#endif

	if (!TPageOutline_Start(&self->fPageOutline, self->fEvaluator->fNetDocProcessorClass->fItemSizeProc))
		goto error_exit;
		/* The page outline should be started before the start of the content parser */
	parser_class = self->fEvaluator->fContentParserClass;
	parser = &self->fContentParserStore.uContentParser;
	if (!TContentParser_Start(parser, parser_class, in_content, self, &self->fPageOutline)){
		TNetDoc_TidyMetainfoPool(self);
		TPageOutline_Tidy(&self->fPageOutline);
		goto error_exit;
	}
	processor_class = self->fEvaluator->fNetDocProcessorClass;
	if (!(*processor_class->fStartProc)(self)){
		TNetDoc_TidyMetainfoPool(self);
		TContentParser_Tidy(parser);
		TPageOutline_Tidy(&self->fPageOutline);
		goto error_exit;
	}
	SLIM_ASSERT(self->fBaseURL == slim_nil);
	self->fBaseURL = base;
	if ((TContent_RequestFlag(in_content) & SLIM_CONTENT_BY_DOCWRITE) && TContent_IsWriteOpen(in_content))
		self->fFlag |= SLIM_NETDOC_WRITEOPEN;
	return slim_true;

error_exit:
#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	if(self->fVirusChecker)
		TVirusChecker_Delete(&self->fVirusChecker->fBase);
#endif
error_exit1:
	self->fFlag |= SLIM_NETDOC_ERROR|SLIM_NETDOC_DONE;
	TURLString_Delete(base);
	self->fContent = slim_nil;
	return slim_false;
}

slim_bool
TNetDoc_RestartProcessor(TNetDoc *self, slim_bool in_reset_i18_conv_param)
{
	TContentParserClass *parser_class;
	TContentParser *parser;
	TNetDocProcessorClass *processor_class;
	TURLString base;

#ifdef SLIM_CONFIG_OMIT_NEWFSCHECK
	SLIM_ASSERT(TContent_URL(self->fContent) != slim_nil);
#endif
	base = URLString_NewUS(TContent_URL(self->fContent));
#ifndef SLIM_CONFIG_OMIT_NEWFSCHECK
	if (base == slim_nil)
		return slim_false;
#endif

	self->fFlag &= ~SLIM_NETDOC_WAIT_RESTART;

	if (self->fEvaluator == slim_nil)
		goto error_exit;

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	if(self->fVirusChecker)
		TContentVirusChecker_SetCharSet(self->fVirusChecker, TI18NConverter_DeterminedCharSet(&self->fContentParserStore.uContentParser.fI18NConverter));
#endif

	if (!TPageOutline_Start(&self->fPageOutline, self->fEvaluator->fNetDocProcessorClass->fItemSizeProc))
		goto error_exit;
		/* The page outline should be started before the start of the content parser */
	parser_class = self->fEvaluator->fContentParserClass;
	parser = &self->fContentParserStore.uContentParser;
	if (!TContentParser_Restart(parser, parser_class,
		self->fContent, self, &self->fPageOutline, in_reset_i18_conv_param)){
		TNetDoc_TidyMetainfoPool(self);
		TPageOutline_Tidy(&self->fPageOutline);
		goto error_exit;
	}
	processor_class = self->fEvaluator->fNetDocProcessorClass;
	if (!(*processor_class->fStartProc)(self)){
		TNetDoc_TidyMetainfoPool(self);
		TContentParser_Tidy(parser);
		TPageOutline_Tidy(&self->fPageOutline);
		goto error_exit;
	}
	SLIM_ASSERT(self->fBaseURL == slim_nil);
	self->fBaseURL = base;
	return slim_true;
error_exit:
	self->fFlag |= SLIM_NETDOC_ERROR|SLIM_NETDOC_DONE;
	TURLString_Delete(base);
	return slim_false;
}

void
TNetDoc_Tidy(TNetDoc *self)
{
	TNetDoc_TidyScript(self);
	TNetDoc_TidyMetainfoPool(self);
	if (self->fContent){
		TContentParser_Tidy(&self->fContentParserStore.uContentParser);
		if (!(self->fFlag & SLIM_NETDOC_WAIT_RESTART))
			TPageOutline_Tidy(&self->fPageOutline);
		self->fContent = slim_nil;
	}

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
	TNetDoc_TidyVirusChecker(self);
#endif

	if (self->fBaseURL)
		TURLString_Delete(self->fBaseURL);
	self->fBaseURL = slim_nil;
	if (self->fBaseTarget)
		TFixedString_Delete(self->fBaseTarget);
	self->fBaseTarget = slim_nil;
	if (self->fWrittenText){
		TString_Delete(self->fWrittenText);
		self->fWrittenText = slim_nil;
	}
	self->fWrittenTextLen = 0;
	if (self->fWrittenTextURL)
		TURLString_Delete(self->fWrittenTextURL);
	self->fWrittenTextURL = slim_nil;
	self->fWrittenTextMIMEType = SLIM_MIME_TEXT_HTML;
	if (self->fReplaceText) {
		TString_Delete(self->fReplaceText);
		self->fReplaceText = slim_nil;
	}
	self->fReplaceTextLen = 0;
	self->fFlag &= (SLIM_NETDOC_USED|SLIM_NETDOC_ALTALLOC);
}

void
TNetDoc_TidyForRestart(TNetDoc *self)
{
	if (self->fFlag & SLIM_NETDOC_WAIT_RESTART)
		return;
	TNetDoc_TidyScript(self);
	TNetDoc_TidyMetainfoPool(self);
	if (self->fContent) {
		TContentParser_TidyForRestart(&self->fContentParserStore.uContentParser);
		TPageOutline_Tidy(&self->fPageOutline);
	}
	if (self->fBaseURL)
		TURLString_Delete(self->fBaseURL);
	self->fBaseURL = slim_nil;
	if (self->fBaseTarget)
		TFixedString_Delete(self->fBaseTarget);
	self->fBaseTarget = slim_nil;
	self->fFlag &= (SLIM_NETDOC_USED|SLIM_NETDOC_ALTALLOC);
	self->fFlag |= SLIM_NETDOC_WAIT_RESTART;
}

void
TNetDoc_SetI18NConvParam(TNetDoc *self, TI18NConverter *in_conv)
{
	TContentParser *parser;

	parser = &self->fContentParserStore.uContentParser;
	TContentParser_SetI18NConvParam(parser, in_conv);
}

static slim_int
TNetDoc_ParseReplaceText(TNetDoc *self, slim_bool in_eod)
{
	slim_char *s;
	slim_int parsed_len, len, err;

	self->fContentParserStore.uContentParser.fExternalParsingContents++;
	s = TString_Lock(self->fReplaceText);
	len = self->fReplaceTextLen;

	SLIM_LOG_FUNCENTER(TContentParser, Parse, &self->fContentParserStore.uContentParser, ("len=%d eod=%d", len, in_eod));
	err = TContentParser_Parse(&self->fContentParserStore.uContentParser, s, len,
		slim_nil, TPageOutline_ContentStringCharSet(&self->fPageOutline), in_eod, &parsed_len);
	SLIM_LOG_FUNCEXIT(("ret=%d, parsed_len=%d", err, parsed_len));

	TString_Unlock(self->fReplaceText);
	self->fContentParserStore.uContentParser.fExternalParsingContents--;
	if (parsed_len == len || parsed_len < 0){
		TString_Delete(self->fReplaceText);
		self->fReplaceText = slim_nil;
		self->fReplaceTextLen = 0;
		/* for safety */
		if (err == SLIM_E_WOULDBLOCK) {
			SLIM_ASSERT(slim_false);
			err = SLIM_E_EOF;
		}
	} else if (parsed_len > 0) {
		TString_SpliceX(self->fReplaceText, 0, parsed_len, &self->fReplaceTextLen);
	}
	if (err == SLIM_E_EOF)
		return SLIM_E_OK;
	SLIM_ASSERT(err == SLIM_E_WOULDBLOCK || err == SLIM_E_GENERIC || err == SLIM_E_NOMEM);
	return err;
}

#ifdef SLIM_CONFIG_DOM
static void
TNetDoc_DeleteDOMBind(TNetDoc *self, slim_pix in_pix)
{
	TPageDepot *depot = TNetDoc_PageDepot(self);
	TPageDepotClass *depot_class = depot->fClass;
	TDOMBindClass *bind_class;
	slim_int i;
	slim_pix window_pix, next_window_pix, entry_pix;
	TDOMBind *bind;
	TDOMBindWindow *window;
	slim_bool ok;
	TDOMBindEntry entry;
	TDOMObj obj;
	TScriptEngineClass *script_class;

	for (i = 0; i < depot_class->fScriptEngines; i++) {
		if (!depot_class->fEnableScriptEngineTable[i]) {
			continue;
		}
		bind_class = &depot_class->fScriptEngineTable[i]->fDOMBindClass;
		SLIM_ASSERT(bind_class != slim_nil);
		window_pix = DOMBind_FirstChild(bind_class, bind_class->fWindowList);
		while (window_pix != slim_pix_nil) {
			next_window_pix = DOMBind_NextItem(bind_class, window_pix);
			window = DOMBind_LocateItem(bind_class, window_pix);
			ok = (window->fNetDoc == self && !TDOMBindWindow_IsInvalid(window));
			bind = window->fBind;
			DOMBind_UnlocateItem(bind_class, window_pix);
			if ((bind != slim_nil) && ok) {
				entry.fBase.fType = SLIM_DOM_BIND_TYPE_NODE;
				entry.fBase.fFlag = SLIM_FLAG_NONE;
				entry.fBase.fObj = TDOMObj_Nil;
				entry.fNode.fWindowPix = window_pix;
				entry.fNode.fTreePix = in_pix;
				entry.fNode.fAttrList = slim_pix_nil;
				obj = TDOMBind_FindBind(bind, &entry);
				if (obj != slim_nil) {
					script_class = TDOMBind_ScriptEngineClass(bind);
					entry_pix = TDOMObj_GetBindPix(script_class, obj);
					TDOMBind_RemoveHash(bind, entry_pix);
					TDOMBind_RemoveEntry(bind, entry_pix);
					DOMBind_DeleteDOMBindWindow(bind->fClass, window_pix);
#ifdef SLIM_CONFIG_LOOM
					TDOMObj_SetBindPix(script_class, obj, slim_pix_nil);
#else
					TScriptEngineClass_RemoveObject(script_class, obj);
#endif
				}
			}
			window_pix = next_window_pix;
		}
	}
}
#endif

static slim_int
TNetDoc_DeleteRewindNode(TNetDoc *self, slim_pix in_rewind_pix)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TPageOutlineTraverse trav;
	slim_pix pix, prev_pix;
	slim_int dir;
	
	prev_pix = slim_pix_nil;
	TPageOutlineTraverse_Initialize(&trav, in_rewind_pix, SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_rewind_pix, SLIM_UP)) {
			break;
		}
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (prev_pix != slim_pix_nil) {
			if (!TNetDoc_NotifyNodeMutation(self, prev_pix, SLIM_NETDOC_NTFY_TYPE_UNCHAIN)) {
				return SLIM_E_NOMEM;
			}
#ifdef SLIM_CONFIG_DOM
			TNetDoc_DeleteDOMBind(self, prev_pix);
#endif
			if (pane != slim_nil) {
				TPageMaker_DoDeleteNode(&pane->fPageMakerStore.uPageMaker, prev_pix);
			}
			TPageOutline_DeleteNode(outline, prev_pix);
			prev_pix = slim_pix_nil;
		}
		if (dir == SLIM_UP) {
			prev_pix = pix;
		}
	}
	if (prev_pix != slim_pix_nil) {
		if (!TNetDoc_NotifyNodeMutation(self, prev_pix, SLIM_NETDOC_NTFY_TYPE_UNCHAIN)) {
			return SLIM_E_NOMEM;
		}
#ifdef SLIM_CONFIG_DOM
		TNetDoc_DeleteDOMBind(self, prev_pix);
#endif
		if (pane != slim_nil) {
			TPageMaker_DoDeleteNode(&pane->fPageMakerStore.uPageMaker, prev_pix);
		}
		TPageOutline_DeleteNode(outline, prev_pix);
		prev_pix = slim_pix_nil;
	}
	return SLIM_E_OK;
}

slim_int
TNetDoc_RewindNode(TNetDoc *self, slim_pix in_rewind_pix, slim_int in_rewind_dir)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);
	TPageOutlineTraverse trav;
	slim_pix pix, stop_pix, prev_pix;
	slim_int dir, stop_dir;
	TOutlineItem *item;
	slim_bool delete_node;
	slim_int ret = SLIM_E_OK;
	
	SLIM_ASSERT(self->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE);

	/* delete outline nodes, element nodes */
	TPageOutlineTraverse_Initialize(&trav, TPageOutline_Root(outline), SLIM_DOWN); /* Ugh!: should use fWriterPix */
	stop_pix = in_rewind_pix;
	stop_dir = (in_rewind_dir == SLIM_DOWN) ? SLIM_UP : SLIM_DOWN;
	prev_pix = slim_pix_nil;
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, TPageOutline_Root(outline), SLIM_UP)) {
			SLIM_ASSERT(slim_false);
			break;
		}
		TPageOutlineTraverse_Prev(&trav, outline, &pix, &dir);
		if (pix == stop_pix && dir == stop_dir) {
			break;
		}
		if (prev_pix != slim_pix_nil) {
			SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), prev_pix));
			ret = TNetDoc_DeleteRewindNode(self, prev_pix);
			if (ret != SLIM_E_OK) {
				return ret;
			}
			prev_pix = slim_pix_nil;
		}
		if (dir == SLIM_UP) {
			item = TPageOutline_LocateItem(outline, pix);
			delete_node = TPageOutline_IsDOMUnreadableItem(outline, item);
			TPageOutline_UnlocateItem(outline, pix);
			if (delete_node) {
				prev_pix = pix;
			}
		}
	}
	if (prev_pix != slim_pix_nil) {
		SLIM_ASSERT(TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), prev_pix));
		ret = TNetDoc_DeleteRewindNode(self, prev_pix);
		prev_pix = slim_pix_nil;
	}
	return ret;
}

slim_int
TNetDoc_PartialProgress(TNetDoc *self)
{
	TBrowserPane *pane;
	TContentParser *parser;
	slim_int err;
	slim_pix partial_root_pix;

	err = TNetDoc_ParseReplaceText(self, slim_true);
	if (err == SLIM_E_WOULDBLOCK)
		return err;
	parser = &self->fContentParserStore.uContentParser;
	TContentParser_EndPartialParse(parser, err, &partial_root_pix);
	if (err != SLIM_E_OK)
		return err;
	pane = self->fNetDocChain->fPane;
	if (pane) {
		err = TPageMaker_ReplaceElement(TBrowserPane_PageMaker(pane),
										self->fReplaceElement, self->fReplaceType,
										partial_root_pix, self->fReplaceRequester, &self->fInvokerInfo);
		return err;
	}
	if (parser->fClass->fReplaceElementProc == slim_nil)
		return SLIM_E_GENERIC;
	return (*parser->fClass->fReplaceElementProc)(parser,
		self->fReplaceElement, self->fReplaceType,
		partial_root_pix, self->fReplaceRequester);
}

slim_int
TNetDoc_Progress(TNetDoc *self, slim_int *inout_sleep)
{
	TPageDepot *depot = TNetDoc_PageDepot(self);
	slim_int poll, sleep, err, start, max_stay;
	TURLString url;
	TBrowserPane *pane;
	slim_bool need_continue;
	slim_char *ptr;
	slim_bool prev_script_running, ok;
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
	slim_int loop = 0;
#endif

	SLIM_INT_UNINITIALIZE(start);

	max_stay = *self->fContentParserStore.uContentParser.fClass->fMaxStayTime;
	need_continue = (max_stay != 0);
	if (need_continue)
		start = slimGetTickCount();
	do {
		if (self->fFlag & SLIM_NETDOC_WAIT_RESTART)
			return SLIM_POLL_DONE;

		if (self->fFlag & SLIM_NETDOC_DOWRITECLOSE) {
			sleep = self->fDocWriteExpired - slimGetTickCount();
			if (sleep > 0) {
				if (*inout_sleep > sleep)
					*inout_sleep = sleep;
			} else {
				self->fFlag &= ~SLIM_NETDOC_DOWRITECLOSE;
				pane = self->fNetDocChain->fPane;
				if (pane) {
					url = self->fWrittenTextURL ? self->fWrittenTextURL : self->fBaseURL;
					ptr = self->fWrittenText ? TString_Lock(self->fWrittenText) : slim_nil;
					ok = TBrowserPane_OpenDocumentWriteWithLength(pane, url, self->fWrittenTextMIMEType,
							ptr, self->fWrittenTextLen, self->fWrittenTextCharSet, SLIM_CONTENT_BY_DOCWRITE);
					if (ptr != slim_nil) {
						TString_Unlock(self->fWrittenText);
					}
					if (ok) {
						TContent_CloseDocumentWrite(pane->fNextContent);
					}
				}
			}
			return SLIM_POLL_FLAG(self->fFlag);
		}
		if (self->fFlag & SLIM_NETDOC_PARTIALPARSE) {
			SLIM_LOG_FUNCENTER(TNetDoc, PartialProgress, self, (""));
			err = TNetDoc_PartialProgress(self);
			SLIM_LOG_FUNCEXIT(("ret=%d", err));
			if (err == SLIM_E_WOULDBLOCK)
				return SLIM_POLL_CONTINUE;
			self->fFlag &= ~SLIM_NETDOC_PARTIALPARSE;
			TInvokerInfo_Initialize(&self->fInvokerInfo);
			if (err != SLIM_E_OK)
				return SLIM_POLL_ERROR;
		}
		if (self->fFlag & SLIM_NETDOC_DONE)
			return SLIM_POLL_DONE;
		if (self->fFlag & SLIM_NETDOC_REWIND) {
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
			SLIM_ASSERT(self->fContentParserStore.uContentParser.fClass == &self->fClass->fBrowser->fTextHTMLParserClass.fBase);
#endif
			err = TContentParser_Rewind(&self->fContentParserStore.uContentParser);
			self->fFlag &= ~SLIM_NETDOC_REWIND;
			if (err != SLIM_E_OK) {
				self->fFlag |= SLIM_POLL_ERROR;
				return SLIM_POLL_FLAG(self->fFlag);
			}
#ifdef SLIM_CONFIG_OPTIMIZE_DRAW_EXPERIMENTAL_USING_REWINDFLAG
			pane = self->fNetDocChain->fPane;
			SLIM_ASSERT(pane != slim_nil);
			pane->fRewindFlag |= SLIM_PANE_REWIND;
#endif
		}
		if (self->fFlag & SLIM_NETDOC_SCRIPT_RUNNING) {
			SLIM_ASSERT(!(self->fClass->fBrowser->fBrowserFlag & SLIM_BROWSER_IN_SCRIPTPROGRESS));
			err = TPageDepot_PageElementThreadProgress(depot, self->fScriptStack[self->fScriptDepth - 1].fPageThread, &sleep);
			if (self->fFlag & SLIM_NETDOC_REWIND) {
				continue; /* retry */
			}
			if (self->fFlag & SLIM_NETDOC_SCRIPT_RUNNING) {
				SLIM_ASSERT(self->fScriptStack[self->fScriptDepth - 1].fPageThread != slim_nil);
				if (TPageDepot_PageElementThreadCheckDone(depot, self->fScriptStack[self->fScriptDepth - 1].fPageThread)) {
					TNetDoc_EndScript(self);
				}
			}
			if (!(self->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE)) {
				if (self->fFlag & (SLIM_NETDOC_SCRIPT_RUNNING|SLIM_NETDOC_PARTIALPARSE))
					return SLIM_POLL_FLAG(self->fFlag);
			}
		}

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
		poll = TNetDoc_CheckVirus(self);
		switch(poll){
		case SLIM_POLL_ERROR:
			self->fFlag |= SLIM_POLL_ERROR;
			/* fall through */
		case SLIM_POLL_BREAK:
			return poll;
		default:
			break;
		}

		if(!TNetDoc_PostCheckLog(self)){
			self->fFlag |= SLIM_POLL_ERROR;
			return SLIM_POLL_ERROR;
		}
#endif
		prev_script_running = (self->fFlag & SLIM_NETDOC_SCRIPT_RUNNING);
		SLIM_LOG_FUNCENTER(TContentParser, Progress, &self->fContentParserStore.uContentParser, (""));
		poll = TContentParser_Progress(&self->fContentParserStore.uContentParser);
		SLIM_LOG_FUNCEXIT(("ret=%s", slimGetPollName(poll)));

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
		if(self->fVirusFlag & SLIM_NETDOC_DONE_VIRUSCHK){
			self->fFlag |= SLIM_POLL_FLAG(poll);
		}
#else
		self->fFlag |= SLIM_POLL_FLAG(poll);
#endif
		if (self->fFlag & SLIM_NETDOC_REWIND) {
			continue; /* retry */
		}
		if (prev_script_running || !(self->fFlag & SLIM_NETDOC_SCRIPT_RUNNING))
			break;
		/* retry only if a new thread has been created. */

		if (max_stay > 0) {
#ifndef SLIM_DISABLE_REDUCE_TICKYIELD
			if (loop++ & SLIM_TICKYIELD_MASK)
				continue;
#endif
			need_continue = ((slimGetTickCount() - start) < max_stay);
		}
	} while (need_continue);

	return SLIM_POLL_FLAG(self->fFlag);
}

void
TNetDoc_Abort(TNetDoc *self)
{
	if (self->fFlag & (SLIM_NETDOC_DONE|SLIM_NETDOC_WAIT_RESTART))
		return;
	TContentParser_Abort(&self->fContentParserStore.uContentParser);
	self->fFlag &= ~SLIM_NETDOC_REWIND;
	self->fFlag |= SLIM_NETDOC_DONE;
}

slim_int
TNetDoc_NewPageThread(TNetDoc *self, slim_pix in_page_script_pix)
{
	TPageDepot *depot = TNetDoc_PageDepot(self);
	slim_int err, nest;
	slim_pix page_thread_pix, before_this;

	if (self->fScriptDepth >= SLIM_NETDOC_MAX_SCRIPT)
		return SLIM_E_GENERIC;	/* check the depth of nest */
	if (self->fScriptDepth == 0) {
		before_this = slim_pix_nil;
	} else {
		before_this = self->fScriptStack[self->fScriptDepth - 1].fPageThread;
		SLIM_ASSERT(before_this != slim_pix_nil);
	}
	err = TPageDepot_NewPageThread_Element(depot, SLIM_PAGETHREAD_FLAG_MANUAL, in_page_script_pix, before_this, &page_thread_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	SLIM_ASSERT(self->fScriptDepth == 0 || self->fFlag & SLIM_NETDOC_SCRIPT_RUNNING);
	self->fFlag |= SLIM_NETDOC_SCRIPT_RUNNING;
	nest = self->fScriptDepth++;
	self->fScriptStack[nest].fPageThread = page_thread_pix;
	self->fScriptStack[nest].fWrittenText = slim_nil;
	self->fScriptStack[nest].fWrittenTextLen = 0;
	return SLIM_E_OK;
}

slim_int
TNetDoc_NewPageThreadInInterrupt(TNetDoc *self, slim_pix in_page_script_pix, slim_pix in_cur_event)
{
	TPageDepot *depot = TNetDoc_PageDepot(self);
	slim_int err, nest;
	slim_pix page_thread_pix, before_this;

	if (self->fScriptDepth >= SLIM_NETDOC_MAX_SCRIPT) {
		err = TPageDepot_NewPageThread_Element(depot, SLIM_FLAG_NONE, in_page_script_pix, slim_pix_nil, slim_nil);
		return SLIM_E_GENERIC;	/* check the depth of nest */
	}
	if (in_cur_event != slim_pix_nil) {
		before_this = in_cur_event;
	} else {
		if (self->fScriptDepth == 0) {
			before_this = slim_pix_nil;
		} else {
			before_this = self->fScriptStack[self->fScriptDepth - 1].fPageThread;
			SLIM_ASSERT(before_this != slim_pix_nil);
		}
	}

	err = TPageDepot_NewPageThread_Element(depot, SLIM_PAGETHREAD_FLAG_INTERRUPT, in_page_script_pix, before_this, &page_thread_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	SLIM_ASSERT(self->fScriptDepth == 0 || self->fFlag & SLIM_NETDOC_SCRIPT_RUNNING);
	self->fFlag |= SLIM_NETDOC_SCRIPT_RUNNING;
	nest = self->fScriptDepth++;
	self->fScriptStack[nest].fPageThread = page_thread_pix;
	self->fScriptStack[nest].fWrittenText = slim_nil;
	self->fScriptStack[nest].fWrittenTextLen = 0;
	return SLIM_E_OK;
}

slim_bool
TNetDoc_EndScript(TNetDoc *self)
{
	TPageDepot *depot = TNetDoc_PageDepot(self);
	slim_int nest;
	TString rest_text;
	slim_bool ok = slim_true;
	TContentParser *parser;
	slim_int rest_len;

	SLIM_ASSERT(self->fScriptDepth > 0 && self->fScriptDepth <= SLIM_NETDOC_MAX_SCRIPT);

	nest = self->fScriptDepth - 1;
	TPageDepot_DeletePageElementThread(depot, self->fScriptStack[nest].fPageThread);
	self->fScriptStack[nest].fPageThread = slim_nil;

	rest_text = self->fScriptStack[nest].fWrittenText;
	rest_len = self->fScriptStack[nest].fWrittenTextLen;
	if (rest_text) {
		if (nest > 0) {
			if (self->fScriptStack[nest - 1].fWrittenText) {
				ok = TString_InsertSS(self->fScriptStack[nest - 1].fWrittenText, 0, TString_Lock(rest_text), rest_len);
				if (ok)
					self->fScriptStack[nest - 1].fWrittenTextLen += rest_len;
				TString_Unlock(rest_text);
				TString_Delete(rest_text);
			} else {
				/* move */
				self->fScriptStack[nest - 1].fWrittenText = rest_text;
				self->fScriptStack[nest - 1].fWrittenTextLen = rest_len;
			}
		} else {
			parser = &self->fContentParserStore.uContentParser;
			ok = TContentParser_Write(parser, TString_Lock(rest_text), rest_len);
			TString_Unlock(rest_text);
			TString_Delete(rest_text);
		}
		self->fScriptStack[nest].fWrittenText = slim_nil;
		self->fScriptStack[nest].fWrittenTextLen = 0;
	}

	self->fScriptDepth--;
	if (self->fScriptDepth == 0) {
		self->fFlag &= ~SLIM_NETDOC_SCRIPT_RUNNING;
	}
	return ok;
}

void
TNetDoc_TidyScript(TNetDoc *self)
{
	TPageDepot *depot = TNetDoc_PageDepot(self);
	slim_int i;

	if (self->fFlag & SLIM_NETDOC_SCRIPT_RUNNING) {
		for (; self->fScriptDepth > 0; self->fScriptDepth--) {
			i = self->fScriptDepth - 1;
			if (self->fScriptStack[i].fPageThread != slim_pix_nil) {
				TPageDepot_DeletePageElementThread(depot, self->fScriptStack[i].fPageThread);
				self->fScriptStack[i].fPageThread = slim_pix_nil;
			}
			if (self->fScriptStack[i].fWrittenText) {
				TString_Delete(self->fScriptStack[i].fWrittenText);
				self->fScriptStack[i].fWrittenText = slim_nil;
				self->fScriptStack[i].fWrittenTextLen = 0;
			}
		}
		self->fScriptDepth = 0;
		self->fFlag &= ~SLIM_NETDOC_SCRIPT_RUNNING;
		/* Ugh!: delete fWrittentext ? */
	}
}

void
TNetDoc_TidyInterruptScript(TNetDoc *self, slim_pix in_thread_pix)
{
	slim_int i, j, start;

	start = self->fScriptDepth - 1;
	for (i = start; i >= 0; i--) {
		if (self->fScriptStack[i].fPageThread == in_thread_pix) {
			self->fScriptStack[i].fPageThread = slim_pix_nil;
			if ((start == 0) && (self->fFlag & SLIM_NETDOC_SCRIPT_RUNNING)) {
				SLIM_ASSERT(i == 0);
				self->fFlag &= ~SLIM_NETDOC_SCRIPT_RUNNING;
			}
			self->fScriptDepth--;
			if (start >= i + 1) {
				/* compact fScriptStac */
				for (j = i + 1; j < SLIM_NETDOC_MAX_SCRIPT; j++) {
					self->fScriptStack[j - 1].fPageThread = self->fScriptStack[j].fPageThread;
					self->fScriptStack[j - 1].fWrittenText = self->fScriptStack[j].fWrittenText;
					self->fScriptStack[j - 1].fWrittenTextLen = self->fScriptStack[j].fWrittenTextLen;
				}
			}
			break;
		}
	}
}

slim_int
TNetDoc_FindThread(TNetDoc *self, slim_opaque in_thread)
{
	TPageDepot *depot = TNetDoc_PageDepot(self);
	slim_pix page_thread_pix;
	TPageThread_Element *page_thread;
	slim_int i;
	slim_bool found;

	for(i = self->fScriptDepth - 1; i >= 0; i--) {
		page_thread_pix = self->fScriptStack[i].fPageThread;
		page_thread = TPageDepot_LocateItem(depot, page_thread_pix);
		found = (page_thread->fThread == in_thread);
		TPageDepot_UnlocateItem(depot, page_thread_pix);
		if (found) {
			return i;
		}
	}
	return -1;
}

slim_int
TNetDoc_DocumentWrite(TNetDoc *self, slim_char *in_s, slim_int in_len, slim_int in_charset,
					  slim_opaque in_thread, TURLString in_url, slim_bool in_same_netdoc)
{
	TStringFormatCookie cookie;
	slim_int err, index;
	TString text;
	TURLString thrd_url;

	if (!(self->fFlag & SLIM_NETDOC_DOCWRITE_SUPPORTED)) {
		SLIM_TRACE();
		return SLIM_E_NOTSUPPORTED;
	}
	index = TNetDoc_FindThread(self, in_thread);
	if (index >= 0) {
		/* from script tag */
		SLIM_ASSERT(index == self->fScriptDepth - 1);
		text = self->fScriptStack[index].fWrittenText;
		if (text == slim_nil){
			text = String_NewSS(slim_nil, 0);
			if (text == slim_nil)
				return SLIM_E_NOMEM;
			self->fScriptStack[index].fWrittenText = text;
			self->fScriptStack[index].fWrittenTextLen = 0;
		}
		TString_ContinueFormat(text, &cookie, self->fScriptStack[index].fWrittenTextLen);
		if (!TString_FormatSS(text, &cookie, in_s, in_len)){
			self->fScriptStack[index].fWrittenTextLen = TString_EndFormat(text, &cookie);
			return SLIM_E_NOMEM;
		}
		self->fScriptStack[index].fWrittenTextLen = TString_EndFormat(text, &cookie);
		self->fWrittenTextCharSet = in_charset;
		if (self->fFlag & SLIM_NETDOC_SPECULATIVE_PARSE) {
			SLIM_ASSERT(index == 0);
			SLIM_DP(("TNetDoc_DocumentWrite: rewind"));
			self->fFlag |= SLIM_NETDOC_REWIND;
			return SLIM_E_WOULDBLOCK;
		}
		if (!(self->fFlag & SLIM_NETDOC_DONE)){
			err = TNetDoc_ParseWrittenText2(self, index, slim_false);
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_WOULDBLOCK ||
				err == SLIM_E_NOMEM || err == SLIM_E_GENERIC);
			return err;
		}else{
			SLIM_ASSERT(slim_false);
			return SLIM_E_OK;
		}
	}

	if ((self->fFlag & (SLIM_NETDOC_DONE|SLIM_NETDOC_WRITEOPEN)) == SLIM_NETDOC_WRITEOPEN) {
		if (!TContent_DocumentWrite(self->fContent, in_s, in_len))
			return SLIM_E_NOMEM;
		return SLIM_E_OK;
	}
	if (in_same_netdoc) {
		thrd_url = ((TJSThread)in_thread)->fURL;
		if (thrd_url != slim_nil && !TURLString_EqualUS(thrd_url, in_url)) {
			return SLIM_E_OK;
		}
	}
	if (self->fWrittenText == slim_nil){
		self->fWrittenText = String_NewSS(slim_nil, 0);
		self->fWrittenTextLen = 0;
		if (self->fWrittenText == slim_nil)
			return SLIM_E_NOMEM;
	}
	TString_ContinueFormat(self->fWrittenText, &cookie, self->fWrittenTextLen);
	if (!TString_FormatSS(self->fWrittenText, &cookie, in_s, in_len)){
		self->fWrittenTextLen = TString_EndFormat(self->fWrittenText, &cookie);
		return SLIM_E_NOMEM;
	}
	self->fWrittenTextLen = TString_EndFormat(self->fWrittenText, &cookie);
	self->fWrittenTextCharSet = in_charset;
	if (!(self->fFlag & SLIM_NETDOC_DOWRITECLOSE)) {
		if (self->fWrittenTextURL) {
			TURLString_Delete(self->fWrittenTextURL);
			self->fWrittenTextURL = slim_nil;
		}
		if (in_url)
			self->fWrittenTextURL = URLString_NewUS(in_url);
	}
	self->fFlag |= SLIM_NETDOC_DOWRITECLOSE;
	self->fDocWriteExpired = slimGetTickCount() + 1000;
	return SLIM_E_OK;
}

slim_int
TNetDoc_DocumentWriteProgress(TNetDoc *self, slim_opaque in_thread)
{
	slim_int err, index;

	SLIM_ASSERT(self->fFlag & SLIM_NETDOC_DOCWRITE_SUPPORTED);
	err = SLIM_E_OK;

	index = TNetDoc_FindThread(self, in_thread);
	SLIM_ASSERT(index >= 0);
	if (index >= 0) {
		if (!(self->fFlag & SLIM_NETDOC_DONE)){
			err = TNetDoc_ParseWrittenText2(self, index, slim_false);
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_WOULDBLOCK ||
				err == SLIM_E_NOMEM || err == SLIM_E_GENERIC);
		}else{
			SLIM_ASSERT(slim_false);
		}
	}
	return err;
}

slim_int
TNetDoc_OpenDocumentWrite(TNetDoc *self, slim_opaque in_thread, slim_int in_mime_type)
{
	slim_int err;

	if (!(self->fFlag & SLIM_NETDOC_DOCWRITE_SUPPORTED)) {
		SLIM_TRACE();
		return SLIM_E_NOTSUPPORTED;
	}
	if (TNetDoc_FindThread(self, in_thread) >= 0)
		return SLIM_E_OK;
	err = TNetDoc_CloseDocumentWrite(self, in_thread, slim_nil);
	if (err != SLIM_E_OK) {
		return err;
	}
	/* Ugh!: set fWrittenTextURL */
	self->fWrittenTextMIMEType = in_mime_type;
	return SLIM_E_OK;
}

slim_int
TNetDoc_CloseDocumentWrite(TNetDoc *self, slim_opaque in_thread, TContent *out_content)
{
	slim_bool ok = slim_true;
	TBrowserPane *pane;
	TContent content = slim_nil;
	TURLString url;
	slim_char *ptr;

	if (!(self->fFlag & SLIM_NETDOC_DOCWRITE_SUPPORTED)) {
		SLIM_TRACE();
		return SLIM_E_NOTSUPPORTED;
	}
	if ((self->fFlag & (SLIM_NETDOC_DONE|SLIM_NETDOC_WRITEOPEN)) == SLIM_NETDOC_WRITEOPEN){
		content = self->fContent;
		TContent_CloseDocumentWrite(content);
		self->fFlag &= ~SLIM_NETDOC_WRITEOPEN;
	}else if (self->fFlag & SLIM_NETDOC_DOWRITECLOSE){
		self->fFlag &= ~SLIM_NETDOC_DOWRITECLOSE;
		pane = self->fNetDocChain->fPane;
		if (pane) {
			url = self->fWrittenTextURL ? self->fWrittenTextURL : self->fBaseURL;
			ptr = self->fWrittenText ? TString_Lock(self->fWrittenText) : slim_nil;
			ok = TBrowserPane_OpenDocumentWriteWithLength(pane, url, self->fWrittenTextMIMEType, 
					ptr, self->fWrittenTextLen, self->fWrittenTextCharSet, SLIM_CONTENT_BY_DOCWRITE);
			if (ptr)
				TString_Unlock(self->fWrittenText);
			if (ok) {
				content = pane->fNextContent;
				TContent_CloseDocumentWrite(content);
			}
		}
	}
	if (out_content)
		*out_content = content;
	return ok ? SLIM_E_OK : SLIM_E_NOMEM;
}

struct TNetDocMIMETypeInfo_ {
	slim_int fMIMEType;
	slim_int fFlag;
};
typedef struct TNetDocMIMETypeInfo_ TNetDocMIMETypeInfo;

slim_int
NetDoc_DetermineTypeX(TNetDocClass *in_class,
		slim_byte *in_data, slim_int in_date_len,
		slim_char *in_fname, slim_int in_fname_len,
		slim_int in_content_type, slim_int in_req_type,
		slim_int in_flag)
{
	return SLIM_MIME_UNCERTAIN;
}

slim_int
TNetDoc_CalcOffsetBytes(TNetDoc *self, slim_char *in_s, slim_int in_len, slim_int in_charset, slim_int in_offset, slim_int *out_offset_bytes)
{
	slim_int offset_bytes;
	slim_int chars;
	TI18NString i18n_str;

	SLIM_ASSERT(out_offset_bytes);

	TI18NString_Init(&i18n_str, (slim_byte *)in_s, in_len, in_charset);
	chars = TI18NString_Chars(&i18n_str);

	offset_bytes = 0;
	if (in_offset > 0) {
		if (in_offset <= chars) {
			offset_bytes = TI18NString_CharsToBytes(&i18n_str, in_offset, slim_nil, slim_nil);
		} else {
			offset_bytes = -1;
		}
	}

	if (offset_bytes < 0) {
		return SLIM_E_INVAL;
	}

	*out_offset_bytes = offset_bytes;

	return SLIM_E_OK;
}

slim_int
TNetDoc_CalcOffsetBytesCountBytes(TNetDoc *self, slim_pix in_pix, slim_int in_offset, slim_int in_count, slim_int *out_offset_bytes, slim_int *out_count_bytes)
{
	slim_char *str;
	slim_int charset, len, chars;
	slim_int offset_bytes;
	slim_int count_bytes;
	TPageOutline *outline;
	TOutlineItem *item;
	TI18NString i18n_str;

	SLIM_ASSERT(in_pix != slim_pix_nil);
	SLIM_ASSERT(out_offset_bytes != slim_nil);
	SLIM_ASSERT(out_count_bytes != slim_nil);

	*out_offset_bytes = -1;
	*out_count_bytes = -1;

	if (in_offset < 0 || in_count < 0) {
		return SLIM_E_INVAL;
	}

	outline = TNetDoc_PageOutline(self);
	item = TPageOutline_LockItem(outline, in_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
				item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_COMMENT ||
				item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
	charset = TPageOutline_ContentStringCharSet(outline);
	str = TPageOutline_LockContentString(outline, item->uText.fOffset);
	len = item->uText.fLength;
	TI18NString_Init(&i18n_str, (slim_byte *)str, len, charset);
	chars = TI18NString_Chars(&i18n_str);
	/* offset */
	offset_bytes = 0;
	if (in_offset > 0) {
		if (in_offset <= chars) {
			offset_bytes = TI18NString_CharsToBytes(&i18n_str, in_offset, slim_nil, slim_nil);
		} else {
			offset_bytes = -1;
		}
	}
	/* count */
	count_bytes = 0;
	if (offset_bytes >= 0) {
		if (in_count > 0) {
			if (in_offset + in_count >= chars) {
				count_bytes = len - offset_bytes;
			} else {
				TI18NString_Init(&i18n_str, (slim_byte *)str + offset_bytes, len - offset_bytes, charset);
				count_bytes = TI18NString_CharsToBytes(&i18n_str, in_count, slim_nil, slim_nil);
			}
		}
	}
	TPageOutline_UnlockContentString(outline);
	TPageOutline_UnlockItem(outline, in_pix);

	if (offset_bytes < 0 || count_bytes < 0) {
		return SLIM_E_INVAL;
	}

	*out_offset_bytes = offset_bytes;
	*out_count_bytes = count_bytes;

	return SLIM_E_OK;
}

#ifdef SLIM_CONFIG_USE_VIRUSCHECKER
/* virus check */

static slim_bool
TNetDoc_InitVirusChecker(TNetDoc *self)
{
	TBrowserPane *pane;
	TBrowser *br;
	slim_int err;
	pane = self->fNetDocChain->fPane;
	br = self->fClass->fBrowser;

	self->fVirusFlag = SLIM_FLAG_NONE;
	self->fVirusChecker = slim_nil;
	if(!br->fVirusCheckerFactory)
		return slim_true;
	if(pane == slim_nil)
		return slim_true;	/* Ugh!: */

	if(TBrowserPane_CanOmitVirusCheck(pane)){
		return slim_true;
	}

	err = TVirusCheckerFactory_NewContentChecker(br->fVirusCheckerFactory, &self->fVirusChecker);
	if(err != SLIM_E_OK){
		TBrowser_PostVirusCheckError(br, SLIM_VIRUSCHK_TYPE_CONTENT, pane, self->fContent, slim_nil, err);
		self->fVirusChecker = slim_nil;
		return slim_true;
	}

	TContentVirusChecker_SetMIMEType(self->fVirusChecker, TContent_ContentType(self->fContent));
	TContentVirusChecker_SetCharSet(self->fVirusChecker, TI18NConverter_DeterminedCharSet(&self->fContentParserStore.uContentParser.fI18NConverter));
	return slim_true;
}

static void
TNetDoc_TidyVirusChecker(TNetDoc *self)
{
	if(self->fVirusChecker){
		TVirusChecker_Delete(&self->fVirusChecker->fBase);
	}
	self->fVirusChecker = slim_nil;
	self->fVirusFlag = SLIM_FLAG_NONE;
}

static void
TNetDoc_UpdateSafeLen(TNetDoc *self, slim_int in_safelen, slim_bool in_eof)
{
	iTContent *icont;
	if(!self->fContent)
		return;
	icont = TContent_Locate(self->fContent);
	icont->fSafeDataLen = in_safelen;
	icont->fSafeDataDone = icont->fSafeDataDone || in_eof;
	TContent_Unlocate(self->fContent);
}

static slim_int
TNetDoc_CheckVirus(TNetDoc *self)
{
	slim_int err, len, safelen, chset, poll;
	slim_byte *data;
	slim_bool eof;
	TBrowserPane *pane;
	TBrowser *br;
	TI18NConverter *i18nconv;
	TContentDeterminer *dtmn;

	pane = self->fNetDocChain->fPane;
	br = self->fClass->fBrowser;
	i18nconv = &self->fContentParserStore.uContentParser.fI18NConverter;
	dtmn = &self->fContentParserStore.uContentParser.fContentDeterminer;

	if(!self->fContent)
		return SLIM_POLL_CONTINUE;

	if(!self->fVirusChecker)
		self->fVirusFlag |= SLIM_NETDOC_DONE_VIRUSCHK;

	if(!self->fVirusChecker ||
	   (self->fVirusFlag & SLIM_NETDOC_POSTED_VIRUSCHKLOG) ||
	   (self->fVirusFlag & SLIM_NETDOC_DONE_VIRUSCHK)){
		return SLIM_POLL_CONTINUE;
	}

	if(self->fVirusFlag & SLIM_NETDOC_POSTED_DETECTVIRUS)
		return SLIM_POLL_BREAK;


	if(!(self->fVirusFlag & SLIM_NETDOC_SET_CHARSET)){
		chset = TI18NConverter_DeterminedCharSet(i18nconv);
		if(chset < 0){
			/* NOTE: should be same as TTextContentReader_Progress */
			err = TContentDeterminer_Progress(dtmn);
			if(err == SLIM_POLL_DONE){
				TContentDeterminer_InitI18NConverter(dtmn, i18nconv);
				chset = TI18NConverter_DeterminedCharSet(i18nconv);
			}else if(!TContent_CheckDone(self->fContent)){
				return SLIM_POLL_BREAK;
			}else{
				SLIM_ASSERT(slim_false);
				chset = SLIM_CHARSET_SHIFT_JIS;
			}
		}
		TContentVirusChecker_SetCharSet(self->fVirusChecker, chset);
		self->fVirusFlag |= SLIM_NETDOC_SET_CHARSET;
	}
		
	eof = TContentSpec_IsDone(TContent_ContentSpec(self->fContent)); /* original EOF */
	data = slim_vhandle_lock(TContent_Content(self->fContent));
	len = TContent_OriginalCurrentLength(self->fContent);
	err = TContentVirusChecker_Analyze(self->fVirusChecker, data, len, eof, &safelen);
	slim_vhandle_unlock(TContent_Content(self->fContent));

	if(err < 0){
		safelen = TContent_CurrentLength(self->fContent);
		TBrowser_PostVirusCheckError(br, SLIM_VIRUSCHK_TYPE_CONTENT, pane, self->fContent, slim_nil, err);
		poll = SLIM_POLL_ERROR;
		goto done;
	}

	TNetDoc_UpdateSafeLen(self, safelen, slim_false);

	if(err > 0){
		if(!(self->fVirusFlag & SLIM_NETDOC_SUPPRESS_DETECTVIRUS)){
			if(!TBrowser_PostDetectVirus(br, SLIM_VIRUSCHK_TYPE_CONTENT, pane, self->fContent, slim_nil, err)){
				poll = SLIM_POLL_ERROR;
				goto done;
			}
			self->fVirusFlag |= SLIM_NETDOC_POSTED_DETECTVIRUS;
		}
		self->fVirusFlag |= SLIM_NETDOC_HAS_VIRUS;
	}
	poll = SLIM_POLL_CONTINUE;
	if(!eof || (self->fVirusFlag & SLIM_NETDOC_POSTED_DETECTVIRUS))
		return poll;

done:
	if(poll == SLIM_POLL_ERROR || !(self->fVirusFlag & SLIM_NETDOC_HAS_VIRUS))
		TNetDoc_UpdateSafeLen(self, safelen, slim_true);
	self->fVirusFlag |= SLIM_NETDOC_DONE_VIRUSCHK;
	return poll;
}

static slim_bool
TNetDoc_PostCheckLog(TNetDoc *self)
{
	TVirusCheckLog *log;
	slim_int safelen, err;
	TBrowserPane *pane;
	TBrowser *br;
	slim_bool ok, eof;

	pane = self->fNetDocChain->fPane;
	br = self->fClass->fBrowser;

	if(!self->fVirusChecker ||
	   !(self->fVirusFlag & SLIM_NETDOC_HAS_VIRUS) ||
	   !(self->fVirusFlag & SLIM_NETDOC_DONE_VIRUSCHK) || 
	   (self->fVirusFlag & SLIM_NETDOC_POSTED_VIRUSCHKLOG)){
		return slim_true;
	}

	err = TVirusChecker_NewLog(&self->fVirusChecker->fBase, &log);
	if(err != SLIM_E_OK){
		TBrowser_PostVirusCheckError(br, SLIM_VIRUSCHK_TYPE_CONTENT, pane, self->fContent, slim_nil, err);
		ok = slim_false;
	}else if(!TBrowser_PostVirusCheckLog(br, SLIM_VIRUSCHK_TYPE_CONTENT, pane, self->fContent, log)){
		TVirusCheckLog_Delete(log);
		ok = slim_false;
	}else{
		ok = slim_true;
	}

	safelen = TContentVirusChecker_SafeLength(self->fVirusChecker);

	eof = slim_true;
	if(ok && (self->fVirusFlag & SLIM_NETDOC_SUPPRESS_DETECTVIRUS)){
		/* application should call IgnoreVirus (with ALL or NONE method)
		 * after checking posted log.
		 * TNetDoc's progress must be continued.
		 */
		eof = slim_false;
	}
	TNetDoc_UpdateSafeLen(self, safelen, eof);

	self->fVirusFlag |= SLIM_NETDOC_POSTED_VIRUSCHKLOG;
	return ok;
}

void
TNetDoc_IgnoreVirus(TNetDoc *self, slim_int in_method)
{
	slim_int safelen;
	slim_bool eof;

	if(!self->fVirusChecker)
		return;

	if(in_method == SLIM_BRCMD_DETECTVIRUS_QUIET){
		self->fVirusFlag |= SLIM_NETDOC_SUPPRESS_DETECTVIRUS;
		return;
	}

	TVirusChecker_IgnoreVirus(&self->fVirusChecker->fBase, in_method);
	safelen = TContentVirusChecker_SafeLength(self->fVirusChecker);

	eof = slim_false;
	if(self->fVirusFlag & SLIM_NETDOC_POSTED_VIRUSCHKLOG){
		eof = slim_true;
	}
	TNetDoc_UpdateSafeLen(self, safelen, eof);
}
#endif

/* metainfo pool */
slim_bool
TNetDoc_StartMetainfoPool(TNetDoc *self)
{
	SLIM_ASSERT(self->fMetainfoPool == slim_nil);
	if (TNetDoc_NotifyMetainfoPool(self, SLIM_NETDOC_NTFY_DOC_START, slim_pix_nil))
		return slim_true;
	self->fNotifyMetainfoPoolProc = slim_nil;
	return slim_false;
}

void
TNetDoc_TidyMetainfoPool(TNetDoc *self)
{
	TNetDoc_NotifyMetainfoPool(self, SLIM_NETDOC_NTFY_DOC_TIDY, slim_pix_nil);
	self->fMetainfoPool = slim_nil;
	self->fNotifyMetainfoPoolProc = slim_nil;
}

/* mutation */

static slim_bool
TNetDoc_NotifyNodeMutation(TNetDoc *self, slim_pix in_pix, slim_int in_ntfy_type)
{
	slim_int type_id;

	SLIM_ASSERT(!(in_ntfy_type & ~SLIM_NETDOC_NTFY_TYPE_MASK));

	type_id = TPageOutline_ItemTypeID(&self->fPageOutline, in_pix);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
	case SLIM_OUTLINE_TYPEID_SIMPLE_ELEMENT:
		if (in_ntfy_type == SLIM_NETDOC_NTFY_TYPE_CHAIN) {
			if (!TPageOutline_RegisterGroupedElem(&self->fPageOutline,
				&self->fContentParserStore.uContentParser.fCDATAFormatter, in_pix, SLIM_MLAT_FLAG_ALL)) {
				return slim_false;
			}
		}
		if (!TNetDoc_NotifyMetainfoPool(self, (SLIM_NETDOC_NTFY_NODE_ELEM | in_ntfy_type), in_pix))
			return slim_false;
		if (in_ntfy_type == SLIM_NETDOC_NTFY_TYPE_UNCHAIN) {
			if (!TPageOutline_UnregisterGroupedElem(&self->fPageOutline,
				&self->fContentParserStore.uContentParser.fCDATAFormatter, in_pix, SLIM_MLAT_FLAG_ALL)) {
				return slim_false;
			}
		}
		break;
	case SLIM_OUTLINE_TYPEID_TEXT:
	case SLIM_OUTLINE_TYPEID_COMMENT:
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		if (!TNetDoc_NotifyMetainfoPool(self, (SLIM_NETDOC_NTFY_NODE_TEXT | in_ntfy_type), in_pix))
			return slim_false;
		break;
	case SLIM_OUTLINE_TYPEID_PI:
		if (!TNetDoc_NotifyMetainfoPool(self, (SLIM_NETDOC_NTFY_NODE_PI | in_ntfy_type), in_pix))
			return slim_false;
		break;
	default:
		break;
	}
	return slim_true;
}

slim_bool
TNetDoc_IsChainedNode(TNetDoc *self, slim_pix in_pix)
{
	TPageOutline *outline = &self->fPageOutline;
	slim_pix parent_pix;

	parent_pix = TPageOutline_ParentItem(outline, in_pix);
	return (outline->fUnchainRoot != parent_pix) && (outline->fDeleteRoot != parent_pix);
}

static void
TNetDoc_NotifyChain(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_pix)
{
	TPageDepotClass *depot_class = &self->fClass->fBrowser->fPageDepotClass;
	
	PageDepot_NotifyMutation(depot_class, self, SLIM_DEPOT_NOTIFY_MUTATION_CHAIN,
							in_parent_pix, in_before_this, in_pix);
}

slim_int
TNetDoc_DoChainChildBefore(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_before_this,
						   slim_pix in_child_start_pix, slim_pix in_child_end_pix)
{
	TPageOutlineTraverse trav;
	TPageOutline *outline = &self->fPageOutline;
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TPageMaker *pmaker = slim_nil;
	slim_int dir, err = SLIM_E_OK;
	slim_pix pix, next_pix, sub_pix;
	slim_bool notify_unchain, notify_chain;

	SLIM_ASSERT(TPageOutline_ParentItem(outline, in_child_start_pix) == TPageOutline_ParentItem(outline, in_child_end_pix));

	if (pane != slim_nil) {
		pmaker = TBrowserPane_PageMaker(pane);
	}
	notify_unchain = TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_child_start_pix);
	notify_chain = TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_parent_pix);
	pix = in_child_start_pix;
	while (pix != slim_pix_nil) {
		if (notify_unchain) {
			TPageOutlineTraverse_Initialize(&trav, pix, SLIM_DOWN);
			for (;;) {
				TPageOutlineTraverse_Next(&trav, outline, &sub_pix, &dir);
				if (dir == SLIM_UP) {
					if (!TNetDoc_NotifyNodeMutation(self, sub_pix, SLIM_NETDOC_NTFY_TYPE_UNCHAIN))
						return SLIM_E_NOMEM;
				}
				if (TPageOutlineTraverse_Visited(&trav, pix, SLIM_UP))
					break;
			}
		}
		if (pane != slim_nil) {
			err = TPageMaker_DoChainNode(pmaker, in_parent_pix, in_before_this, pix);
		}
		if (err == SLIM_E_NOMEM)
			return err;
		next_pix = TPageOutline_NextItem(outline, pix);
		TNetDoc_NotifyUnchain(self, pix, slim_true);
		TPageOutline_ChainChildBefore(outline, in_parent_pix, in_before_this, pix);
		TNetDoc_NotifyChain(self, in_parent_pix, in_before_this, pix);
		if (notify_chain) {
			TPageOutlineTraverse_Initialize(&trav, pix, SLIM_DOWN);
			for (;;) {
				if (TPageOutlineTraverse_Visited(&trav, pix, SLIM_UP))
					break;
				TPageOutlineTraverse_Next(&trav, outline, &sub_pix, &dir);
				if (dir == SLIM_DOWN) {
					if (!TNetDoc_NotifyNodeMutation(self, sub_pix, SLIM_NETDOC_NTFY_TYPE_CHAIN))
						return SLIM_E_NOMEM;
				}
			}
		}
		if (pix == in_child_end_pix)
			break;
		pix = next_pix;
		SLIM_ASSERT(pix != slim_pix_nil);
	}
	return SLIM_E_OK;
}

static slim_bool
TNetDoc_DoUnchainTreeY(TNetDoc *self, TPageMaker *in_pmaker, slim_pix in_pix, slim_bool in_notify_depot)
{
	TPageOutline *outline = &self->fPageOutline;
	TPageOutlineTraverse trav;
	slim_pix pix;
	slim_int dir, err = SLIM_E_OK;
	
	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (dir == SLIM_UP) {
			if (!TNetDoc_NotifyNodeMutation(self, pix, SLIM_NETDOC_NTFY_TYPE_UNCHAIN))
				goto memory_error;
			if (in_pmaker != slim_nil) {
				err = TPageMaker_DoUnchainNode(in_pmaker, pix);
				if (err == SLIM_E_NOMEM)
					goto memory_error;
			}
		}
	}
	
	TNetDoc_NotifyUnchain(self, in_pix, in_notify_depot);
	TPageOutline_ChainChildLast(outline, outline->fDeleteRoot, in_pix);
	return slim_true;
memory_error:
	return slim_false;
}

slim_int
TNetDoc_DoUnchainTreeX(TNetDoc *self, slim_pix in_start_pix, slim_pix in_end_pix, slim_bool in_notify_depot)
{
	TPageOutline *outline = &self->fPageOutline;
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TPageMaker *pmaker = slim_nil;
	slim_pix pix, next_pix;

#ifdef SLIM_CONFIG_DEBUG
	if (in_start_pix != slim_pix_nil && in_end_pix != slim_pix_nil) {
		SLIM_ASSERT(TPageOutline_ParentItem(outline, in_start_pix) == TPageOutline_ParentItem(outline, in_end_pix));
	}
#endif

	if (pane)
		pmaker = TBrowserPane_PageMaker(pane);
	pix = in_start_pix;
	while (pix != slim_pix_nil) {
		next_pix = TPageOutline_NextItem(outline, pix);
		if (!TNetDoc_DoUnchainTreeY(self, pmaker, pix, in_notify_depot))
			return SLIM_E_NOMEM;
		if (pix == in_end_pix)
			break;
		pix = next_pix;
		SLIM_ASSERT(pix != slim_pix_nil);
	}
	return SLIM_E_OK;
}

slim_int
TNetDoc_DoUnchainTree(TNetDoc *self, slim_pix in_start_pix, slim_pix in_end_pix)
{
	return TNetDoc_DoUnchainTreeX(self, in_start_pix, in_end_pix, slim_true);
}

void
TNetDoc_NotifyUnchainPageDepot(TNetDoc *self, slim_pix in_start_pix, slim_pix in_end_pix)
{
	TPageDepotClass *depot_class = &self->fClass->fBrowser->fPageDepotClass;
	TPageOutline *outline = &self->fPageOutline;
	slim_pix pix, next_pix;

#ifdef SLIM_CONFIG_DEBUG
	if (in_start_pix != slim_pix_nil && in_end_pix != slim_pix_nil) {
		SLIM_ASSERT(TPageOutline_ParentItem(outline, in_start_pix) == TPageOutline_ParentItem(outline, in_end_pix));
	}
#endif

	pix = in_start_pix;
	while (pix != slim_pix_nil) {
		next_pix = TPageOutline_NextItem(outline, pix);
		PageDepot_NotifyMutation(depot_class, self, SLIM_DEPOT_NOTIFY_MUTATION_UNCHAIN, pix, slim_pix_nil, slim_pix_nil);
		if (pix == in_end_pix)
			break;
		pix = next_pix;
		SLIM_ASSERT(pix != slim_pix_nil);
	}
}

void
TNetDoc_RequestDeleteTree(TNetDoc *self, slim_pix in_pix)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);

	SLIM_ASSERT(!TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_pix));
	TPageOutline_ChainChildLast(outline, outline->fDeleteRoot, in_pix);
}

static slim_bool
TNetDoc_CheckDeleteTree(TNetDoc *self, slim_pix in_pix)
{
	TPageOutlineTraverse trav;
	TBrowser *browser = self->fClass->fBrowser;
	TPageDepotClass *depot_class = &browser->fPageDepotClass;
	TPageOutline *outline = TNetDoc_PageOutline(self);
	slim_bool remove;
	slim_pix pix;
	slim_int dir;

	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			PageDepot_QueryDeleteNode(depot_class, self, pix, &remove);
			if (!remove)
				return slim_false;
		}
	}
	return slim_true;
}

slim_int
TNetDoc_DoDeleteTree(TNetDoc *self, slim_pix in_pix)
{
	TPageOutline *outline = &self->fPageOutline;
	TPageOutlineTraverse trav;
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TPageMaker *pmaker;
	slim_pix pix, prev_pix;
	slim_int dir, err = SLIM_E_OK;

	pmaker = (pane) ? TBrowserPane_PageMaker(pane) : slim_nil;
	prev_pix = slim_pix_nil;
	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, outline, &pix, &dir);
		if (prev_pix != slim_pix_nil) {
			if (pmaker) {
				err = TPageMaker_DoDeleteNode(pmaker, prev_pix);
			}
			TPageOutline_DeleteNode(outline, prev_pix);
			prev_pix = slim_pix_nil;
		}
		if (dir == SLIM_UP)
			prev_pix = pix;
	}
	if (prev_pix != slim_pix_nil) {
		if (pmaker) {
			err = TPageMaker_DoDeleteNode(pmaker, prev_pix);
		}
		TPageOutline_DeleteNode(outline, prev_pix);
	}
	return err;
}

void
TNetDoc_DeleteUnusedNodes(TNetDoc *self)
{
	TPageOutline *outline = &self->fPageOutline;
	slim_pix pix, next_pix;

	if (self->fFlag & SLIM_NETDOC_WAIT_RESTART) {
		return;
	}
	pix = TPageOutline_FirstChild(outline, outline->fDeleteRoot);
	while (pix != slim_pix_nil) {
		next_pix = TPageOutline_NextItem(outline, pix);
		if (TNetDoc_CheckDeleteTree(self, pix)) {
			TNetDoc_DoDeleteTree(self, pix);
		} else {
			TPageOutline_ChainChildLast(outline, outline->fUnchainRoot, pix);
		}
		pix = next_pix;
	}
}

slim_int
TNetDoc_DoReplaceTree(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_start_pix, slim_pix in_end_pix,
					  slim_pix in_old_start_pix, slim_pix in_old_end_pix)
{
	slim_int err;

	SII_ASSERT(TNetDoc_BrowserPane(self) != slim_nil);
	/* When this assertion is violated, you should add to call PageDepot_NotifyMutation(). */

	err = TNetDoc_DoChainChildBefore(self, in_parent_pix, in_old_start_pix, in_start_pix, in_end_pix);
	if (err != SLIM_E_OK)
		return err;
	return TNetDoc_DoUnchainTree(self, in_old_start_pix, in_old_end_pix);
}

slim_int
TNetDoc_DoReplaceElement(TNetDoc *self, slim_pix in_parent_pix,
							   slim_int in_replace_type, slim_pix in_start_pix, slim_pix in_end_pix)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);
	slim_int err;

	SII_ASSERT(TNetDoc_BrowserPane(self) != slim_nil);
	/* When this assertion is violated, you should add to call PageDepot_NotifyMutation(). */

	switch(in_replace_type & SLIM_NETDOC_REPLACE_WHERE_MASK) {
	default:
		SLIM_ASSERT(slim_false);
		/* through */
	case SLIM_NETDOC_REPLACE_WHERE_INNER:
		err = TNetDoc_DoReplaceTree(self, in_parent_pix, in_start_pix, in_end_pix,
			TPageOutline_FirstChild(outline, in_parent_pix), TPageOutline_LastChild(outline, in_parent_pix));
		break;
	case SLIM_NETDOC_REPLACE_WHERE_OUTER:
		err = TNetDoc_DoReplaceTree(self, TPageOutline_ParentItem(outline, in_parent_pix),
			in_start_pix, in_end_pix, in_parent_pix, in_parent_pix);
		break;
	case SLIM_NETDOC_REPLACE_WHERE_BEFOREBEGIN:
		err = TNetDoc_DoChainChildBefore(self, TPageOutline_ParentItem(outline, in_parent_pix), in_parent_pix, in_start_pix, in_end_pix);
		break;
	case SLIM_NETDOC_REPLACE_WHERE_AFTERBEGIN:
		err = TNetDoc_DoChainChildBefore(self, in_parent_pix, TPageOutline_FirstChild(outline, in_parent_pix), in_start_pix, in_end_pix);
		break;
	case SLIM_NETDOC_REPLACE_WHERE_BEFOREEND:
		err = TNetDoc_DoChainChildBefore(self, in_parent_pix, slim_pix_nil, in_start_pix, in_end_pix);
		break;
	case SLIM_NETDOC_REPLACE_WHERE_AFTEREND:
		err = TNetDoc_DoChainChildBefore(self, TPageOutline_ParentItem(outline, in_parent_pix), TPageOutline_NextItem(outline, in_parent_pix), in_start_pix, in_end_pix);
		break;
	}
	return err;
}

slim_int
TNetDoc_CreateElement(TNetDoc *self, slim_char *in_tag, slim_int in_len, slim_int in_charset, slim_pix *out_pix)
{
	TContentParser *parser;
	slim_int err;
	TBrowserPane *pane = self->fNetDocChain->fPane;

	if (self->fContent == slim_nil || self->fEvaluator == slim_nil)
		return SLIM_E_INVAL;
	parser = &self->fContentParserStore.uContentParser;
	err = TContentParser_CreateElement(parser, in_tag, in_len, in_charset, out_pix);
	if (err != SLIM_E_OK) {
		return err;
	}
	if (pane) {
		err = TPageMaker_NotifyCreateElement(TBrowserPane_PageMaker(pane), *out_pix);
		if (err != SLIM_E_NOMEM) {
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
			return SLIM_E_OK;
		} else {
			return SLIM_E_NOMEM;
		}
	}
	return SLIM_E_OK;
}

slim_int
TNetDoc_CreateElementNS(TNetDoc *self, slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, slim_split_ss *in_localname,
	slim_int in_charset, slim_pix *out_pix)
{
	TContentParser *parser;
	TxxMLSchema *schema;
	TxxMLInfo *info;
	TToken *eleminfo;
	slim_pix pix;
	TOutlineNameID nameid;
	TPageOutline *outline;
	slim_char *elem_s;
	slim_int elem_len, err;
	TBrowserPane *pane = self->fNetDocChain->fPane;

	SLIM_PTR_UNINITIALIZE(info);

	if (self->fContent == slim_nil || self->fEvaluator == slim_nil) {
		return SLIM_E_INVAL;
	}

	if ((in_prefix->len > 0 && !slim_isxml_name_1st(in_prefix->s[0]) && !slim_isnonascii(in_prefix->s[0])) ||
		(in_localname->len > 0 && !slim_isxml_name_1st(in_localname->s[0]) && !slim_isnonascii(in_localname->s[0]))) {
		return SLIM_E_INVAL;
	}

	parser = &self->fContentParserStore.uContentParser;
	schema = slim_nil;
	if (in_namespaceURI && in_namespaceURI->len > 0) {
		schema = TContentParser_FindSchemaByNameSpace(parser, in_namespaceURI->s, in_namespaceURI->len);
		if (schema != slim_nil) {
			if (parser->fClass->fSelectDefaultSchema) {
				schema = (*parser->fClass->fSelectDefaultSchema)(parser, schema->fxxMLID, schema);
				if (schema != slim_nil) {
					info = TContentParser_FindInfoBySchema(parser, schema);
				}
			} else {
				info = TContentParser_FindInfoBySchema(parser, schema);
				schema = info->fDefaultSchema;
			}
		}
	}
	if (schema == slim_nil) {
		schema = parser->fDefaultSchema;
		info = TContentParser_FindInfoBySchema(parser, schema);
	}

	elem_s = in_localname->s;
	elem_len = in_localname->len;
	eleminfo = (TToken *)TxxMLSchema_FindElementBySS(schema, elem_s, elem_len);
	if (eleminfo && eleminfo->fID != SLIM_TKID_xxMLEL_UNKNOWN) {
		TOutlineNameID_TK_Init(&nameid, info, eleminfo);
		elem_s = slim_nil;
		elem_len = eleminfo->fID;
	} else {
		info = &parser->fClass->fSchemaStore->fAnonInfo;
		if (!TOutlineNameID_FS_Init(&nameid, info, elem_s, elem_len)) {
			return SLIM_E_NOMEM;
		}
	}

	outline = &self->fPageOutline;
	pix = TPageOutline_AppendXMLElement(outline, outline->fUnchainRoot, &nameid, in_namespaceURI, in_prefix, slim_pix_nil, -1);
	TOutlineNameID_Tidy(&nameid);
	if (pix == slim_pix_nil)
		return SLIM_E_NOMEM;
	*out_pix = pix;
	if (pane) {
		err = TPageMaker_NotifyCreateElement(TBrowserPane_PageMaker(pane), pix);
		if (err != SLIM_E_NOMEM) {
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
			return SLIM_E_OK;
		} else {
			return SLIM_E_NOMEM;
		}
	}
	return SLIM_E_OK;
}

slim_pix
TNetDoc_CreateTextNode(TNetDoc *self, slim_char *in_text, slim_int in_len, slim_int in_flag)
{
	TPageOutline *outline = &self->fPageOutline;
	slim_pix pix;

	pix = TPageOutline_NewTextNode(outline, in_text, in_len, in_flag, -1);
	if (pix)
		TPageOutline_ChainChildLast(outline, outline->fUnchainRoot, pix);
	return pix;
}

slim_pix
TNetDoc_CreateComment(TNetDoc *self, slim_char *in_text, slim_int in_len)
{
	TPageOutline *outline = &self->fPageOutline;

	return TPageOutline_AppendComment(outline, outline->fUnchainRoot, in_text, in_len, -1);
}

slim_pix
TNetDoc_CreateCDATASection(TNetDoc *self, slim_char *in_text, slim_int in_len)
{
	TPageOutline *outline = &self->fPageOutline;

	return TPageOutline_AppendCDATASection(outline, outline->fUnchainRoot, in_text, in_len, SLIM_OUTLINE_TEXTFLAG_PRE, -1);
}

slim_int
TNetDoc_CreateProcessingInstruction(TNetDoc *self, slim_char *in_target_text, slim_int in_target_len, slim_char *in_data_text, slim_int in_data_len, slim_pix *out_pix)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);
	slim_pix pix;

	if (!(self->fFlag & SLIM_NETDOC_DOMXHTML_SUPPORTED)) {
		return SLIM_E_NOTSUPPORTED;
	}

	pix = TPageOutline_AppendPI(outline, outline->fUnchainRoot, in_target_text, in_target_len, in_data_text, in_data_len, -1);
	if (pix == slim_pix_nil) {
		return SLIM_E_NOMEM;
	}

	*out_pix = pix;
	return SLIM_E_OK;
}

static slim_bool
TNetDoc_ImportScriptListener(TNetDoc *self, slim_pix in_pix, TNetDoc_RegisterScriptListenerProc in_register_proc)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);
	slim_bool result = slim_true;

	if(in_register_proc == slim_nil) {
		return result;
	}
	switch (TPageOutline_ItemTypeID(outline, in_pix)) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		result = in_register_proc(self, in_pix);
		break;
	default:
		break;
	}
	return result;
}

/* 
	return value:
		SLIM_E_OK
		SLIM_E_NOMEM
		SLIM_E_NOTSUPPORTED
	*/

slim_int
TNetDoc_ImportNodeX(TNetDoc *self, TNetDoc *in_src_netdoc, slim_pix in_pix, slim_bool in_deep, slim_pix *out_pix, TNetDoc_RegisterScriptListenerProc in_register_proc)
{
	TPageOutlineTraverse trav;
	slim_pix pix, parent_pix, result_pix, new_pix;
	slim_int err, dir;
	TPageOutline *dst_outline = TNetDoc_PageOutline(self);
	TPageOutline *src_outline = TNetDoc_PageOutline(in_src_netdoc);

	err = TPageOutline_ImportNode(dst_outline, src_outline, in_pix, &result_pix);
	if (err != SLIM_E_OK)
		return err;
	TPageOutline_ChainChildLast(dst_outline, dst_outline->fUnchainRoot, result_pix);
	if (!TNetDoc_ImportScriptListener(self, result_pix, in_register_proc))
		goto memory_error;
	*out_pix = result_pix;
	if (!in_deep)
		return SLIM_E_OK;

	parent_pix = result_pix;
	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	TPageOutlineTraverse_Next(&trav, src_outline, &pix, &dir);
	for (;;) {
		if (TPageOutlineTraverse_Visited(&trav, in_pix, SLIM_UP))
			break;
		TPageOutlineTraverse_Next(&trav, src_outline, &pix, &dir);
		if (dir == SLIM_DOWN) {
			err = TPageOutline_ImportNode(dst_outline, src_outline, pix, &new_pix);
			if (err == SLIM_E_NOMEM) {
				goto memory_error;
			} else if (err != SLIM_E_OK) {
				TPageOutlineTraverse_SkipDescendants(&trav);
				TPageOutlineTraverse_Next(&trav, src_outline, &pix, &dir);
			} else {
				TPageOutline_ChainChildLast(dst_outline, parent_pix, new_pix);
				if (!TNetDoc_ImportScriptListener(self, new_pix, in_register_proc))
					goto memory_error;
				parent_pix = new_pix;
			}
		} else {
			parent_pix = TPageOutline_ParentItem(dst_outline, parent_pix);
		}
	}
	return SLIM_E_OK;

memory_error:
	/* delete sub tree */
	return SLIM_E_NOMEM;
}

slim_int
TNetDoc_CheckInsertBefore(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);
	slim_pix pix;
	slim_int err;

	if (!TPageOutline_CheckInsertBefore(outline, in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix))
		return SLIM_E_INVAL;
	pix = in_child_start_pix;
	while (pix != slim_pix_nil) {
		err = TNetDoc_QueryUnchain(self, in_invoker, pix);
		if (err != SLIM_E_OK)
			return err;
		if (pix == in_child_end_pix) {
			break;
		}
		pix = TPageOutline_NextItem(outline, pix);
	}
	return SLIM_E_OK;
}

slim_int
TNetDoc_CheckRemoveChild(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);
	slim_pix pix;
	slim_int err;

	if (!TPageOutline_CheckRemoveChild(outline, in_parent_pix, in_child_start_pix, in_child_end_pix))
		return SLIM_E_INVAL;
	pix = in_child_start_pix;
	while (pix != slim_pix_nil) {
		err = TNetDoc_QueryUnchain(self, in_invoker, pix);
		if (err != SLIM_E_OK)
			return err;
		if (pix == in_child_end_pix) {
			break;
		}
		pix = TPageOutline_NextItem(outline, pix);
	}
	return SLIM_E_OK;
}

slim_int
TNetDoc_CheckReplaceChild(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix, TInvokerInfo *in_invoker)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);
	slim_pix pix;
	slim_int err;

	if (!TPageOutline_CheckReplaceChild(outline, in_parent_pix, in_child_start_pix, in_child_end_pix, in_old_pix))
		return SLIM_E_INVAL;
	pix = in_child_start_pix;
	while (pix != slim_pix_nil) {
		err = TNetDoc_QueryUnchain(self, in_invoker, pix);
		if (err != SLIM_E_OK)
			return err;
		if (pix == in_child_end_pix) {
			break;
		}
		pix = TPageOutline_NextItem(outline, pix);
	}
	err = TNetDoc_QueryUnchain(self, in_invoker, in_old_pix);
	return err;
}

slim_int
TNetDoc_InsertBeforeNode(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_before_this, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TContentParser *parser;

	if (pane) {
		return TPageMaker_InsertBeforeNode(TBrowserPane_PageMaker(pane),
			in_parent_pix, in_before_this, in_child_start_pix, in_child_end_pix, in_invoker);
	}
	parser = &self->fContentParserStore.uContentParser;
	if (parser->fClass->fInsertBeforeNodeProc == slim_nil)
		return SLIM_E_GENERIC;
	return (*parser->fClass->fInsertBeforeNodeProc)(parser, in_parent_pix,
		in_before_this, in_child_start_pix, in_child_end_pix);
}

slim_int
TNetDoc_RemoveChildNode(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TContentParser *parser;

	if (pane) {
		return TPageMaker_RemoveChildNode(TBrowserPane_PageMaker(pane),
			in_parent_pix, in_child_start_pix, in_child_end_pix, in_invoker);
	}
	parser = &self->fContentParserStore.uContentParser;
	if (parser->fClass->fRemoveChildNodeProc == slim_nil)
		return SLIM_E_GENERIC;
	return (*parser->fClass->fRemoveChildNodeProc)(parser,
		in_parent_pix, in_child_start_pix, in_child_end_pix);
}

slim_int
TNetDoc_ReplaceChildNode(TNetDoc *self, slim_pix in_parent_pix, slim_pix in_child_start_pix, slim_pix in_child_end_pix, slim_pix in_old_pix, TInvokerInfo *in_invoker)
{
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TContentParser *parser;

	if (pane) {
		return TPageMaker_ReplaceChildNode(TBrowserPane_PageMaker(pane),
			in_parent_pix, in_child_start_pix, in_child_end_pix, in_old_pix, in_invoker);
	}
	parser = &self->fContentParserStore.uContentParser;
	if (parser->fClass->fReplaceChildNodeProc == slim_nil)
		return SLIM_E_GENERIC;
	return (*parser->fClass->fReplaceChildNodeProc)(parser,
		in_parent_pix, in_child_start_pix, in_child_end_pix, in_old_pix);
}

slim_int
TNetDoc_ReplaceElement(TNetDoc *self, slim_pix in_pix, slim_char *in_s, slim_int in_len,
	slim_int in_replace_type, slim_bool in_text_mode, slim_opaque in_requester, TInvokerInfo *in_invoker)
{
	TPageOutline *outline = &self->fPageOutline;
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TContentParser *parser = &self->fContentParserStore.uContentParser;
	slim_int err;
	slim_pix pix, parent_pix;

	if (!parser->fClass->fStartPartialParseProc || !parser->fClass->fEndPartialParseProc)
		return SLIM_E_GENERIC; /* no suport */
	if (pane && !TBrowserPane_PageMaker(pane)->fClass->fReplaceElementProc)
		return SLIM_E_GENERIC; /* no suport */

	switch (in_replace_type & SLIM_NETDOC_REPLACE_WHERE_MASK) {
	case SLIM_NETDOC_REPLACE_WHERE_OUTER:
		err = TNetDoc_QueryUnchain(self, in_invoker, in_pix);
		if (err != SLIM_E_OK) {
			return err;
		}
		break;
	case SLIM_NETDOC_REPLACE_WHERE_INNER:
		pix = TPageOutline_FirstChild(outline, in_pix);
		while (pix != slim_pix_nil) {
			err = TNetDoc_QueryUnchain(self, in_invoker, pix);
			if (err != SLIM_E_OK) {
				return err;
			}
			pix = TPageOutline_NextItem(outline, pix);
		}
		break;
	default:
		break;
	}
	if (self->fFlag & SLIM_NETDOC_PARTIALPARSE)
		return SLIM_E_WOULDBLOCK;
	self->fReplaceElement = in_pix;
	self->fReplaceType = in_replace_type;
	switch(in_replace_type & SLIM_NETDOC_REPLACE_WHERE_MASK) {
	case SLIM_NETDOC_REPLACE_WHERE_OUTER:
	case SLIM_NETDOC_REPLACE_WHERE_BEFOREBEGIN:
	case SLIM_NETDOC_REPLACE_WHERE_AFTEREND:
		parent_pix = TPageOutline_ParentItem(outline, in_pix);
		break;
	default:
		parent_pix = in_pix;
		break;
	}
	self->fReplaceRequester = in_requester;
	self->fReplaceText = String_NewSS(in_s, in_len);
	if (!self->fReplaceText)
		return SLIM_E_NOMEM;
	self->fReplaceTextLen = in_len;
	err = TContentParser_StartPartialParse(parser, parent_pix, in_text_mode);
	if (err != SLIM_E_OK) {
		TString_Delete(self->fReplaceText);
		self->fReplaceText = slim_nil;
		self->fReplaceTextLen = 0;
		return err;
	}
	self->fFlag |= SLIM_NETDOC_PARTIALPARSE;
	TInvokerInfo_Duplicate(&self->fInvokerInfo, in_invoker);
	SLIM_LOG_FUNCENTER(TNetDoc, PartialProgress, self, (""));
	err = TNetDoc_PartialProgress(self);
	SLIM_LOG_FUNCEXIT(("ret=%d", err));
	if (err == SLIM_E_WOULDBLOCK) {
		err = SLIM_E_OK;
	} else {
		self->fFlag &= ~SLIM_NETDOC_PARTIALPARSE;
		TInvokerInfo_Initialize(&self->fInvokerInfo);
	}

	return err;
}

slim_int
TNetDoc_InsertElement(TNetDoc *self, slim_pix in_parent_pix, slim_int in_replace_type, slim_pix in_child_start_pix, slim_pix in_child_end_pix, TInvokerInfo *in_invoker)
{
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TContentParser *parser;

	if (pane) {
		return TPageMaker_InsertElement(TBrowserPane_PageMaker(pane),
			in_parent_pix, in_replace_type, in_child_start_pix, in_child_end_pix, in_invoker);
	}
	parser = &self->fContentParserStore.uContentParser;
	if (parser->fClass->fInsertElementProc == slim_nil)
		return SLIM_E_GENERIC;
	return (*parser->fClass->fInsertElementProc)(parser, in_parent_pix, in_replace_type, in_child_start_pix, in_child_end_pix);
}

/*
	return value:
		SLIM_E_OK			-> attribute is modifiable
		SLIM_E_NOTSUPPORTED	-> attribute is readonly
*/

static slim_int
TNetDoc_QueryModifyAttribute(TNetDoc *self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_int *out_flag)
{
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TContentParser *parser;
	slim_int err;

	if (pane != slim_nil) {
		err = TPageMaker_QueryModifyAttribute(TBrowserPane_PageMaker(pane), in_outline_pix, in_nameid, out_flag);
	} else {
		parser = &self->fContentParserStore.uContentParser;
		if (parser->fClass->fQueryModifyAttributeProc != slim_nil) {
			err = (*parser->fClass->fQueryModifyAttributeProc)(parser, in_outline_pix, in_nameid, out_flag);
		} else {
			err = SLIM_E_NOTSUPPORTED;
		}
	}
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_NOTSUPPORTED);
	return err;
}

static slim_int
TNetDoc_NotifyModifyAttribute(TNetDoc *self, slim_pix in_outline_pix, TOutlineNameID *in_nameid, slim_char *in_value_s, slim_int in_value_len, TInvokerInfo *in_invoker)
{
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TContentParser *parser;
	slim_int err;

	if (pane) {
		err = TPageMaker_NotifyModifyAttribute(TBrowserPane_PageMaker(pane), in_outline_pix, in_nameid, in_value_s, in_value_len, in_invoker);
	} else {
		parser = &self->fContentParserStore.uContentParser;
		if (parser->fClass->fNotifyModifyAttributeProc) {
			err = (*parser->fClass->fNotifyModifyAttributeProc)(parser, in_outline_pix, in_nameid, in_value_s, in_value_len);
		} else {
			err = SLIM_E_OK;
		}
	}
	return err;
}

static slim_int
TNetDoc_InitNameIDAttr(TNetDoc *self, slim_pix in_outline_pix, slim_split_ss *in_name, TOutlineNameID *out_nameid)
{
	TPageOutline *outline = &self->fPageOutline;
	TxxMLInfo *ml_info;
	TxxMLAttrInfo *attr_info;
	TOutlineItem *item;
	TxxMLSchemaStore *schema_store;

	item = TPageOutline_LocateItem(outline, in_outline_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_ELEMENT);
	ml_info = item->uElement.fNameID.fxxMLInfo;
	TPageOutline_UnlocateItem(outline, in_outline_pix);

	attr_info = TxxMLSchema_FindAttrByIDSS(ml_info->fDefaultSchema, SLIM_TKID_xxMLEL_ANON, in_name->s, in_name->len);
	schema_store = outline->fClass->fSchemaStore;
	if (attr_info == slim_nil || attr_info->fBase.fID == SLIM_TKID_HTAT_UNKNOWN) {
		if (!TOutlineNameID_FS_Init(out_nameid, &schema_store->fAnonInfo, in_name->s, in_name->len)) {
			return SLIM_E_NOMEM;
		}
	} else {
		TOutlineNameID_TK_Init(out_nameid, ml_info, &attr_info->fBase);
	}
	return SLIM_E_OK;
}

static slim_int
TNetDoc_InitNameIDAttrNS(TNetDoc *self, slim_pix in_outline_pix, slim_split_ss *in_namespaceURI,
	slim_split_ss *in_localname, TOutlineNameID *out_nameid)
{
	TContentParser *parser = &self->fContentParserStore.uContentParser;
	TPageOutline *outline = &self->fPageOutline;
	TOutlineItem_SimpleElement *elem;
	TxxMLSchema *schema, *elem_schema, *attrschema;
	TxxMLAttrInfo *attrinfo;
	TxxMLInfo *info;
	slim_char *elem_uri_s;
	slim_int err, elem_uri_len;
	TFixedString elem_uri;
	slim_split_ss elem_ss;

	elem = TPageOutline_LockItem(outline, in_outline_pix);
	elem_schema = elem->fNameID.fxxMLInfo->fDefaultSchema;
	if (!TOutlineNameID_Lock(&elem->fNameID, slim_true, &elem_ss)) {
		TPageOutline_UnlockItem(outline, in_outline_pix);
		return SLIM_E_NOTSUPPORTED;
	}

	if (elem_schema->fFindAttr2ByX) {
		TPageOutline_ElementURIAndPrefix(outline, in_outline_pix, &elem_uri, slim_nil);
		if (elem_uri) {
			elem_uri_s = TFixedString_Lock(elem_uri);
			elem_uri_len = TFixedString_Length(elem_uri);
		} else {
			elem_uri_s = slim_nil;
			elem_uri_len = 0;
		}
		schema = TContentParser_FindSchemaByNameSpace(parser, in_namespaceURI->s, in_namespaceURI->len);

		/* Ugh!: case sensitive */
		err = (*elem_schema->fFindAttr2ByX)(elem_schema, elem_uri_s, elem_uri_len, elem_ss.s, elem_ss.len,
			schema, in_namespaceURI->s, in_namespaceURI->len, in_localname->s, in_localname->len, &attrschema, &attrinfo);
		TOutlineNameID_Unlock(&elem->fNameID, slim_true);
		TPageOutline_UnlockItem(outline, in_outline_pix);
		if (elem_uri)
			TFixedString_Unlock(elem_uri);
		if (err != SLIM_E_OK)
			return SLIM_E_NOTSUPPORTED; /* append no attribute */
		if (attrschema && attrinfo && attrinfo->fBase.fID != SLIM_TKID_xxMLAT_UNKNOWN) {
			info = TContentParser_FindInfoBySchema(parser, attrschema);
			TOutlineNameID_TK_Init(out_nameid, info, &attrinfo->fBase);
		} else {
			info = &parser->fClass->fSchemaStore->fAnonInfo;
			if (!TOutlineNameID_FS_Init(out_nameid, info, in_localname->s, in_localname->len)) {
				return SLIM_E_NOMEM;
			}
		}
	} else {
		/* Ugh!: */
		TPageOutline_UnlockItem(outline, in_outline_pix);
		return SLIM_E_NOTSUPPORTED;
	}
	return SLIM_E_OK;
}

slim_bool
TNetDoc_AppendAttributeNS(TNetDoc *self, slim_pix in_outline_pix, slim_pix in_attr_pix,
						  slim_split_ss *in_namespaceURI, slim_split_ss *in_prefix, TOutlineNameID *in_nameid,
						  slim_char *in_value_s, slim_int in_value_len, slim_int in_flag)
{
	TPageOutline *outline;
	TCDATAFormatter *formatter;
	slim_bool need_register, ok = slim_true;

	outline = &self->fPageOutline;
	formatter = &self->fContentParserStore.uContentParser.fCDATAFormatter;
	/* new attr pix will be created */
	need_register = (in_flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS))
		&& TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix);
	ok = TPageOutline_AppendAttributeNS(outline, in_outline_pix, in_attr_pix,
		in_namespaceURI, in_prefix, in_nameid, in_value_s, in_value_len, in_flag);
	if (ok && need_register) {
		ok = TPageOutline_RegisterGroupedElem(outline, formatter, in_outline_pix, in_flag);
	}
	return ok;
}

slim_int
TNetDoc_SetElementAttributeNS(TNetDoc *self, slim_pix in_outline_pix, slim_split_ss *in_namespaceURI,
	slim_split_ss *in_prefix, slim_split_ss *in_localname, slim_char *in_value_s, slim_int in_value_len, TInvokerInfo *in_invoker)
{
	TPageOutline *outline;
	TCDATAFormatter *formatter;
	TOutlineItem *item;
	TOutlineAttrItem *attr_item;
	TOutlineNameID nameid;
	slim_int err, flag;
	slim_bool ok, need_register;
	slim_pix index, attr_pix;

	outline = &self->fPageOutline;
	formatter = &self->fContentParserStore.uContentParser.fCDATAFormatter;
	item = TPageOutline_LocateItem(outline, in_outline_pix);
	attr_pix = item->uSimpleElement.fAttrPix;
	TPageOutline_UnlocateItem(outline, in_outline_pix);

	if (in_namespaceURI != slim_nil) {
		index = TPageOutline_FindAttributeNS(outline, attr_pix, in_namespaceURI, in_localname, slim_nil, slim_nil);
	} else {
		index = TPageOutline_FindAttribute(outline, attr_pix, in_localname->s, in_localname->len, slim_nil, slim_nil);
	}
	if (index != slim_pix_nil) {
		/* modify */
		attr_item = TPageOutline_LockItem(outline, index);
		err = TNetDoc_QueryModifyAttribute(self, in_outline_pix, &(attr_item->fNameID), &flag);
		if (err != SLIM_E_OK) {
			TPageOutline_UnlockItem(outline, index);
			return err;
		}
		need_register = (flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS))
			&& TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix);
		if (need_register) {
			ok = TPageOutline_UnregisterGroupedElem(outline, formatter, in_outline_pix, flag);
		} else {
			ok = slim_true;
		}
		if (ok) {
			if (in_namespaceURI != slim_nil) {
				ok = TOutlineAttrItem_ReplaceNS(attr_item, outline, in_namespaceURI, in_prefix, in_value_s, in_value_len);
			} else {
				ok = TOutlineAttrItem_Replace(attr_item, outline, in_value_s, in_value_len);
			}
		}
		if (ok && (!need_register || TPageOutline_RegisterGroupedElem(outline, formatter, in_outline_pix, flag))) {
			err = TNetDoc_NotifyModifyAttribute(self, in_outline_pix, &(attr_item->fNameID), in_value_s, in_value_len, in_invoker);
		} else {
			err = SLIM_E_NOMEM;
		}
		TPageOutline_UnlockItem(outline, index);
	} else {
		/* addition */
		if (in_namespaceURI != slim_nil) {
			err = TNetDoc_InitNameIDAttrNS(self, in_outline_pix, in_namespaceURI, in_localname, &nameid);
		} else {
			err = TNetDoc_InitNameIDAttr(self, in_outline_pix, in_localname, &nameid);
		}
		if (err != SLIM_E_OK)
			return err;
		err = TNetDoc_QueryModifyAttribute(self, in_outline_pix, &nameid, &flag);
		if (err != SLIM_E_OK) {
			TOutlineNameID_Tidy(&nameid);
			return err;
		}
		ok = TNetDoc_AppendAttributeNS(self, in_outline_pix, attr_pix, in_namespaceURI, in_prefix,
			&nameid, in_value_s, in_value_len, flag);
		if (ok) {
			err = TNetDoc_NotifyModifyAttribute(self,  in_outline_pix, &nameid, in_value_s, in_value_len, in_invoker);
		} else {
			err = SLIM_E_NOMEM;
		}
		TOutlineNameID_Tidy(&nameid);
	}
	if (err != SLIM_E_OK)
		return err;
	if (!TNetDoc_NotifyMetainfoPool(self, SLIM_NETDOC_NTFY_ATTR_MODIFY, in_outline_pix))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_int
TNetDoc_RemoveElemAttrNS(TNetDoc *self, slim_pix in_outline_pix, slim_split_ss *in_namespaceURI, slim_split_ss *in_localname, TInvokerInfo *in_invoker)
{
	TPageOutline *outline = &self->fPageOutline;
	TOutlineItem *item;
	TOutlineAttributes *attrs;
	TOutlineAttrItem *attr_item, *temp_item, *pre_item;
	TOutlineNameID tmp_nameid;
	slim_int err, flag;
	slim_bool need_unregister, ok;
	slim_pix index, attr_pix, pre_pix, next_pix;
	slim_split_ss ss;
	slim_bool match;
	TOutlinePrefixInfo *info;
	TFixedString uri;

	item = TPageOutline_LocateItem(outline, in_outline_pix);
	attr_pix = item->uSimpleElement.fAttrPix;
	TPageOutline_UnlocateItem(outline, in_outline_pix);
	if ( attr_pix == slim_pix_nil) {
		return SLIM_E_OK;
	}
	attrs = TPageOutline_LockItem(outline, attr_pix);

	index = attrs->fItemList;
	pre_pix = slim_pix_nil;
	while(index != slim_pix_nil) {
		temp_item = TPageOutline_LocateItem(outline, index);
		if (TOutlineNameID_LockAttribute(&(temp_item->fNameID), &ss)) {
			if (in_namespaceURI == slim_nil) {
				match = slim_ss_istreq_ss(in_localname->s, in_localname->len, ss.s, ss.len);
			} else {
				match = slim_ss_streq_ss(in_localname->s, in_localname->len, ss.s, ss.len);
			}
			TOutlineNameID_UnlockAttribute(&(temp_item->fNameID));
			if (match) {
				if (in_namespaceURI == slim_nil) {
					TPageOutline_UnlocateItem(outline, index);/*unlocate attrs*/
					break;
				}
				if (temp_item->fPrefixInfo) {
					info = TPageOutline_LocateItem(outline, temp_item->fPrefixInfo);
					uri = info->fURI;
					TPageOutline_UnlocateItem(outline, temp_item->fPrefixInfo);
				} else {
					uri = slim_nil;
				}
				if (uri) {
					match = TFixedString_EqualSS(uri, in_namespaceURI->s, in_namespaceURI->len);
				} else {
					match = (in_namespaceURI->len == 0);
				}
 				if (match) {
					TPageOutline_UnlocateItem(outline, index);/*unlocate attrs*/
					break;
				}
			}
		}
		next_pix = temp_item->fNextItemPix;
		TPageOutline_UnlocateItem(outline, index);
		pre_pix = index;
		index = next_pix;
	}

	if (index == slim_pix_nil) {
		TPageOutline_UnlockItem(outline, attr_pix);
		return SLIM_E_OK;
	}

	attr_item = TPageOutline_LockItem(outline, index);
	err = TNetDoc_QueryModifyAttribute(self, in_outline_pix, &(attr_item->fNameID), &flag);
	if (err != SLIM_E_OK) {
		TPageOutline_UnlockItem(outline, index);
		TPageOutline_UnlockItem(outline, attr_pix);
		return err;
	}
	ok = TOutlineNameID_Copy(&tmp_nameid, &(attr_item->fNameID));
	if (!ok) {
		TPageOutline_UnlockItem(outline, index);
		TPageOutline_UnlockItem(outline, attr_pix);
		return SLIM_E_NOMEM;
	}
	need_unregister = (flag & (SLIM_MLAT_FLAG_ID|SLIM_MLAT_FLAG_NAME|SLIM_MLAT_FLAG_CLASS))
		&& TPageOutline_IsAncestorOf(outline, TPageOutline_Root(outline), in_outline_pix);
	if (need_unregister) {
		if (!TPageOutline_UnregisterGroupedElem(outline,
			&self->fContentParserStore.uContentParser.fCDATAFormatter, in_outline_pix, flag)) {
			TPageOutline_UnlockItem(outline, index);
			TPageOutline_UnlockItem(outline, attr_pix);
			TOutlineNameID_Tidy(&tmp_nameid);
			return SLIM_E_NOMEM;
		}
	}

	if (attr_item->fNextItemPix == slim_pix_nil ) { /* this is the last one!*/
		attrs->fLastItemPix = pre_pix;
	}
	if (pre_pix != slim_pix_nil) {
		pre_item = TPageOutline_LocateItem(outline, pre_pix);
		pre_item->fNextItemPix = attr_item->fNextItemPix;
		TPageOutline_UnlocateItem(outline, pre_pix);
	} else {
		attrs->fItemList = attr_item->fNextItemPix;
	}

	TOutlineAttrItem_Tidy(attr_item, outline);
	TPageOutline_UnlockItem(outline, index);
	TPageOutline_RemoveItem(outline, index);

	TPageOutline_UnlockItem(outline, attr_pix);
	err = TNetDoc_NotifyModifyAttribute(self, in_outline_pix, &tmp_nameid, slim_nil, 0, in_invoker);
	TOutlineNameID_Tidy(&tmp_nameid);
	if (err != SLIM_E_OK)
		return err;
	if (!TNetDoc_NotifyMetainfoPool(self, SLIM_NETDOC_NTFY_ATTR_REMOVE, in_outline_pix))
		return SLIM_E_NOMEM;
	return SLIM_E_OK;
}

slim_int
TNetDoc_ModifyPIData(TNetDoc *self, slim_pix in_pix, slim_char *in_data, slim_int in_len)
{
	TPageOutline *outline = TNetDoc_PageOutline(self);
	slim_int off, len, old_off, old_len;

	if (!TPageOutline_WriteContentString(outline, in_data, in_len, &off, &len)) {
		return SLIM_E_NOMEM;
	}
	
	TPageOutline_ModifyPIData(outline, in_pix, off, len, &old_off, &old_len);
	TPageOutline_FreeContentString(outline, old_off, old_len);

	if (!TNetDoc_NotifyMetainfoPool(self, SLIM_NETDOC_NTFY_PI_MODIFY, in_pix)) {
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

slim_int
TNetDoc_ModifyTextData(TNetDoc *self, slim_pix in_pix, slim_char *in_data, slim_int in_len, TInvokerInfo *in_invoker)
{
	TPageOutline *outline = &self->fPageOutline;
	TBrowserPane *pane = self->fNetDocChain->fPane;
	slim_int err, off, len, old_off, old_len;
	TOutlineItem *item;

	if (!TPageOutline_WriteContentString(outline, in_data, in_len, &off, &len)) {
		return SLIM_E_NOMEM;
	}

	item = TPageOutline_LocateItem(outline, in_pix);
	old_off = item->uCharacterData.fOffset;
	TPageOutline_UnlocateItem(outline, in_pix);

	if (pane) {
		err = TPageMaker_ModifyTextData(TBrowserPane_PageMaker(pane), in_pix, off, len, off - old_off, in_invoker);
	} else {
		err = SLIM_E_OK;
	}

	if (err == SLIM_E_OK) {
		TPageOutline_ModifyText(outline, in_pix, off, len, &old_off, &old_len);
		TPageOutline_FreeContentString(outline, old_off, old_len);
		if (!TNetDoc_NotifyMetainfoPool(self, SLIM_NETDOC_NTFY_TEXT_MODIFY, in_pix)) {
			err = SLIM_E_NOMEM;
		}
	} else {
		TPageOutline_FreeContentString(outline, off, len);
	}
	return err;
}

slim_int
TNetDoc_TryAppendTextData(TNetDoc *self, slim_pix in_pix, slim_char *in_s, slim_int in_len, slim_int in_flag)
{
	TPageOutline *outline = &self->fPageOutline;
	TBrowserPane *pane = self->fNetDocChain->fPane;
	TOutlineItem *item;
	slim_int err, new_off, new_len, cur_off, cur_len, tmp_off, tmp_len;
	slim_char *s, *prev_end;
	slim_split_ss ss;
	slim_bool is_enablefreelist;

	item = TPageOutline_LocateItem(outline, in_pix);
	if ((item->uObject.fType->fID != SLIM_OUTLINE_TYPEID_TEXT) ||
		(item->uText.fType->fVariantFlag & (SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_TEXTVARIANT_SHY))) {
		TPageOutline_UnlocateItem(outline, in_pix);
		return SLIM_E_GENERIC; /* fail to append text */
	}
	cur_off = item->uText.fOffset;
	cur_len = item->uText.fLength;
	TPageOutline_UnlocateItem(outline, in_pix);
	is_enablefreelist = TContentString_IsEnableFreeList(&outline->fContentString);
	if (!is_enablefreelist) {
		/* Ugh!: very dirty */
		if (TPageOutline_ContentStringLen(outline) != cur_off + cur_len) {
			return SLIM_E_GENERIC; /* fail to append text */
		}
		SLIM_SPLIT_SS_SET(ss, in_s, in_len);
		if ((cur_len > 0) && (in_flag == SLIM_OUTLINE_TEXTFLAG_NONE)) {
			/* it's need to check for being squeezable white characters between prev text and substring. */
			prev_end = TPageOutline_LocateContentString(outline, cur_off+cur_len-1);
			if (slim_iswhite(*prev_end))
				slim_ss_skipwhite(&ss.s, &ss.len);
			TPageOutline_UnlocateContentString(outline);
			if (ss.len == 0)
				/* all characters are white. */
				return SLIM_E_OK;
		}
		if (!TPageOutline_WriteContentStringX(outline, ss.s, ss.len, in_flag, &new_off, &new_len))
			return SLIM_E_NOMEM;
		item = TPageOutline_LocateItem(outline, in_pix);
		SLIM_ASSERT(item->uText.fOffset + item->uText.fLength == new_off);
		item->uText.fLength += new_len;
		TPageOutline_UnlocateItem(outline, in_pix);
		new_off = cur_off;
		new_len += cur_len;
	} else {
		if (!TPageOutline_WriteContentStringX(outline, in_s, in_len, in_flag, &tmp_off, &tmp_len))
			return SLIM_E_NOMEM;
		if (!TPageOutline_WriteContentStringX(outline, slim_nil, cur_len + tmp_len, SLIM_FLAG_NONE, &new_off, &new_len)) {
			TPageOutline_FreeContentString(outline, tmp_off, tmp_len);
			return SLIM_E_NOMEM;
		}
		s = TPageOutline_LocateContentString(outline, 0);
		slim_memcpy(s + new_off, s + cur_off, cur_len);
		slim_memcpy(s + new_off + cur_len, s + tmp_off, tmp_len);
		TPageOutline_UnlocateContentString(outline);
		TPageOutline_FreeContentString(outline, tmp_off, tmp_len);
	}

	if (pane) {
		err = TPageMaker_AppendTextData(TBrowserPane_PageMaker(pane), in_pix, new_off, new_len, cur_off, cur_len);
	} else {
		err = SLIM_E_OK;
	}

	if (err == SLIM_E_OK) {
		if (is_enablefreelist) {
			TPageOutline_FreeContentString(outline, cur_off, cur_len);
			item = TPageOutline_LocateItem(outline, in_pix);
			item->uText.fOffset = new_off;
			item->uText.fLength = new_len;
			TPageOutline_UnlocateItem(outline, in_pix);
		}
		if (!(self->fFlag & SLIM_NETDOC_PARTIALPARSE)) {
			if (!TNetDoc_NotifyMetainfoPool(self, SLIM_NETDOC_NTFY_TEXT_MODIFY, in_pix))
				err = SLIM_E_NOMEM;
		}
	} else {
		if (is_enablefreelist) {
			TPageOutline_FreeContentString(outline, new_off, new_len);
		}
	}
	return err;
}

slim_int
TNetDoc_SplitText(TNetDoc *self, slim_pix in_pix, slim_int in_offset, slim_pix *out_pix, TInvokerInfo *in_invoker)
{
	TPageOutline *outline;
	slim_pix parent_pix, next_pix;
	TOutlineItem *item;
	slim_int text_off, text_len;
	slim_int variant_flag;
	slim_int offset_bytes;
	slim_int charset;
	slim_char *text_str;
	slim_int err, type_id;
	TString str1, str2;
	slim_pix new_pix;

	outline = TNetDoc_PageOutline(self);
	parent_pix = slim_pix_nil;
	next_pix = slim_pix_nil;
	if (TNetDoc_IsChainedNode(self, in_pix)) {
		parent_pix = TPageOutline_ParentItem(outline, in_pix);
		SLIM_ASSERT(parent_pix);
		next_pix = TPageOutline_NextItem(outline, in_pix);
		err = TNetDoc_InsertBeforeNode(self, parent_pix, next_pix, slim_pix_nil, slim_pix_nil, slim_nil); /* pre-check the availability of the method with using pix_nil */
		if (SLIM_E_OK != err) {
			SLIM_ASSERT(SLIM_E_NOMEM == err || SLIM_E_WOULDBLOCK == err);
			return err;
		}
	}

	item = TPageOutline_LocateItem(outline, in_pix);
	SLIM_ASSERT(item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_TEXT ||
				item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_COMMENT ||
				item->uObject.fType->fID == SLIM_OUTLINE_TYPEID_CDATASECTION);
	text_off = item->uText.fOffset;
	text_len = item->uText.fLength;
	variant_flag = item->uText.fType->fVariantFlag;
	TPageOutline_UnlocateItem(outline, in_pix);

	charset = TPageOutline_ContentStringCharSet(outline);
	text_str = TPageOutline_LockContentString(outline, text_off);
	err = TNetDoc_CalcOffsetBytes(self, text_str, text_len, charset, in_offset, &offset_bytes);
	TPageOutline_UnlockContentString(outline);
	if (SLIM_E_OK != err) {
		return err;
	}

	SLIM_ASSERT(offset_bytes >= 0 && offset_bytes <= text_len);

	text_str = TPageOutline_LockContentString(outline, text_off);
	str1 = String_NewSS(text_str, offset_bytes);
	if (!str1) {
		TPageOutline_UnlockContentString(outline);
		return SLIM_E_NOMEM;
	}
	str2 = String_NewSS(text_str + offset_bytes, text_len - offset_bytes);
	TPageOutline_UnlockContentString(outline);
	if (!str2) {
		TString_Delete(str1);
		return SLIM_E_NOMEM;
	}

	if (item->uText.fLength > offset_bytes) {
		err = TNetDoc_ModifyTextData(self, in_pix, TString_Lock(str1), TString_Length(str1), in_invoker);
		TString_Unlock(str1);
	}
	TString_Delete(str1);
	if (SLIM_E_OK != err) {
		SLIM_ASSERT(SLIM_E_NOMEM == err);
		TString_Delete(str2);
		return SLIM_E_NOMEM;
	}

	type_id = TPageOutline_ItemTypeID(outline, in_pix);
	switch (type_id) {
	case SLIM_OUTLINE_TYPEID_TEXT:
		new_pix = TNetDoc_CreateTextNode(self, TString_Lock(str2), TString_Length(str2), SLIM_OUTLINE_TEXTFLAG_NONE);
		break;
	case SLIM_OUTLINE_TYPEID_COMMENT:
		new_pix = TNetDoc_CreateComment(self, TString_Lock(str2), TString_Length(str2));
		break;
	case SLIM_OUTLINE_TYPEID_CDATASECTION:
		new_pix = TNetDoc_CreateCDATASection(self, TString_Lock(str2), TString_Length(str2));
		break;
	default:
		SLIM_ASSERT(slim_false);
		/* for safety */
		new_pix = TNetDoc_CreateTextNode(self, TString_Lock(str2), TString_Length(str2), SLIM_OUTLINE_TEXTFLAG_NONE);
		break;
	}
	
	TString_Unlock(str2);
	TString_Delete(str2);
	if (!new_pix) {
		return SLIM_E_NOMEM;
	}

	/* inherit variant flag */
	if (variant_flag & (SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_TEXTVARIANT_SHY)) {
		item = TPageOutline_LocateItem(outline, new_pix);
		if (0 < item->uText.fLength) {
			SLIM_ASSERT(offset_bytes == 0);
			item->uText.fType = TOutlineItemTypeByID(SLIM_OUTLINE_TYPEID_TEXT, variant_flag);
		}
		TPageOutline_UnlocateItem(outline, new_pix);
	}

	if (TNetDoc_IsChainedNode(self, in_pix)) {
		SLIM_ASSERT(parent_pix);
		err = TNetDoc_InsertBeforeNode(self, parent_pix, next_pix, new_pix, new_pix, in_invoker);
		SLIM_ASSERT(SLIM_E_WOULDBLOCK != err); /* ensured by pre-checking */
		if (SLIM_E_OK != err) {
			SLIM_ASSERT(SLIM_E_NOMEM == err);
			return SLIM_E_NOMEM;
		}
	}

	PageDepot_NotifyMutation(&self->fClass->fBrowser->fPageDepotClass, self, SLIM_DEPOT_NOTIFY_MUTATION_SPLITTEXT, parent_pix, in_pix, new_pix);

	*out_pix = new_pix;

	return SLIM_E_OK;

}

slim_int
TNetDoc_Normalize(TNetDoc *self, slim_pix in_pix, TInvokerInfo *in_invoker)
{
	slim_int err;
	slim_bool ok;
	TPageOutline *outline;
	TPageOutlineTraverse trav;
	slim_int dir;
	TOutlineItem *item;
	slim_int type1, type2;
	slim_bool is_nbsp_or_shy1, is_nbsp_or_shy2;
	slim_int variant_flag;
	slim_int text_off, text_len;
	slim_char *text_str;
	slim_pix child_pix, next_pix;
	slim_pix first_text_pix, second_text_pix, last_text_pix;
	slim_pix parent_pix;
	TString new_str;
	slim_int new_len;
	TStringFormatCookie cookie;

	err = SLIM_E_OK;
	outline = TNetDoc_PageOutline(self);

	if (!in_pix) {
		return SLIM_E_OK;
	}

	child_pix = TPageOutline_FirstChild(outline, in_pix);
	if (!child_pix) {
		return SLIM_E_OK;
	}

	err = TNetDoc_RemoveChildNode(self, in_pix, slim_pix_nil, slim_pix_nil, slim_nil);  /* pre-check whether descendant node can be removed at once */
	if (SLIM_E_OK != err) {
		if (SLIM_E_WOULDBLOCK == err) {
			return SLIM_E_IOSLEEP; /* means that it is in the tree mutation process */
		}
		return err;
	}

	first_text_pix = second_text_pix = last_text_pix = slim_pix_nil;
	TPageOutlineTraverse_Initialize(&trav, in_pix, SLIM_DOWN);
	do {
		TPageOutlineTraverse_Next(&trav, outline, &child_pix, &dir);
		if (SLIM_DOWN == dir) {
			next_pix = TPageOutline_NextItem(outline, child_pix);
			if (next_pix) {
				type1 = TPageOutline_ItemTypeID(outline, child_pix);
				item = TPageOutline_LocateItem(outline, child_pix);
				is_nbsp_or_shy1 = item->uText.fType->fVariantFlag & (SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_TEXTVARIANT_SHY) ? slim_true : slim_false;
				TPageOutline_UnlocateItem(outline, child_pix);

				type2 = TPageOutline_ItemTypeID(outline, next_pix);
				item = TPageOutline_LocateItem(outline, next_pix);
				is_nbsp_or_shy2 = item->uText.fType->fVariantFlag & (SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_TEXTVARIANT_SHY) ? slim_true : slim_false;
				TPageOutline_UnlocateItem(outline, next_pix);

				if (SLIM_OUTLINE_TYPEID_TEXT == type1 && !is_nbsp_or_shy1 && SLIM_OUTLINE_TYPEID_TEXT == type2 && !is_nbsp_or_shy2) { /* currently nbsp and shy are not supported */
					first_text_pix = child_pix;
					second_text_pix = next_pix;
					break;
				}
			}
		}
	} while (!TPageOutlineTraverse_Visited(&trav, in_pix, SLIM_UP));

	if (!second_text_pix) {
		/* there is no text node pair */
		return SLIM_E_OK;
	}

	new_str = String_NewSS(slim_nil, 0);
	if (!new_str) {
		return SLIM_E_NOMEM;
	}
	TString_ContinueFormat(new_str, &cookie, 0);

	child_pix = first_text_pix;
	ok = slim_true;
	while (child_pix) {
		if (SLIM_OUTLINE_TYPEID_TEXT == TPageOutline_ItemTypeID(outline, child_pix)) {
			last_text_pix = child_pix;
			item = TPageOutline_LocateItem(outline, child_pix);
			variant_flag = item->uText.fType->fVariantFlag;
			text_off = item->uText.fOffset;
			text_len = item->uText.fLength;
			TPageOutline_UnlocateItem(outline, child_pix);

			if (variant_flag & (SLIM_OUTLINE_TEXTVARIANT_NBSP | SLIM_OUTLINE_TEXTVARIANT_SHY)) {
				/* currently nbsp and shy are not supported */
				break;
			}
			text_str = TPageOutline_LockContentString(outline, text_off);
			ok = TString_FormatSS(new_str, &cookie, text_str, text_len);
			TPageOutline_UnlockContentString(outline);
			if (!ok) {
				break;
			}
		} else {
			break;
		}
		child_pix = TPageOutline_NextItem(outline, child_pix);
	}
	new_len = TString_EndFormat(new_str, &cookie);

	if (!ok) {
		TString_Delete(new_str);
		return SLIM_E_NOMEM;
	}

	if (second_text_pix) {
		SLIM_ASSERT(first_text_pix != second_text_pix);
		SLIM_ASSERT(last_text_pix);
		parent_pix = TPageOutline_ParentItem(outline, second_text_pix);
		err = TNetDoc_RemoveChildNode(self, parent_pix, second_text_pix, last_text_pix, in_invoker);
		SLIM_ASSERT(SLIM_E_WOULDBLOCK != err); /* ensured by pre-checking */
	}
	if (SLIM_E_OK == err) {
		SLIM_ASSERT(first_text_pix);
		err = TNetDoc_ModifyTextData(self, first_text_pix, TString_Lock(new_str), new_len, in_invoker);
		TString_Unlock(new_str);
	}
	TString_Delete(new_str);

	if (SLIM_E_OK == err) {
		return SLIM_E_WOULDBLOCK;
	}

	return err;
}

slim_bool
TNetDoc_IsRequestingReplaceElement(TNetDoc *self, slim_opaque in_requester)
{
	TBrowserPane *pane = self->fNetDocChain->fPane;

	if (self->fFlag & SLIM_NETDOC_PARTIALPARSE) {
		if (self->fReplaceRequester == in_requester)
			return slim_true;
	}
	if (pane && TPageMaker_IsRequestingMutation(TBrowserPane_PageMaker(pane), in_requester))
		return slim_true;
	return slim_false;
}

slim_bool
TNetDoc_IsWaitForMutation(TNetDoc *self, slim_pix in_pix)
{
	TPageOutline *outline = &self->fPageOutline;
	TBrowserPane *pane = self->fNetDocChain->fPane;

	if (self->fFlag & SLIM_NETDOC_PARTIALPARSE) {
		if (TPageOutline_IsAncestorOf(outline, self->fReplaceElement, in_pix) ||
			TPageOutline_IsAncestorOf(outline, in_pix, self->fReplaceElement))
			return slim_true;
	}
	if (pane && TPageMaker_IsWaitForMutation(TBrowserPane_PageMaker(pane), in_pix))
		return slim_true;
	return slim_false;
}

slim_bool
TNetDoc_IsWaitForFormat(TNetDoc *self, slim_pix in_pix)
{
	TPageOutline *outline = &self->fPageOutline;
	TBrowserPane *pane = self->fNetDocChain->fPane;

	if (self->fFlag & SLIM_NETDOC_PARTIALPARSE) {
		if (TPageOutline_IsAncestorOf(outline, self->fReplaceElement, in_pix) ||
			TPageOutline_IsAncestorOf(outline, in_pix, self->fReplaceElement))
			return slim_true;
	}
	if (pane && TPageMaker_IsWaitForFormat(TBrowserPane_PageMaker(pane), in_pix))
		return slim_true;
	return slim_false;
}

slim_int
TNetDoc_QueryUnchain(TNetDoc *self, TInvokerInfo *in_invoker, slim_pix in_pix)
{
	TContentParser *parser = &self->fContentParserStore.uContentParser;

	if (parser->fClass == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (parser->fClass->fQueryUnchainProc == slim_nil) {
		return SLIM_E_INVAL;
	}
	return (*parser->fClass->fQueryUnchainProc)(parser, in_invoker, in_pix);
}

slim_int
TNetDoc_NotifyUnchain(TNetDoc *self, slim_pix in_pix, slim_bool in_notify_depot)
{
	TContentParser *parser = &self->fContentParserStore.uContentParser;
	TPageDepotClass *depot_class = &self->fClass->fBrowser->fPageDepotClass;

	if (in_notify_depot) {
		PageDepot_NotifyMutation(depot_class, self, SLIM_DEPOT_NOTIFY_MUTATION_UNCHAIN, in_pix, slim_pix_nil, slim_pix_nil);
	}

	if (parser->fClass == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (parser->fClass->fNotifyUnchainProc == slim_nil) {
		return SLIM_E_INVAL;
	}
	return (*parser->fClass->fNotifyUnchainProc)(parser, in_pix);
}

slim_int
TNetDoc_MakeXMLBaseURL(TNetDoc *self, TURLSchemeInfoClass *in_scheme_class, slim_pix in_elem_pix,
					   slim_int in_dest_charset, TURLString *out_url, slim_int *out_scheme_id)
{
	slim_pix pix, item_pix;
	slim_int off, len, err = SLIM_E_OK;
	slim_bool ok, found;
	TPageOutline *outline = &self->fPageOutline;
	TURLString url, base;
	slim_char *contstr = slim_nil;
	slim_bool meets_abs_url, strict;
	TSpecList stack;
	TListVisit visit;
	slim_offlen item, *pitem;
	slim_int charset, resolve_mode;

	strict = in_scheme_class->fFlag & SLIM_URLSCHEMEINFO_FLAG_STRICT;
	if (in_scheme_class->fFlag & SLIM_URLSCHEMEINFO_FLAG_USE_IDN) {
		resolve_mode = SLIM_URL_RESOLVE_DEFAULT_IDN;
	} else {
		resolve_mode = SLIM_FLAG_NONE;
	}

	ok = TSpecList_Initialize(&stack, sizeof(slim_offlen));
	if (!ok) {
		return SLIM_E_NOMEM;
	}

	/* Build a stack of xml:base */
	pix = in_elem_pix;
	meets_abs_url = slim_false;
	if (strict) {
		contstr = TPageOutline_LockContentString(outline, 0);
	}
	while (pix != slim_pix_nil) {
		found = TPageOutline_FindElemSpecialAttr(outline, pix,
			SLIM_MLAT_FLAG_BASE, slim_nil, &off, &len, slim_nil, slim_nil);
		if (found) {
			item.off = off;
			item.len = len;
			item_pix = TSpecList_Prepend(&stack, &item);
			if (item_pix == slim_pix_nil) {
				err = SLIM_E_NOMEM;
				break;
			}
			if (strict) {
				/* Skip building the stack if absolute URL is met and SLIM_URLSCHEMEINFO_FLAG_STRICT. */
				meets_abs_url = slim_url_is_absolute(contstr + off, len);
				if (meets_abs_url) {
					break;
				}
			}
		}
		pix = TPageOutline_ParentItem(outline, pix);
	}
	if (strict) {
		TPageOutline_UnlockContentString(outline);
	}
	if (err != SLIM_E_OK) {
		TSpecList_Finalize(&stack);
		return err;
	}

	/* Make base URL with the stack */
	charset = TPageOutline_ContentStringCharSet(outline);
	base = meets_abs_url ? (TURLString)slim_nil : URLString_NewUS(TNetDoc_BaseURL(self));
	if (TSpecList_BeginVisit(&stack, slim_pix_nil, &visit)) {
		contstr = TPageOutline_LockContentString(outline, 0);
		pitem = TSpecList_VisitFirst(&stack, &visit);
		while (pitem) {
			err = URLSchemeInfo_MakeResolvedURL(in_scheme_class, base, contstr + pitem->off, pitem->len,
												charset, in_dest_charset, resolve_mode, &url, out_scheme_id);
			SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL || err == SLIM_E_NOMEM);
			if (err != SLIM_E_OK) {
				break;
			}
			if (base) {
				TURLString_Delete(base);
			}
			base = url;
			pitem = TSpecList_VisitNext(&stack, &visit);
		}
		TSpecList_EndVisit(&stack, &visit);
		TPageOutline_UnlockContentString(outline);
	}
	TSpecList_Finalize(&stack);
	if (err != SLIM_E_OK) {
		if (base) {
			TURLString_Delete(base);
		}
		return err;
	}
	SLIM_ASSERT(base != slim_nil);
	*out_url = base;
	return SLIM_E_OK;
}

slim_int
TNetDoc_MakeResolvedURLByXMLBase(TNetDoc *self, TURLSchemeInfoClass *in_scheme_class, slim_pix in_elem_pix,
								 slim_char *in_s, slim_int in_len, slim_int in_src_charset,
								 slim_int in_dest_charset, TURLString *out_url, slim_int *out_scheme_id)
{
	TURLString base;
	slim_int err;
	slim_int resolve_mode;

	if (in_scheme_class->fFlag & SLIM_URLSCHEMEINFO_FLAG_USE_IDN) {
		resolve_mode = SLIM_URL_RESOLVE_DEFAULT_IDN;
	} else {
		resolve_mode = SLIM_FLAG_NONE;
	}

	if (slim_url_is_absolute(in_s, in_len)) {
		base = slim_nil;
	} else {
		err = TNetDoc_MakeXMLBaseURL(self, in_scheme_class, in_elem_pix, in_dest_charset, &base, slim_nil);
		SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL || err == SLIM_E_NOMEM);
		if (err != SLIM_E_OK) {
			return err;
		}
	}
	err = URLSchemeInfo_MakeResolvedURL(in_scheme_class, base, in_s, in_len, in_src_charset, in_dest_charset,
										resolve_mode, out_url, out_scheme_id);
	SLIM_ASSERT(err == SLIM_E_OK || err == SLIM_E_INVAL || err == SLIM_E_NOMEM);
	if (base) {
		TURLString_Delete(base);
	}
	return err;
}

slim_bool
TNetDoc_OutlineEventTarget(TNetDoc *self, slim_pix in_outline_pix, TPageDepot **out_depot, slim_pix *out_event_target_pix)
{
	TBrowserPane *pane;
	TPageEditor *editor;
	TPageOutline *outline;
	TOutlineItem *item;
	slim_pix element_pix, event_target_pix;

	pane = TNetDoc_BrowserPane(self);
	if (pane == slim_nil) {
		*out_depot = slim_nil;
		*out_event_target_pix = slim_pix_nil;
		SLIM_TRACE();
		return slim_true;
	}
	editor = TBrowserPane_PageEditor(pane);
	outline = TNetDoc_PageOutline(self);
	item = TPageOutline_LocateItem(outline, in_outline_pix);
	switch(item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		element_pix = item->uElement.fEditorElement;
		TPageOutline_UnlocateItem(outline, in_outline_pix);
		if (element_pix == slim_pix_nil) {
			element_pix = TPageEditor_NewElement(editor, slim_nil, slim_nil);
			if (element_pix == slim_pix_nil) {
				return slim_false;
			}
			item = TPageOutline_LocateItem(outline, in_outline_pix);
			item->uElement.fEditorElement = element_pix;
			TPageOutline_UnlocateItem(outline, in_outline_pix);
		}
		break;
	case SLIM_OUTLINE_TYPEID_ROOT:
		TPageOutline_UnlocateItem(outline, in_outline_pix);
		if (TPageOutline_Root(outline) == in_outline_pix) {
			element_pix = TPageEditor_ElementRoot(editor);
			break;
		}
		/* DocumentFragment */
		*out_depot = slim_nil;
		*out_event_target_pix = slim_pix_nil;
		SLIM_TRACE();
		return slim_true;
	default:
		TPageOutline_UnlocateItem(outline, in_outline_pix);
		*out_depot = slim_nil;
		*out_event_target_pix = slim_pix_nil;
		SLIM_TRACE();
		return slim_true;
	}
	event_target_pix = TPageEditor_ElementEventTarget(editor, element_pix, in_outline_pix);
	if (event_target_pix == slim_pix_nil) {
		return slim_false;
	}
	*out_depot = TBrowserPane_PageDepot(pane);
	*out_event_target_pix = event_target_pix;
	return slim_true;
}

void
TNetDoc_FindOutlineEventTarget(TNetDoc *self, slim_pix in_outline_pix, TPageDepot **out_depot, slim_pix *out_event_target_pix)
{
	TBrowserPane *pane;
	TPageEditor *editor;
	TPageOutline *outline;
	TOutlineItem *item;
	slim_pix element_pix, event_target_pix;
	TEditorItem_Element *element;

	pane = TNetDoc_BrowserPane(self);
	if (pane == slim_nil) {
		*out_depot = slim_nil;
		*out_event_target_pix = slim_pix_nil;
		return;
	}
	editor = TBrowserPane_PageEditor(pane);
	outline = TNetDoc_PageOutline(self);
	item = TPageOutline_LocateItem(outline, in_outline_pix);
	switch(item->uObject.fType->fID) {
	case SLIM_OUTLINE_TYPEID_ELEMENT:
		element_pix = item->uElement.fEditorElement;
		TPageOutline_UnlocateItem(outline, in_outline_pix);
		if (element_pix == slim_pix_nil) {
			*out_depot = TBrowserPane_PageDepot(pane);
			*out_event_target_pix = slim_pix_nil;
			return;
		}
		break;
	case SLIM_OUTLINE_TYPEID_ROOT:
		TPageOutline_UnlocateItem(outline, in_outline_pix);
		if (TPageOutline_Root(outline) == in_outline_pix) {
			element_pix = TPageEditor_ElementRoot(editor);
			break;
		}
		/* DocumentFragment */
		*out_depot = slim_nil;
		*out_event_target_pix = slim_pix_nil;
		return;
	default:
		TPageOutline_UnlocateItem(outline, in_outline_pix);
		*out_depot = slim_nil;
		*out_event_target_pix = slim_pix_nil;
		return;
	}
	element = TPageEditor_LocateItem(editor, element_pix);
	event_target_pix = element->fEventTarget;
	TPageEditor_UnlocateItem(editor, element_pix);
	*out_depot = TBrowserPane_PageDepot(pane);
	*out_event_target_pix = event_target_pix;
	return;
}
